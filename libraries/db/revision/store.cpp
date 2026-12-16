module;

#include <forge/exceptions/macros.hpp>
#include <forge/log/macros.hpp>

#include <boost/asio/awaitable.hpp>

#include <cstddef>
#include <exception>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

module forge.db.revision.store;

import forge.db.core.record;
import forge.db.ids.object_id;
import forge.log.logger;
import forge.db.object.registration;
import forge.db.object.system;
import forge.db.revision.exceptions;

#include "details/store_impl.hxx"

namespace forge::db::revision {

store::store(std::shared_ptr<impl> implementation)
    : impl_{std::move(implementation)} {}

boost::asio::awaitable<store>
store::open(std::shared_ptr<forge::db::core::driver> driver,
            forge::db::object::store objects) {
   co_return co_await open_impl(std::move(driver), std::move(objects), true);
}

boost::asio::awaitable<store> store::open_existing(std::shared_ptr<forge::db::core::driver> driver,
                                                   forge::db::object::store objects) {
   co_return co_await open_impl(std::move(driver), std::move(objects), false);
}

boost::asio::awaitable<store> store::open_impl(std::shared_ptr<forge::db::core::driver> driver,
                                               forge::db::object::store objects, bool initialize) {
   auto implementation = std::make_shared<impl>(std::move(driver), std::move(objects));
   try {
      co_await implementation->initialize(initialize);
   } catch (const exceptions::corrupt_state&) {
      elog("forge.db.revision", "revision initialization rejected",
           ("event", "initialization.rejected")("reason", "corrupt_state"));
      throw;
   }
   dlog("forge.db.revision", "revision store initialized", ("event", "store.initialized"));
   co_return store{std::move(implementation)};
}

boost::asio::awaitable<void> store::require_pristine(forge::db::object::transaction& active) {
   // Exact owning Object impl, not its family/participant name.
   auto objects = co_await impl_->objects.join(active);
   impl_->require_joinable(objects.db_transaction());
   co_await impl_->require_pristine(objects);
}

boost::asio::awaitable<scope> store::join(forge::db::core::transaction& active) {
   return join_impl(active, std::nullopt);
}

boost::asio::awaitable<scope> store::join(forge::db::object::transaction& active) {
   return join_impl(active, std::nullopt);
}

boost::asio::awaitable<scope> store::join_initial(forge::db::core::transaction& active, std::uint64_t position) {
   return join_impl(active, position);
}

boost::asio::awaitable<scope> store::join_initial(forge::db::object::transaction& active, std::uint64_t position) {
   return join_impl(active, position);
}

boost::asio::awaitable<scope> store::join_impl(forge::db::core::transaction& active,
                                               std::optional<std::uint64_t> initial_position) {
   impl_->require_joinable(active, initial_position.has_value());
   if (!forge::db::object::system::access::joined(impl_->objects, active)) {
      auto objects = co_await impl_->objects.join(active);
      static_cast<void>(objects);
   }
   co_return co_await impl_->join(active, initial_position);
}

boost::asio::awaitable<scope> store::join_impl(forge::db::object::transaction& active,
                                               std::optional<std::uint64_t> initial_position) {
   impl_->require_joinable(active.db_transaction(), initial_position.has_value());
   auto objects = co_await impl_->objects.join(active);
   static_cast<void>(objects);
   co_return co_await impl_->join(active.db_transaction(), initial_position);
}

boost::asio::awaitable<transaction> store::begin_transaction() {
   return begin_impl(std::nullopt);
}

boost::asio::awaitable<transaction> store::begin_initial_transaction(std::uint64_t position) {
   return begin_impl(position);
}

boost::asio::awaitable<std::optional<std::vector<std::byte>>>
store::get_before_bytes(forge::db::core::snapshot view, revision_id_t revision, forge::db::ids::object_id id,
                        forge::db::object::registration model, std::uint64_t max_deltas, std::size_t max_bytes) const {
   return impl_->get_before(std::move(view), revision, id, model, max_deltas, max_bytes);
}

void store::fail_before_image(const char* message) {
   FORGE_THROW_EXCEPTION(exceptions::corrupt_state, message);
}

boost::asio::awaitable<transaction> store::begin_impl(std::optional<std::uint64_t> initial_position) {
   auto active = co_await impl_->driver->begin_transaction();
   auto error = std::exception_ptr{};
   auto joined = scope{};
   try {
      joined = co_await join_impl(active, initial_position);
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
   co_return transaction{std::move(active), std::move(joined)};
}

boost::asio::awaitable<void>
store::revert(forge::db::core::transaction& active, revision_id_t expected_head) {
   impl_->require_control(active);
   if (!forge::db::object::system::access::joined(impl_->objects, active)) {
      auto objects = co_await impl_->objects.join(active);
      static_cast<void>(objects);
   }
   co_await impl_->revert(active, expected_head);
}

boost::asio::awaitable<void>
store::revert(forge::db::object::transaction& active, revision_id_t expected_head) {
   impl_->require_control(active.db_transaction());
   auto objects = co_await impl_->objects.join(active);
   static_cast<void>(objects);
   co_await impl_->revert(active.db_transaction(), expected_head);
}

boost::asio::awaitable<prune_result>
store::prune_through(forge::db::core::transaction& active,
                     revision_id_t inclusive_boundary,
                     prune_options options) {
   impl_->require_control(active);
   if (!forge::db::object::system::access::joined(impl_->objects, active)) {
      auto objects = co_await impl_->objects.join(active);
      static_cast<void>(objects);
   }
   co_return co_await impl_->prune_through(active, inclusive_boundary, options);
}

boost::asio::awaitable<prune_result>
store::prune_through(forge::db::object::transaction& active,
                     revision_id_t inclusive_boundary,
                     prune_options options) {
   impl_->require_control(active.db_transaction());
   auto objects = co_await impl_->objects.join(active);
   static_cast<void>(objects);
   co_return co_await impl_->prune_through(
      active.db_transaction(), inclusive_boundary, options);
}

} // namespace forge::db::revision
