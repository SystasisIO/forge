module;

#include <forge/exceptions/macros.hpp>

#include <boost/asio/awaitable.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <typeindex>
#include <utility>
#include <vector>

module forge.db.revision.store;

import forge.db.core.exceptions;
import forge.db.core.record;
import forge.db.ids.object_id;
import forge.db.object.registration;
import forge.db.object.system;
import forge.db.revision.exceptions;
import forge.raw.raw;

#include "details/codec.hxx"
#include "details/store_impl.hxx"
#include "details/transaction_impl.hxx"

namespace forge::db::revision {

namespace {

bool same_owner(const std::shared_ptr<forge::db::core::driver>& left,
                const std::shared_ptr<forge::db::core::driver>& right) noexcept {
   const auto less = std::owner_less<std::shared_ptr<forge::db::core::driver>>{};
   return !less(left, right) && !less(right, left);
}

bool is_positioned(const state& value) noexcept {
   return value.format_version == state::positioned_format_version;
}

void validate_state(const state& value) {
   if (value.id != state_id || (value.format_version != state::legacy_format_version && !is_positioned(value)) ||
       value.next_revision == 0 || value.next_delta == 0 ||
       (value.head && *value.head >= value.next_revision) ||
       value.oldest_retained == 0 || value.oldest_retained > value.next_revision ||
       value.prune_baseline >= value.oldest_retained) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision state is inconsistent");
   }
   if (!is_positioned(value)) {
      return;
   }
   if (!value.base_position || value.next_revision == 1U || value.position.has_value() != value.head.has_value()) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision position metadata is inconsistent");
   }
   if (!value.head) {
      if (value.prune_baseline != 0U || value.oldest_retained != value.next_revision) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "empty positioned revision history is inconsistent");
      }
      return;
   }
   if (*value.head == value.prune_baseline) {
      if (value.prune_baseline == 0U || value.position != value.base_position ||
          value.oldest_retained != value.next_revision) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision position differs from its prune baseline");
      }
      return;
   }
   const auto base_revision = value.prune_baseline == 0U ? value.oldest_retained : value.prune_baseline;
   if (*value.head < value.oldest_retained || *value.position < *value.base_position ||
       (value.prune_baseline != 0U && value.position == value.base_position) ||
       *value.position - *value.base_position > *value.head - base_revision) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision head position is inconsistent");
   }
}

// Adjacent retained revisions advance exactly one logical position, even when their IDs have gaps.
void require_position_step(std::optional<std::uint64_t> parent, std::optional<std::uint64_t> child) {
   if (parent.has_value() != child.has_value() ||
       (parent && (*parent == std::numeric_limits<std::uint64_t>::max() || *child != *parent + 1U))) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision positions are not contiguous");
   }
}

void require_entry_position(const state& current, const entry& value) {
   if (value.position.has_value() != is_positioned(current) ||
       (is_positioned(current) && value.parent == std::optional<revision_id_t>{0U})) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry does not match the journal format");
   }
}

void require_oldest_position(const state& current, const entry& value) {
   if (!is_positioned(current)) {
      return;
   }
   if (current.prune_baseline == 0U) {
      if (value.parent || value.position != current.base_position) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "first db revision does not match its initial position");
      }
   } else {
      if (value.parent != current.prune_baseline) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "oldest db revision does not follow the prune baseline");
      }
      require_position_step(current.base_position, value.position);
   }
}

void require_retained_parent(const state& current, const entry& value) {
   if (value.id.instance == current.oldest_retained) {
      require_oldest_position(current, value);
   } else if (!value.parent || *value.parent < current.oldest_retained) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision parent is not retained");
   }
}

boost::asio::awaitable<state>
read_state(auto& active, const forge::db::core::family& family) {
   const auto encoded = co_await active.get(family, detail::state_key());
   if (!encoded) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision state record is missing");
   }
   auto value = detail::decode<state>(*encoded, "state");
   validate_state(value);
   co_return value;
}

boost::asio::awaitable<state>
lock_state(forge::db::core::transaction& active, const forge::db::core::family& family) {
   if (!active.capabilities().record_locks) {
      FORGE_THROW_EXCEPTION(exceptions::unsupported_operation,
                            "db revision requires backend record locks");
   }
   const auto encoded = co_await active.get_for_update(family, detail::state_key());
   if (!encoded) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision state record is missing");
   }
   auto value = detail::decode<state>(*encoded, "state");
   validate_state(value);
   co_return value;
}

entry decode_entry(const std::vector<std::byte>& encoded, const forge::db::core::record_key& key,
                   const state& current) {
   auto value = detail::decode<entry>(encoded, "entry");
   if (key != detail::entry_key(value.id.instance) ||
       (value.parent && *value.parent >= value.id.instance)) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry id is inconsistent");
   }
   require_entry_position(current, value);
   return value;
}

boost::asio::awaitable<entry>
read_entry(forge::db::core::transaction& active, const forge::db::core::family& family, revision_id_t id,
           const state& current) {
   const auto key = detail::entry_key(id);
   const auto encoded = co_await active.get(family, key);
   if (!encoded) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry is missing",
                            forge::exceptions::ctx("revision", id));
   }
   co_return decode_entry(*encoded, key, current);
}

void require_retained_entry(const state& current, const entry& value) {
   const auto id = value.id.instance;
   if (id < current.oldest_retained || id > *current.head) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry is outside the retained range");
   }
   if (id == current.oldest_retained && value.parent.value_or(0U) != current.prune_baseline) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "oldest db revision does not follow the prune baseline");
   }
   require_retained_parent(current, value);
   if (id == *current.head && value.position != current.position) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision head entry does not match its logical position");
   }
   if (value.position) {
      const auto base_id = current.prune_baseline == 0U ? current.oldest_retained : current.prune_baseline;
      const auto base = *current.base_position;
      const auto head = *current.position;
      const auto position = *value.position;
      if (position < base || position > head || (id > base_id && position == base) ||
          position - base > id - base_id || head - position > *current.head - id) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry position is outside the retained range");
      }
   }
}

boost::asio::awaitable<entry>
read_lookup_entry(forge::db::core::snapshot& active, const forge::db::core::family& family, revision_id_t id,
                  const state& current) {
   // A reverted revision leaves an ID gap. Its successor links across a legitimate gap.
   const auto range = forge::db::core::record_range{
      .begin = detail::entry_key(id),
      .end = detail::entry_key(*current.head + 1U),
   };
   const auto page = co_await active.scan_page(family, range, forge::db::core::page_request{.limit = 2U});
   if (page.entries.empty()) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision retained range is incomplete");
   }
   const auto& record = page.entries.front();
   auto value = decode_entry(record.value, record.key, current);
   require_retained_entry(current, value);
   if (value.id.instance < id) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry is outside the retained lookup range");
   }
   if (value.id.instance != id) {
      if (id == current.oldest_retained || !value.parent || *value.parent >= id) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision entry is missing inside the retained chain");
      }
      FORGE_THROW_EXCEPTION(exceptions::change_not_found, "db revision is not retained");
   }
   if (id != *current.head) {
      if (page.entries.size() != 2U) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision retained successor is missing");
      }
      const auto& next_record = page.entries[1];
      const auto next = decode_entry(next_record.value, next_record.key, current);
      require_retained_entry(current, next);
      if (next.parent != id) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision retained successor has the wrong parent");
      }
      require_position_step(value.position, next.position);
   }
   co_return value;
}

boost::asio::awaitable<std::optional<entry>>
read_next_entry(forge::db::core::transaction& active,
                const forge::db::core::family& family,
                const entry& current) {
   const auto current_key = detail::entry_key(current.id.instance);
   const auto page = co_await active.scan_page(
      family,
      forge::db::core::record_range{
         .begin = current_key,
         .end = detail::entry_key(std::numeric_limits<revision_id_t>::max()),
      },
      forge::db::core::page_request{
         .after = forge::db::core::cursor{.boundary = current_key},
         .limit = 1U,
      });
   if (page.entries.empty()) {
      co_return std::nullopt;
   }

   auto value = detail::decode<entry>(page.entries.front().value, "entry");
   if (page.entries.front().key != detail::entry_key(value.id.instance) ||
       value.id.instance <= current.id.instance ||
       value.parent != std::optional<revision_id_t>{current.id.instance}) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                            "db revision retained chain is inconsistent");
   }
   require_position_step(current.position, value.position);
   co_return value;
}

boost::asio::awaitable<void> validate_positioned_head(forge::db::core::transaction& active,
                                                     const forge::db::core::family& family,
                                                     const state& current, const entry& head) {
   if (head.position != current.position) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision head entry does not match its logical position");
   }
   require_retained_parent(current, head);
   if (head.id.instance != current.oldest_retained) {
      const auto parent = co_await read_entry(active, family, *head.parent, current);
      require_retained_parent(current, parent);
      require_position_step(parent.position, head.position);
   }
}

boost::asio::awaitable<void> validate_head(forge::db::core::transaction& active,
                                          const forge::db::core::family& family, const state& current) {
   if (!current.head || *current.head == current.prune_baseline) {
      co_return;
   }
   const auto head = co_await read_entry(active, family, *current.head, current);
   if (is_positioned(current)) {
      co_await validate_positioned_head(active, family, current, head);
   }
}

boost::asio::awaitable<void> require_initial_journal(forge::db::core::transaction& active,
                                                    const forge::db::core::family& family, const state& current) {
   auto initial = state{};
   initial.id = state_id;
   if (current != initial) {
      FORGE_THROW_EXCEPTION(exceptions::unsupported_operation,
                            "logical position requires the first revision of a fresh journal");
   }

   // These reserved system records are contiguous. Include the largest delta key in the bounded range.
   auto end = detail::delta_key(std::numeric_limits<std::uint64_t>::max()).bytes();
   end.push_back(std::byte{});
   const auto first = detail::state_key();
   const auto records = co_await active.scan_page(
       family, {.begin = first, .end = forge::db::core::record_key{std::move(end)}},
       {.after = forge::db::core::cursor{.boundary = first}, .limit = 1U});
   if (!records.entries.empty()) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "fresh db revision state has journal records");
   }
}

void require_delta_range(const entry& revision_entry) {
   if (revision_entry.delta_count == 0) {
      if (revision_entry.first_delta != 0) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "empty db revision has a delta range");
      }
      return;
   }
   if (revision_entry.first_delta == 0 ||
       revision_entry.delta_count > std::numeric_limits<std::uint64_t>::max() - revision_entry.first_delta) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision delta range is invalid");
   }
}

boost::asio::awaitable<std::vector<std::byte>>
read_delta_record(auto& active, const forge::db::core::family& family, std::uint64_t id) {
   auto encoded = co_await active.get(family, detail::delta_key(id));
   if (!encoded) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision delta is missing",
                            forge::exceptions::ctx("delta", id));
   }
   co_return std::move(*encoded);
}

delta decode_delta(const std::vector<std::byte>& encoded, const entry& revision_entry, std::uint64_t ordinal) {
   auto value = detail::decode<delta>(encoded, "delta");
   if (value.id.instance != revision_entry.first_delta + ordinal || value.revision != revision_entry.id.instance ||
       value.ordinal != ordinal || value.family.empty() || value.key.empty()) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision delta is inconsistent");
   }
   if (value.retention_guard && (value.retention_guard->family.empty() || value.retention_guard->key.empty())) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision retention guard is inconsistent");
   }
   return value;
}

boost::asio::awaitable<std::vector<delta>>
read_deltas(forge::db::core::transaction& active, const forge::db::core::family& family, const entry& revision_entry) {
   require_delta_range(revision_entry);
   auto result = std::vector<delta>{};
   for (auto ordinal = std::uint64_t{0}; ordinal < revision_entry.delta_count; ++ordinal) {
      const auto encoded = co_await read_delta_record(active, family, revision_entry.first_delta + ordinal);
      result.push_back(decode_delta(encoded, revision_entry, ordinal));
   }
   co_return result;
}

void require_control_transaction(const forge::db::core::transaction& active) {
   if (active.has_participant("forge.db.revision")) {
      FORGE_THROW_EXCEPTION(exceptions::unsupported_operation,
                            "db revision control operation cannot run inside a revision scope");
   }
}

} // namespace

store::impl::impl(std::shared_ptr<forge::db::core::driver> driver_value,
                  forge::db::object::store objects_value)
    : driver{std::move(driver_value)},
      objects{std::move(objects_value)},
      family{forge::db::object::system::access::family(objects)} {
   if (!driver || !same_owner(driver, forge::db::object::system::access::driver(objects))) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_store,
                            "db revision and db object stores must share one driver");
   }
}

boost::asio::awaitable<void> store::impl::require_pristine(forge::db::object::transaction& active) {
   auto encoded = co_await forge::db::object::system::access::inspect_pristine_revision(objects, active);
   const auto current = detail::decode<state>(encoded, "state");
   validate_state(current);
   auto initial = state{};
   initial.id = state_id;
   if (current != initial || encoded != detail::encode(initial)) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision state is not pristine");
   }
}

boost::asio::awaitable<std::optional<std::vector<std::byte>>>
store::impl::get_before(forge::db::core::snapshot view, revision_id_t revision, forge::db::ids::object_id id,
                        forge::db::object::registration model, std::uint64_t max_deltas, std::size_t max_bytes) const {
   if (!view.active() || !view.belongs_to(*driver)) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_store, "db revision lookup requires a same-origin snapshot");
   }
   if (max_deltas == 0U || max_bytes == 0U) {
      FORGE_THROW_EXCEPTION(exceptions::lookup_limit_exceeded, "db revision lookup bounds must be positive");
   }
   objects.require_registered(model);
   const auto current = co_await read_state(view, family);
   if (revision != 0U && revision <= current.prune_baseline) {
      FORGE_THROW_EXCEPTION(exceptions::revision_pruned, "db revision is no longer retained");
   }
   if (!current.head || revision < current.oldest_retained || revision > *current.head) {
      FORGE_THROW_EXCEPTION(exceptions::change_not_found, "db revision is not retained");
   }

   const auto metadata = co_await read_lookup_entry(view, family, revision, current);
   require_delta_range(metadata);
   if (metadata.first_delta + metadata.delta_count > current.next_delta) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision delta range is outside the journal");
   }
   if (metadata.delta_count > max_deltas) {
      FORGE_THROW_EXCEPTION(exceptions::lookup_limit_exceeded, "db revision lookup exceeds its delta limit");
   }

   const auto key = forge::db::object::system::access::record_key(id);
   auto matched = std::optional<delta>{};
   auto remaining_bytes = max_bytes;
   for (auto ordinal = std::uint64_t{0}; ordinal < metadata.delta_count; ++ordinal) {
      if (remaining_bytes == 0U) {
         FORGE_THROW_EXCEPTION(exceptions::lookup_limit_exceeded, "db revision lookup exceeds its byte limit");
      }
      const auto encoded = co_await read_delta_record(view, family, metadata.first_delta + ordinal);
      if (encoded.size() > remaining_bytes) {
         FORGE_THROW_EXCEPTION(exceptions::lookup_limit_exceeded, "db revision lookup exceeds its byte limit");
      }
      remaining_bytes -= encoded.size();
      auto value = decode_delta(encoded, metadata, ordinal);
      if (value.family == family.name && value.key == key.bytes()) {
         if (matched) {
            FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision contains duplicate changes for one object");
         }
         matched.emplace(std::move(value));
      }
   }
   if (!matched) {
      FORGE_THROW_EXCEPTION(exceptions::change_not_found, "db revision contains no effective change for the object");
   }
   co_return std::move(matched->before);
}

boost::asio::awaitable<void> store::impl::initialize(bool create_missing) {
   forge::db::object::system::access::register_object<state_index>(objects);
   forge::db::object::system::access::register_object<entry_index>(objects);
   forge::db::object::system::access::register_object<delta_index>(objects);

   auto active = co_await driver->begin_transaction();
   if (!create_missing) {
      auto error = std::exception_ptr{};
      try {
         const auto capabilities = active.capabilities();
         if (!capabilities.record_locks) {
            FORGE_THROW_EXCEPTION(exceptions::unsupported_operation, "db revision requires backend record locks");
         }
         const auto current = co_await read_state(active, family);
         // Without a snapshot, separate reads can observe different commits.
         if (capabilities.snapshot_reads) {
            co_await validate_head(active, family, current);
         }
      } catch (...) {
         error = std::current_exception();
      }
      // No journal/Object participant or mutation was admitted. Rollback is
      // nevertheless mandatory and must succeed before publishing this store.
      // Core closes/retires its SAME session even when rollback reports failure.
      co_await active.rollback();
      if (error) {
         std::rethrow_exception(error);
      }
      co_return;
   }
   auto error = std::exception_ptr{};
   try {
      auto object_scope = co_await objects.join(active);
      static_cast<void>(object_scope);
      if (!active.capabilities().record_locks) {
         FORGE_THROW_EXCEPTION(exceptions::unsupported_operation,
                               "db revision requires backend record locks");
      }
      const auto existing = co_await active.get_for_update(family, detail::state_key());
      if (!existing) {
         auto initial = state{};
         initial.id = state_id;
         co_await active.put(family, detail::state_key(), detail::encode(initial));
      } else {
         const auto current = detail::decode<state>(*existing, "state");
         validate_state(current);
         co_await validate_head(active, family, current);
      }
      co_await active.commit();
   } catch (...) {
      error = std::current_exception();
   }
   if (error) {
      try {
         co_await active.rollback();
      } catch (...) {
      }
      std::rethrow_exception(error);
   }
}

boost::asio::awaitable<scope>
store::impl::join(forge::db::core::transaction& active, std::optional<std::uint64_t> initial_position) {
   require_joinable(active);
   auto current = co_await read_state(active, family);
   auto participant = std::make_shared<detail::transaction_impl>(family, std::move(current));
   active.attach_participant(participant);
   try {
      auto locked = co_await lock_state(active, family);
      if (initial_position) {
         co_await require_initial_journal(active, family, locked);
         locked.format_version = state::positioned_format_version;
         locked.base_position = initial_position;
      } else {
         co_await validate_head(active, family, locked);
      }
      participant->reset_state(std::move(locked));
   } catch (...) {
      participant->invalidate();
      throw;
   }
   co_return scope{participant->id(), participant->position()};
}

void store::impl::require_joinable(const forge::db::core::transaction& active, bool require_known_origin) const {
   if (require_known_origin && active.active() && !active.belongs_to(*driver)) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_store,
                            "initial db revision requires a transaction from the store's driver");
   }
   if (active.has_participant("forge.db.revision")) {
      FORGE_THROW_EXCEPTION(exceptions::unsupported_operation,
                            "db transaction already has a revision scope");
   }
}

void store::impl::require_control(const forge::db::core::transaction& active) const {
   require_control_transaction(active);
}

boost::asio::awaitable<void>
store::impl::revert(forge::db::core::transaction& active, revision_id_t expected_head) {
   require_control_transaction(active);
   auto current = co_await lock_state(active, family);
   if (!current.head || *current.head != expected_head) {
      FORGE_THROW_EXCEPTION(exceptions::stale_head, "db revision head does not match expected value",
                            forge::exceptions::ctx("expected", expected_head));
   }
   if (expected_head <= current.prune_baseline) {
      FORGE_THROW_EXCEPTION(exceptions::revision_pruned,
                            "db revision head no longer has retained undo data",
                            forge::exceptions::ctx("revision", expected_head));
   }

   const auto revision_entry = co_await read_entry(active, family, expected_head, current);
   if (revision_entry.position != current.position) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state, "db revision head entry does not match its logical position");
   }
   const auto positioned = is_positioned(current);
   if (positioned) {
      require_retained_parent(current, revision_entry);
   }
   auto restored_head = std::optional<entry>{};
   auto parent_position = std::optional<std::uint64_t>{};
   if (revision_entry.parent) {
      if (*revision_entry.parent < current.prune_baseline) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                               "db revision parent is older than the prune baseline");
      }
      if (*revision_entry.parent > current.prune_baseline) {
         restored_head.emplace(co_await read_entry(active, family, *revision_entry.parent, current));
         const auto child = co_await read_next_entry(active, family, *restored_head);
         if (!child || child->id.instance != expected_head) {
            FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                                  "db revision parent chain is inconsistent");
         }
         parent_position = restored_head->position;
      } else {
         parent_position = current.base_position;
      }
   } else if (current.prune_baseline != 0) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                            "db revision parent is missing after the prune baseline");
   }

   current.head = revision_entry.parent;
   current.position = parent_position;
   if (current.oldest_retained == expected_head) {
      current.oldest_retained = current.next_revision;
   }
   if (positioned) {
      validate_state(current);
      if (restored_head) {
         co_await validate_positioned_head(active, family, current, *restored_head);
      }
   }

   const auto deltas = co_await read_deltas(active, family, revision_entry);
   for (auto iterator = deltas.rbegin(); iterator != deltas.rend(); ++iterator) {
      auto target_family = forge::db::core::family{iterator->family};
      auto target_key = forge::db::core::record_key{iterator->key};
      if (iterator->before) {
         co_await active.put(std::move(target_family), std::move(target_key), *iterator->before);
      } else {
         co_await active.erase(std::move(target_family), std::move(target_key));
      }
   }
   for (const auto& value : deltas) {
      if (value.retention_guard) {
         co_await active.erase(
            forge::db::core::family{value.retention_guard->family},
            forge::db::core::record_key{value.retention_guard->key});
      }
      co_await active.erase(family, detail::delta_key(value.id.instance));
   }
   co_await active.erase(family, detail::entry_key(expected_head));

   co_await active.put(family, detail::state_key(), detail::encode(current));
}

boost::asio::awaitable<prune_result>
store::impl::prune_through(forge::db::core::transaction& active,
                          revision_id_t inclusive_boundary,
                          prune_options options) {
   require_control_transaction(active);
   if (options.max_revisions == 0 || options.max_deltas == 0) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_prune, "db revision prune limits must be positive");
   }
   auto current = co_await lock_state(active, family);
   if (!current.head || inclusive_boundary >= *current.head) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_prune,
                            "db revision prune boundary must be older than the active head");
   }
   if (inclusive_boundary <= current.prune_baseline) {
      co_return prune_result{.complete = true};
   }
   co_await validate_head(active, family, current);
   const auto boundary_record = co_await active.get(family, detail::entry_key(inclusive_boundary));
   if (!boundary_record) {
      FORGE_THROW_EXCEPTION(exceptions::invalid_prune,
                            "db revision prune boundary is not retained");
   }
   const auto boundary_entry = detail::decode<entry>(*boundary_record, "entry");
   if (boundary_entry.id.instance != inclusive_boundary ||
       (boundary_entry.parent && *boundary_entry.parent >= inclusive_boundary)) {
      FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                            "db revision prune boundary is inconsistent");
   }
   require_entry_position(current, boundary_entry);

   struct planned_revision {
      entry metadata;
      std::vector<delta> deltas;
      revision_id_t next = 0;
   };
   auto planned = std::vector<planned_revision>{};
   auto cursor = current.oldest_retained;
   auto delta_count = std::uint64_t{0};
   while (cursor <= inclusive_boundary && planned.size() < options.max_revisions) {
      auto metadata = co_await read_entry(active, family, cursor, current);
      if (cursor == current.oldest_retained) {
         require_oldest_position(current, metadata);
      }
      if (metadata.delta_count > options.max_deltas - delta_count) {
         if (planned.empty()) {
            FORGE_THROW_EXCEPTION(exceptions::prune_limit_too_small,
                                  "db revision delta limit cannot hold the first complete revision");
         }
         break;
      }
      auto deltas = co_await read_deltas(active, family, metadata);
      const auto next = co_await read_next_entry(active, family, metadata);
      const auto next_id = next ? next->id.instance : current.next_revision;
      if (metadata.id.instance != *current.head && !next) {
         FORGE_THROW_EXCEPTION(exceptions::corrupt_state,
                               "db revision retained chain ends before head");
      }
      delta_count += metadata.delta_count;
      planned.push_back(planned_revision{
         .metadata = std::move(metadata),
         .deltas = std::move(deltas),
         .next = next_id,
      });
      cursor = next_id;
   }

   auto result = prune_result{};
   for (const auto& revision : planned) {
      for (const auto& value : revision.deltas) {
         if (value.retention_guard) {
            co_await active.erase(
               forge::db::core::family{value.retention_guard->family},
               forge::db::core::record_key{value.retention_guard->key});
         }
         co_await active.erase(family, detail::delta_key(value.id.instance));
         ++result.deltas_pruned;
      }
      co_await active.erase(family, detail::entry_key(revision.metadata.id.instance));
      result.last_pruned = revision.metadata.id.instance;
      ++result.revisions_pruned;
   }

   if (result.last_pruned) {
      current.prune_baseline = *result.last_pruned;
      current.base_position = planned.back().metadata.position;
      current.oldest_retained = planned.back().next;
      co_await active.put(family, detail::state_key(), detail::encode(current));
   }
   result.complete = current.oldest_retained > inclusive_boundary;
   co_return result;
}

} // namespace forge::db::revision
