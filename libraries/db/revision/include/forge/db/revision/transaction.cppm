module;

#include <boost/asio/awaitable.hpp>

#include <cstdint>
#include <optional>

export module forge.db.revision.transaction;

import forge.db.core.driver;
import forge.db.revision.types;

export namespace forge::db::revision {

class scope {
 public:
   scope() = default;
   explicit scope(revision_id_t candidate);
   scope(revision_id_t candidate, std::optional<std::uint64_t> position);

   [[nodiscard]] revision_id_t id() const;
   // The candidate position becomes durable on commit. Empty for v1 or an unbound scope.
   [[nodiscard]] std::optional<std::uint64_t> position() const noexcept;

 private:
   std::optional<revision_id_t> candidate_;
   std::optional<std::uint64_t> position_;
};

class transaction {
 public:
   transaction() = default;
   ~transaction() = default;

   transaction(const transaction&) = delete;
   transaction& operator=(const transaction&) = delete;
   transaction(transaction&&) noexcept = default;
   transaction& operator=(transaction&&) noexcept = default;
   transaction(forge::db::core::transaction active, scope joined);

   [[nodiscard]] forge::db::core::transaction& db_transaction();
   [[nodiscard]] revision_id_t id() const;
   [[nodiscard]] std::optional<std::uint64_t> position() const noexcept;

   boost::asio::awaitable<void> commit();
   boost::asio::awaitable<void> rollback();

 private:
   std::optional<forge::db::core::transaction> active_;
   scope scope_;
};

} // namespace forge::db::revision
