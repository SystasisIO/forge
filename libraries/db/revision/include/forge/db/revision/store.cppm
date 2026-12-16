module;

#include <boost/asio/awaitable.hpp>

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <memory>
#include <new>
#include <optional>
#include <span>
#include <utility>
#include <vector>

export module forge.db.revision.store;

import forge.db.core.driver;
import forge.db.ids.object_id;
import forge.db.object.object;
import forge.db.object.registration;
import forge.db.object.store;
import forge.db.object.transaction;
import forge.db.revision.transaction;
import forge.db.revision.types;
import forge.raw.raw;

export namespace forge::db::revision {

class store {
 public:
   static boost::asio::awaitable<store>
   open(std::shared_ptr<forge::db::core::driver> driver,
        forge::db::object::store objects);
   static boost::asio::awaitable<store> open_existing(std::shared_ptr<forge::db::core::driver> driver,
                                                      forge::db::object::store objects);

   // No journal scope is attached and no record is written.
   boost::asio::awaitable<void> require_pristine(forge::db::object::transaction& active);

   boost::asio::awaitable<scope> join(forge::db::core::transaction& active);
   boost::asio::awaitable<scope> join(forge::db::object::transaction& active);
   // Enable positioned history on the first committed revision, at exactly position.
   boost::asio::awaitable<scope> join_initial(forge::db::core::transaction& active, std::uint64_t position);
   boost::asio::awaitable<scope> join_initial(forge::db::object::transaction& active, std::uint64_t position);
   boost::asio::awaitable<transaction> begin_transaction();
   // Own a transaction for the same first-revision operation as join_initial().
   boost::asio::awaitable<transaction> begin_initial_transaction(std::uint64_t position);

   /**
    * Read the registered model before its effective change in one retained revision.
    * Use an active snapshot from this store's driver. Both bounds must be positive
    * and cover all journal deltas in the revision, including unrelated records.
    * The byte bound counts their encoded values. An empty result denotes a creation.
    * A missing effective change, pruned revision, exhausted bound or corrupt record
    * raises the corresponding Revision exception.
    */
   template <forge::db::object::application_object_value Model>
   [[nodiscard]] boost::asio::awaitable<std::optional<Model>>
   get_before(forge::db::core::snapshot view, revision_id_t revision, typename Model::id_t id,
              std::uint64_t max_deltas, std::size_t max_bytes) const {
      return get_before_owned<Model>(*this, std::move(view), revision, id, max_deltas, max_bytes);
   }

   boost::asio::awaitable<void>
   revert(forge::db::core::transaction& active, revision_id_t expected_head);
   boost::asio::awaitable<void>
   revert(forge::db::object::transaction& active, revision_id_t expected_head);

   boost::asio::awaitable<prune_result>
   prune_through(forge::db::core::transaction& active,
                 revision_id_t inclusive_boundary,
                 prune_options options);
   boost::asio::awaitable<prune_result>
   prune_through(forge::db::object::transaction& active,
                 revision_id_t inclusive_boundary,
                 prune_options options);

 private:
   struct impl;
   explicit store(std::shared_ptr<impl> implementation);
   static boost::asio::awaitable<store> open_impl(std::shared_ptr<forge::db::core::driver> driver,
                                                  forge::db::object::store objects, bool initialize);
   boost::asio::awaitable<scope> join_impl(forge::db::core::transaction& active,
                                            std::optional<std::uint64_t> initial_position);
   boost::asio::awaitable<scope> join_impl(forge::db::object::transaction& active,
                                            std::optional<std::uint64_t> initial_position);
   boost::asio::awaitable<transaction> begin_impl(std::optional<std::uint64_t> initial_position);
   boost::asio::awaitable<std::optional<std::vector<std::byte>>>
   get_before_bytes(forge::db::core::snapshot view, revision_id_t revision, forge::db::ids::object_id id,
                    forge::db::object::registration model, std::uint64_t max_deltas, std::size_t max_bytes) const;
   [[noreturn]] static void fail_before_image(const char* message);

   template <forge::db::object::application_object_value Model>
   static boost::asio::awaitable<std::optional<Model>>
   get_before_owned(store owner, forge::db::core::snapshot view, revision_id_t revision, typename Model::id_t id,
                    std::uint64_t max_deltas, std::size_t max_bytes);

   std::shared_ptr<impl> impl_;
};

} // namespace forge::db::revision

namespace forge::db::revision {

template <forge::db::object::application_object_value Model>
boost::asio::awaitable<std::optional<Model>>
store::get_before_owned(store owner, forge::db::core::snapshot view, revision_id_t revision, typename Model::id_t id,
                        std::uint64_t max_deltas, std::size_t max_bytes) {
   using descriptor = forge::db::object::index_for_id_t<typename Model::id_t>;
   static_assert(std::same_as<typename descriptor::value_type, Model>);
   const auto encoded = co_await owner.get_before_bytes(std::move(view), revision, forge::db::ids::to_object_id(id),
                                                        forge::db::object::registration::of<descriptor>(),
                                                        max_deltas, max_bytes);
   if (!encoded) {
      co_return std::nullopt;
   }

   auto value = Model{};
   try {
      forge::raw::unpack_exact(
          std::span<const std::uint8_t>{reinterpret_cast<const std::uint8_t*>(encoded->data()), encoded->size()},
          value);
   } catch (const std::bad_alloc&) {
      throw;
   } catch (const std::exception&) {
      fail_before_image("db revision before-image cannot be decoded");
   }
   if (value.id != id) {
      fail_before_image("db revision before-image object id is inconsistent");
   }
   co_return value;
}

} // namespace forge::db::revision
