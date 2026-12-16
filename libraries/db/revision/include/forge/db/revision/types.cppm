module;

#include <boost/describe.hpp>
#include <forge/exceptions/macros.hpp>

#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <string>
#include <vector>

export module forge.db.revision.types;

import forge.db.object.index;
import forge.db.object.object;
import forge.db.object.system;
import forge.db.ids.object_id;
import forge.raw.exceptions;
import forge.raw.raw;

export namespace forge::db::revision {

using revision_id_t = std::uint64_t;

struct prune_options {
   std::uint64_t max_revisions = 0;
   std::uint64_t max_deltas = 0;
};

struct prune_result {
   std::uint64_t revisions_pruned = 0;
   std::uint64_t deltas_pruned = 0;
   std::optional<revision_id_t> last_pruned;
   bool complete = false;
};

struct retention_guard_address {
   std::string family;
   std::vector<std::byte> key;

   bool operator==(const retention_guard_address&) const = default;
};

BOOST_DESCRIBE_STRUCT(retention_guard_address, (), (family, key))

struct state : forge::db::object::system_object<state, forge::db::object::system::type_id::revision_state> {
   using base_type = forge::db::object::system_object<
      state, forge::db::object::system::type_id::revision_state>;

   static constexpr std::uint32_t legacy_format_version = 1;
   static constexpr std::uint32_t current_format_version = legacy_format_version;
   static constexpr std::uint32_t positioned_format_version = 2;

   std::uint32_t format_version = current_format_version;
   revision_id_t next_revision = 1;
   std::optional<revision_id_t> head;
   revision_id_t prune_baseline = 0;
   revision_id_t oldest_retained = 1;
   std::uint64_t next_delta = 1;

   // Logical position of head in a positioned journal. Absent before the first active revision and in v1.
   std::optional<std::uint64_t> position;
   // Logical position of prune_baseline, or the initial position when no revision has been pruned.
   std::optional<std::uint64_t> base_position;

   bool operator==(const state&) const = default;

   template <typename Stream> friend void raw_pack(Stream& stream, const state& value) {
      forge::raw::pack(stream, value.id, value.format_version, value.next_revision, value.head,
                       value.prune_baseline, value.oldest_retained, value.next_delta);
      if (value.format_version == positioned_format_version) {
         forge::raw::pack(stream, value.position, value.base_position);
      }
   }

   template <typename Stream> friend void raw_unpack(Stream& stream, state& value) {
      forge::raw::unpack(stream, value.id, value.format_version);
      if (value.format_version != legacy_format_version && value.format_version != positioned_format_version) {
         FORGE_THROW_EXCEPTION(forge::raw::exceptions::codec_error, "unsupported db revision state version");
      }
      forge::raw::unpack(stream, value.next_revision, value.head, value.prune_baseline, value.oldest_retained,
                         value.next_delta);
      value.position.reset();
      value.base_position.reset();
      if (value.format_version == positioned_format_version) {
         forge::raw::unpack(stream, value.position, value.base_position);
         if (!value.base_position || value.position.has_value() != value.head.has_value()) {
            FORGE_THROW_EXCEPTION(forge::raw::exceptions::codec_error, "invalid db revision position metadata");
         }
      }
   }

   BOOST_DESCRIBE_CLASS(state, (base_type),
                        (format_version, next_revision, head, prune_baseline, oldest_retained, next_delta, position,
                         base_position), (), ())
};

struct entry : forge::db::object::system_object<entry, forge::db::object::system::type_id::revision_entry> {
   using base_type = forge::db::object::system_object<
      entry, forge::db::object::system::type_id::revision_entry>;

   std::optional<revision_id_t> parent;
   std::uint64_t first_delta = 0;
   std::uint64_t delta_count = 0;

   // Logical position of this revision. Absent in v1 entries.
   std::optional<std::uint64_t> position;

   bool operator==(const entry&) const = default;

 private:
   // The allocator never assigns this ID to a delta, so the prefix is unambiguous in nested Raw values.
   static constexpr auto positioned_marker = std::numeric_limits<std::uint64_t>::max();

   template <typename Stream> friend void raw_pack(Stream& stream, const entry& value) {
      forge::raw::pack(stream, value.id, value.parent);
      if (value.position) {
         forge::raw::pack(stream, positioned_marker, value.first_delta, value.delta_count, *value.position);
      } else {
         forge::raw::pack(stream, value.first_delta, value.delta_count);
      }
   }

   template <typename Stream> friend void raw_unpack(Stream& stream, entry& value) {
      forge::raw::unpack(stream, value.id, value.parent, value.first_delta);
      value.position.reset();
      if (value.first_delta == positioned_marker) {
         forge::raw::unpack(stream, value.first_delta, value.delta_count, value.position.emplace());
         if (value.first_delta == positioned_marker) {
            FORGE_THROW_EXCEPTION(forge::raw::exceptions::codec_error, "invalid db revision entry delta range");
         }
      } else {
         forge::raw::unpack(stream, value.delta_count);
      }
   }

 public:
   BOOST_DESCRIBE_CLASS(entry, (base_type), (parent, first_delta, delta_count, position), (), ())
};

struct delta : forge::db::object::system_object<delta, forge::db::object::system::type_id::revision_delta> {
   using base_type = forge::db::object::system_object<
      delta, forge::db::object::system::type_id::revision_delta>;

   revision_id_t revision = 0;
   std::uint64_t ordinal = 0;
   std::string family;
   std::vector<std::byte> key;
   std::optional<std::vector<std::byte>> before;
   std::optional<retention_guard_address> retention_guard;

   bool operator==(const delta&) const = default;

   BOOST_DESCRIBE_CLASS(delta, (base_type),
                        (revision, ordinal, family, key, before, retention_guard), (), ())
};

struct state_by_id;
struct entry_by_id;
struct delta_by_id;

using state_index = forge::db::object::object_index<
   state, forge::db::object::indexed_by<forge::db::object::primary_unique<state_by_id>>>;
using entry_index = forge::db::object::object_index<
   entry, forge::db::object::indexed_by<forge::db::object::primary_unique<entry_by_id>>>;
using delta_index = forge::db::object::object_index<
   delta, forge::db::object::indexed_by<forge::db::object::primary_unique<delta_by_id>>>;

inline constexpr auto state_id = state::id_t{0};

} // namespace forge::db::revision

export namespace forge::db::object {

template <> struct index_for_id<forge::db::revision::state::id_t> {
   using type = forge::db::revision::state_index;
};

template <> struct index_for_id<forge::db::revision::entry::id_t> {
   using type = forge::db::revision::entry_index;
};

template <> struct index_for_id<forge::db::revision::delta::id_t> {
   using type = forge::db::revision::delta_index;
};

} // namespace forge::db::object
