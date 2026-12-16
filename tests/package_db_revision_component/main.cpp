#include <concepts>
#include <cstdint>
#include <memory>
#include <optional>
#include <utility>

#include <boost/asio/awaitable.hpp>
#include <boost/describe.hpp>
#include <forge/db/object/macros.hpp>

import forge.db.core.driver;
import forge.db.object.index;
import forge.db.object.object;
import forge.db.object.store;
import forge.db.object.transaction;
import forge.db.object.system;
import forge.db.revision.store;
import forge.db.revision.transaction;
import forge.db.revision.types;

namespace package_revision {

struct counter : forge::db::object::object<counter, 1, 1> {
   std::uint64_t value = 0;
};

struct by_id;
using counter_index = forge::db::object::object_index<
   counter,
   forge::db::object::indexed_by<forge::db::object::primary_unique<by_id>>
>;

BOOST_DESCRIBE_STRUCT(counter, (forge::db::object::object<counter, 1, 1>), (value))

} // namespace package_revision

FORGE_DB_OBJECT(package_revision::counter_index)

boost::asio::awaitable<void>
join_object_revision(forge::db::object::store& objects,
                     forge::db::revision::store& revisions,
                     forge::db::core::transaction& active) {
   auto object_tx = co_await objects.join(active);
   const auto revision = co_await revisions.join(object_tx);
   static_cast<void>(revision.id());
}

boost::asio::awaitable<void> require_initial_revision(forge::db::revision::store& revisions,
                                                      forge::db::object::transaction& active) {
   co_await revisions.require_pristine(active);
}

boost::asio::awaitable<void> join_initial_revision(forge::db::revision::store& revisions,
                                                   forge::db::object::transaction& active, std::uint64_t position) {
   const auto revision = co_await revisions.join_initial(active, position);
   static_cast<void>(revision.position());
}

boost::asio::awaitable<std::optional<package_revision::counter>>
read_before(const forge::db::revision::store& revisions, forge::db::core::snapshot view,
            forge::db::revision::revision_id_t revision, package_revision::counter::id_t id) {
   return revisions.get_before<package_revision::counter>(std::move(view), revision, id, 32U, 4096U);
}

int main() {
   static_assert(requires(forge::db::revision::store& revisions, forge::db::object::transaction& active) {
      { revisions.require_pristine(active) } -> std::same_as<boost::asio::awaitable<void>>;
   });
   static_assert(requires(std::shared_ptr<forge::db::core::driver> driver, forge::db::object::store objects) {
      {
         forge::db::revision::store::open_existing(driver, objects)
      } -> std::same_as<boost::asio::awaitable<forge::db::revision::store>>;
   });
   static_assert(requires(forge::db::revision::store& revisions, forge::db::core::transaction& active) {
      { revisions.join_initial(active, 0U) } -> std::same_as<boost::asio::awaitable<forge::db::revision::scope>>;
      {
         revisions.begin_initial_transaction(0U)
      } -> std::same_as<boost::asio::awaitable<forge::db::revision::transaction>>;
   });
   static_assert(std::same_as<decltype(forge::db::revision::transaction{}.position()), std::optional<std::uint64_t>>);
   static_assert(std::same_as<decltype(forge::db::revision::state{}.position), std::optional<std::uint64_t>>);
   static_assert(std::same_as<decltype(forge::db::revision::entry{}.position), std::optional<std::uint64_t>>);
   static_assert(std::same_as<forge::db::revision::revision_id_t, std::uint64_t>);
   static_assert(forge::db::object::system_object_model<forge::db::revision::state_index>);
   static_assert(forge::db::object::system_object_model<forge::db::revision::entry_index>);
   static_assert(forge::db::object::system_object_model<forge::db::revision::delta_index>);

   const auto options = forge::db::revision::prune_options{
      .max_revisions = 10,
      .max_deltas = 100,
   };
   return options.max_revisions == 10 && forge::db::revision::state_id.instance == 0 ? 0 : 1;
}
