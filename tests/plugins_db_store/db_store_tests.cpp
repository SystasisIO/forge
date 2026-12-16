#include <boost/asio/awaitable.hpp>
#include <boost/asio/bind_cancellation_slot.hpp>
#include <boost/asio/cancellation_signal.hpp>
#include <boost/asio/cancellation_type.hpp>
#include <boost/asio/co_spawn.hpp>
#include <boost/asio/detached.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/post.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <boost/asio/use_future.hpp>
#include <boost/describe.hpp>
#include <boost/scope/scope_exit.hpp>
#include <boost/test/unit_test.hpp>
#include <boost/system/system_error.hpp>
#include <forge/exceptions/macros.hpp>
#include <forge/db/object/macros.hpp>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <functional>
#include <future>
#include <iostream>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <stdexcept>
#include <string>
#include <string_view>
#include <thread>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "../quic_p2p/libp2p_identity_fixture.hxx"

import forge.api.core.binding;
import forge.api.core.registry;
import forge.app.application_builder;
import forge.app.application_shell;
import forge.app.events;
import forge.app.exceptions;
import forge.app.plugin;
import forge.app.plugin_context;
import forge.app.plugin_registry;
import forge.asio.blocking;
import forge.asio.exceptions;
import forge.asio.runtime;
import forge.asio.notification;
import forge.asio.task;
import forge.config.core.component;
import forge.config.core.document;
import forge.config.core.value;
import forge.db.authenticated.proof;
import forge.db.authenticated.exceptions;
import forge.db.authenticated.hash;
import forge.db.authenticated.store;
import forge.db.authenticated.transaction;
import forge.db.authenticated.types;
import forge.db.ids.object_id;
import forge.db.blob.ref;
import forge.db.blob.snapshot;
import forge.db.blob.store;
import forge.db.blob.transaction;
import forge.db.blob.types;
import forge.db.object.cursor;
import forge.db.object.exceptions;
import forge.db.object.header;
import forge.db.object.hooks;
import forge.db.object.index;
import forge.db.object.object;
import forge.db.core.driver;
import forge.db.core.exceptions;
import forge.db.core.record;
import forge.db.object.store;
import forge.db.revision.exceptions;
import forge.db.revision.store;
import forge.db.revision.transaction;
import forge.db.revision.types;
import forge.net.p2p.diagnostics;
import forge.net.p2p.dht;
import forge.net.p2p.endpoint;
import forge.net.p2p.identity;
import forge.net.p2p.identify;
import forge.net.p2p.exceptions;
import forge.net.p2p.node;
import forge.net.p2p.protocol;
import forge.net.p2p.stream;
import forge.net.quic.exceptions;
import forge.net.transport.exceptions;
import forge.plugins.crypto.secrets.api;
import forge.plugins.crypto.secrets.exceptions;
import forge.plugins.crypto.secrets.plugin;
import forge.plugins.crypto.secrets.types;
import forge.plugins.db.store.api;
import forge.plugins.db.store.exceptions;
import forge.plugins.db.store.plugin;
import forge.plugins.db.store.types;
import forge.plugins.net.p2p.node.api;
import forge.plugins.net.p2p.node.diagnostics_api;
import forge.plugins.net.p2p.node.configuration_api;
import forge.plugins.net.p2p.node.exceptions;
import forge.plugins.net.p2p.node.plugin;
import forge.plugins.net.p2p.node.protocol_api;
import forge.plugins.net.p2p.node.protocol_registration;
import forge.plugins.net.p2p.node.types;
import forge.raw.raw;
import forge.log.logger;

#if FORGE_HAS_ROCKSDB
import forge.db.rocksdb.driver;
#endif

#if FORGE_HAS_MDBX
import forge.asio.affine;
import forge.db.mdbx.driver;
#endif

namespace {

namespace crypto_secrets = forge::plugins::crypto::secrets;
namespace p2p_node = forge::plugins::net::p2p::node;
namespace store_plugin = forge::plugins::db::store;

class store_log_capture_sink final : public forge::sink {
 public:
   void log(const forge::log_record& record) override {
      {
         const auto lock = std::scoped_lock{mutex};
         records.push_back(record);
      }
      if (probe) { probe(); }
   }
   std::mutex mutex;
   std::vector<forge::log_record> records;
   std::function<void()> probe;
};

boost::asio::awaitable<void> probe_store_status(forge::api::core::handle<store_plugin::api> api) {
   static_cast<void>(co_await api->status());
}

struct by_id;
struct by_name;
struct by_path;
struct by_usage_id;
struct by_usage_state;
struct by_usage_bytes;

struct account : forge::db::object::object<account, 1, 7> {
   std::string name;
   std::uint64_t balance = 0;

   bool operator==(const account&) const = default;
};

BOOST_DESCRIBE_STRUCT(account, (forge::db::object::object<account, 1, 7>), (name, balance))

using account_object = forge::db::object::object_index<
    account, forge::db::object::indexed_by<
                 forge::db::object::primary_unique<by_id>,
                 forge::db::object::ordered_unique<by_name, forge::db::object::member<&account::name>>>>;

class setup_interceptor final : public forge::db::object::interceptor {
 public:
   boost::asio::awaitable<void> before_mutation(const forge::db::object::object_mutation&) override {
      co_return;
   }
};

class setup_observer final : public forge::db::object::observer {
 public:
   boost::asio::awaitable<void> after_commit(const forge::db::object::change_set&) override {
      co_return;
   }
};

class contract_store_handle_state final : public store_plugin::store_handle_state {
 public:
   [[nodiscard]] std::string name() const override {
      return "legacy";
   }

   [[nodiscard]] std::shared_ptr<forge::db::core::driver> require_driver() const override {
      return {};
   }

   [[nodiscard]] std::shared_ptr<forge::db::object::store> require_objects() const override {
      return {};
   }

   [[nodiscard]] std::shared_ptr<forge::db::blob::store> require_blobs() const override {
      return {};
   }

   boost::asio::awaitable<store_plugin::transaction> begin_transaction() const override {
      co_return store_plugin::transaction{};
   }
};

static_assert(!std::is_abstract_v<contract_store_handle_state>);

class checkpoint_store_handle_state final : public store_plugin::store_handle_state {
 public:
   explicit checkpoint_store_handle_state(std::shared_ptr<forge::db::core::driver> driver,
                                          std::string name = "checkpoint")
       : driver_{std::move(driver)}, name_{std::move(name)} {}
   [[nodiscard]] std::string name() const override { return name_; }
   [[nodiscard]] std::shared_ptr<forge::db::core::driver> require_driver() const override { return driver_; }
   [[nodiscard]] std::shared_ptr<forge::db::object::store> require_objects() const override {
      FORGE_THROW_EXCEPTION(store_plugin::exceptions::unavailable_layer, "test store has no object layer");
   }
   [[nodiscard]] std::shared_ptr<forge::db::blob::store> require_blobs() const override {
      FORGE_THROW_EXCEPTION(store_plugin::exceptions::unavailable_layer, "test store has no blob layer");
   }
   boost::asio::awaitable<store_plugin::transaction> begin_transaction() const override {
      co_return store_plugin::transaction{co_await driver_->begin_transaction(), name()};
   }
 private:
   std::shared_ptr<forge::db::core::driver> driver_;
   std::string name_;
};

forge::db::authenticated::store::config checkpoint_settings() {
   return {.family = forge::db::core::family{"authenticated.checkpoint"},
           .domain = "forge.tests.store.checkpoint.v1",
           .bounds = {.max_key_bytes = 128U, .max_value_bytes = 4096U}};
}

forge::db::authenticated::checkpoint_limits checkpoint_policy() {
   return {.max_records = 4096U, .max_encoded_bytes = 1U << 20U, .max_value_bytes = 1U << 20U,
           .max_frame_bytes = 8192U, .max_working_bytes = 1U << 20U, .max_depth = 32U};
}

struct file_record : forge::db::object::object<file_record, 1, 8> {
   std::string path;
   forge::db::blob::ref<> content;

   bool operator==(const file_record&) const = default;
};

BOOST_DESCRIBE_STRUCT(file_record, (forge::db::object::object<file_record, 1, 8>), (path, content))

using file_object = forge::db::object::object_index<
    file_record, forge::db::object::indexed_by<
                     forge::db::object::primary_unique<by_id>,
                     forge::db::object::ordered_unique<by_path, forge::db::object::member<&file_record::path>>>>;

struct usage_record : forge::db::object::object<usage_record, 1, 9> {
   std::uint32_t state = 0;
   std::uint64_t bytes = 0;

   bool operator==(const usage_record&) const = default;
};

BOOST_DESCRIBE_STRUCT(usage_record, (forge::db::object::object<usage_record, 1, 9>), (state, bytes))

using usage_object = forge::db::object::object_index<
    usage_record,
    forge::db::object::indexed_by<
        forge::db::object::ranked_primary_unique<
            by_usage_id, forge::db::object::ranked_schema<1>,
            forge::db::object::sum<by_usage_bytes, forge::db::object::member<&usage_record::bytes>>>,
        forge::db::object::ranked_non_unique<
            by_usage_state, forge::db::object::member<&usage_record::state>, forge::db::object::ranked_schema<1>,
            forge::db::object::sum<by_usage_bytes, forge::db::object::member<&usage_record::bytes>>>>>;

struct byte_less {
   bool operator()(const forge::db::core::record_key& left, const forge::db::core::record_key& right) const {
      return left.bytes() < right.bytes();
   }
};

struct memory_state {
   std::map<std::string, std::map<forge::db::core::record_key, std::vector<std::byte>, byte_less>> records;
   std::size_t flush_calls = 0;
   std::size_t snapshot_calls = 0;
   std::size_t transaction_calls = 0;
   std::size_t active_writes = 0;
   std::size_t put_calls = 0;
   std::size_t erase_calls = 0;
   std::size_t commit_calls = 0;
   bool overlapping_writes = false;
};

class memory_session final : public forge::db::core::session {
 public:
   memory_session(std::shared_ptr<memory_state> state, bool writes)
       : state_{std::move(state)}, writes_{writes}, working_{state_->records} {
      if (writes_) {
         ++state_->active_writes;
         if (state_->active_writes > 1U) {
            state_->overlapping_writes = true;
         }
      }
   }

   ~memory_session() override {
      close();
   }

   [[nodiscard]] forge::db::core::capabilities capabilities() const noexcept override {
      return forge::db::core::capabilities{
          .snapshot_reads = !writes_,
          .writes = writes_,
          .savepoints = writes_,
          .record_locks = writes_,
      };
   }

   boost::asio::awaitable<std::optional<std::vector<std::byte>>> get(forge::db::core::family family,
                                                                     forge::db::core::record_key key) override {
      const auto family_found = working_.find(family.name);
      if (family_found == working_.end()) {
         co_return std::nullopt;
      }
      const auto found = family_found->second.find(key);
      if (found == family_found->second.end()) {
         co_return std::nullopt;
      }
      co_return found->second;
   }

   boost::asio::awaitable<std::optional<std::vector<std::byte>>>
   get_for_update(forge::db::core::family family, forge::db::core::record_key key) override {
      if (!writes_) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation,
                               "test snapshot cannot lock records");
      }
      co_return co_await get(std::move(family), std::move(key));
   }

   boost::asio::awaitable<void> put(forge::db::core::family family, forge::db::core::record_key key,
                                    std::vector<std::byte> value) override {
      ++state_->put_calls;
      if (!writes_) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation, "test snapshot is read-only");
      }
      working_[family.name][std::move(key)] = std::move(value);
      co_return;
   }

   boost::asio::awaitable<void> erase(forge::db::core::family family, forge::db::core::record_key key) override {
      ++state_->erase_calls;
      if (!writes_) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation, "test snapshot is read-only");
      }
      working_[family.name].erase(key);
      co_return;
   }

   boost::asio::awaitable<forge::db::core::record_page> scan_page(forge::db::core::family family,
                                                                  forge::db::core::record_range range,
                                                                  forge::db::core::page_request request) override {
      forge::db::object::validate_page_request(request);

      auto result = forge::db::core::record_page{};
      auto& records = working_[family.name];
      auto current = records.lower_bound(request.after ? request.after->boundary : range.begin);
      if (request.after && current != records.end() && current->first == request.after->boundary) {
         ++current;
      }

      auto last_returned = std::optional<forge::db::core::record_key>{};
      while (current != records.end()) {
         if (range.has_end && !(current->first.bytes() < range.end.bytes())) {
            break;
         }
         result.entries.push_back(forge::db::core::record_entry{.key = current->first, .value = current->second});
         last_returned = current->first;
         ++current;
         if (result.entries.size() == request.limit) {
            break;
         }
      }

      if (current != records.end() && (!range.has_end || current->first.bytes() < range.end.bytes())) {
         result.next = forge::db::core::cursor{.boundary = std::move(*last_returned)};
      }

      co_return result;
   }

   boost::asio::awaitable<void> commit() override {
      ++state_->commit_calls;
      if (!writes_) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation, "test snapshot cannot commit");
      }
      state_->records = std::move(working_);
      close();
      co_return;
   }

   boost::asio::awaitable<void> rollback() override {
      close();
      co_return;
   }

   boost::asio::awaitable<void> create_savepoint() override {
      savepoints_.push_back(working_);
      co_return;
   }

   boost::asio::awaitable<void> rollback_to_savepoint() override {
      if (savepoints_.empty()) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation, "test savepoint stack is empty");
      }
      working_ = std::move(savepoints_.back());
      savepoints_.pop_back();
      co_return;
   }

   boost::asio::awaitable<void> release_savepoint() override {
      if (savepoints_.empty()) {
         FORGE_THROW_EXCEPTION(forge::db::object::exceptions::unsupported_operation, "test savepoint stack is empty");
      }
      savepoints_.pop_back();
      co_return;
   }

 private:
   void close() noexcept {
      if (writes_ && !closed_) {
         closed_ = true;
         --state_->active_writes;
      }
   }

   std::shared_ptr<memory_state> state_;
   bool writes_ = false;
   bool closed_ = false;
   std::map<std::string, std::map<forge::db::core::record_key, std::vector<std::byte>, byte_less>> working_;
   std::vector<decltype(working_)> savepoints_;
};

class memory_driver final : public forge::db::core::driver {
 public:
   [[nodiscard]] auto mutation_calls() const noexcept {
      return std::array{state_->put_calls, state_->erase_calls, state_->commit_calls};
   }
   boost::asio::awaitable<void> async_flush(bool) override {
      ++state_->flush_calls;
      co_return;
   }

   [[nodiscard]] std::size_t flush_calls() const noexcept {
      return state_->flush_calls;
   }

   [[nodiscard]] std::size_t snapshot_calls() const noexcept {
      return state_->snapshot_calls;
   }

   [[nodiscard]] std::size_t transaction_calls() const noexcept {
      return state_->transaction_calls;
   }

   [[nodiscard]] std::size_t active_writes() const noexcept {
      return state_->active_writes;
   }

   [[nodiscard]] bool overlapping_writes() const noexcept {
      return state_->overlapping_writes;
   }

   [[nodiscard]] std::size_t close_calls() const noexcept {
      return close_calls_;
   }

   void seed_record(forge::db::core::family family, forge::db::core::record_key key, std::vector<std::byte> value) {
      state_->records[family.name][std::move(key)] = std::move(value);
   }

 private:
   boost::asio::awaitable<std::unique_ptr<forge::db::core::session>> open_transaction() override {
      ++state_->transaction_calls;
      co_return std::make_unique<memory_session>(state_, true);
   }

   boost::asio::awaitable<std::unique_ptr<forge::db::core::session>> open_snapshot() override {
      ++state_->snapshot_calls;
      co_return std::make_unique<memory_session>(state_, false);
   }

   boost::asio::awaitable<void> close_driver() override {
      ++close_calls_;
      co_return;
   }

   std::shared_ptr<memory_state> state_ = std::make_shared<memory_state>();
   std::size_t close_calls_ = 0;
};

// Counts actual reads while retaining the real Secrets plugin's validation and
// configured PEM results. No fabricated identity or alternative storage path.
class counted_p2p_secrets final : public crypto_secrets::api {
 public:
   explicit counted_p2p_secrets(std::shared_ptr<crypto_secrets::api> source) : source_(std::move(source)) {}
   std::atomic_uint reads{0};
   std::atomic_bool hold_psk{false};
   std::promise<void> psk_entered;
   forge::asio::notification psk_released;
   boost::asio::awaitable<crypto_secrets::snapshot> status(crypto_secrets::query query) override {
      return source_->status(std::move(query));
   }
   boost::asio::awaitable<crypto_secrets::get_result> get_bytes(crypto_secrets::get_request request) override {
      ++reads;
      if (request.purpose == "p2p.private-network.psk" && hold_psk.load()) {
         psk_entered.set_value();
         while (hold_psk.load()) {
            const auto epoch = psk_released.epoch();
            if (!hold_psk.load()) { break; }
            co_await psk_released.async_wait(epoch);
         }
      }
      co_return co_await source_->get_bytes(std::move(request));
   }
   boost::asio::awaitable<crypto_secrets::derive_result> derive_hkdf_sha256(crypto_secrets::derive_request request) override {
      return source_->derive_hkdf_sha256(std::move(request));
   }
   boost::asio::awaitable<crypto_secrets::aead_encrypt_result> encrypt_aes_gcm(crypto_secrets::aead_encrypt_request request) override {
      return source_->encrypt_aes_gcm(std::move(request));
   }
   boost::asio::awaitable<crypto_secrets::aead_decrypt_result> decrypt_aes_gcm(crypto_secrets::aead_decrypt_request request) override {
      return source_->decrypt_aes_gcm(std::move(request));
   }
 private:
   std::shared_ptr<crypto_secrets::api> source_;
};

class installer_plugin final : public forge::app::plugin {
 public:
   explicit installer_plugin(std::shared_ptr<memory_driver> driver, std::string store_name = "accounts")
       : driver_{std::move(driver)}, store_name_{std::move(store_name)} {}

   [[nodiscard]] forge::app::plugin_id id() const override {
      return forge::app::plugin_id{.value = "test.plugins.db.store.installer"};
   }

   [[nodiscard]] std::string version() const override {
      return "1";
   }

   boost::asio::awaitable<void> on_initialize(forge::app::plugin_context& context) override {
      auto api = context.apis().get<store_plugin::api>(store_plugin::api::ref());
      co_await api->add_store(store_name_, driver_);
   }

   boost::asio::awaitable<void> on_startup() override {
      co_return;
   }

   boost::asio::awaitable<void> on_shutdown() override {
      co_return;
   }

 private:
   std::shared_ptr<memory_driver> driver_;
   std::string store_name_;
};

[[nodiscard]] forge::app::plugin_descriptor installer_descriptor(std::shared_ptr<memory_driver> driver,
                                                                 std::string store_name = "accounts") {
   return forge::app::plugin_descriptor{
       .id = forge::app::plugin_id{.value = "test.plugins.db.store.installer"},
       .dependencies = {forge::app::plugin_id{.value = "forge.plugins.db.store"}},
       .factory = [driver = std::move(driver),
                   store_name =
                       std::move(store_name)] { return std::make_unique<installer_plugin>(driver, store_name); },
   };
}

[[nodiscard]] std::unique_ptr<forge::app::application_shell> make_app(forge::config::core::document document = {},
                                                                      std::shared_ptr<memory_driver> driver = {}) {
   auto builder = forge::app::application_builder{};
   builder.name("db-store-plugin-test")
       .runtime(forge::asio::runtime_options{.worker_threads = 1, .thread_name = "db-store-plugin-test"})
       .plugin(store_plugin::plugin::descriptor());
   if (driver) {
      builder.plugin(installer_descriptor(std::move(driver)));
   }

   auto app = std::move(builder).build();
   app->configure(document);
   forge::asio::blocking::run(app->runtime(), app->startup());
   return app;
}

[[nodiscard]] account make_account(std::uint64_t instance, std::string name, std::uint64_t balance) {
   auto value = account{};
   value.id = decltype(value.id){instance};
   value.name = std::move(name);
   value.balance = balance;
   return value;
}

[[nodiscard]] file_record make_file(std::uint64_t instance, std::string path, forge::db::blob::ref<> content) {
   auto value = file_record{};
   value.id = decltype(value.id){instance};
   value.path = std::move(path);
   value.content = std::move(content);
   return value;
}

[[nodiscard]] std::vector<std::byte> bytes(std::string_view value) {
   return std::vector<std::byte>{
       reinterpret_cast<const std::byte*>(value.data()),
       reinterpret_cast<const std::byte*>(value.data() + value.size()),
   };
}

constexpr auto p2p_peer_store_name = std::string_view{"p2p-peer-state"};
constexpr auto p2p_certificate_secret_id = std::string_view{"p2p/test-certificate"};
constexpr auto p2p_private_key_secret_id = std::string_view{"p2p/test-private-key"};

[[nodiscard]] forge::config::core::value p2p_secret(std::string id, std::string_view material, std::string purpose) {
   auto source = forge::config::core::value::object_type{};
   source.emplace("type", forge::config::core::value{"value"});
   source.emplace("encoding", forge::config::core::value{"raw"});
   source.emplace("value", forge::config::core::value{std::string{material}});

   auto secret = forge::config::core::value::object_type{};
   secret.emplace("id", forge::config::core::value{std::move(id)});
   secret.emplace("kind", forge::config::core::value{"bytes"});
   secret.emplace("source", forge::config::core::value{std::move(source)});
   secret.emplace("purposes", forge::config::core::value::array_type{
                                  forge::config::core::value{std::move(purpose)},
                              });
   secret.emplace("operations", forge::config::core::value::array_type{
                                    forge::config::core::value{"get_bytes"},
                                });
   secret.emplace("allow-raw-export", forge::config::core::value{true});
   return forge::config::core::value{std::move(secret)};
}

[[nodiscard]] forge::config::core::document
p2p_production_config(const forge::tests::p2p::identity_fixture& identity,
                      std::string peer_store = std::string{p2p_peer_store_name}, bool include_private_key = true) {
   auto secrets = forge::config::core::value::array_type{};
   secrets.push_back(
       p2p_secret(std::string{p2p_certificate_secret_id}, identity.certificate_pem, "p2p.identity.certificate"));
   if (include_private_key) {
      secrets.push_back(
          p2p_secret(std::string{p2p_private_key_secret_id}, identity.private_key_pem, "p2p.identity.private-key"));
   }

   auto document = forge::config::core::document{};
   document.set("plugins.crypto.secrets.secrets", std::move(secrets));
   document.set("plugins.net.p2p.node.listen", forge::config::core::value::array_type{
                                               forge::config::core::value{"/ip4/127.0.0.1/udp/0/quic-v1"},
                                           });
   document.set("plugins.net.p2p.node.peer-store.store", std::move(peer_store));
   document.set("plugins.net.p2p.node.identity.certificate-secret", std::string{p2p_certificate_secret_id});
   document.set("plugins.net.p2p.node.identity.private-key-secret", std::string{p2p_private_key_secret_id});
   return document;
}

void set_p2p_bootstrap(forge::config::core::document& document, const std::optional<std::string>& bootstrap) {
   if (bootstrap) {
      document.set("plugins.net.p2p.node.bootstrap", forge::config::core::value::array_type{
                                                     forge::config::core::value{*bootstrap},
                                                 });
   }
}

[[nodiscard]] std::unique_ptr<forge::app::application_shell> make_p2p_app(std::shared_ptr<memory_driver> driver,
                                                                          forge::config::core::document document) {
   auto builder = forge::app::application_builder{};
   builder.name("p2p-node-db-store-lifecycle-test")
       .runtime(forge::asio::runtime_options{.worker_threads = 1, .thread_name = "p2p-node-db-store-test"})
       .plugin(store_plugin::plugin::descriptor())
       .plugin(crypto_secrets::plugin::descriptor())
       .plugin(p2p_node::plugin::descriptor());
   if (driver) {
      builder.plugin(installer_descriptor(std::move(driver), std::string{p2p_peer_store_name}));
   }

   auto app = std::move(builder).build();
   app->configure(document);
   return app;
}

template<class T> T transport_run(forge::app::application_shell& app, boost::asio::awaitable<T> operation,
                                  std::string_view phase) {
   using namespace std::chrono_literals;
   auto result = boost::asio::co_spawn(app.runtime().context(), std::move(operation), boost::asio::use_future);
   if (result.wait_for(10s) != std::future_status::ready) {
      std::cerr << "secure transport fixture exceeded owned join budget: " << phase << '\n';
      std::terminate();
   }
   return result.get();
}

void shutdown_transport_app(forge::app::application_shell& app) {
   app.request_stop();
   auto shutdown_failure = std::exception_ptr{};
   try { transport_run(app, app.shutdown(), "reverse plugin shutdown and scheduler join"); }
   catch (...) { shutdown_failure = std::current_exception(); }
   // This fixture has no compute pool. A plugin failure can bypass the shell's scheduler join.
   auto scheduler_failure = std::exception_ptr{};
   try { transport_run(app, app.scheduler().shutdown(), "unconditional fixture scheduler join"); }
   catch (...) { scheduler_failure = std::current_exception(); }
   const auto report = [](const std::exception_ptr& failure, std::string_view phase) {
      if (!failure) { return; }
      try { std::rethrow_exception(failure); }
      catch (const std::exception& error) { BOOST_ERROR("secure transport " << phase << ": " << error.what()); }
      catch (...) { BOOST_ERROR("secure transport " << phase << ": non-standard exception"); }
   };
   report(shutdown_failure, "plugin cleanup");
   report(scheduler_failure, "scheduler join");
}

forge::config::core::document secure_transport_config(const forge::tests::p2p::identity_fixture& identity) {
   auto config = p2p_production_config(identity);
   config.set("plugins.net.p2p.node.allow-insecure-test-mode", false);
   config.set("plugins.net.p2p.node.topology.mode", "static-only");
   config.set("plugins.net.p2p.node.tcp.security", "noise");
   return config;
}

boost::asio::awaitable<bool> await_secure_transport_sessions(std::shared_ptr<p2p_node::diagnostics_api> reads,
                                                            std::size_t count,
                                                            std::optional<forge::net::p2p::peer_id> expected = {}) {
   using namespace std::chrono_literals;
   const auto executor = co_await boost::asio::this_coro::executor;
   auto timer = boost::asio::steady_timer{executor};
   const auto deadline = std::chrono::steady_clock::now() + 4s;
   do {
      const auto state = reads->snapshot();
      if (state.sessions.size() == count && std::ranges::all_of(state.sessions, [&](const auto& session) {
             return !session.closed && session.identify_state == forge::net::p2p::identify::state::identified &&
                 session.authentication == forge::net::p2p::peer_authentication::quic_tls &&
                 (!expected || session.remote_peer == *expected);
          })) { co_return true; }
      timer.expires_after(5ms);
      co_await timer.async_wait(boost::asio::use_awaitable);
   } while (std::chrono::steady_clock::now() < deadline);
   co_return false;
}

boost::asio::awaitable<forge::net::p2p::stream>
open_after_identify_cleanup(std::shared_ptr<p2p_node::protocol_api> api, forge::net::p2p::peer_id peer,
                            forge::net::p2p::protocol_id protocol, forge::net::p2p::node::open_options options,
                            std::chrono::steady_clock::time_point deadline) {
   using namespace std::chrono_literals;
   const auto executor = co_await boost::asio::this_coro::executor;
   auto timer = boost::asio::steady_timer{executor};
   auto last_rejection = std::exception_ptr{};
   for (;;) {
      const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
          deadline - std::chrono::steady_clock::now());
      if (remaining <= 0ms && last_rejection) { std::rethrow_exception(last_rejection); }
      BOOST_REQUIRE_MESSAGE(remaining > 0ms, "Identify streams did not release QUIC capacity within 4s");
      auto attempt_options = options;
      attempt_options.timeout = std::min(options.timeout, remaining);
      try { co_return co_await api->open(peer, protocol, attempt_options); }
      catch (const forge::exceptions::base& error) {
         if (!forge::net::p2p::exceptions::is(error, forge::net::p2p::exceptions::code::backpressure_rejected)) {
            throw;
         }
         last_rejection = std::current_exception();
      }
      timer.expires_at(std::min(deadline, std::chrono::steady_clock::now() + 5ms));
      co_await timer.async_wait(boost::asio::use_awaitable);
   }
}

forge::net::p2p::node::protocol_handler transport_echo() {
   return [](forge::net::p2p::node::incoming_protocol_stream incoming) -> boost::asio::awaitable<void> {
      for (;;) {
         const auto bytes = co_await incoming.stream.async_read_frame();
         if (bytes.empty()) { break; }
         co_await incoming.stream.async_write_frame(bytes);
      }
      co_await incoming.stream.async_close();
   };
}

[[nodiscard]] forge::db::core::record_key header_record_key() {
   return forge::db::core::record_key{std::vector<std::byte>(11U, std::byte{0U})};
}

[[nodiscard]] std::vector<std::byte> packed_header(std::uint32_t version) {
   auto value = forge::db::object::header{};
   value.id = forge::db::object::header_id;
   value.version = version;
   const auto packed = forge::raw::pack(value);
   auto result = std::vector<std::byte>{};
   result.reserve(packed.size());
   for (const auto byte : packed) {
      result.push_back(static_cast<std::byte>(byte));
   }
   return result;
}

[[nodiscard]] const forge::config::core::field_descriptor&
require_field(const forge::config::core::component_descriptor& descriptor, const std::string& name) {
   const auto found = std::ranges::find_if(descriptor.fields, [&](const auto& field) { return field.name == name; });
   BOOST_REQUIRE(found != descriptor.fields.end());
   return *found;
}

[[nodiscard]] forge::config::core::value configured_store(std::string name, std::filesystem::path path,
                                                          bool revision = false) {
   auto object = forge::config::core::value::object_type{};
   object.emplace("name", forge::config::core::value{std::move(name)});
   object.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
   object.emplace("path", forge::config::core::value{path.string()});
   auto object_layer = forge::config::core::value::object_type{};
   object_layer.emplace("family", forge::config::core::value{std::string{"objectdb"}});
   object_layer.emplace("write-policy", forge::config::core::value{std::string{"single-writer"}});
   object.emplace("object", forge::config::core::value{std::move(object_layer)});
   if (revision) {
      object.emplace("revision", forge::config::core::value{forge::config::core::value::object_type{}});
   }
   return forge::config::core::value{std::move(object)};
}

[[nodiscard]] forge::config::core::value configured_object_blob_store(std::string name, std::filesystem::path path,
                                                                      bool revision = false) {
   auto object = forge::config::core::value::object_type{};
   object.emplace("name", forge::config::core::value{std::move(name)});
   object.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
   object.emplace("path", forge::config::core::value{path.string()});

   auto object_layer = forge::config::core::value::object_type{};
   object_layer.emplace("family", forge::config::core::value{std::string{"objectdb"}});
   object_layer.emplace("write-policy", forge::config::core::value{std::string{"single-writer"}});
   object.emplace("object", forge::config::core::value{std::move(object_layer)});

   auto data_blobs = forge::config::core::value::object_type{};
   data_blobs.emplace("enable-blob-files", forge::config::core::value{true});
   data_blobs.emplace("min-blob-size", forge::config::core::value{std::uint64_t{16U}});

   auto blob_layer = forge::config::core::value::object_type{};
   blob_layer.emplace("data-family", forge::config::core::value{std::string{"blobdb.data"}});
   blob_layer.emplace("refs-family", forge::config::core::value{std::string{"blobdb.refs"}});
   blob_layer.emplace("data-blobs", forge::config::core::value{std::move(data_blobs)});
   object.emplace("blob", forge::config::core::value{std::move(blob_layer)});
   if (revision) {
      object.emplace("revision", forge::config::core::value{forge::config::core::value::object_type{}});
   }

   return forge::config::core::value{std::move(object)};
}

[[nodiscard]] forge::config::core::value configured_mdbx_store(std::string name, std::filesystem::path path,
                                                               bool blob = false, bool revision = true,
                                                               std::optional<std::string> durability = "durable-sync",
                                                               std::vector<std::string> families = {},
                                                               bool create = true) {
   auto object = forge::config::core::value::object_type{};
   object.emplace("name", forge::config::core::value{std::move(name)});
   object.emplace("driver", forge::config::core::value{std::string{"mdbx"}});
   object.emplace("path", forge::config::core::value{path.string()});
   object.emplace("create-if-missing", create);
   object.emplace("create-missing-column-families", create);

   if (!families.empty()) {
      auto configured_families = forge::config::core::value::array_type{};
      configured_families.reserve(families.size());
      for (auto& family : families) {
         configured_families.emplace_back(std::move(family));
      }
      object.emplace("families", forge::config::core::value{std::move(configured_families)});
   }

   if (durability) {
      auto lane = forge::config::core::value::object_type{};
      lane.emplace("max-pending-operations", forge::config::core::value{std::uint64_t{64U}});
      lane.emplace("max-waiting-submissions", forge::config::core::value{std::uint64_t{64U}});
      lane.emplace("thread-name", forge::config::core::value{std::string{"store-mdbx-test"}});

      auto map = forge::config::core::value::object_type{};
      map.emplace("upper-size", forge::config::core::value{std::uint64_t{64U * 1024U * 1024U}});
      map.emplace("growth-step", forge::config::core::value{std::uint64_t{1024U * 1024U}});

      auto mdbx = forge::config::core::value::object_type{};
      mdbx.emplace("durability", forge::config::core::value{std::move(*durability)});
      mdbx.emplace("max-readers", forge::config::core::value{std::uint64_t{64U}});
      mdbx.emplace("map", forge::config::core::value{std::move(map)});
      mdbx.emplace("lane", forge::config::core::value{std::move(lane)});
      object.emplace("mdbx", forge::config::core::value{std::move(mdbx)});
   }

   auto object_layer = forge::config::core::value::object_type{};
   object_layer.emplace("family", forge::config::core::value{std::string{"objectdb"}});
   object_layer.emplace("write-policy", forge::config::core::value{std::string{"single-writer"}});
   object.emplace("object", forge::config::core::value{std::move(object_layer)});

   if (blob) {
      auto blob_layer = forge::config::core::value::object_type{};
      blob_layer.emplace("data-family", forge::config::core::value{std::string{"blobdb.data"}});
      blob_layer.emplace("refs-family", forge::config::core::value{std::string{"blobdb.refs"}});
      object.emplace("blob", forge::config::core::value{std::move(blob_layer)});
   }
   if (revision) {
      object.emplace("revision", forge::config::core::value{forge::config::core::value::object_type{}});
   }

   return forge::config::core::value{std::move(object)};
}

[[nodiscard]] forge::config::core::document document_for_rocksdb(const std::filesystem::path& path) {
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_store("accounts", path)});
   return document;
}

[[nodiscard]] forge::config::core::document document_for_mdbx(const std::filesystem::path& path, bool blob = false,
                                                              bool revision = true,
                                                              std::string durability = "durable-sync") {
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                               "files", path, blob, revision, std::move(durability))});
   return document;
}

struct root_guard {
   std::filesystem::path root =
       std::filesystem::temp_directory_path() /
       ("forge_db_store_plugin_tests_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));

   root_guard() {
      std::filesystem::remove_all(root);
   }

   ~root_guard() {
      std::filesystem::remove_all(root);
   }
};

#if FORGE_HAS_MDBX
using mdbx_layer_records = std::map<std::string, std::map<forge::db::core::record_key, std::vector<std::byte>>>;

// Test-owned native preparation/readback only; no Object/Revision key decoder.
boost::asio::awaitable<mdbx_layer_records> inspect_mdbx_layers(const std::filesystem::path& path, bool seed,
                                                               bool with_header) {
   auto driver = co_await forge::db::mdbx::driver::open(
       forge::db::mdbx::config{
           .path = path.string(),
           .families = {"objectdb", "blobdb.data", "blobdb.refs"},
           .map = {.upper_size = 64U * 1024U * 1024U, .growth_step = 1024U * 1024U},
           .create_if_missing = seed,
           .create_missing_families = seed,
       },
       forge::asio::affine::lane::options{
           .max_pending_operations = 64U,
           .max_waiting_submissions = 64U,
           .thread_name = "store-existing-native",
       });
   auto records = mdbx_layer_records{};
   auto failure = std::exception_ptr{};
   auto read = forge::db::core::snapshot{};
   try {
      if (seed) {
         if (with_header) {
            auto objects = co_await forge::db::object::store::open(driver);
            static_cast<void>(objects.header());
         }
         auto active = co_await driver->begin_transaction();
         co_await active.put(forge::db::core::family{"blobdb.data"}, forge::db::core::record_key{bytes("unrelated")},
                             bytes("preserved"));
         co_await active.commit();
      }
      read = co_await driver->begin_read();
      for (const auto name : {"objectdb", "blobdb.data", "blobdb.refs"}) {
         const auto page =
             co_await read.scan_page(forge::db::core::family{name}, forge::db::core::record_range{.has_end = false},
                                     forge::db::core::page_request{.limit = 64U});
         if (page.next) {
            throw std::logic_error{"existing-layer fixture exceeded its finite complete readback bound"};
         }
         auto& family = records[name];
         for (const auto& entry : page.entries) {
            family.emplace(entry.key, entry.value);
         }
      }
   } catch (...) {
      failure = std::current_exception();
   }
   read = {};
   try {
      co_await driver->async_close();
   } catch (...) {
      std::terminate(); // BEFORE destroying a native lane with unproven retirement; no retry.
   }
   if (failure) {
      std::rethrow_exception(failure);
   }
   co_return records;
}

forge::config::core::document existing_mdbx_document(const std::filesystem::path& path) {
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                               "files", path, true, true, "durable-sync", {}, false)});
   return document;
}

void check_existing_mdbx_rejection(bool with_header) {
   auto root = root_guard{};
   const auto path = root.root / "existing-layer";
   auto runtime = forge::asio::runtime{};
   const auto before = forge::asio::blocking::run(runtime, inspect_mdbx_layers(path, true, with_header));
   auto builder = forge::app::application_builder{};
   builder.name("store-existing-partial-test")
       .runtime({.worker_threads = 1, .thread_name = "store-existing-partial"})
       .plugin(store_plugin::plugin::descriptor());
   auto app = std::move(builder).build();
   auto failure = std::exception_ptr{};
   try {
      app->configure(existing_mdbx_document(path));
      forge::asio::blocking::run(app->runtime(), app->startup());
   } catch (...) {
      failure = std::current_exception();
   }
   try {
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   } catch (...) {
      std::terminate(); // SAME App must retire before its runtime or exact owned directory.
   }
   app.reset();
   const auto after = forge::asio::blocking::run(runtime, inspect_mdbx_layers(path, false, false));
   BOOST_CHECK(after == before);
   BOOST_REQUIRE(static_cast<bool>(failure));
   BOOST_CHECK_THROW(std::rethrow_exception(failure), store_plugin::exceptions::initialize_failed);
}
#endif

void check_p2p_started(forge::app::application_shell& app) {
   auto p2p = app.apis().get<p2p_node::api>(p2p_node::api::ref());
   const auto info = p2p->network_info();
   BOOST_TEST(info.started);
   BOOST_REQUIRE_EQUAL(info.local_endpoints.size(), 1U);
   BOOST_TEST(info.local_endpoints.front().is_direct_quic());
   BOOST_TEST(info.local_endpoints.front().transport.host == "127.0.0.1");
   BOOST_TEST(info.local_endpoints.front().transport.port != 0U);
   BOOST_REQUIRE(info.local_endpoints.front().peer.has_value());
}

void check_p2p_identity_secret_purposes(forge::app::application_shell& app) {
   auto secrets = app.apis().get<crypto_secrets::api>(crypto_secrets::api::ref());
   const auto status = forge::asio::blocking::run(app.runtime(), secrets->status({}));
   BOOST_REQUIRE_EQUAL(status.configured_secrets, 2U);

   const auto certificate = std::find_if(status.secrets.begin(), status.secrets.end(),
                                         [](const auto& secret) { return secret.id == p2p_certificate_secret_id; });
   BOOST_REQUIRE(certificate != status.secrets.end());
   BOOST_REQUIRE_EQUAL(certificate->purposes.size(), 1U);
   BOOST_TEST(certificate->purposes.front() == "p2p.identity.certificate");

   const auto private_key = std::find_if(status.secrets.begin(), status.secrets.end(),
                                         [](const auto& secret) { return secret.id == p2p_private_key_secret_id; });
   BOOST_REQUIRE(private_key != status.secrets.end());
   BOOST_REQUIRE_EQUAL(private_key->purposes.size(), 1U);
   BOOST_TEST(private_key->purposes.front() == "p2p.identity.private-key");
}

void check_p2p_peer_visible(forge::app::application_shell& app, const forge::net::p2p::peer_id& expected) {
   auto diagnostics = app.apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref());
   const auto snapshot = diagnostics->snapshot();
   BOOST_TEST(std::ranges::any_of(snapshot.peers, [&](const auto& peer) { return peer.peer == expected; }));
}

template <typename AppFactory> void check_p2p_private_peer_state_reopens(AppFactory&& make_client) {
   const auto server_identity = forge::tests::p2p::make_identity_fixture("p2p-peer-state-server");
   const auto client_identity = forge::tests::p2p::make_identity_fixture("p2p-peer-state-client");
   auto server = make_p2p_app(std::make_shared<memory_driver>(), p2p_production_config(server_identity));
   forge::asio::blocking::run(server->runtime(), server->startup());
   auto server_p2p = server->apis().get<p2p_node::api>(p2p_node::api::ref());
   const auto server_endpoint = server_p2p->local_endpoint();
   BOOST_REQUIRE(server_endpoint.has_value());
   BOOST_REQUIRE(server_endpoint->peer.has_value());
   const auto server_peer = *server_endpoint->peer;

   {
      auto client = make_client(client_identity, std::optional<std::string>{server_endpoint->to_string()});
      forge::asio::blocking::run(client->runtime(), client->startup());
      check_p2p_started(*client);
      check_p2p_identity_secret_purposes(*client);
      check_p2p_peer_visible(*client, server_peer);
      forge::asio::blocking::run(client->runtime(), client->shutdown());
   }

   forge::asio::blocking::run(server->runtime(), server->shutdown());

   {
      auto reopened = make_client(client_identity, std::nullopt);
      forge::asio::blocking::run(reopened->runtime(), reopened->startup());
      check_p2p_started(*reopened);
      check_p2p_peer_visible(*reopened, server_peer);
      forge::asio::blocking::run(reopened->runtime(), reopened->shutdown());
   }
}

#if FORGE_HAS_MDBX || FORGE_HAS_ROCKSDB
void configure_static_topology(forge::config::core::document& document) {
   document.set("plugins.net.p2p.node.topology.mode", std::string{"static-only"});
   document.set("plugins.net.p2p.node.topology.peers.low", std::uint64_t{3});
   document.set("plugins.net.p2p.node.topology.peers.target", std::uint64_t{5});
   document.set("plugins.net.p2p.node.topology.peers.high", std::uint64_t{7});
   document.set("plugins.net.p2p.node.topology.refresh-interval-ms", std::uint64_t{321});
   document.set("plugins.net.p2p.node.topology.query-timeout-ms", std::uint64_t{123});
   document.set("plugins.net.p2p.node.topology.max-candidates", std::uint64_t{11});
   document.set("plugins.net.p2p.node.topology.max-parallel-queries", std::uint64_t{2});
   document.set("plugins.net.p2p.node.topology.max-parallel-dials", std::uint64_t{1});
   document.set("plugins.net.p2p.node.peer-exchange.enabled", true);
   document.set("plugins.net.p2p.node.peer-exchange.max-peers", std::uint64_t{2});
}

void check_static_topology_snapshot(forge::app::application_shell& app) {
   auto diagnostics = app.apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref());
   const auto snapshot = diagnostics->snapshot();
   BOOST_TEST(snapshot.topology.mode == "static-only");
   BOOST_TEST(snapshot.topology.phase == "idle");
   BOOST_TEST(snapshot.topology.low_watermark == 3U);
   BOOST_TEST(snapshot.topology.target_watermark == 5U);
   BOOST_TEST(snapshot.topology.high_watermark == 7U);
   BOOST_TEST(snapshot.topology.refresh_interval == std::chrono::milliseconds{321});
   BOOST_TEST(snapshot.topology.query_timeout == std::chrono::milliseconds{123});
   BOOST_TEST(snapshot.topology.max_candidates == 11U);
   BOOST_TEST(snapshot.topology.max_parallel_queries == 2U);
   BOOST_TEST(snapshot.topology.max_parallel_dials == 1U);
   BOOST_TEST(snapshot.topology.max_peer_exchange_peers == 2U);
   BOOST_TEST(!snapshot.topology.dht_enabled);
   BOOST_TEST(snapshot.topology.peer_exchange_enabled);
   BOOST_TEST(snapshot.topology.completed_refreshes == 0U);
   BOOST_TEST(!snapshot.topology.refresh_queued);
   BOOST_TEST(!snapshot.topology.refresh_in_flight);
   BOOST_TEST(snapshot.topology.active_operations == 0U);
   BOOST_TEST(snapshot.connections.active_sessions == 0U);
   BOOST_TEST(snapshot.metrics.sessions_opened == 0U);
   BOOST_TEST(snapshot.metrics.dht_queries == 0U);
   BOOST_TEST(snapshot.metrics.peer_exchange_messages == 0U);
   BOOST_TEST(snapshot.metrics.rendezvous_registrations == 0U);
   BOOST_TEST(snapshot.metrics.rendezvous_discovers == 0U);
}

template <typename AppFactory> void check_p2p_static_topology_reopens(AppFactory&& make_client) {
   const auto identity = forge::tests::p2p::make_identity_fixture("p2p-static-topology-reopen");
   for (auto attempt = 0U; attempt < 2U; ++attempt) {
      auto app = make_client(identity);
      forge::asio::blocking::run(app->runtime(), app->startup());
      check_static_topology_snapshot(*app);
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }
}
#endif

} // namespace

FORGE_DB_OBJECT(account_object)
FORGE_DB_OBJECT(file_object)
FORGE_DB_OBJECT(usage_object)

template <typename Handle>
concept can_register_system_header =
    requires(const Handle& handle) { handle.template register_object<forge::db::object::header_index>(); };

template <typename Handle>
concept can_insert_system_header =
    requires(const Handle& handle, forge::db::object::header value) { handle.insert(value); };

static_assert(!can_register_system_header<store_plugin::object_handle>);
static_assert(!can_insert_system_header<store_plugin::object_handle>);

// Construction only; the real App owns provide/initialize/rollback/shutdown.
// Keep failure-path ownership visible to each scenario below.
[[nodiscard]] std::unique_ptr<forge::app::application_shell>
make_open_prerequisite_app(forge::config::core::document document, store_plugin::plugin::options options,
                           std::shared_ptr<memory_driver> custom = {}) {
   auto builder = forge::app::application_builder{};
   builder.name("store-opening-prerequisite")
       .runtime(forge::asio::runtime_options{.worker_threads = 1})
       .plugin(store_plugin::plugin::descriptor(std::move(options)));
   if (custom) {
      builder.plugin(installer_descriptor(std::move(custom)));
   }
   auto app = std::move(builder).build();
   app->configure(document);
   return app;
}

BOOST_AUTO_TEST_SUITE(store_plugin_test_suite)

BOOST_AUTO_TEST_CASE(store_plugin_descriptor_api_and_config_are_nested) {
   auto plugin = store_plugin::plugin{};
   BOOST_TEST(plugin.id().value == "forge.plugins.db.store");
   BOOST_TEST(plugin.version() == "2.0.0");
   BOOST_TEST(store_plugin::api::ref().id.value == "forge.plugins.db.store");

   const auto descriptor = plugin.describe_config();
   BOOST_REQUIRE(descriptor.has_value());
   BOOST_TEST(descriptor->section == "plugins.db.store");

   const auto& stores = require_field(*descriptor, "stores");
   BOOST_TEST(!stores.has_default);

   const auto api_descriptor = store_plugin::api::describe();
   BOOST_TEST(api_descriptor.id.value == "forge.plugins.db.store");
   BOOST_TEST(api_descriptor.version.major == 2U);
   BOOST_TEST(api_descriptor.version.revision == 0U);
   BOOST_TEST(api_descriptor.methods.empty());
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_descriptor_keeps_production_dependencies_and_api_major) {
   const auto descriptor = p2p_node::plugin::descriptor();
   BOOST_TEST(descriptor.id.value == "forge.plugins.net.p2p.node");
   BOOST_REQUIRE_EQUAL(descriptor.dependencies.size(), 2U);
   BOOST_TEST(descriptor.dependencies[0].value == "forge.plugins.db.store");
   BOOST_TEST(descriptor.dependencies[1].value == "forge.plugins.crypto.secrets");

   const auto plugin = descriptor.factory();
   BOOST_REQUIRE(plugin != nullptr);
   BOOST_TEST(plugin->version() == "8.0.0");

   const auto api_descriptor = p2p_node::api::describe();
   BOOST_TEST(api_descriptor.id.value == "forge.plugins.net.p2p.node");
   BOOST_TEST(api_descriptor.version.major == 3U);

   const auto diagnostics_api_descriptor = p2p_node::diagnostics_api::describe();
   BOOST_TEST(diagnostics_api_descriptor.id.value == "forge.plugins.net.p2p.node.diagnostics");
   BOOST_TEST(diagnostics_api_descriptor.version.major == 1U);
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_production_lifecycle_reopens_persisted_peer_state) {
   auto driver = std::make_shared<memory_driver>();
   check_p2p_private_peer_state_reopens(
       [driver](const forge::tests::p2p::identity_fixture& identity, const std::optional<std::string>& bootstrap) {
          auto document = p2p_production_config(identity);
          set_p2p_bootstrap(document, bootstrap);
          return make_p2p_app(driver, std::move(document));
       });
}

BOOST_AUTO_TEST_CASE(p2p_transport_config_noise_only_keeps_quic_tls_and_configured_queue_rejects_then_recovers) {
   using namespace std::chrono_literals;
   namespace p2p = forge::net::p2p;
   const auto server_identity = forge::tests::p2p::make_identity_fixture("transport-queue-server");
   const auto client_identity = forge::tests::p2p::make_identity_fixture("transport-queue-client");
   auto server = make_p2p_app(std::make_shared<memory_driver>(), secure_transport_config(server_identity));
   auto client_config = secure_transport_config(client_identity);
   constexpr auto queued_bytes = std::uint64_t{65536};
   client_config.set("plugins.net.p2p.node.quic.max-queued-bytes", queued_bytes);
   auto client = make_p2p_app(std::make_shared<memory_driver>(), std::move(client_config));
   auto cleanup = boost::scope::scope_exit{[&] {
      shutdown_transport_app(*client);
      shutdown_transport_app(*server);
   }};
   transport_run(*server, server->startup(), "server production startup");
   transport_run(*client, client->startup(), "client production startup");
   const auto server_api = server->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto client_api = client->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto server_reads = server->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto client_reads = client->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto expected_client = p2p::make_peer_id_from_certificate_pem(client_identity.certificate_pem);
   BOOST_CHECK(client_api->local_peer() == expected_client);
   const auto endpoint = server_api->local_endpoint();
   BOOST_REQUIRE(endpoint);
   const auto protocol = p2p::protocol_id{"/stage7/transport-queue/1"};
   const auto server_raw = server->apis().get<p2p_node::protocol_api>(p2p_node::protocol_api::ref()).shared();
   const auto client_raw = client->apis().get<p2p_node::protocol_api>(p2p_node::protocol_api::ref()).shared();
   auto registration = server_raw->register_protocol(protocol, transport_echo());
   const auto connected = transport_run(*client, client_api->connect(*endpoint,
       {.expected_peer = server_api->local_peer(), .allow_relay = false, .timeout = 3s,
        .direct_attempt_timeout = 2s, .allow_hole_punch = false}), "authenticated QUIC connect");
   BOOST_CHECK(connected.remote_peer == server_api->local_peer());
   BOOST_CHECK(connected.identify_state == p2p::identify::state::identified);
   BOOST_REQUIRE(transport_run(*client, await_secure_transport_sessions(client_reads, 1, server_api->local_peer()),
       "client identified QUIC TLS session"));
   BOOST_REQUIRE(transport_run(*server, await_secure_transport_sessions(server_reads, 1, expected_client),
       "server identified QUIC TLS client identity"));
   auto stream = transport_run(*client, client_raw->open(server_api->local_peer(), protocol,
       {.allow_relay = false, .timeout = 3s, .allow_hole_punch = false}), "open queue probe stream");
   auto cancel = boost::scope::scope_exit{[&] { stream.request_cancel(); }};
   BOOST_CHECK(stream.authentication() == p2p::peer_authentication::quic_tls);
   const auto oversized = std::vector<std::uint8_t>(queued_bytes + 1, 0x7a);
   BOOST_CHECK_EXCEPTION(transport_run(*client, stream.async_write(oversized), "oversized write rejection"),
       forge::exceptions::base, [](const auto& error) {
          return forge::net::quic::exceptions::is(error, forge::net::quic::exceptions::code::backpressure_rejected);
       });
   const auto small = std::vector<std::uint8_t>{7, 8, 9};
   transport_run(*client, stream.async_write_frame(small), "small write after rejection");
   const auto response = transport_run(*client, stream.async_read_frame(), "small echo after rejection");
   BOOST_CHECK(response == small);
   transport_run(*client, stream.async_close(), "close queue probe stream");
   cancel.set_active(false);
   registration.close();
}

BOOST_AUTO_TEST_CASE(p2p_transport_config_quic_local_open_limit_rejects_and_reset_reuses_capacity) {
   using namespace std::chrono_literals;
   namespace p2p = forge::net::p2p;
   const auto server_identity = forge::tests::p2p::make_identity_fixture("transport-stream-server");
   const auto client_identity = forge::tests::p2p::make_identity_fixture("transport-stream-client");
   auto server = make_p2p_app(std::make_shared<memory_driver>(), secure_transport_config(server_identity));
   auto config = secure_transport_config(client_identity);
   constexpr auto active_limit = std::uint64_t{4};
   config.set("plugins.net.p2p.node.quic.max-streams-per-connection", active_limit);
   auto client = make_p2p_app(std::make_shared<memory_driver>(), std::move(config));
   auto cleanup = boost::scope::scope_exit{[&] {
      shutdown_transport_app(*client);
      shutdown_transport_app(*server);
   }};
   transport_run(*server, server->startup(), "stream-limit server startup");
   transport_run(*client, client->startup(), "stream-limit client startup");
   const auto server_api = server->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto client_api = client->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto server_reads = server->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto client_reads = client->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto raw = client->apis().get<p2p_node::protocol_api>(p2p_node::protocol_api::ref()).shared();
   const auto server_raw = server->apis().get<p2p_node::protocol_api>(p2p_node::protocol_api::ref()).shared();
   const auto protocol = p2p::protocol_id{"/stage7/transport-active-streams/1"};
   auto registration = server_raw->register_protocol(protocol, transport_echo());
   const auto endpoint = server_api->local_endpoint();
   BOOST_REQUIRE(endpoint);
   transport_run(*client, client_api->connect(*endpoint,
       {.expected_peer = server_api->local_peer(), .allow_relay = false, .timeout = 3s,
        .direct_attempt_timeout = 2s, .allow_hole_punch = false}), "stream-limit authenticated connect");
   BOOST_REQUIRE(transport_run(*server, await_secure_transport_sessions(server_reads, 1, client_api->local_peer()),
       "server Identify complete before local stream budget probe"));
   BOOST_REQUIRE(transport_run(*client, await_secure_transport_sessions(client_reads, 1, server_api->local_peer()),
       "client Identify complete before local stream budget probe"));
   auto streams = std::vector<p2p::stream>{};
   auto cancel = boost::scope::scope_exit{[&] {
      for (auto& stream : streams) { stream.request_cancel(); }
   }};
   const auto open_options = p2p::node::open_options{
       .allow_relay = false, .timeout = 3s, .allow_hole_punch = false};
   const auto small = std::vector<std::uint8_t>{1, 2, 3};
   // identified starts initial Identify Push; native admission, not that state, witnesses FIN cleanup.
   const auto cleanup_deadline = std::chrono::steady_clock::now() + 4s;
   // This exercises local async_open_stream admission, not a global bidirectional hard count.
   for (auto index = std::uint64_t{0}; index != active_limit; ++index) {
      streams.push_back(transport_run(*client,
          open_after_identify_cleanup(raw, server_api->local_peer(), protocol, open_options, cleanup_deadline),
          "open configured active slot after observed Identify cleanup"));
      BOOST_CHECK(streams.back().authentication() == p2p::peer_authentication::quic_tls);
      transport_run(*client, streams.back().async_write_frame(small), "keep active slot usable");
      BOOST_CHECK(transport_run(*client, streams.back().async_read_frame(), "active slot echo") == small);
   }
   BOOST_REQUIRE_EQUAL(streams.size(), active_limit);
   BOOST_CHECK_EXCEPTION(transport_run(*client, raw->open(server_api->local_peer(), protocol, open_options),
       "local open exceeds configured active limit"), forge::exceptions::base, [](const auto& error) {
          return p2p::exceptions::is(error, p2p::exceptions::code::backpressure_rejected);
       });
   BOOST_TEST(client_reads->snapshot().connections.active_sessions == 1U);
   streams.front().request_cancel();
   BOOST_CHECK_EXCEPTION(transport_run(*client, streams.front().async_read(), "local reset terminal witness"),
       forge::exceptions::base, [](const auto& error) {
          return forge::net::quic::exceptions::is(error, forge::net::quic::exceptions::code::stream_reset);
       });
   try { transport_run(*client, streams.front().async_close(), "join reset stream cleanup"); }
   catch (const forge::exceptions::base& error) {
      BOOST_CHECK(forge::net::transport::exceptions::is(error, forge::net::transport::exceptions::code::canceled) ||
                  forge::net::quic::exceptions::is(error, forge::net::quic::exceptions::code::stream_reset));
   }
   streams.push_back(transport_run(*client, raw->open(server_api->local_peer(), protocol, open_options),
       "replacement open after joined reset"));
   BOOST_CHECK(streams.back().authentication() == p2p::peer_authentication::quic_tls);
   transport_run(*client, streams.back().async_write_frame(small), "replacement stream write");
   BOOST_CHECK(transport_run(*client, streams.back().async_read_frame(), "replacement stream echo") == small);
   // Neighbouring streams and the original connection survive the reset.
   transport_run(*client, streams[1].async_write_frame(small), "neighbour write after reset");
   BOOST_CHECK(transport_run(*client, streams[1].async_read_frame(), "neighbour echo after reset") == small);
   BOOST_TEST(client_reads->snapshot().connections.active_sessions == 1U);
   registration.close();
}

BOOST_AUTO_TEST_CASE(p2p_transport_config_quic_listener_connection_limit_denies_then_reuses_slot) {
   using namespace std::chrono_literals;
   namespace p2p = forge::net::p2p;
   const auto server_identity = forge::tests::p2p::make_identity_fixture("transport-listener-server");
   const auto first_identity = forge::tests::p2p::make_identity_fixture("transport-listener-first");
   const auto denied_identity = forge::tests::p2p::make_identity_fixture("transport-listener-denied");
   const auto replacement_identity = forge::tests::p2p::make_identity_fixture("transport-listener-replacement");
   auto config = secure_transport_config(server_identity);
   config.set("plugins.net.p2p.node.quic.max-connections", std::uint64_t{1});
   auto server = make_p2p_app(std::make_shared<memory_driver>(), std::move(config));
   auto first = make_p2p_app(std::make_shared<memory_driver>(), secure_transport_config(first_identity));
   auto denied = make_p2p_app(std::make_shared<memory_driver>(), secure_transport_config(denied_identity));
   auto replacement = make_p2p_app(std::make_shared<memory_driver>(), secure_transport_config(replacement_identity));
   auto cleanup = boost::scope::scope_exit{[&] {
      shutdown_transport_app(*replacement);
      shutdown_transport_app(*denied);
      shutdown_transport_app(*first);
      shutdown_transport_app(*server);
   }};
   for (auto* app : {server.get(), first.get(), denied.get(), replacement.get()}) {
      transport_run(*app, app->startup(), "listener-limit production startup");
   }
   const auto server_api = server->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto first_api = first->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto denied_api = denied->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto replacement_api = replacement->apis().get<p2p_node::api>(p2p_node::api::ref()).shared();
   const auto server_reads = server->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto denied_reads = denied->apis().get<p2p_node::diagnostics_api>(p2p_node::diagnostics_api::ref()).shared();
   const auto endpoint = server_api->local_endpoint();
   BOOST_REQUIRE(endpoint);
   const auto connect_options = p2p::node::connect_options{
       .expected_peer = server_api->local_peer(), .allow_relay = false, .timeout = 3s,
       .direct_attempt_timeout = 2s, .allow_hole_punch = false};
   transport_run(*first, first_api->connect(*endpoint, connect_options), "occupy configured listener slot");
   BOOST_REQUIRE(transport_run(*server, await_secure_transport_sessions(server_reads, 1, first_api->local_peer()),
       "authenticated first listener occupant"));
   const auto before = denied_reads->snapshot();
   // Listener admission drops the extra Initial; the remote dial observes its bounded timeout.
   BOOST_CHECK_EXCEPTION(transport_run(*denied, denied_api->connect(*endpoint, connect_options),
       "dial while listener slot is occupied"), forge::exceptions::base, [](const auto& error) {
          return p2p::exceptions::is(error, p2p::exceptions::code::timeout);
       });
   const auto after = denied_reads->snapshot();
   BOOST_TEST(after.connections.active_sessions == 0U);
   BOOST_TEST(after.resources.active_dials == before.resources.active_dials);
   BOOST_TEST(after.resources.system.outbound_connections == before.resources.system.outbound_connections);
   BOOST_TEST(after.resources.system.file_descriptors == before.resources.system.file_descriptors);
   BOOST_TEST(after.resources.transient.outbound_connections == before.resources.transient.outbound_connections);
   BOOST_REQUIRE(transport_run(*server, await_secure_transport_sessions(server_reads, 1, first_api->local_peer()),
       "listener still retains only the first authenticated occupant"));
   transport_run(*first, first_api->ping(server_api->local_peer(),
       {.allow_relay = false, .timeout = 3s, .allow_hole_punch = false}), "first occupant remains usable");
   first->request_stop();
   transport_run(*first, first->shutdown(), "release first listener connection slot");
   BOOST_REQUIRE(transport_run(*server, await_secure_transport_sessions(server_reads, 0),
       "server observes released connection slot"));
   // A fresh peer avoids turning slot reuse into a dial-backoff timing test.
   const auto connected = transport_run(*replacement, replacement_api->connect(*endpoint, connect_options),
       "replacement uses released listener slot");
   BOOST_CHECK(connected.remote_peer == server_api->local_peer());
   BOOST_CHECK(connected.identify_state == p2p::identify::state::identified);
   BOOST_REQUIRE(transport_run(*server,
       await_secure_transport_sessions(server_reads, 1, replacement_api->local_peer()),
       "authenticated replacement listener occupant"));
   transport_run(*replacement, replacement_api->ping(server_api->local_peer(),
       {.allow_relay = false, .timeout = 3s, .allow_hole_punch = false}), "replacement connection remains usable");
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_rejects_unknown_named_peer_store_before_listening) {
   const auto identity = forge::tests::p2p::make_identity_fixture("p2p-unknown-store");
   auto app = make_p2p_app(std::make_shared<memory_driver>(), p2p_production_config(identity, "missing-peer-store"));

   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), app->startup()),
                     store_plugin::exceptions::unknown_store);

   auto p2p = app->apis().get<p2p_node::api>(p2p_node::api::ref());
   BOOST_CHECK_THROW((void)p2p->local_endpoint(), p2p_node::exceptions::plugin_not_initialized);
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_rejects_missing_identity_secret_before_listening) {
   const auto identity = forge::tests::p2p::make_identity_fixture("p2p-missing-secret");
   auto app = make_p2p_app(std::make_shared<memory_driver>(),
                           p2p_production_config(identity, std::string{p2p_peer_store_name}, false));

   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), app->startup()),
                     crypto_secrets::exceptions::secret_not_found);

   auto p2p = app->apis().get<p2p_node::api>(p2p_node::api::ref());
   BOOST_CHECK_THROW((void)p2p->local_endpoint(), p2p_node::exceptions::plugin_not_initialized);
}

BOOST_AUTO_TEST_CASE(p2p_configuration_preflight_precedes_real_secrets_and_object_adapter_transactions) {
   namespace p2p = forge::net::p2p;
   using value = forge::config::core::value;
   using namespace std::chrono_literals;
   auto runtime = forge::asio::runtime{forge::asio::runtime_options{.worker_threads = 1}};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto events = forge::app::event_journal{};
   const auto identity = forge::tests::p2p::make_identity_fixture("configuration-preflight");
   auto document = p2p_production_config(identity);
   document.set("plugins.net.p2p.node.topology.mode", "static-only");
   document.set("plugins.net.p2p.node.max-sessions", std::uint64_t{9});
   document.set("plugins.net.p2p.node.dht.profiles", value::array_type{
       value::object_type{{"kind", "custom"}, {"mode", "server"}, {"protocol", "/configuration/store/kad/1"},
                          {"peers", true}, {"providers", false}, {"values", true}}});
   auto run = [&]<class T>(boost::asio::awaitable<T> operation) -> T {
      auto result = boost::asio::co_spawn(runtime.context(), std::move(operation), boost::asio::use_future);
      if (result.wait_for(10s) != std::future_status::ready) {
         std::cerr << "configuration DB fixture failed its owned join budget\n";
         std::terminate();
      }
      return result.get();
   };
   auto runtime_cleanup = boost::scope::scope_exit{[&] { run(scheduler.shutdown()); }};
   enum class startup_case { unopened_provider, missing_policy, ready };
   const auto exercise = [&](startup_case attempt) {
      // Failed lifecycle owners cannot be reconfigured or restarted. Each
      // attempt owns real providers and an independent ObjectDB transaction log.
      auto apis = forge::api::core::registry{};
      auto secret_apis = forge::api::core::registry{};
      auto context = forge::app::plugin_context{scheduler, apis, events};
      auto store = store_plugin::plugin{};
      auto secrets = crypto_secrets::plugin{};
      auto node = p2p_node::plugin{};
      auto driver = std::make_shared<memory_driver>();
      auto cleanup = boost::scope::scope_exit{[&] {
         // Keep providers alive until every startup/adapter operation has joined.
         node.request_stop();
         auto failure = std::exception_ptr{};
         for (auto step = 0; step != 3; ++step) {
            try {
               switch (step) {
               case 0: run(node.shutdown()); break;
               case 1: run(secrets.shutdown()); break;
               case 2: run(store.shutdown()); break;
               }
            } catch (...) { if (!failure) { failure = std::current_exception(); } }
         }
         if (failure) { BOOST_ERROR("configuration DB fixture cleanup failed after all provider joins"); }
      }};
      run(store.configure({document, "plugins.db.store"}));
      run(secrets.configure({document, "plugins.crypto.secrets"}));
      run(node.configure({document, "plugins.net.p2p.node"}));
      auto provider = forge::api::core::installer{apis};
      auto secret_provider = forge::api::core::installer{secret_apis};
      run(store.provide(provider));
      run(secrets.provide(secret_provider));
      auto counted = std::make_shared<counted_p2p_secrets>(
          secret_apis.get<crypto_secrets::api>(crypto_secrets::api::ref()).shared());
      apis.install<crypto_secrets::api>(crypto_secrets::api::describe(), counted);
      run(node.provide(provider));
      run(store.initialize(context));
      auto stores = apis.get<store_plugin::api>(store_plugin::api::ref());
      run(stores->add_store(std::string{p2p_peer_store_name}, driver));
      run(secrets.initialize(context));
      run(node.initialize(context));
      auto api = apis.get<p2p_node::api>(p2p_node::api::ref());
      if (attempt == startup_case::unopened_provider) {
         const auto snapshots = driver->snapshot_calls();
         const auto transactions = driver->transaction_calls();
         // Startup now performs after_initialize, which rejects an unopened DB.
         BOOST_CHECK_THROW(run(node.startup()), store_plugin::exceptions::stopped);
         BOOST_TEST(counted->reads.load() == 0U);
         BOOST_TEST(driver->snapshot_calls() == snapshots);
         BOOST_TEST(driver->transaction_calls() == transactions);
         BOOST_CHECK_THROW(static_cast<void>(api->local_endpoint()), p2p_node::exceptions::plugin_not_initialized);
         return;
      }
      run(store.after_initialize());
      run(node.after_initialize());
      run(store.startup());
      run(secrets.startup());

      // Baselines follow actual provider setup and schema registration, not a
      // synthetic unopened adapter. Native startup must do no work before policy.
      const auto snapshots = driver->snapshot_calls();
      const auto transactions = driver->transaction_calls();
      if (attempt == startup_case::missing_policy) {
         BOOST_CHECK_THROW(run(node.startup()), p2p_node::exceptions::invalid_config);
         BOOST_TEST(counted->reads.load() == 0U);
         BOOST_TEST(driver->snapshot_calls() == snapshots);
         BOOST_TEST(driver->transaction_calls() == transactions);
         BOOST_CHECK_THROW(static_cast<void>(api->local_endpoint()), p2p_node::exceptions::plugin_not_initialized);
         return;
      }

      for (const auto* name : {"different", ""}) {
         auto rebound = document;
         rebound.set("plugins.net.p2p.node.peer-store.store", name);
         BOOST_CHECK_THROW(run(node.configure({rebound, "plugins.net.p2p.node"})),
                           forge::app::exceptions::invalid_state);
      }
      auto configuration = apis.get<p2p_node::configuration_api>(p2p_node::configuration_api::ref());
      auto policies = std::vector<p2p::dht::value_policy>{{
          .key_prefix = {'/', 't', '/'},
          .validate = [](const p2p::dht::record&, p2p::dht::value_validation_context) {},
          .select = [](std::span<const p2p::dht::record>) { return std::size_t{0}; },
          .expiry = [](const p2p::dht::record&, p2p::dht::value_expiry_context context) { return context.supplied_expires_at; },
      }};
      configuration->set_dht_value_policies({"/configuration/store/kad/1"}, std::move(policies));
      for (const auto& records : {
               value::object_type{{"max-values", std::uint64_t{0}}},
               value::object_type{{"hydration-page-limit", std::uint64_t{1'000'000}}}}) {
         auto invalid = document;
         invalid.set("plugins.net.p2p.node.dht.profiles", value::array_type{value::object_type{
             {"kind", "custom"}, {"mode", "server"}, {"protocol", "/configuration/store/kad/1"},
             {"peers", true}, {"providers", false}, {"values", true}, {"records", records}}});
         auto invalid_node = p2p_node::plugin{};
         BOOST_CHECK_THROW(run(invalid_node.configure({invalid, "plugins.net.p2p.node"})),
                           p2p_node::exceptions::invalid_config);
         run(invalid_node.shutdown());
         BOOST_CHECK_THROW(run(node.configure({invalid, "plugins.net.p2p.node"})),
                           forge::app::exceptions::invalid_state);
      }
      BOOST_TEST(driver->snapshot_calls() == snapshots);
      BOOST_TEST(driver->transaction_calls() == transactions);
      BOOST_TEST(counted->reads.load() == 0U);
      run(node.startup());
      BOOST_TEST(counted->reads.load() == 2U);
      BOOST_TEST(driver->snapshot_calls() > snapshots);
      BOOST_TEST(driver->transaction_calls() > transactions);
      const auto listening = api->local_endpoint();
      BOOST_REQUIRE(listening.has_value());
      BOOST_TEST(!listening->transport.host.empty());
      run(node.shutdown());
      BOOST_TEST(driver->active_writes() == 0U);
      BOOST_TEST(!driver->overlapping_writes());
   };
   exercise(startup_case::unopened_provider);
   exercise(startup_case::missing_policy);
   exercise(startup_case::ready);
}

BOOST_AUTO_TEST_CASE(p2p_held_psk_stop_does_not_open_object_adapter_after_secret_returns) {
   using value = forge::config::core::value;
   using namespace std::chrono_literals;
   auto runtime = forge::asio::runtime{forge::asio::runtime_options{.worker_threads = 2}};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto secret_apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto context = forge::app::plugin_context{scheduler, apis, events};
   auto store = store_plugin::plugin{};
   auto secrets = crypto_secrets::plugin{};
   auto node = p2p_node::plugin{};
   auto driver = std::make_shared<memory_driver>();
   const auto identity = forge::tests::p2p::make_identity_fixture("held-psk-store");
   auto document = p2p_production_config(identity);
   document.set("plugins.crypto.secrets.secrets", value::array_type{
       p2p_secret(std::string{p2p_certificate_secret_id}, identity.certificate_pem, "p2p.identity.certificate"),
       p2p_secret(std::string{p2p_private_key_secret_id}, identity.private_key_pem, "p2p.identity.private-key"),
       p2p_secret("network/psk", std::string(32, 's'), "p2p.private-network.psk")});
   document.set("plugins.net.p2p.node.listen", value::array_type{value{"/ip4/127.0.0.1/tcp/0"}});
   document.set("plugins.net.p2p.node.topology.mode", "static-only");
   document.set("plugins.net.p2p.node.path.policy", "direct-only");
   document.set("plugins.net.p2p.node.relay.client-enabled", false);
   document.set("plugins.net.p2p.node.relay.server-enabled", false);
   document.set("plugins.net.p2p.node.relay.auto-discovery-enabled", false);
   document.set("plugins.net.p2p.node.private-network.psk-secret", "network/psk");
   auto join = []<class T>(std::future<T>& future) -> T {
      if (future.wait_for(10s) != std::future_status::ready) {
         std::cerr << "held PSK/ObjectDB fixture exceeded owned join budget\n";
         std::terminate();
      }
      return future.get();
   };
   auto run = [&]<class T>(boost::asio::awaitable<T> operation) -> T {
      auto future = boost::asio::co_spawn(runtime.context(), std::move(operation), boost::asio::use_future);
      return join(future);
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      node.request_stop();
      auto failure = std::exception_ptr{};
      for (auto step = 0; step != 4; ++step) {
         try {
            switch (step) {
            case 0: run(node.shutdown()); break;
            case 1: run(secrets.shutdown()); break;
            case 2: run(store.shutdown()); break;
            case 3: run(scheduler.shutdown()); break;
            }
         } catch (...) { if (!failure) { failure = std::current_exception(); } }
      }
      if (failure) { BOOST_ERROR("held PSK/ObjectDB cleanup failed after all shutdown steps completed"); }
   }};
   run(store.configure({document, "plugins.db.store"}));
   run(secrets.configure({document, "plugins.crypto.secrets"}));
   run(node.configure({document, "plugins.net.p2p.node"}));
   auto provider = forge::api::core::installer{apis};
   auto secret_provider = forge::api::core::installer{secret_apis};
   run(store.provide(provider));
   run(secrets.provide(secret_provider));
   auto counted = std::make_shared<counted_p2p_secrets>(
       secret_apis.get<crypto_secrets::api>(crypto_secrets::api::ref()).shared());
   apis.install<crypto_secrets::api>(crypto_secrets::api::describe(), counted);
   run(node.provide(provider));
   run(store.initialize(context));
   run(apis.get<store_plugin::api>(store_plugin::api::ref())->add_store(std::string{p2p_peer_store_name}, driver));
   run(secrets.initialize(context));
   run(node.initialize(context));
   run(store.after_initialize());
   run(node.after_initialize());
   run(store.startup());
   run(secrets.startup());
   const auto snapshots = driver->snapshot_calls();
   const auto transactions = driver->transaction_calls();
   counted->hold_psk.store(true);
   auto entered = counted->psk_entered.get_future();
   auto startup = boost::asio::co_spawn(runtime.context(), node.startup(), boost::asio::use_future);
   auto shutdown = std::future<void>{};
   auto release = boost::scope::scope_exit{[&] {
      counted->hold_psk.store(false);
      counted->psk_released.notify();
      auto failure = std::exception_ptr{};
      for (auto* pending : {&startup, &shutdown}) {
         if (!pending->valid()) { continue; }
         try { join(*pending); }
         catch (...) { if (!failure) { failure = std::current_exception(); } }
      }
      if (failure) { BOOST_ERROR("held PSK/ObjectDB operations failed after both joins completed"); }
   }};
   join(entered);
   node.request_stop();
   shutdown = boost::asio::co_spawn(runtime.context(), node.shutdown(), boost::asio::use_future);
   BOOST_CHECK(shutdown.wait_for(30ms) == std::future_status::timeout);
   BOOST_TEST(driver->snapshot_calls() == snapshots);
   BOOST_TEST(driver->transaction_calls() == transactions);
   counted->hold_psk.store(false);
   counted->psk_released.notify();
   BOOST_CHECK_THROW(join(startup), forge::app::exceptions::operation_stopped);
   join(shutdown);
   BOOST_TEST(counted->reads.load() == 3U);
   BOOST_TEST(driver->snapshot_calls() == snapshots);
   BOOST_TEST(driver->transaction_calls() == transactions);
   BOOST_CHECK_THROW(static_cast<void>(apis.get<p2p_node::api>(p2p_node::api::ref())->local_endpoint()),
                     p2p_node::exceptions::plugin_not_initialized);
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_invalid_programmatic_setup) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();

   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("", driver)),
                     store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("bad", nullptr)),
                     store_plugin::exceptions::invalid_argument);

   auto revision_without_object = store_plugin::store_options{};
   revision_without_object.object.reset();
   revision_without_object.blob = store_plugin::blob_layer_options{};
   revision_without_object.revision = store_plugin::revision_layer_options{};
   BOOST_CHECK_THROW(
       forge::asio::blocking::run(runtime, api->add_store("revision-without-object", driver, revision_without_object)),
       store_plugin::exceptions::invalid_argument);

   forge::asio::blocking::run(runtime, api->add_store("accounts", driver));
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("accounts", driver)),
                     store_plugin::exceptions::duplicate_store);

   forge::asio::blocking::run(runtime, plugin.after_initialize());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("ready-late", driver)),
                     store_plugin::exceptions::stopped);
   forge::asio::blocking::run(runtime, plugin.startup());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("late", driver)),
                     store_plugin::exceptions::stopped);

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_pristine_forwarders_preserve_the_cached_writer_and_neutral_policy) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         run(plugin.shutdown());
         run(scheduler.shutdown());
      } catch (...) {
         std::terminate(); // Do not destroy borrowed owners after unproven retirement.
      }
   }};
   auto document = forge::config::core::document{};
   run(plugin.configure({document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   run(plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   run(plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto drivers = std::array{std::make_shared<memory_driver>(), std::make_shared<memory_driver>(),
                             std::make_shared<memory_driver>(), std::make_shared<memory_driver>()};
   const auto names = std::array{"monotonic", "transactional", "revision", "backend"};
   for (auto i = std::size_t{}; i != names.size(); ++i) {
      auto options = store_plugin::store_options{};
      if (i == 1U || i == 2U) {
         options.object->runtime.id_allocation = forge::db::object::id_allocation_policy::transactional;
      }
      if (i == 2U) {
         options.revision = store_plugin::revision_layer_options{};
      }
      if (i == 3U) {
         options.object->runtime.writes = forge::db::object::write_policy::backend;
      }
      run(api->add_store(names[i], drivers[i], options));
   }
   run(plugin.after_initialize());
   run(plugin.startup());
   for (auto i = std::size_t{}; i != names.size(); ++i) {
      const auto store = run(api->store(names[i]));
      auto driver = drivers[i];
      store.objects().register_object<account_object>();
      const auto read_family =
          [&]() -> boost::asio::awaitable<std::map<forge::db::core::record_key, std::vector<std::byte>, byte_less>> {
         auto snapshot = co_await driver->begin_read();
         auto page = co_await snapshot.scan_page(forge::db::core::family{"objectdb"}, {.has_end = false}, {.limit = 64U});
         BOOST_REQUIRE(!page.next);
         auto records = std::map<forge::db::core::record_key, std::vector<std::byte>, byte_less>{};
         for (auto& entry : page.entries) {
            records.emplace(std::move(entry.key), std::move(entry.value));
         }
         co_return records;
      };
      const auto before = run(read_family());
      auto active = run(store.begin_transaction());
      auto active_cleanup = boost::scope::scope_exit{[&] {
         if (active.active()) {
            try {
               run(active.rollback());
            } catch (...) {
               std::terminate();
            }
         }
      }};
      const auto transactions = driver->transaction_calls();
      const auto mutations = driver->mutation_calls();
      const auto check = [&]() -> boost::asio::awaitable<void> {
         if (i == 2U) {
            co_await store.revisions().require_pristine(active);
         } else {
            co_await store.objects().require_pristine(active);
         }
      };
      if (i == 3U) {
         BOOST_CHECK_THROW(run(check()), forge::db::object::exceptions::unsupported_operation);
         BOOST_CHECK(driver->mutation_calls() == mutations);
         BOOST_TEST(driver->transaction_calls() == transactions);
         run(active.rollback());
         continue;
      }
      if (i != 2U) {
         BOOST_CHECK_THROW(run(store.revisions().require_pristine(active)),
                           store_plugin::exceptions::unavailable_layer);
      }
      run(check());
      run(check());
      BOOST_CHECK(driver->mutation_calls() == mutations);
      BOOST_TEST(driver->transaction_calls() == transactions);
      BOOST_TEST(driver->active_writes() == 1U);
      BOOST_CHECK(!active.db_transaction().has_participant("forge.db.revision"));
      BOOST_CHECK(run(read_family()) == before);
      // The bridge retained the SAME writer; mutation and rollback are still the caller's job.
      auto objects = run(store.objects().join(active));
      run(objects.insert(make_account(1U, "temporary", 7U)));
      run(active.rollback());
      BOOST_TEST(driver->active_writes() == 0U);
      BOOST_CHECK(run(read_family()) == before);
      active = run(store.begin_transaction());
      run(check());
      auto changed = run(store.objects().join(active));
      run(changed.insert(make_account(1U, "committed", 9U)));
      run(active.commit());
      active = run(store.begin_transaction());
      BOOST_CHECK_THROW(run(check()), forge::db::object::exceptions::invalid_descriptor);
      run(active.rollback());
      BOOST_CHECK(!driver->overlapping_writes());
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_pristine_forwarders_reject_foreign_closed_and_uncached_transactions) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto other_apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto other_plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         run(other_plugin.shutdown());
         run(plugin.shutdown());
         run(scheduler.shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   auto driver = std::make_shared<memory_driver>();
   auto other_driver = std::make_shared<memory_driver>();
   auto context = forge::app::plugin_context{scheduler, apis, events};
   auto other_context = forge::app::plugin_context{scheduler, other_apis, events};
   auto document = forge::config::core::document{};
   auto provider = forge::api::core::installer{apis};
   auto other_provider = forge::api::core::installer{other_apis};
   run(plugin.configure({document, "plugins.db.store"}));
   run(other_plugin.configure({document, "plugins.db.store"}));
   run(plugin.provide(provider));
   run(other_plugin.provide(other_provider));
   run(plugin.initialize(context));
   run(other_plugin.initialize(other_context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto other_api = other_apis.get<store_plugin::api>(store_plugin::api::ref());
   auto options = store_plugin::store_options{};
   options.revision = store_plugin::revision_layer_options{};
   run(api->add_store("same", driver, options));
   run(other_api->add_store("same", other_driver, options));
   run(plugin.after_initialize());
   run(other_plugin.after_initialize());
   run(plugin.startup());
   run(other_plugin.startup());
   const auto store = run(api->store("same"));
   const auto foreign = run(other_api->store("same"));
   auto empty = store_plugin::transaction{};
   BOOST_CHECK_THROW(run(store_plugin::object_handle{}.require_pristine(empty)), store_plugin::exceptions::stopped);
   BOOST_CHECK_THROW(run(store_plugin::revision_handle{}.require_pristine(empty)), store_plugin::exceptions::stopped);
   BOOST_CHECK_THROW(run(store.objects().require_pristine(empty)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(empty)), store_plugin::exceptions::invalid_argument);
   auto active = run(foreign.begin_transaction());
   auto active_cleanup = boost::scope::scope_exit{[&] {
      if (active.active()) {
         try {
            run(active.rollback());
         } catch (...) {
            std::terminate();
         }
      }
   }};
   BOOST_CHECK_THROW(run(store.objects().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   active = store_plugin::transaction{run(foreign.objects().begin_transaction()), "another-name"};
   BOOST_CHECK_THROW(run(store.objects().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   auto raw = run(driver->begin_transaction());
   auto forged = store_plugin::transaction{std::move(raw), "same"};
   auto forged_cleanup = boost::scope::scope_exit{[&] {
      if (forged.active()) {
         try {
            run(forged.rollback());
         } catch (...) {
            std::terminate();
         }
      }
   }};
   const auto transactions = driver->transaction_calls();
   BOOST_CHECK_THROW(run(store.objects().require_pristine(forged)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(forged)), store_plugin::exceptions::invalid_argument);
   BOOST_TEST(driver->transaction_calls() == transactions); // No fallback join/second writer.
   run(forged.rollback());
   active = run(store.begin_transaction());
   run(active.db_transaction().rollback());
   BOOST_TEST(active.active()); // Optional cached facade alone is deliberately NOT liveness proof.
   BOOST_CHECK_THROW(run(store.objects().require_pristine(active)), forge::db::object::exceptions::transaction_closed);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(active)),
                     forge::db::object::exceptions::transaction_closed);
   active = {}; // Core and its participants have already completed the explicit rollback.
   active = run(store.begin_transaction());
   static_cast<void>(run(store.revisions().join(active)));
   const auto mutations = driver->mutation_calls();
   BOOST_CHECK_THROW(run(store.objects().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(store.revisions().require_pristine(active)), store_plugin::exceptions::invalid_argument);
   BOOST_CHECK(driver->mutation_calls() == mutations);
   run(active.rollback());
   BOOST_CHECK_THROW(run(store.objects().require_pristine(active)), store_plugin::exceptions::invalid_argument);
}

BOOST_AUTO_TEST_CASE(store_plugin_restores_allocations_through_the_same_cached_writer) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         run(plugin.shutdown());
         run(scheduler.shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   auto document = forge::config::core::document{};
   run(plugin.configure({document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   run(plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   run(plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();
   auto options = store_plugin::store_options{};
   options.object->runtime.id_allocation = forge::db::object::id_allocation_policy::transactional;
   run(api->add_store("stage", driver, options));
   run(plugin.after_initialize());
   run(plugin.startup());
   const auto store = run(api->store("stage"));
   store.objects().register_object<account_object>();
   const auto values = std::vector<forge::db::object::store::allocation>{
       {.type = forge::db::object::object_id_of<account_object>::value, .next = 9U}};
   auto active = run(store.begin_transaction());
   auto rollback = boost::scope::scope_exit{[&] {
      if (active.active()) {
         try {
            run(active.rollback());
         } catch (...) {
            std::terminate();
         }
      }
   }};
   const auto transactions = driver->transaction_calls();
   const auto commits = driver->mutation_calls()[2U];
   run(store.objects().restore_allocations(active, values));
   BOOST_TEST(driver->transaction_calls() == transactions);
   BOOST_TEST(driver->active_writes() == 1U);
   BOOST_TEST(driver->mutation_calls()[2U] == commits);
   BOOST_CHECK(!active.db_transaction().has_participant("forge.db.revision"));
   {
      auto objects = run(store.objects().join(active));
      BOOST_TEST(run(objects.template allocation_next<account_object>()) == 9U);
      const auto created = run(objects.create<account>([](auto& value) { value.name = "discarded"; }));
      BOOST_TEST(created.id.instance == 9U);
   }
   run(active.rollback());
   {
      auto read = run(store.begin_read());
      BOOST_TEST(run(read.objects().template allocation_next<account_object>()) == 0U);
      BOOST_CHECK(!run(read.objects().find(account::id_t{9U})));
   }
   active = run(store.begin_transaction());
   run(store.objects().restore_allocations(active, values));
   {
      auto objects = run(store.objects().join(active));
      const auto created = run(objects.create<account>([](auto& value) { value.name = "committed"; }));
      BOOST_TEST(created.id.instance == 9U);
   }
   run(active.commit());
   {
      auto read = run(store.begin_read());
      BOOST_TEST(run(read.objects().template allocation_next<account_object>()) == 10U);
      const auto saved = run(read.objects().get(account::id_t{9U}));
      BOOST_TEST(saved.name == "committed");
   }
   active = run(store.begin_transaction());
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     forge::db::object::exceptions::invalid_descriptor);
   run(active.rollback());
   BOOST_TEST(!driver->overlapping_writes());
}

BOOST_AUTO_TEST_CASE(store_plugin_allocation_restore_rejects_foreign_closed_uncached_and_revision_scopes) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         run(plugin.shutdown());
         run(scheduler.shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   auto document = forge::config::core::document{};
   run(plugin.configure({document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   run(plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   run(plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();
   auto options = store_plugin::store_options{};
   options.object->runtime.id_allocation = forge::db::object::id_allocation_policy::transactional;
   run(api->add_store("stage", driver, options));
   options.revision = store_plugin::revision_layer_options{};
   run(api->add_store("revision", std::make_shared<memory_driver>(), options));
   run(api->add_store("monotonic", std::make_shared<memory_driver>()));
   run(plugin.after_initialize());
   run(plugin.startup());
   const auto store = run(api->store("stage"));
   store.objects().register_object<account_object>();
   const auto values = std::vector<forge::db::object::store::allocation>{
       {.type = forge::db::object::object_id_of<account_object>::value, .next = 9U}};
   auto active = store_plugin::transaction{};
   auto rollback = boost::scope::scope_exit{[&] {
      if (active.active()) {
         try {
            run(active.rollback());
         } catch (...) {
            std::terminate();
         }
      }
   }};
   BOOST_CHECK_THROW(run(store_plugin::object_handle{}.restore_allocations(active, values)),
                     store_plugin::exceptions::stopped);
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     store_plugin::exceptions::invalid_argument);
   auto foreign = run(forge::db::object::store::open(std::make_shared<memory_driver>()));
   active = store_plugin::transaction{run(foreign.begin_transaction()), "another-name"};
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   active = store_plugin::transaction{run(foreign.begin_transaction()), "stage"};
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   active = store_plugin::transaction{run(driver->begin_transaction()), "stage"};
   const auto transactions = driver->transaction_calls();
   const auto mutations = driver->mutation_calls();
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     store_plugin::exceptions::invalid_argument);
   BOOST_TEST(driver->transaction_calls() == transactions);
   BOOST_CHECK(driver->mutation_calls() == mutations);
   run(active.rollback());
   active = run(store.begin_transaction());
   run(active.db_transaction().rollback());
   BOOST_TEST(active.active()); // Cached optional alone is not a live Core proof.
   BOOST_CHECK_THROW(run(store.objects().restore_allocations(active, values)),
                     forge::db::object::exceptions::transaction_closed);
   active = {};
   const auto revision = run(api->store("revision"));
   active = run(revision.begin_transaction());
   static_cast<void>(run(revision.revisions().join(active)));
   BOOST_CHECK_THROW(run(revision.objects().restore_allocations(active, values)),
                     store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   const auto monotonic = run(api->store("monotonic"));
   monotonic.objects().register_object<account_object>();
   active = run(monotonic.begin_transaction());
   BOOST_CHECK_THROW(run(monotonic.objects().restore_allocations(active, values)),
                     forge::db::object::exceptions::unsupported_operation);
   run(active.rollback());
}

BOOST_AUTO_TEST_CASE(store_plugin_reports_actual_programmatic_allocator_policy_without_opening_a_transaction) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto default_driver = std::make_shared<memory_driver>();
   auto safe_driver = std::make_shared<memory_driver>();
   forge::asio::blocking::run(runtime, api->add_store("default-policy", default_driver));
   auto safe_options = store_plugin::store_options{};
   safe_options.object->runtime.id_allocation = forge::db::object::id_allocation_policy::transactional;
   forge::asio::blocking::run(runtime, api->add_store("tracked-policy", safe_driver, safe_options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());
   const auto unsafe = forge::asio::blocking::run(runtime, api->store("default-policy"));
   const auto safe = forge::asio::blocking::run(runtime, api->store("tracked-policy"));
   const auto default_transactions = default_driver->transaction_calls();
   const auto safe_transactions = safe_driver->transaction_calls();
   const auto default_reads = default_driver->snapshot_calls();
   const auto safe_reads = safe_driver->snapshot_calls();
   const auto actual_default = unsafe.objects().runtime_options();
   const auto actual_safe = safe.objects().runtime_options();
   BOOST_CHECK(actual_default.writes == forge::db::object::write_policy::single_writer);
   BOOST_CHECK(actual_default.id_allocation == forge::db::object::id_allocation_policy::monotonic);
   BOOST_CHECK(actual_safe.writes == forge::db::object::write_policy::single_writer);
   BOOST_CHECK(actual_safe.id_allocation == forge::db::object::id_allocation_policy::transactional);
   BOOST_CHECK_EQUAL(default_driver->transaction_calls(), default_transactions);
   BOOST_CHECK_EQUAL(safe_driver->transaction_calls(), safe_transactions);
   BOOST_CHECK_EQUAL(default_driver->snapshot_calls(), default_reads);
   BOOST_CHECK_EQUAL(safe_driver->snapshot_calls(), safe_reads);
   forge::asio::blocking::run(runtime, [&]() -> boost::asio::awaitable<void> {
      auto untracked = co_await unsafe.objects().begin_transaction();
      BOOST_CHECK(!untracked.tracks_allocations());
      co_await untracked.rollback();
      auto tracked = co_await safe.objects().begin_transaction();
      BOOST_CHECK(tracked.tracks_allocations());
      co_await tracked.rollback();
      BOOST_CHECK(!tracked.tracks_allocations());
   }());
   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_does_not_publish_object_store_with_incompatible_header) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();
   driver->seed_record(forge::db::core::family{"objectdb"}, header_record_key(),
                       packed_header(forge::db::object::header::current_version + 1U));

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("accounts", driver));

   const auto handle = forge::asio::blocking::run(runtime, api->store("accounts"));
   // Startup performs after_initialize, where ObjectDB header validation runs.
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.startup()), store_plugin::exceptions::initialize_failed);

   const auto status = forge::asio::blocking::run(runtime, api->status());
   BOOST_REQUIRE_EQUAL(status.stores.size(), 1U);
   BOOST_CHECK(!status.stores.front().started);

   BOOST_CHECK_THROW((void)handle.objects(), store_plugin::exceptions::stopped);
   BOOST_CHECK_THROW(static_cast<void>(forge::asio::blocking::run(runtime, api->store("accounts"))),
                     store_plugin::exceptions::stopped);
   BOOST_CHECK_EQUAL(driver->active_writes(), 0U);

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_programmatic_overlapping_layer_families) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();

   auto object_data_overlap = store_plugin::store_options{};
   object_data_overlap.object = store_plugin::object_layer_options{.family = forge::db::core::family{"shared"}};
   object_data_overlap.blob = store_plugin::blob_layer_options{
       .data_family = forge::db::core::family{"shared"},
       .refs_family = forge::db::core::family{"blob.refs"},
   };
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("object-data", driver, object_data_overlap)),
                     store_plugin::exceptions::invalid_argument);

   auto object_refs_overlap = store_plugin::store_options{};
   object_refs_overlap.object = store_plugin::object_layer_options{.family = forge::db::core::family{"shared"}};
   object_refs_overlap.blob = store_plugin::blob_layer_options{
       .data_family = forge::db::core::family{"blob.data"},
       .refs_family = forge::db::core::family{"shared"},
   };
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("object-refs", driver, object_refs_overlap)),
                     store_plugin::exceptions::invalid_argument);

   auto blob_overlap = store_plugin::store_options{};
   blob_overlap.blob = store_plugin::blob_layer_options{
       .data_family = forge::db::core::family{"blob.shared"},
       .refs_family = forge::db::core::family{"blob.shared"},
   };
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, api->add_store("blob-overlap", driver, blob_overlap)),
                     store_plugin::exceptions::invalid_argument);
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_duplicate_configured_store_names) {
   auto runtime = forge::asio::runtime{};
   auto plugin = store_plugin::plugin{};
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores", forge::config::core::value::array_type{
                                               configured_store("accounts", "/tmp/forge-db-store-plugin-duplicate-a"),
                                               configured_store("accounts", "/tmp/forge-db-store-plugin-duplicate-b"),
                                           });

   BOOST_CHECK_THROW(forge::asio::blocking::run(
                         runtime, plugin.configure(forge::config::core::component_view{document, "plugins.db.store"})),
                     store_plugin::exceptions::invalid_config);
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_configured_store_without_layers) {
   auto runtime = forge::asio::runtime{};
   auto plugin = store_plugin::plugin{};
   auto store = forge::config::core::value::object_type{};
   store.emplace("name", forge::config::core::value{std::string{"empty"}});
   store.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
   store.emplace("path", forge::config::core::value{std::string{"/tmp/forge-db-store-plugin-no-layers"}});

   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{forge::config::core::value{std::move(store)}});

   BOOST_CHECK_THROW(forge::asio::blocking::run(
                         runtime, plugin.configure(forge::config::core::component_view{document, "plugins.db.store"})),
                     store_plugin::exceptions::invalid_config);
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_invalid_object_id_allocation_configuration) {
   auto runtime = forge::asio::runtime{};

   const auto expect_invalid = [&](std::string allocation, std::string writes) {
      auto plugin = store_plugin::plugin{};
      auto configured = configured_store("accounts", "/tmp/forge-db-store-plugin-id-allocation");
      auto& store = std::get<forge::config::core::value::object_type>(configured.storage);
      auto& object = std::get<forge::config::core::value::object_type>(store.at("object").storage);
      object["id-allocation"] = forge::config::core::value{std::move(allocation)};
      object["write-policy"] = forge::config::core::value{std::move(writes)};

      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores", forge::config::core::value::array_type{std::move(configured)});
      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        store_plugin::exceptions::invalid_config);
   };

   expect_invalid("unknown", "single-writer");
   expect_invalid("transactional", "backend");
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_configured_revision_without_object_layer) {
   auto runtime = forge::asio::runtime{};
   auto plugin = store_plugin::plugin{};
   auto store = forge::config::core::value::object_type{};
   store.emplace("name", forge::config::core::value{std::string{"invalid-revision"}});
   store.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
   store.emplace("path", forge::config::core::value{std::string{"/tmp/forge-db-store-plugin-revision"}});
   auto blob = forge::config::core::value::object_type{};
   blob.emplace("data-family", forge::config::core::value{std::string{"blob.data"}});
   blob.emplace("refs-family", forge::config::core::value{std::string{"blob.refs"}});
   store.emplace("blob", forge::config::core::value{std::move(blob)});
   store.emplace("revision", forge::config::core::value{forge::config::core::value::object_type{}});

   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{forge::config::core::value{std::move(store)}});

   BOOST_CHECK_THROW(forge::asio::blocking::run(
                         runtime, plugin.configure(forge::config::core::component_view{document, "plugins.db.store"})),
                     store_plugin::exceptions::invalid_config);
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_configured_overlapping_layer_families) {
   auto runtime = forge::asio::runtime{};

   auto expect_invalid = [&](std::string object_family, std::string data_family, std::string refs_family) {
      auto plugin = store_plugin::plugin{};
      auto store = forge::config::core::value::object_type{};
      store.emplace("name", forge::config::core::value{std::string{"files"}});
      store.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
      store.emplace("path", forge::config::core::value{std::string{"/tmp/forge-db-store-plugin-overlap"}});

      auto object_layer = forge::config::core::value::object_type{};
      object_layer.emplace("family", forge::config::core::value{std::move(object_family)});
      store.emplace("object", forge::config::core::value{std::move(object_layer)});

      auto blob_layer = forge::config::core::value::object_type{};
      blob_layer.emplace("data-family", forge::config::core::value{std::move(data_family)});
      blob_layer.emplace("refs-family", forge::config::core::value{std::move(refs_family)});
      store.emplace("blob", forge::config::core::value{std::move(blob_layer)});

      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{forge::config::core::value{std::move(store)}});

      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        store_plugin::exceptions::invalid_config);
   };

   expect_invalid("shared", "shared", "blob.refs");
   expect_invalid("shared", "blob.data", "shared");
   expect_invalid("objectdb", "blob.shared", "blob.shared");
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_invalid_configured_extra_families) {
   auto runtime = forge::asio::runtime{};

   const auto expect_invalid = [&](std::vector<std::string> families) {
      auto plugin = store_plugin::plugin{};
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                                  "files", "/tmp/forge-db-store-plugin-extra-families", true, true,
                                                  "durable-sync", std::move(families))});

      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        store_plugin::exceptions::invalid_config);
   };

   expect_invalid({""});
   expect_invalid({"spine-chain-state", "spine-chain-state"});
   expect_invalid({"objectdb"});
   expect_invalid({"blobdb.data"});
   expect_invalid({"blobdb.refs"});
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_invalid_mdbx_configuration) {
   auto runtime = forge::asio::runtime{};
   const auto expect_invalid = [&](forge::config::core::value store) {
      auto plugin = store_plugin::plugin{};
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores", forge::config::core::value::array_type{std::move(store)});
      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        store_plugin::exceptions::invalid_config);
   };

   {
      auto store = forge::config::core::value::object_type{};
      store.emplace("name", forge::config::core::value{std::string{"rocks-with-mdbx"}});
      store.emplace("driver", forge::config::core::value{std::string{"rocksdb"}});
      store.emplace("path", forge::config::core::value{std::string{"/tmp/rocks-with-mdbx"}});
      store.emplace("object", forge::config::core::value{forge::config::core::value::object_type{}});
      store.emplace("mdbx", forge::config::core::value{forge::config::core::value::object_type{}});
      expect_invalid(forge::config::core::value{std::move(store)});
   }
   {
      auto store = forge::config::core::value::object_type{};
      store.emplace("name", forge::config::core::value{std::string{"bad-durability"}});
      store.emplace("driver", forge::config::core::value{std::string{"mdbx"}});
      store.emplace("path", forge::config::core::value{std::string{"/tmp/bad-durability"}});
      store.emplace("object", forge::config::core::value{forge::config::core::value::object_type{}});
      auto mdbx = forge::config::core::value::object_type{};
      mdbx.emplace("durability", forge::config::core::value{std::string{"unsafe"}});
      store.emplace("mdbx", forge::config::core::value{std::move(mdbx)});
      expect_invalid(forge::config::core::value{std::move(store)});
   }
   {
      auto store = forge::config::core::value::object_type{};
      store.emplace("name", forge::config::core::value{std::string{"zero-lane"}});
      store.emplace("driver", forge::config::core::value{std::string{"mdbx"}});
      store.emplace("path", forge::config::core::value{std::string{"/tmp/zero-lane"}});
      store.emplace("object", forge::config::core::value{forge::config::core::value::object_type{}});
      auto lane = forge::config::core::value::object_type{};
      lane.emplace("max-pending-operations", forge::config::core::value{std::uint64_t{0U}});
      auto mdbx = forge::config::core::value::object_type{};
      mdbx.emplace("lane", forge::config::core::value{std::move(lane)});
      store.emplace("mdbx", forge::config::core::value{std::move(mdbx)});
      expect_invalid(forge::config::core::value{std::move(store)});
   }
   {
      auto store = forge::config::core::value::object_type{};
      store.emplace("name", forge::config::core::value{std::string{"mdbx-blob-files"}});
      store.emplace("driver", forge::config::core::value{std::string{"mdbx"}});
      store.emplace("path", forge::config::core::value{std::string{"/tmp/mdbx-blob-files"}});
      auto blob_files = forge::config::core::value::object_type{};
      blob_files.emplace("enable-blob-files", forge::config::core::value{true});
      auto blob = forge::config::core::value::object_type{};
      blob.emplace("data-blobs", forge::config::core::value{std::move(blob_files)});
      store.emplace("blob", forge::config::core::value{std::move(blob)});
      store.emplace("mdbx", forge::config::core::value{forge::config::core::value::object_type{}});
      expect_invalid(forge::config::core::value{std::move(store)});
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_configure_after_stop_or_shutdown) {
   auto runtime = forge::asio::runtime{};
   auto document = forge::config::core::document{};

   {
      auto plugin = store_plugin::plugin{};
      plugin.request_stop();

      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        forge::app::exceptions::invalid_state);
      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.startup()),
                        forge::app::exceptions::invalid_state);
   }

   {
      auto plugin = store_plugin::plugin{};
      auto scheduler = forge::asio::task::scheduler{runtime};
      auto apis = forge::api::core::registry{};
      auto events = forge::app::event_journal{};
      auto context = forge::app::plugin_context{scheduler, apis, events};
      forge::asio::blocking::run(runtime,
                                 plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
      forge::asio::blocking::run(runtime, plugin.initialize(context));
      forge::asio::blocking::run(runtime, plugin.after_initialize());
      forge::asio::blocking::run(runtime, plugin.startup());
      forge::asio::blocking::run(runtime, plugin.shutdown());

      BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, plugin.configure(forge::config::core::component_view{
                                                                document, "plugins.db.store"})),
                        forge::app::exceptions::invalid_state);
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_custom_driver_store_handle_reads_writes_flushes_and_stops) {
   auto driver = std::make_shared<memory_driver>();
   auto app = make_app({}, driver);
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());

   auto handle = forge::asio::blocking::run(app->runtime(), api->store("accounts"));
   BOOST_TEST(handle.name() == "accounts");
   BOOST_CHECK_THROW((void)handle.blobs(), store_plugin::exceptions::unavailable_layer);
   BOOST_CHECK_THROW((void)handle.revisions(), store_plugin::exceptions::unavailable_layer);
   handle.objects().register_object<account_object>();

   forge::asio::blocking::run(app->runtime(), handle.objects().insert(make_account(42, "alice", 100)));

   const auto loaded = forge::asio::blocking::run(app->runtime(), handle.objects().get(decltype(account{}.id){42}));
   BOOST_TEST(loaded.name == "alice");
   BOOST_TEST(loaded.balance == 100U);

   auto read = forge::asio::blocking::run(app->runtime(), handle.begin_read());
   BOOST_CHECK(read.active());
   BOOST_TEST(read.name() == "accounts");
   BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.objects().get(decltype(account{}.id){42})).name ==
              "alice");
   BOOST_CHECK_THROW((void)read.blobs(), store_plugin::exceptions::unavailable_layer);

   const auto found_by_name =
       forge::asio::blocking::run(app->runtime(), handle.objects().index<account_object, by_name>().find("alice"));
   BOOST_REQUIRE(found_by_name.has_value());
   BOOST_TEST(found_by_name->id.instance == 42U);

   forge::asio::blocking::run(app->runtime(), handle.objects().modify(decltype(account{}.id){42},
                                                                      [](account& value) { value.balance += 50; }));
   BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.objects().get(decltype(account{}.id){42})).balance ==
              150U);

   forge::asio::blocking::run(app->runtime(), api->flush("accounts", true));
   BOOST_TEST(driver->flush_calls() == 1U);
   forge::asio::blocking::run(app->runtime(), api->flush_all(true));
   BOOST_TEST(driver->flush_calls() == 2U);

   const auto status = forge::asio::blocking::run(app->runtime(), api->status());
   BOOST_REQUIRE_EQUAL(status.stores.size(), 1U);
   BOOST_TEST(status.stores.front().name == "accounts");
   BOOST_TEST(status.stores.front().driver == "custom");
   BOOST_TEST(!status.stores.front().durability.has_value());
   BOOST_TEST(status.stores.front().started);

   forge::asio::blocking::run(app->runtime(), app->shutdown());
   BOOST_TEST(driver->close_calls() == 0U);
   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), handle.objects().find(decltype(account{}.id){42})),
                     store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_logging_preserves_programmatic_ownership_and_reentrant_status) {
   auto previous = forge::logger::get("forge.db.store");
   auto route = forge::logger{"forge.db.store"};
   auto captured = std::make_shared<store_log_capture_sink>();
   route.set_log_level(forge::log_level::all);
   route.add_sink(captured);
   forge::logger::update("forge.db.store", route);
   auto restore = boost::scope::scope_exit{[&] { forge::logger::update("forge.db.store", previous); }};
   auto runtime = forge::asio::runtime{};
   auto probe_runtime = forge::asio::runtime{{.worker_threads = 2}};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime, plugin.configure(
      forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto probes_ok = std::atomic_bool{true};
   auto probes = std::atomic_uint{0};
   captured->probe = [&] {
      ++probes;
      if (!forge::asio::blocking::run_for(probe_runtime, probe_store_status(api), std::chrono::seconds{1})) {
         probes_ok.store(false);
      }
   };
   auto driver = std::make_shared<memory_driver>();
   forge::asio::blocking::run(runtime, api->add_store("logical.accounts", driver));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());
   forge::asio::blocking::run(runtime, plugin.shutdown());
   const auto first_shutdown_records = captured->records.size();
   forge::asio::blocking::run(runtime, plugin.shutdown());
   BOOST_TEST(captured->records.size() == first_shutdown_records);
   captured->probe = {};
   BOOST_TEST(probes_ok.load());
   BOOST_TEST(probes.load() >= 4U);
   BOOST_TEST(driver->close_calls() == 0U);
   auto registrations = std::size_t{0};
   auto stopped = std::size_t{0};
   for (const auto& record : captured->records) {
      BOOST_TEST(record.logger == "forge.db.store");
      auto event = std::string{};
      auto ownership = std::string{};
      auto store = std::string{};
      auto backend = std::string{};
      for (const auto& field : record.fields) {
         if (field.key == "event") { event = field.value; }
         if (field.key == "owns_driver") { ownership = field.value; }
         if (field.key == "store") { store = field.value; }
         if (field.key == "backend") { backend = field.value; }
      }
      if (event == "store.registered") {
         ++registrations;
         BOOST_TEST(ownership == "false");
         BOOST_TEST(store == "logical.accounts");
         BOOST_TEST(backend == "custom");
         BOOST_CHECK(record.level == forge::log_level::debug);
      }
      if (event == "plugin.stopped") {
         ++stopped;
         BOOST_CHECK(record.level == forge::log_level::info);
      }
      BOOST_CHECK(record.level != forge::log_level::warn);
   }
   BOOST_TEST(registrations == 1U);
   BOOST_TEST(stopped == 1U);
}

BOOST_AUTO_TEST_CASE(store_plugin_object_handle_forwards_ranked_aggregates_and_snapshot_ranks) {
   auto driver = std::make_shared<memory_driver>();
   auto app = make_app({}, driver);
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto handle = forge::asio::blocking::run(app->runtime(), api->store("accounts"));
   handle.objects().register_object<usage_object>();

   auto insert = [&handle, &app](std::uint64_t id, std::uint32_t state, std::uint64_t bytes) {
      auto value = usage_record{};
      value.id = usage_record::id_t{id};
      value.state = state;
      value.bytes = bytes;
      forge::asio::blocking::run(app->runtime(), handle.objects().insert(value));
   };
   insert(1U, 1U, 10U);
   insert(2U, 1U, 20U);
   insert(3U, 2U, 30U);

   auto ranked = handle.objects().index<usage_object, by_usage_state>();
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(app->runtime(), ranked.count()), 3U);
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(app->runtime(), ranked.sum<by_usage_bytes>()), 60U);
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(app->runtime(), ranked.equal_range(1U).count()), 2U);
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(app->runtime(), ranked.lower_bound_rank(2U)), 2U);

   auto read = forge::asio::blocking::run(app->runtime(), handle.begin_read());
   auto snapshot_ranked = read.objects().index<usage_object, by_usage_state>();
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(app->runtime(), snapshot_ranked.nth(2U))->id.instance, 3U);

   auto stream = ranked.lower_bound(0U).stream({.page_size = 1U});
   const auto first = forge::asio::blocking::run(app->runtime(), stream.next());
   BOOST_REQUIRE(first.has_value());
   BOOST_CHECK_EQUAL(first->id.instance, 1U);

   forge::asio::blocking::run(app->runtime(), app->shutdown());

   const auto second = forge::asio::blocking::run(app->runtime(), stream.next());
   BOOST_REQUIRE(second.has_value());
   BOOST_CHECK_EQUAL(second->id.instance, 2U);

   auto unopened = ranked.lower_bound(0U).stream({.page_size = 1U});
   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), unopened.next()), store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_after_initialize_opens_store_for_central_object_registration) {
   auto driver = std::make_shared<memory_driver>();
   auto registered = false;
   auto ready_handle = store_plugin::store_handle{};
   auto builder = forge::app::application_builder{};
   builder.name("db-store-ready-test")
       .runtime(forge::asio::runtime_options{.worker_threads = 1, .thread_name = "db-store-ready-test"})
       .plugin(store_plugin::plugin::descriptor())
       .plugin(installer_descriptor(driver))
       .after_initialize([&](const forge::app::application_context& context) -> boost::asio::awaitable<void> {
          auto api = context.api_view().get<store_plugin::api>(store_plugin::api::ref());
          const auto state = co_await api->status();
          BOOST_REQUIRE_EQUAL(state.stores.size(), 1U);
          BOOST_TEST(!state.stores.front().started);

          auto handle = co_await api->store("accounts");
          auto objects = handle.objects();
          objects.register_object<account_object>();
          objects.add_interceptor(std::make_shared<setup_interceptor>());
          objects.add_observer(std::make_shared<setup_observer>());

          BOOST_CHECK_THROW(co_await handle.begin_transaction(), store_plugin::exceptions::stopped);
          BOOST_CHECK_THROW(co_await handle.begin_read(), store_plugin::exceptions::stopped);
          BOOST_CHECK_THROW(co_await objects.begin_read(), store_plugin::exceptions::stopped);
          BOOST_CHECK_THROW(co_await objects.insert(make_account(7, "too-early", 1)),
                            store_plugin::exceptions::stopped);
          BOOST_CHECK_THROW(co_await api->flush("accounts"), store_plugin::exceptions::stopped);

          ready_handle = handle;
          registered = true;
          co_return;
       });

   auto app = std::move(builder).build();
   app->configure(forge::config::core::document{});
   forge::asio::blocking::run(app->runtime(), app->initialize());
   BOOST_TEST(registered);

   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto before_startup = forge::asio::blocking::run(app->runtime(), api->status());
   BOOST_TEST(!before_startup.stores.front().started);

   forge::asio::blocking::run(app->runtime(), app->startup());
   auto after_startup = forge::asio::blocking::run(app->runtime(), api->status());
   BOOST_TEST(after_startup.stores.front().started);

   forge::asio::blocking::run(app->runtime(), ready_handle.objects().insert(make_account(7, "ready", 70)));
   const auto loaded =
       forge::asio::blocking::run(app->runtime(), ready_handle.objects().get(decltype(account{}.id){7}));
   BOOST_TEST(loaded.name == "ready");

   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_blob_only_programmatic_store_rejects_objects_and_roundtrips_blob) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.object.reset();
   options.blob = store_plugin::blob_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("blobs", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   auto handle = forge::asio::blocking::run(runtime, api->store("blobs"));
   BOOST_CHECK_THROW((void)handle.blobs(), store_plugin::exceptions::stopped);
   forge::asio::blocking::run(runtime, plugin.startup());

   BOOST_CHECK_THROW((void)handle.objects(), store_plugin::exceptions::unavailable_layer);
   BOOST_CHECK_THROW((void)handle.revisions(), store_plugin::exceptions::unavailable_layer);

   auto content = forge::asio::blocking::run(runtime, handle.blobs().put(bytes("blob-only-payload")));
   BOOST_TEST(content.size == 17U);
   BOOST_TEST(forge::asio::blocking::run(runtime, handle.blobs().has(content)));
   BOOST_TEST(forge::asio::blocking::run(runtime, handle.blobs().get(content)).size() == 17U);

   auto read = forge::asio::blocking::run(runtime, handle.begin_read());
   BOOST_CHECK_THROW((void)read.objects(), store_plugin::exceptions::unavailable_layer);
   BOOST_TEST(forge::asio::blocking::run(runtime, read.blobs().get(content)).size() == 17U);

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_shared_transaction_commits_object_metadata_and_blob_payload) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<file_object>();

   auto tx = forge::asio::blocking::run(runtime, handle.begin_transaction());
   auto object_tx = forge::asio::blocking::run(runtime, handle.objects().join(tx));
   auto first_blob_tx = handle.blobs().join(tx);
   auto second_blob_tx = handle.blobs().join(tx);

   auto content = forge::asio::blocking::run(runtime, first_blob_tx.put(bytes("shared payload")));
   forge::asio::blocking::run(runtime, second_blob_tx.retain(content, forge::db::blob::owner_ref{"file:1"}));
   forge::asio::blocking::run(runtime, object_tx.insert(make_file(1, "/a.txt", content)));
   forge::asio::blocking::run(runtime, tx.commit());

   const auto loaded = forge::asio::blocking::run(runtime, handle.objects().get(decltype(file_record{}.id){1}));
   BOOST_TEST(loaded.path == "/a.txt");
   BOOST_TEST(loaded.content == content);
   BOOST_TEST(forge::asio::blocking::run(runtime, handle.blobs().get(loaded.content)).size() == 14U);
   BOOST_TEST(forge::asio::blocking::run(runtime, handle.blobs().ref_count(content)) == 1U);

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_repeated_blob_join_reuses_revision_transaction_participant) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};
   options.revision = store_plugin::revision_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   auto tx = forge::asio::blocking::run(runtime, handle.begin_transaction());
   BOOST_TEST(forge::asio::blocking::run(runtime, handle.revisions().join(tx)).id() == 1U);
   auto first = handle.blobs().join(tx);
   auto moved = std::move(tx);
   auto second = handle.blobs().join(moved);

   const auto content = forge::asio::blocking::run(runtime, first.put(bytes("shared participant")));
   forge::asio::blocking::run(runtime, second.retain(content, forge::db::blob::owner_ref{"file:1"}));
   forge::asio::blocking::run(runtime, moved.rollback());

   BOOST_CHECK(!forge::asio::blocking::run(runtime, handle.blobs().has(content)));
   BOOST_CHECK_THROW((void)handle.blobs().join(moved), store_plugin::exceptions::stopped);

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_unified_snapshot_preserves_object_blob_and_refs_after_collection) {
   auto runtime = forge::asio::runtime{forge::asio::runtime_options{.worker_threads = 2}};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<file_object>();
   const auto owner = forge::db::blob::owner_ref{"file:snapshot"};
   const auto raw_family = forge::db::core::family{"application.settings"};
   const auto raw_key = forge::db::core::record_key{bytes("active")};

   auto seed = forge::asio::blocking::run(runtime, handle.begin_transaction());
   auto seed_objects = forge::asio::blocking::run(runtime, handle.objects().join(seed));
   auto seed_blobs = handle.blobs().join(seed);
   forge::asio::blocking::run(runtime, seed.db_transaction().put(raw_family, raw_key, bytes("original")));
   const auto content = forge::asio::blocking::run(runtime, seed_blobs.put(bytes("unified snapshot payload")));
   forge::asio::blocking::run(runtime, seed_blobs.retain(content, owner));
   forge::asio::blocking::run(runtime, seed_objects.insert(make_file(1, "/snapshot.txt", content)));
   forge::asio::blocking::run(runtime, seed.commit());

   const auto snapshot_calls = driver->snapshot_calls();
   auto read = forge::asio::blocking::run(runtime, handle.begin_read());
   BOOST_CHECK(read.active());
   BOOST_TEST(read.name() == "files");
   BOOST_CHECK_EQUAL(driver->snapshot_calls(), snapshot_calls + 1U);

   auto erase = forge::asio::blocking::run(runtime, handle.begin_transaction());
   const auto writer_calls = driver->transaction_calls();
   BOOST_CHECK(forge::asio::blocking::run(runtime, read.get(raw_family, raw_key)) == bytes("original"));
   BOOST_CHECK_EQUAL(driver->transaction_calls(), writer_calls);
   auto erase_objects = forge::asio::blocking::run(runtime, handle.objects().join(erase));
   auto erase_blobs = handle.blobs().join(erase);
   forge::asio::blocking::run(runtime, erase.db_transaction().put(raw_family, raw_key, bytes("replacement")));
   forge::asio::blocking::run(runtime, erase_objects.erase(file_record::id_t{1}));
   forge::asio::blocking::run(runtime, erase_blobs.release(content, owner));
   const auto collected = forge::asio::blocking::run(runtime, erase_blobs.collect_unreferenced({.limit = 10}));
   BOOST_CHECK_EQUAL(collected.removed, 1U);
   forge::asio::blocking::run(runtime, erase.commit());
   BOOST_CHECK(forge::asio::blocking::run(runtime, read.get(raw_family, raw_key)) == bytes("original"));
   auto latest = forge::asio::blocking::run(runtime, handle.begin_read());
   BOOST_CHECK(forge::asio::blocking::run(runtime, latest.get(raw_family, raw_key)) == bytes("replacement"));
   BOOST_CHECK(!forge::asio::blocking::run(runtime, latest.get(raw_family, forge::db::core::record_key{bytes("absent")})));

   BOOST_CHECK(!forge::asio::blocking::run(runtime, handle.objects().find(file_record::id_t{1})).has_value());
   BOOST_CHECK(!forge::asio::blocking::run(runtime, handle.blobs().has(content)));

   forge::asio::blocking::run(runtime, [&]() -> boost::asio::awaitable<void> {
      struct object_result {
         std::optional<file_record> value;
         std::exception_ptr error;
      };
      struct blob_result {
         std::vector<std::byte> value;
         std::exception_ptr error;
      };

      auto object_out = std::make_shared<object_result>();
      auto blob_out = std::make_shared<blob_result>();
      auto completed = std::make_shared<std::atomic_size_t>(0U);
      const auto executor = co_await boost::asio::this_coro::executor;
      boost::asio::co_spawn(
          executor,
          [view = read.objects(), object_out, completed]() mutable -> boost::asio::awaitable<void> {
             try {
                object_out->value = co_await view.find(file_record::id_t{1});
             } catch (...) {
                object_out->error = std::current_exception();
             }
             completed->fetch_add(1U, std::memory_order_release);
             co_return;
          },
          boost::asio::detached);
      boost::asio::co_spawn(
          executor,
          [view = read.blobs(), content, blob_out, completed]() mutable -> boost::asio::awaitable<void> {
             try {
                blob_out->value = co_await view.get(content);
             } catch (...) {
                blob_out->error = std::current_exception();
             }
             completed->fetch_add(1U, std::memory_order_release);
             co_return;
          },
          boost::asio::detached);

      auto timer = boost::asio::steady_timer{executor};
      while (completed->load(std::memory_order_acquire) != 2U) {
         timer.expires_after(std::chrono::milliseconds{1});
         co_await timer.async_wait(boost::asio::use_awaitable);
      }
      if (object_out->error) {
         std::rethrow_exception(object_out->error);
      }
      if (blob_out->error) {
         std::rethrow_exception(blob_out->error);
      }
      BOOST_REQUIRE(object_out->value.has_value());
      BOOST_TEST(object_out->value->path == "/snapshot.txt");
      BOOST_TEST(blob_out->value == bytes("unified snapshot payload"));
      co_return;
   }());

   const auto indexed =
       forge::asio::blocking::run(runtime, read.objects().index<file_object, by_path>().find("/snapshot.txt"));
   BOOST_REQUIRE(indexed.has_value());
   BOOST_CHECK_EQUAL(forge::asio::blocking::run(runtime, read.blobs().ref_count(content)), 1U);

   plugin.request_stop();
   auto stopping_read = forge::asio::blocking::run(runtime, handle.begin_read());
   BOOST_CHECK(stopping_read.active());
   forge::asio::blocking::run(runtime, plugin.shutdown());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, handle.begin_read()), store_plugin::exceptions::stopped);

   const auto after_shutdown = forge::asio::blocking::run(runtime, read.objects().get(file_record::id_t{1}));
   BOOST_TEST(after_shutdown.path == "/snapshot.txt");
   BOOST_TEST(forge::asio::blocking::run(runtime, read.blobs().get(content)) == bytes("unified snapshot payload"));
}

BOOST_AUTO_TEST_CASE(store_plugin_revision_layer_is_explicit_and_atomic) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};
   options.revision = store_plugin::revision_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<account_object>();
   handle.objects().register_object<file_object>();

   const auto ready = forge::asio::blocking::run(runtime, api->status());
   BOOST_REQUIRE_EQUAL(ready.stores.size(), 1U);
   BOOST_TEST(ready.stores.front().revision);
   BOOST_TEST(!ready.stores.front().started);
   BOOST_CHECK_THROW((void)handle.revisions(), store_plugin::exceptions::stopped);

   forge::asio::blocking::run(runtime, plugin.startup());
   auto revisions = handle.revisions();

   forge::asio::blocking::run(runtime, handle.objects().insert(make_account(10, "outside-revision", 10)));
   auto state = forge::asio::blocking::run(runtime, handle.objects().get(forge::db::revision::state_id));
   BOOST_CHECK(!state.head.has_value());

   auto committed = forge::asio::blocking::run(runtime, handle.begin_transaction());
   const auto committed_revision = forge::asio::blocking::run(runtime, revisions.join(committed));
   BOOST_TEST(committed_revision.id() == 1U);
   auto committed_objects = forge::asio::blocking::run(runtime, handle.objects().join(committed));
   auto committed_blobs = handle.blobs().join(committed);
   const auto content = forge::asio::blocking::run(runtime, committed_blobs.put(bytes("revision payload")));
   forge::asio::blocking::run(runtime, committed_blobs.retain(content, forge::db::blob::owner_ref{"file:1"}));
   forge::asio::blocking::run(runtime, committed_objects.insert(make_file(1, "/revision.txt", content)));
   forge::asio::blocking::run(runtime, committed.commit());

   state = forge::asio::blocking::run(runtime, handle.objects().get(forge::db::revision::state_id));
   BOOST_REQUIRE(state.head.has_value());
   BOOST_TEST(*state.head == 1U);
   const auto first_entry =
       forge::asio::blocking::run(runtime, handle.objects().get(forge::db::revision::entry::id_t{1U}));
   BOOST_TEST(first_entry.delta_count > 0U);

   auto rolled_back = forge::asio::blocking::run(runtime, handle.begin_transaction());
   const auto rolled_back_revision = forge::asio::blocking::run(runtime, revisions.join(rolled_back));
   BOOST_TEST(rolled_back_revision.id() == 2U);
   auto rolled_back_objects = forge::asio::blocking::run(runtime, handle.objects().join(rolled_back));
   auto rolled_back_blobs = handle.blobs().join(rolled_back);
   const auto discarded_content =
       forge::asio::blocking::run(runtime, rolled_back_blobs.put(bytes("discarded payload")));
   forge::asio::blocking::run(runtime, rolled_back_objects.insert(make_file(2, "/discarded.txt", discarded_content)));
   forge::asio::blocking::run(runtime, rolled_back.rollback());

   state = forge::asio::blocking::run(runtime, handle.objects().get(forge::db::revision::state_id));
   BOOST_REQUIRE(state.head.has_value());
   BOOST_TEST(*state.head == 1U);
   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.objects().find(decltype(file_record{}.id){2U})).has_value());
   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.blobs().has(discarded_content)));

   auto savepoint_tx = forge::asio::blocking::run(runtime, handle.begin_transaction());
   const auto savepoint_revision = forge::asio::blocking::run(runtime, revisions.join(savepoint_tx));
   BOOST_TEST(savepoint_revision.id() == 2U);
   auto savepoint_objects = forge::asio::blocking::run(runtime, handle.objects().join(savepoint_tx));
   const auto point = forge::asio::blocking::run(runtime, savepoint_tx.db_transaction().create_savepoint());
   forge::asio::blocking::run(runtime, savepoint_objects.insert(make_account(11, "savepoint-discarded", 11)));
   forge::asio::blocking::run(runtime, savepoint_tx.db_transaction().rollback_to_savepoint(point));
   forge::asio::blocking::run(runtime, savepoint_tx.commit());

   const auto second_entry =
       forge::asio::blocking::run(runtime, handle.objects().get(forge::db::revision::entry::id_t{2U}));
   BOOST_TEST(second_entry.delta_count == 0U);
   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.objects().find(decltype(account{}.id){11U})).has_value());

   forge::asio::blocking::run(runtime, plugin.shutdown());
   BOOST_CHECK_THROW((void)handle.revisions(), store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_revision_handle_reverts_prunes_and_rejects_foreign_transactions) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto first_options = store_plugin::store_options{};
   first_options.object = store_plugin::object_layer_options{
       .family = forge::db::core::family{"objects.first"},
   };
   first_options.revision = store_plugin::revision_layer_options{};
   auto second_options = store_plugin::store_options{};
   second_options.object = store_plugin::object_layer_options{
       .family = forge::db::core::family{"objects.second"},
   };
   second_options.revision = store_plugin::revision_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("first", driver, first_options));
   forge::asio::blocking::run(runtime, api->add_store("second", driver, second_options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto first = forge::asio::blocking::run(runtime, api->store("first"));
   auto second = forge::asio::blocking::run(runtime, api->store("second"));
   first.objects().register_object<account_object>();
   second.objects().register_object<account_object>();

   auto foreign = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, second.revisions().join(foreign)),
                     store_plugin::exceptions::invalid_argument);
   forge::asio::blocking::run(runtime, foreign.rollback());

   auto revision_one = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_TEST(forge::asio::blocking::run(runtime, first.revisions().join(revision_one)).id() == 1U);
   auto object_one = forge::asio::blocking::run(runtime, first.objects().join(revision_one));
   forge::asio::blocking::run(runtime, object_one.insert(make_account(1, "one", 10)));
   forge::asio::blocking::run(runtime, revision_one.commit());

   auto revision_two = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_TEST(forge::asio::blocking::run(runtime, first.revisions().join(revision_two)).id() == 2U);
   auto object_two = forge::asio::blocking::run(runtime, first.objects().join(revision_two));
   forge::asio::blocking::run(
       runtime, object_two.modify(decltype(account{}.id){1U}, [](account& value) { value.balance = 20U; }));
   forge::asio::blocking::run(runtime, revision_two.commit());

   auto revert = forge::asio::blocking::run(runtime, first.begin_transaction());
   forge::asio::blocking::run(runtime, first.revisions().revert(revert, 2U));
   forge::asio::blocking::run(runtime, revert.commit());
   BOOST_TEST(forge::asio::blocking::run(runtime, first.objects().get(decltype(account{}.id){1U})).balance == 10U);

   auto revision_three = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_TEST(forge::asio::blocking::run(runtime, first.revisions().join(revision_three)).id() == 3U);
   auto object_three = forge::asio::blocking::run(runtime, first.objects().join(revision_three));
   forge::asio::blocking::run(
       runtime, object_three.modify(decltype(account{}.id){1U}, [](account& value) { value.balance = 30U; }));
   forge::asio::blocking::run(runtime, revision_three.commit());

   auto prune = forge::asio::blocking::run(runtime, first.begin_transaction());
   const auto pruned = forge::asio::blocking::run(
       runtime, first.revisions().prune_through(
                    prune, 1U, forge::db::revision::prune_options{.max_revisions = 1U, .max_deltas = 100U}));
   BOOST_TEST(pruned.revisions_pruned == 1U);
   BOOST_TEST(pruned.complete);
   forge::asio::blocking::run(runtime, prune.commit());

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_revision_handle_seeds_position_in_its_named_store) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   forge::asio::blocking::run(runtime, [&]() -> boost::asio::awaitable<void> {
      auto document = forge::config::core::document{};
      co_await plugin.configure({document, "plugins.db.store"});
      auto provider = forge::api::core::installer{apis};
      co_await plugin.provide(provider);
      auto context = forge::app::plugin_context{scheduler, apis, events};
      co_await plugin.initialize(context);
      auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
      auto options = store_plugin::store_options{};
      options.revision = store_plugin::revision_layer_options{};
      options.object = store_plugin::object_layer_options{.family = forge::db::core::family{"objects.first"}};
      co_await api->add_store("first", driver, options);
      options.object->family = forge::db::core::family{"objects.second"};
      co_await api->add_store("second", driver, options);
      co_await plugin.after_initialize();
      co_await plugin.startup();

      auto first = co_await api->store("first");
      auto second = co_await api->store("second");
      first.objects().register_object<account_object>();
      const auto imported = make_account(1U, "imported", 10U);
      co_await first.objects().insert(imported);

      const auto old_view = co_await first.begin_read();
      auto foreign = co_await second.begin_transaction();
      BOOST_CHECK_THROW(co_await first.revisions().join_initial(foreign, 100U), store_plugin::exceptions::invalid_argument);
      co_await foreign.rollback();
      auto active = co_await first.begin_transaction();
      const auto revision = co_await first.revisions().join_initial(active, 100U);
      BOOST_CHECK_EQUAL(revision.id(), 1U);
      BOOST_CHECK(revision.position() == 100U);
      auto objects = co_await first.objects().join(active);
      co_await objects.modify(imported.id, [](auto& value) { value.balance = 11U; });
      co_await active.commit();
      BOOST_CHECK((co_await first.objects().get(forge::db::revision::state_id)).position == 100U);
      BOOST_CHECK(!(co_await second.objects().get(forge::db::revision::state_id)).position.has_value());
      auto source = first;
      auto pending_view = source.begin_read();
      source = second;
      const auto view = co_await std::move(pending_view);
      const auto before = co_await first.revisions().get_before<account>(view, revision.id(), imported.id, 32U, 4096U);
      BOOST_CHECK(before == imported);
      BOOST_CHECK_EQUAL((co_await view.objects().get(imported.id)).balance, 11U);
      BOOST_CHECK_THROW(co_await first.revisions().get_before<account>(old_view, revision.id(), imported.id, 32U, 4096U),
                        forge::db::revision::exceptions::change_not_found);
      const auto other_owner = store_plugin::store_handle{
         std::make_shared<checkpoint_store_handle_state>(driver, "first")};
      const auto wrong_view = co_await other_owner.begin_read();
      BOOST_CHECK_EQUAL(wrong_view.name(), view.name());
      BOOST_CHECK_THROW(co_await first.revisions().get_before<account>(wrong_view, revision.id(), imported.id, 32U, 4096U),
                        store_plugin::exceptions::invalid_argument);
      co_await plugin.shutdown();
   }());
}

BOOST_AUTO_TEST_CASE(store_plugin_authenticated_handle_shares_named_store_transaction) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("first", driver));
   forge::asio::blocking::run(runtime, api->add_store("second", driver));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto first = forge::asio::blocking::run(runtime, api->store("first"));
   auto second = forge::asio::blocking::run(runtime, api->store("second"));
   auto authenticated = first.authenticated({
       .family = forge::db::core::family{"authenticated.first"},
       .domain = "forge.tests.store.first",
   });
   auto foreign_authenticated = second.authenticated({
       .family = forge::db::core::family{"authenticated.second"},
       .domain = "forge.tests.store.second",
   });

   auto foreign = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, foreign_authenticated.join(foreign, 1U)),
                     store_plugin::exceptions::invalid_argument);
   forge::asio::blocking::run(runtime, foreign.rollback());

   auto active = forge::asio::blocking::run(runtime, first.begin_transaction());
   auto authenticated_transaction = forge::asio::blocking::run(runtime, authenticated.join(active, 0U));
   const auto mutations = std::vector<forge::db::authenticated::mutation>{
       {
           .key = {std::byte{0x01}},
           .value = forge::db::authenticated::bytes{std::byte{0x02}},
       },
   };
   const auto staged = forge::asio::blocking::run(runtime, authenticated_transaction.stage(mutations));
   BOOST_TEST(staged.commitment.version == 0U);
   forge::asio::blocking::run(runtime, active.commit());

   const auto latest = forge::asio::blocking::run(runtime, authenticated.latest());
   BOOST_REQUIRE(latest.has_value());
   BOOST_TEST(latest->version == 0U);
   const auto proof = forge::asio::blocking::run(runtime, authenticated.prove(0U, mutations.front().key));
   const auto verified =
       forge::db::authenticated::verify_point("forge.tests.store.first", proof.anchor, mutations.front().key, proof);
   BOOST_TEST(verified.exists);
   BOOST_REQUIRE(verified.value.has_value());
   BOOST_TEST(*verified.value == *mutations.front().value);
   const auto page = forge::asio::blocking::run(
       runtime, authenticated.scan_range(0U, forge::db::authenticated::range_request{.include_values = true}));
   BOOST_REQUIRE(page.items.size() == 1U);
   BOOST_TEST(page.items.front().key == mutations.front().key);
   BOOST_REQUIRE(page.items.front().value.has_value());
   BOOST_TEST(*page.items.front().value == *mutations.front().value);

   forge::asio::blocking::run(runtime, plugin.shutdown());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, authenticated.latest()), store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_checkpoint_exports_the_same_historical_snapshot_and_restores_then_advances) {
   namespace auth = forge::db::authenticated;
   auto source_driver = std::make_shared<memory_driver>();
   auto target_driver = std::make_shared<memory_driver>();
   auto source_app = make_app({}, source_driver);
   auto target_app = make_app({}, target_driver);
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(source_app->runtime(), std::move(operation));
   };
   auto source = run(source_app->apis().get<store_plugin::api>(store_plugin::api::ref())->store("accounts"));
   auto target = run(target_app->apis().get<store_plugin::api>(store_plugin::api::ref())->store("accounts"));
   auto source_auth = source.authenticated(checkpoint_settings());
   auto target_auth = target.authenticated(checkpoint_settings());
   const auto initial = std::vector<auth::mutation>{
       {.key = {std::byte{1}}, .value = auth::bytes{std::byte{11}}},
       {.key = {std::byte{2}}, .value = auth::bytes{std::byte{22}}},
       {.key = {std::byte{3}}, .value = auth::bytes{std::byte{33}}}};
   const auto changes = std::vector<auth::mutation>{
       {.key = {std::byte{1}}, .value = auth::bytes{std::byte{44}}},
       {.key = {std::byte{2}}, .value = std::nullopt},
       {.key = {std::byte{4}}, .value = auth::bytes{std::byte{55}}}};
   auto active = run(source.begin_transaction());
   auto first = run(source_auth.join(active, 41U));
   const auto expected = run(first.stage(initial)).commitment;
   run(active.commit());
   auto read = run(source.begin_read());
   const auto snapshots = source_driver->snapshot_calls();
   active = run(source.begin_transaction());
   auto second = run(source_auth.join(active, 42U));
   const auto next_expected = run(second.stage(changes)).commitment;
   run(active.commit());

   auto frames = std::vector<auth::checkpoint_record>{};
   const auto summary = run(source.authenticated(checkpoint_settings()).export_checkpoint(
       read, expected,
       [&frames](auth::checkpoint_record value) -> boost::asio::awaitable<void> {
          frames.push_back(std::move(value));
          co_return;
       }, checkpoint_policy()));
   BOOST_CHECK(summary.anchor == expected);
   BOOST_TEST(summary.records == frames.size());
   BOOST_TEST(summary.records > 2U);
   BOOST_TEST(source_driver->snapshot_calls() == snapshots);
   BOOST_CHECK_THROW(run(source_auth.export_checkpoint(
                         read, next_expected,
                         [](auth::checkpoint_record) -> boost::asio::awaitable<void> { co_return; },
                         checkpoint_policy())), auth::exceptions::version_unavailable);
   BOOST_TEST(source_driver->snapshot_calls() == snapshots);
   BOOST_CHECK(run(source_auth.export_checkpoint(
                       run(source.begin_read()), next_expected,
                       [](auth::checkpoint_record) -> boost::asio::awaitable<void> { co_return; },
                       checkpoint_policy())).anchor == next_expected);

   active = run(target.begin_transaction());
   const auto transactions = target_driver->transaction_calls();
   auto restoring = target_auth.join_restore(active, expected, checkpoint_policy());
   BOOST_TEST(target_driver->transaction_calls() == transactions);
   BOOST_TEST(target_driver->active_writes() == 1U);
   auto cursor = std::size_t{0};
   auto verified = false;
   const auto restored = run(restoring.restore_checkpoint(
       [&frames, &cursor]() -> boost::asio::awaitable<std::optional<auth::checkpoint_record>> {
          if (cursor == frames.size()) co_return std::nullopt;
          co_return frames[cursor++];
       },
       [&verified, &summary, &cursor, &frames](auth::checkpoint_summary value) -> boost::asio::awaitable<void> {
          BOOST_CHECK(value == summary);
          BOOST_TEST(cursor == frames.size());
          verified = true;
          co_return;
       }));
   BOOST_CHECK(restored == summary);
   BOOST_CHECK(verified);
   BOOST_CHECK(restoring.restored() == expected);
   run(active.commit());
   BOOST_CHECK(run(target_auth.latest()) == expected);
   for (const auto& value : initial) BOOST_CHECK(run(target_auth.get(41U, value.key)) == value.value);
   const auto proof = run(target_auth.prove(41U, initial.front().key));
   BOOST_CHECK(auth::verify_point(checkpoint_settings().domain, expected, initial.front().key, proof).value ==
               initial.front().value);
   active = run(target.begin_transaction());
   auto advancing = run(target_auth.join(active, 42U));
   BOOST_CHECK(run(advancing.stage(changes)).commitment == next_expected);
   run(active.commit());
   BOOST_CHECK(run(target_auth.latest()) == next_expected);
   BOOST_TEST(!source_driver->overlapping_writes());
   BOOST_TEST(!target_driver->overlapping_writes());
   read = {};
   run(target_app->shutdown());
   run(source_app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_checkpoint_export_pins_managed_owner_until_lazy_terminal_completion) {
   namespace auth = forge::db::authenticated;
   auto runtime = forge::asio::runtime{};
   auto driver = std::make_shared<memory_driver>();
   auto owner = std::make_shared<checkpoint_store_handle_state>(driver);
   auto weak = std::weak_ptr<checkpoint_store_handle_state>{owner};
   auto store = store_plugin::store_handle{owner};
   auto authenticated = store.authenticated(checkpoint_settings());
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto active = run(store.begin_transaction());
   auto joined = run(authenticated.join(active, 9U));
   const auto mutations = std::vector<auth::mutation>{{.key = {std::byte{1}}, .value = auth::bytes{std::byte{2}}}};
   const auto expected = run(joined.stage(mutations)).commitment;
   run(active.commit());
   auto read = run(store.begin_read());
   auto calls = std::size_t{0};
   auto operation = store.authenticated(checkpoint_settings()).export_checkpoint(
       read, expected,
       [weak, &calls](auth::checkpoint_record) -> boost::asio::awaitable<void> {
          BOOST_CHECK(!weak.expired());
          auto timer = boost::asio::steady_timer{co_await boost::asio::this_coro::executor};
          timer.expires_after(std::chrono::milliseconds{1});
          co_await timer.async_wait(boost::asio::use_awaitable);
          BOOST_CHECK(!weak.expired());
          ++calls;
       }, checkpoint_policy());
   authenticated = {};
   store = {};
   read = {};
   owner.reset();
   BOOST_CHECK(!weak.expired());
   BOOST_TEST(calls == 0U);
   BOOST_CHECK(run(std::move(operation)).anchor == expected);
   BOOST_TEST(calls > 0U);
   BOOST_CHECK(weak.expired());
}

BOOST_AUTO_TEST_CASE(store_plugin_checkpoint_checks_names_and_actual_origins_and_accepts_core_only_restore) {
   namespace auth = forge::db::authenticated;
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try { run(plugin.shutdown()); run(scheduler.shutdown()); } catch (...) { std::terminate(); }
   }};
   auto document = forge::config::core::document{};
   run(plugin.configure({document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   run(plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   run(plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();
   run(api->add_store("accounts", driver));
   run(api->add_store("alias", driver));
   run(plugin.after_initialize());
   run(plugin.startup());
   auto store = run(api->store("accounts"));
   auto alias = run(api->store("alias"));
   auto foreign_app = make_app({}, std::make_shared<memory_driver>());
   auto foreign = run(foreign_app->apis().get<store_plugin::api>(store_plugin::api::ref())->store("accounts"));
   auto authenticated = store.authenticated(checkpoint_settings());
   const auto settings = checkpoint_settings();
   const auto expected = auth::root{
       .version = 7U,
       .state_root = auth::hash_empty(auth::canonical_tree_domain(settings.domain, auth::proof_tree::state)),
       .change_root = auth::hash_empty(auth::canonical_tree_domain(settings.domain, auth::proof_tree::changes))};
   const auto sink = [](auth::checkpoint_record) -> boost::asio::awaitable<void> { co_return; };
   BOOST_CHECK_THROW(static_cast<void>(authenticated.export_checkpoint(
                         run(alias.begin_read()), expected, sink, checkpoint_policy())),
                     store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW(run(authenticated.export_checkpoint(
                         run(foreign.begin_read()), expected, sink, checkpoint_policy())),
                     auth::exceptions::invalid_store);
   BOOST_CHECK_THROW(static_cast<void>(store_plugin::authenticated_handle{}.export_checkpoint(
                         run(store.begin_read()), expected, sink, checkpoint_policy())),
                     store_plugin::exceptions::stopped);
   auto active = run(alias.begin_transaction());
   BOOST_CHECK_THROW(static_cast<void>(authenticated.join_restore(active, expected, checkpoint_policy())),
                     store_plugin::exceptions::invalid_argument);
   run(active.rollback());
   active = run(foreign.begin_transaction());
   BOOST_CHECK_THROW(static_cast<void>(authenticated.join_restore(active, expected, checkpoint_policy())),
                     auth::exceptions::invalid_store);
   run(active.commit()); // Rejected foreign admission does not attach to the foreign Core.
   active = store_plugin::transaction{forge::db::core::transaction{}, "accounts"};
   BOOST_CHECK_THROW(static_cast<void>(authenticated.join_restore(active, expected, checkpoint_policy())),
                     auth::exceptions::invalid_store);
   active = store_plugin::transaction{run(driver->begin_transaction()), "accounts"};
   const auto transactions = driver->transaction_calls();
   auto restoring = authenticated.join_restore(active, expected, checkpoint_policy());
   BOOST_TEST(driver->transaction_calls() == transactions);
   BOOST_CHECK(!active.db_transaction().has_participant("forge.db.object"));
   static_cast<void>(run(restoring.restore_checkpoint(
       []() -> boost::asio::awaitable<std::optional<auth::checkpoint_record>> { co_return std::nullopt; },
       [](auth::checkpoint_summary) -> boost::asio::awaitable<void> { co_return; })));
   run(active.commit());
   BOOST_CHECK(run(authenticated.latest()) == expected);
   run(foreign_app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_checkpoint_restore_guard_survives_abandonment_caught_failure_and_revision_capture) {
   namespace auth = forge::db::authenticated;
   namespace core = forge::db::core;
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   const auto run = [&]<typename T>(boost::asio::awaitable<T> operation) -> T {
      return forge::asio::blocking::run(runtime, std::move(operation));
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      try { run(plugin.shutdown()); run(scheduler.shutdown()); } catch (...) { std::terminate(); }
   }};
   auto document = forge::config::core::document{};
   run(plugin.configure({document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   run(plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   run(plugin.initialize(context));
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   auto driver = std::make_shared<memory_driver>();
   auto options = store_plugin::store_options{};
   options.revision = store_plugin::revision_layer_options{};
   run(api->add_store("stage", driver, options));
   run(plugin.after_initialize());
   run(plugin.startup());
   const auto store = run(api->store("stage"));
   const auto authenticated = store.authenticated(checkpoint_settings());
   const auto settings = checkpoint_settings();
   const auto expected = auth::root{
       .version = 12U,
       .state_root = auth::hash_empty(auth::canonical_tree_domain(settings.domain, auth::proof_tree::state)),
       .change_root = auth::hash_empty(auth::canonical_tree_domain(settings.domain, auth::proof_tree::changes))};
   auto active = run(store.begin_transaction());
   static_cast<void>(run(store.revisions().join(active)));
   BOOST_CHECK_THROW(static_cast<void>(authenticated.join_restore(active, expected, checkpoint_policy())),
                     auth::exceptions::invalid_store);
   run(active.rollback());
   for (auto scenario = 0U; scenario < 8U; ++scenario) {
      active = run(store.begin_transaction());
      const auto before = driver->mutation_calls();
      auto joined = std::make_shared<auth::transaction>(
          authenticated.join_restore(active, expected, checkpoint_policy()));
      auto callbacks = std::size_t{0};
      if (scenario == 0U) joined.reset();
      if (scenario == 1U) {
         auto abandoned = joined->restore_checkpoint(
             [&callbacks]() -> boost::asio::awaitable<std::optional<auth::checkpoint_record>> {
                ++callbacks;
                co_return std::nullopt;
             }, [](auth::checkpoint_summary) -> boost::asio::awaitable<void> { co_return; });
      }
      if (scenario >= 2U) {
         if (scenario == 4U) static_cast<void>(run(store.revisions().join(active)));
         auto restoring = joined->restore_checkpoint(
             [&, scenario]() -> boost::asio::awaitable<std::optional<auth::checkpoint_record>> {
                ++callbacks;
                if (scenario == 2U) throw std::runtime_error{"source failed"};
                if (scenario == 6U) static_cast<void>(co_await store.revisions().join(active));
                co_return std::nullopt;
             },
             [&, scenario](auth::checkpoint_summary) -> boost::asio::awaitable<void> {
                ++callbacks;
                if (scenario == 3U) throw std::runtime_error{"verification failed"};
                if (scenario == 7U) static_cast<void>(co_await store.revisions().join(active));
                co_return;
             });
         if (scenario == 5U) static_cast<void>(run(store.revisions().join(active)));
         if (scenario < 4U) {
            BOOST_CHECK_THROW(run(std::move(restoring)), std::runtime_error);
         } else if (scenario < 6U) {
            BOOST_CHECK_THROW(run(std::move(restoring)), auth::exceptions::invalid_store);
         } else {
            BOOST_CHECK_THROW(run(std::move(restoring)), core::exceptions::mutation_forbidden);
         }
      }
      if (scenario < 2U || (scenario >= 4U && scenario < 6U)) BOOST_TEST(callbacks == 0U);
      BOOST_CHECK_THROW(run(active.commit()), auth::exceptions::transaction_not_staged);
      BOOST_CHECK_THROW(run(active.commit()), core::exceptions::transaction_rollback_only);
      run(active.rollback());
      BOOST_TEST(driver->mutation_calls()[2U] == before[2U]);
      BOOST_CHECK(!run(authenticated.latest()));
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_begin_transaction_preserves_object_single_writer_gate) {
   auto driver = std::make_shared<memory_driver>();
   auto app = make_app({}, driver);
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto handle = forge::asio::blocking::run(app->runtime(), api->store("accounts"));
   handle.objects().register_object<account_object>();

   forge::asio::blocking::run(app->runtime(), [&]() -> boost::asio::awaitable<void> {
      auto first = co_await handle.begin_transaction();

      auto second_started = std::make_shared<bool>(false);
      auto second_error = std::make_shared<std::exception_ptr>();
      const auto executor = co_await boost::asio::this_coro::executor;
      boost::asio::co_spawn(
          executor,
          [handle, second_started, second_error]() mutable -> boost::asio::awaitable<void> {
             try {
                auto second = co_await handle.begin_transaction();
                *second_started = true;
                co_await second.rollback();
             } catch (...) {
                *second_error = std::current_exception();
             }
             co_return;
          },
          boost::asio::detached);

      auto timer = boost::asio::steady_timer{executor};
      timer.expires_after(std::chrono::milliseconds{50});
      co_await timer.async_wait(boost::asio::use_awaitable);

      BOOST_CHECK(!*second_started);
      BOOST_CHECK(!driver->overlapping_writes());

      co_await first.rollback();

      timer.expires_after(std::chrono::milliseconds{50});
      co_await timer.async_wait(boost::asio::use_awaitable);

      if (*second_error) {
         std::rethrow_exception(*second_error);
      }
      BOOST_CHECK(*second_started);
      BOOST_CHECK(!driver->overlapping_writes());
      BOOST_CHECK_EQUAL(driver->active_writes(), 0U);
      co_return;
   }());

   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_rejects_layer_joins_from_another_named_store) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto first_options = store_plugin::store_options{};
   first_options.object = store_plugin::object_layer_options{
       .family = forge::db::core::family{"objects.first"},
   };
   first_options.blob = store_plugin::blob_layer_options{
       .data_family = forge::db::core::family{"blobs.first.data"},
       .refs_family = forge::db::core::family{"blobs.first.refs"},
   };
   first_options.revision = store_plugin::revision_layer_options{};
   auto second_options = store_plugin::store_options{};
   second_options.object = store_plugin::object_layer_options{
       .family = forge::db::core::family{"objects.second"},
   };
   second_options.blob = store_plugin::blob_layer_options{
       .data_family = forge::db::core::family{"blobs.second.data"},
       .refs_family = forge::db::core::family{"blobs.second.refs"},
   };

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("first", driver, first_options));
   forge::asio::blocking::run(runtime, api->add_store("second", driver, second_options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto first = forge::asio::blocking::run(runtime, api->store("first"));
   auto second = forge::asio::blocking::run(runtime, api->store("second"));
   auto tx = forge::asio::blocking::run(runtime, first.begin_transaction());
   BOOST_TEST(forge::asio::blocking::run(runtime, first.revisions().join(tx)).id() == 1U);
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, second.objects().join(tx)),
                     store_plugin::exceptions::invalid_argument);
   BOOST_CHECK_THROW((void)second.blobs().join(tx), store_plugin::exceptions::invalid_argument);

   auto blobs = first.blobs().join(tx);
   const auto content = forge::asio::blocking::run(runtime, blobs.put(bytes("owned payload")));
   forge::asio::blocking::run(runtime, tx.rollback());
   BOOST_TEST(!forge::asio::blocking::run(runtime, first.blobs().has(content)));

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_shared_transaction_rollback_hides_object_and_blob) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<file_object>();

   auto tx = forge::asio::blocking::run(runtime, handle.begin_transaction());
   auto object_tx = forge::asio::blocking::run(runtime, handle.objects().join(tx));
   auto blob_tx = handle.blobs().join(tx);

   auto content = forge::asio::blocking::run(runtime, blob_tx.put(bytes("rollback payload")));
   forge::asio::blocking::run(runtime, object_tx.insert(make_file(2, "/rollback.txt", content)));
   forge::asio::blocking::run(runtime, tx.rollback());

   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.objects().find(decltype(file_record{}.id){2})).has_value());
   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.blobs().has(content)));

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_shared_transaction_object_failure_rolls_back_blob_payload) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<file_object>();
   forge::asio::blocking::run(runtime, handle.objects().insert(make_file(1, "/duplicate.txt", {})));

   auto tx = forge::asio::blocking::run(runtime, handle.begin_transaction());
   auto object_tx = forge::asio::blocking::run(runtime, handle.objects().join(tx));
   auto blob_tx = handle.blobs().join(tx);

   auto content = forge::asio::blocking::run(runtime, blob_tx.put(bytes("orphan candidate")));
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, object_tx.insert(make_file(2, "/duplicate.txt", content))),
                     forge::db::object::exceptions::duplicate_object);
   forge::asio::blocking::run(runtime, tx.rollback());

   BOOST_TEST(!forge::asio::blocking::run(runtime, handle.blobs().has(content)));
   const auto existing = forge::asio::blocking::run(runtime, handle.objects().get(decltype(file_record{}.id){1}));
   BOOST_TEST(existing.path == "/duplicate.txt");
   BOOST_TEST(!driver->overlapping_writes());

   forge::asio::blocking::run(runtime, plugin.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_store_handle_remains_valid_during_dependent_shutdown) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("shutdown", driver));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("shutdown"));
   handle.objects().register_object<account_object>();
   forge::asio::blocking::run(runtime, handle.objects().insert(make_account(9, "startup", 1)));

   plugin.request_stop();

   forge::asio::blocking::run(runtime, handle.objects().replace(make_account(9, "shutdown", 77)));
   forge::asio::blocking::run(runtime, api->flush("shutdown", true));
   const auto loaded = forge::asio::blocking::run(
       runtime, handle.objects().get<account_object>(forge::db::ids::object_id{.space = 1, .type = 7, .instance = 9}));
   BOOST_TEST(loaded.balance == 77U);
   BOOST_TEST(driver->flush_calls() == 1U);

   forge::asio::blocking::run(runtime, plugin.shutdown());
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, handle.objects().find(decltype(account{}.id){9})),
                     store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_store_handle_concurrent_close_is_snapshot_safe) {
   auto runtime = forge::asio::runtime{};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};
   auto driver = std::make_shared<memory_driver>();

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("shutdown", driver));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   forge::asio::blocking::run(runtime, plugin.startup());

   auto handle = forge::asio::blocking::run(runtime, api->store("shutdown"));
   handle.objects().register_object<account_object>();
   forge::asio::blocking::run(runtime, handle.objects().insert(make_account(10, "close-race", 1)));

   plugin.request_stop();

   auto done = std::atomic_bool{false};
   auto closer_error = std::exception_ptr{};
   auto closer = std::thread{[&] {
      try {
         forge::asio::blocking::run(runtime, plugin.shutdown());
      } catch (...) {
         closer_error = std::current_exception();
      }
      done.store(true, std::memory_order_release);
   }};

   auto successes = std::size_t{0};
   auto stopped = std::size_t{0};
   do {
      try {
         (void)forge::asio::blocking::run(runtime, handle.objects().find(decltype(account{}.id){10}));
         ++successes;
      } catch (const store_plugin::exceptions::stopped&) {
         ++stopped;
      }
   } while (!done.load(std::memory_order_acquire));

   closer.join();
   if (closer_error) {
      std::rethrow_exception(closer_error);
   }

   BOOST_TEST(successes + stopped > 0U);
   BOOST_CHECK_THROW(forge::asio::blocking::run(runtime, handle.objects().find(decltype(account{}.id){10})),
                     store_plugin::exceptions::stopped);
}

BOOST_AUTO_TEST_CASE(store_plugin_unknown_store_fails_typed) {
   auto app = make_app();
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());

   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), api->store("missing")),
                     store_plugin::exceptions::unknown_store);
   BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), api->flush("missing", true)),
                     store_plugin::exceptions::unknown_store);

   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

#if FORGE_HAS_MDBX
BOOST_AUTO_TEST_CASE(store_plugin_existing_mdbx_rejects_missing_object_header_without_repair) {
   check_existing_mdbx_rejection(false);
}

BOOST_AUTO_TEST_CASE(store_plugin_existing_mdbx_rejects_missing_revision_state_without_repair) {
   check_existing_mdbx_rejection(true);
}

namespace {

void check_existing_mdbx_revision_reopen(std::optional<std::uint64_t> initial_position) {
   auto root = root_guard{};
   const auto path = root.root / "existing-complete";
   auto content = forge::db::blob::ref<>{};
   auto expected = forge::db::revision::state{};
   {
      auto app = make_app(document_for_mdbx(path, true, true));
      const auto close = boost::scope::scope_exit{[&] {
         try {
            forge::asio::blocking::run(app->runtime(), app->shutdown());
         } catch (...) {
            std::terminate();
         }
      }};
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();
      auto active = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      auto write_error = std::exception_ptr{};
      auto revision_id = std::uint64_t{};
      try {
         auto objects = forge::asio::blocking::run(app->runtime(), handle.objects().join(active));
         const auto revision = forge::asio::blocking::run(
             app->runtime(), initial_position ? handle.revisions().join_initial(active, *initial_position)
                                             : handle.revisions().join(active));
         auto blobs = handle.blobs().join(active);
         revision_id = revision.id();
         content = forge::asio::blocking::run(app->runtime(), blobs.put(bytes("existing payload")));
         forge::asio::blocking::run(app->runtime(), objects.insert(make_file(7U, "/existing.bin", content)));
         forge::asio::blocking::run(app->runtime(), active.commit());
      } catch (...) {
         write_error = std::current_exception();
      }
      if (write_error) {
         try {
            forge::asio::blocking::run(app->runtime(), active.rollback());
         } catch (...) {
            std::terminate(); // No App/runtime teardown before transaction retirement.
         }
         std::rethrow_exception(write_error);
      }
      BOOST_TEST(revision_id == 1U);
      expected = forge::asio::blocking::run(app->runtime(), handle.objects().get(forge::db::revision::state_id));
   }
   auto runtime = forge::asio::runtime{};
   const auto before = forge::asio::blocking::run(runtime, inspect_mdbx_layers(path, false, false));
   {
      auto app = make_app(existing_mdbx_document(path));
      const auto close = boost::scope::scope_exit{[&] {
         try {
            forge::asio::blocking::run(app->runtime(), app->shutdown());
         } catch (...) {
            std::terminate();
         }
      }};
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();
      const auto view = forge::asio::blocking::run(app->runtime(), handle.begin_read());
      auto objects = view.objects();
      const auto file = forge::asio::blocking::run(app->runtime(), objects.get(file_record::id_t{7U}));
      const auto before_create = forge::asio::blocking::run(
          app->runtime(), handle.revisions().get_before<file_record>(view, 1U, file.id, 32U, 4096U));
      BOOST_CHECK(!before_create.has_value());
      BOOST_TEST(file.path == "/existing.bin");
      BOOST_CHECK(file.content == content);
      BOOST_CHECK(forge::asio::blocking::run(app->runtime(), handle.blobs().get(content)) == bytes("existing payload"));
      const auto reopened =
          forge::asio::blocking::run(app->runtime(), handle.objects().get(forge::db::revision::state_id));
      BOOST_CHECK(reopened == expected);
      if (initial_position) {
         BOOST_CHECK(reopened.id == forge::db::revision::state_id);
         BOOST_CHECK_EQUAL(reopened.format_version, forge::db::revision::state::positioned_format_version);
         BOOST_CHECK(reopened.head == 1U);
         BOOST_CHECK(reopened.position == initial_position);
         BOOST_CHECK(reopened.base_position == initial_position);
         const auto entry_id = forge::db::revision::entry::id_t{1U};
         const auto entry = forge::asio::blocking::run(app->runtime(), handle.objects().get(entry_id));
         BOOST_CHECK(entry.id == entry_id);
         BOOST_CHECK(entry.position == initial_position);

         auto active = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
         const auto rollback = boost::scope::scope_exit{[&] {
            try {
               forge::asio::blocking::run(app->runtime(), active.rollback());
            } catch (...) {
               std::terminate();
            }
         }};
         const auto next = forge::asio::blocking::run(app->runtime(), handle.revisions().join(active));
         BOOST_CHECK_EQUAL(next.id(), 2U);
         BOOST_CHECK(next.position() == *initial_position + 1U);
      }
   }
   const auto after = forge::asio::blocking::run(runtime, inspect_mdbx_layers(path, false, false));
   BOOST_CHECK(after == before);
}

} // namespace

BOOST_AUTO_TEST_CASE(store_plugin_existing_mdbx_reopens_complete_object_blob_revision_unchanged) {
   check_existing_mdbx_revision_reopen(std::nullopt);
}

BOOST_AUTO_TEST_CASE(store_plugin_existing_mdbx_reopens_positioned_revision_unchanged) {
   check_existing_mdbx_revision_reopen(123'456U);
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_mdbx_private_peer_state_persists_across_reopen) {
   auto root = root_guard{};
   const auto path = root.root / "p2p-peer-state-mdbx";

   check_p2p_private_peer_state_reopens(
       [&](const forge::tests::p2p::identity_fixture& identity, const std::optional<std::string>& bootstrap) {
          auto document = p2p_production_config(identity);
          set_p2p_bootstrap(document, bootstrap);
          document.set("plugins.db.store.stores",
                       forge::config::core::value::array_type{
                           configured_mdbx_store(std::string{p2p_peer_store_name}, path, false, false),
                       });
          return make_p2p_app({}, std::move(document));
       });
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_mdbx_static_topology_configuration_has_parity_after_reopen) {
   auto root = root_guard{};
   const auto path = root.root / "p2p-static-topology-mdbx";

   check_p2p_static_topology_reopens([&](const forge::tests::p2p::identity_fixture& identity) {
      auto document = p2p_production_config(identity);
      configure_static_topology(document);
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{
                       configured_mdbx_store(std::string{p2p_peer_store_name}, path, false, false),
                   });
      return make_p2p_app({}, std::move(document));
   });
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_mdbx_exposes_extra_family_through_driver) {
   auto root = root_guard{};
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store(
                    "files", root.root / "configured-extra-family", true, true, "safe-nosync", {"spine-chain-state"})});

   auto app = make_app(std::move(document));
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
   (void)handle.objects();
   (void)handle.blobs();
   (void)handle.revisions();

   auto authenticated = handle.authenticated({
       .family = forge::db::core::family{"spine-chain-state"},
       .domain = "forge.tests.store.configured-family",
   });
   auto transaction = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
   auto participant = forge::asio::blocking::run(app->runtime(), authenticated.join(transaction, 1U));
   const auto mutations = std::vector<forge::db::authenticated::mutation>{
       {
           .key = {std::byte{0x01}},
           .value = forge::db::authenticated::bytes{std::byte{0x02}},
       },
   };
   const auto staged = forge::asio::blocking::run(app->runtime(), participant.stage(mutations));
   BOOST_TEST(staged.commitment.version == 1U);
   forge::asio::blocking::run(app->runtime(), transaction.commit());

   const auto latest = forge::asio::blocking::run(app->runtime(), authenticated.latest());
   BOOST_REQUIRE(latest.has_value());
   BOOST_TEST(latest->version == 1U);
   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_programmatic_mdbx_store_shares_all_db_layers) {
   auto root = root_guard{};
   auto runtime = forge::asio::runtime{};
   auto lane = forge::asio::affine::lane{{.thread_name = "store-mdbx-test"}};
   auto scheduler = forge::asio::task::scheduler{runtime};
   auto apis = forge::api::core::registry{};
   auto events = forge::app::event_journal{};
   auto plugin = store_plugin::plugin{};

   auto driver = forge::asio::blocking::run(runtime, forge::db::mdbx::driver::open(
                                                         forge::db::mdbx::config{
                                                             .path = (root.root / "mdbx-store").string(),
                                                             .families = {"objectdb", "blobdb.data", "blobdb.refs"},
                                                         },
                                                         lane.get_executor()));

   auto document = forge::config::core::document{};
   forge::asio::blocking::run(runtime,
                              plugin.configure(forge::config::core::component_view{document, "plugins.db.store"}));
   auto provider = forge::api::core::installer{apis};
   forge::asio::blocking::run(runtime, plugin.provide(provider));
   auto context = forge::app::plugin_context{scheduler, apis, events};
   forge::asio::blocking::run(runtime, plugin.initialize(context));

   auto options = store_plugin::store_options{};
   options.blob = store_plugin::blob_layer_options{};
   options.revision = store_plugin::revision_layer_options{};
   auto api = apis.get<store_plugin::api>(store_plugin::api::ref());
   forge::asio::blocking::run(runtime, api->add_store("files", driver, options));
   forge::asio::blocking::run(runtime, plugin.after_initialize());
   auto handle = forge::asio::blocking::run(runtime, api->store("files"));
   handle.objects().register_object<file_object>();
   forge::asio::blocking::run(runtime, plugin.startup());

   auto transaction = forge::asio::blocking::run(runtime, handle.begin_transaction());
   auto objects = forge::asio::blocking::run(runtime, handle.objects().join(transaction));
   auto blobs = handle.blobs().join(transaction);
   const auto revision = forge::asio::blocking::run(runtime, handle.revisions().join(transaction));
   const auto content = forge::asio::blocking::run(runtime, blobs.put(bytes("mdbx plugin payload")));
   forge::asio::blocking::run(runtime, blobs.retain(content, forge::db::blob::owner_ref{"file:1"}));
   forge::asio::blocking::run(runtime, objects.insert(make_file(1, "/mdbx.bin", content)));
   forge::asio::blocking::run(runtime, transaction.commit());
   BOOST_TEST(revision.id() == 1U);

   auto read = forge::asio::blocking::run(runtime, handle.begin_read());
   const auto loaded = forge::asio::blocking::run(runtime, read.objects().get(file_record::id_t{1}));
   BOOST_TEST(loaded.path == "/mdbx.bin");
   BOOST_TEST(forge::asio::blocking::run(runtime, read.blobs().get(loaded.content)) == bytes("mdbx plugin payload"));

   read = {};
   forge::asio::blocking::run(runtime, plugin.shutdown());
   forge::asio::blocking::run(runtime, driver->async_close());
   driver.reset();
   forge::asio::blocking::run(runtime, lane.shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_mdbx_store_persists_all_layers) {
   auto root = root_guard{};
   const auto path = root.root / "configured-mdbx";
   auto content = forge::db::blob::ref<>{};

   {
      auto app = make_app(document_for_mdbx(path, true, true, "safe-nosync"));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      const auto status = forge::asio::blocking::run(app->runtime(), api->status());
      BOOST_REQUIRE_EQUAL(status.stores.size(), 1U);
      BOOST_REQUIRE(status.stores.front().durability.has_value());
      BOOST_TEST(*status.stores.front().durability == "safe-nosync");
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();
      handle.objects().register_object<usage_object>();

      auto transaction = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      const auto revision = forge::asio::blocking::run(app->runtime(), handle.revisions().join(transaction));
      auto objects = forge::asio::blocking::run(app->runtime(), handle.objects().join(transaction));
      auto blobs = handle.blobs().join(transaction);
      content = forge::asio::blocking::run(app->runtime(), blobs.put(bytes("configured mdbx payload")));
      forge::asio::blocking::run(app->runtime(), blobs.retain(content, forge::db::blob::owner_ref{"file:7"}));
      forge::asio::blocking::run(app->runtime(), objects.insert(make_file(7, "/configured.bin", content)));

      auto usage = usage_record{};
      usage.id = usage_record::id_t{7};
      usage.state = 2U;
      usage.bytes = content.size;
      forge::asio::blocking::run(app->runtime(), objects.insert(usage));
      forge::asio::blocking::run(app->runtime(), transaction.commit());
      BOOST_TEST(revision.id() == 1U);

      auto ranked = handle.objects().index<usage_object, by_usage_state>();
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), ranked.count()) == 1U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), ranked.sum<by_usage_bytes>()) == content.size);
      forge::asio::blocking::run(app->runtime(), api->flush_all(true));
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }

   {
      auto app = make_app(document_for_mdbx(path, true));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();
      handle.objects().register_object<usage_object>();

      auto read = forge::asio::blocking::run(app->runtime(), handle.begin_read());
      const auto file = forge::asio::blocking::run(app->runtime(), read.objects().get(file_record::id_t{7}));
      BOOST_TEST(file.path == "/configured.bin");
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.blobs().get(file.content)) ==
                 bytes("configured mdbx payload"));
      const auto state = forge::asio::blocking::run(app->runtime(), read.objects().get(forge::db::revision::state_id));
      BOOST_REQUIRE(state.head.has_value());
      BOOST_TEST(*state.head == 1U);

      auto ranked = read.objects().index<usage_object, by_usage_state>();
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), ranked.count()) == 1U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), ranked.sum<by_usage_bytes>()) == content.size);

      read = {};
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_mdbx_reports_default_durability) {
   auto root = root_guard{};
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                               "files", root.root / "default-mdbx", false, false, std::nullopt)});

   auto app = make_app(std::move(document));
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   const auto status = forge::asio::blocking::run(app->runtime(), api->status());
   BOOST_REQUIRE_EQUAL(status.stores.size(), 1U);
   BOOST_REQUIRE(status.stores.front().durability.has_value());
   BOOST_TEST(*status.stores.front().durability == "durable-sync");
   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_mdbx_snapshot_defers_physical_close) {
   auto root = root_guard{};
   const auto path = root.root / "deferred-close";
   auto read = store_plugin::snapshot{};
   auto content = forge::db::blob::ref<>{};

   {
      auto app = make_app(document_for_mdbx(path, true, false));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();

      auto transaction = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      auto objects = forge::asio::blocking::run(app->runtime(), handle.objects().join(transaction));
      auto blobs = handle.blobs().join(transaction);
      content = forge::asio::blocking::run(app->runtime(), blobs.put(bytes("snapshot survives shutdown")));
      forge::asio::blocking::run(app->runtime(), objects.insert(make_file(1, "/snapshot.bin", content)));
      forge::asio::blocking::run(app->runtime(), transaction.commit());

      read = forge::asio::blocking::run(app->runtime(), handle.begin_read());
      forge::asio::blocking::run(app->runtime(), app->shutdown());
      BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), handle.begin_read()),
                        store_plugin::exceptions::stopped);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.objects().get(file_record::id_t{1})).path ==
                 "/snapshot.bin");
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.blobs().get(content)) ==
                 bytes("snapshot survives shutdown"));
   }

   auto runtime = forge::asio::runtime{};
   BOOST_CHECK_THROW(forge::asio::blocking::run(
                         runtime, forge::db::mdbx::driver::open(
                                      forge::db::mdbx::config{
                                          .path = path.string(),
                                          .families = {"objectdb", "blobdb.data", "blobdb.refs"},
                                      },
                                      forge::asio::affine::lane::options{.thread_name = "mdbx-competing-open"})),
                     forge::db::mdbx::exceptions::environment_busy);

   read = {};

   auto reopened = make_app(document_for_mdbx(path, true, false));
   auto api = reopened->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto handle = forge::asio::blocking::run(reopened->runtime(), api->store("files"));
   handle.objects().register_object<file_object>();
   BOOST_TEST(forge::asio::blocking::run(reopened->runtime(), handle.objects().get(file_record::id_t{1})).path ==
              "/snapshot.bin");
   forge::asio::blocking::run(reopened->runtime(), reopened->shutdown());
}
#endif

#if FORGE_HAS_ROCKSDB
BOOST_AUTO_TEST_CASE(p2p_node_plugin_rocksdb_private_peer_state_persists_across_reopen) {
   auto root = root_guard{};
   const auto path = root.root / "p2p-peer-state-rocksdb";

   check_p2p_private_peer_state_reopens(
       [&](const forge::tests::p2p::identity_fixture& identity, const std::optional<std::string>& bootstrap) {
          auto document = p2p_production_config(identity);
          set_p2p_bootstrap(document, bootstrap);
          document.set("plugins.db.store.stores", forge::config::core::value::array_type{
                                                      configured_store(std::string{p2p_peer_store_name}, path),
                                                  });
          return make_p2p_app({}, std::move(document));
       });
}

BOOST_AUTO_TEST_CASE(p2p_node_plugin_rocksdb_static_topology_configuration_has_parity_after_reopen) {
   auto root = root_guard{};
   const auto path = root.root / "p2p-static-topology-rocksdb";

   check_p2p_static_topology_reopens([&](const forge::tests::p2p::identity_fixture& identity) {
      auto document = p2p_production_config(identity);
      configure_static_topology(document);
      document.set("plugins.db.store.stores", forge::config::core::value::array_type{
                                                  configured_store(std::string{p2p_peer_store_name}, path),
                                              });
      return make_p2p_app({}, std::move(document));
   });
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_rocksdb_store_persists_across_reopen) {
   auto root = root_guard{};
   const auto db_path = root.root / "objectdb";

   {
      auto app = make_app(document_for_rocksdb(db_path));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("accounts"));
      handle.objects().register_object<account_object>();

      forge::asio::blocking::run(app->runtime(), handle.objects().insert(make_account(7, "persisted", 900)));
      forge::asio::blocking::run(app->runtime(), api->flush_all(true));
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }

   {
      auto app = make_app(document_for_rocksdb(db_path));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("accounts"));
      handle.objects().register_object<account_object>();

      const auto loaded = forge::asio::blocking::run(app->runtime(), handle.objects().get(decltype(account{}.id){7}));
      BOOST_TEST(loaded.name == "persisted");
      BOOST_TEST(loaded.balance == 900U);

      auto snapshot = forge::asio::blocking::run(app->runtime(), handle.objects().begin_read());
      const auto from_snapshot = forge::asio::blocking::run(app->runtime(), snapshot.get(decltype(account{}.id){7}));
      BOOST_TEST(from_snapshot.name == "persisted");

      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_rocksdb_store_persists_object_and_blob_across_reopen) {
   auto root = root_guard{};
   const auto db_path = root.root / "storedb";

   {
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{configured_object_blob_store("files", db_path)});
      auto app = make_app(std::move(document));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();

      auto tx = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      auto object_tx = forge::asio::blocking::run(app->runtime(), handle.objects().join(tx));
      auto blob_tx = handle.blobs().join(tx);

      const auto content = forge::asio::blocking::run(app->runtime(), blob_tx.put(bytes("configured rocksdb blob")));
      forge::asio::blocking::run(app->runtime(), object_tx.insert(make_file(11, "/rocks.txt", content)));
      forge::asio::blocking::run(app->runtime(), tx.commit());
      forge::asio::blocking::run(app->runtime(), api->flush_all(true));
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }

   {
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{configured_object_blob_store("files", db_path)});
      auto app = make_app(std::move(document));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
      handle.objects().register_object<file_object>();

      const auto loaded =
          forge::asio::blocking::run(app->runtime(), handle.objects().get(decltype(file_record{}.id){11}));
      BOOST_TEST(loaded.path == "/rocks.txt");
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().get(loaded.content)).size() == 23U);

      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }
}

BOOST_AUTO_TEST_CASE(store_plugin_rocksdb_unified_snapshot_survives_blob_collection) {
   auto root = root_guard{};
   const auto db_path = root.root / "snapshot-store";
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_object_blob_store("files", db_path)});
   auto app = make_app(std::move(document));
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));
   handle.objects().register_object<file_object>();
   const auto owner = forge::db::blob::owner_ref{"file:rocksdb-snapshot"};

   auto seed = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
   auto seed_objects = forge::asio::blocking::run(app->runtime(), handle.objects().join(seed));
   auto seed_blobs = handle.blobs().join(seed);
   const auto content =
       forge::asio::blocking::run(app->runtime(), seed_blobs.put(bytes("rocksdb unified snapshot payload")));
   forge::asio::blocking::run(app->runtime(), seed_blobs.retain(content, owner));
   forge::asio::blocking::run(app->runtime(), seed_objects.insert(make_file(21, "/snapshot.bin", content)));
   forge::asio::blocking::run(app->runtime(), seed.commit());

   auto read = forge::asio::blocking::run(app->runtime(), handle.begin_read());

   auto erase = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
   auto erase_objects = forge::asio::blocking::run(app->runtime(), handle.objects().join(erase));
   auto erase_blobs = handle.blobs().join(erase);
   forge::asio::blocking::run(app->runtime(), erase_objects.erase(file_record::id_t{21}));
   forge::asio::blocking::run(app->runtime(), erase_blobs.release(content, owner));
   BOOST_TEST(forge::asio::blocking::run(app->runtime(), erase_blobs.collect_unreferenced({.limit = 10})).removed ==
              1U);
   forge::asio::blocking::run(app->runtime(), erase.commit());

   BOOST_CHECK(!forge::asio::blocking::run(app->runtime(), handle.objects().find(file_record::id_t{21})).has_value());
   BOOST_CHECK(!forge::asio::blocking::run(app->runtime(), handle.blobs().has(content)));

   const auto old_file = forge::asio::blocking::run(app->runtime(), read.objects().get(file_record::id_t{21}));
   BOOST_TEST(old_file.path == "/snapshot.bin");
   const auto indexed =
       forge::asio::blocking::run(app->runtime(), read.objects().index<file_object, by_path>().find("/snapshot.bin"));
   BOOST_REQUIRE(indexed.has_value());
   BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.blobs().ref_count(content)) == 1U);

   forge::asio::blocking::run(app->runtime(), app->shutdown());
   BOOST_TEST(forge::asio::blocking::run(app->runtime(), read.blobs().get(content)) ==
              bytes("rocksdb unified snapshot payload"));
}

BOOST_AUTO_TEST_CASE(store_plugin_configured_rocksdb_revision_preserves_blob_retention_across_reopen) {
   auto root = root_guard{};
   const auto db_path = root.root / "revision-store";
   auto content = forge::db::blob::ref<>{};

   {
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{configured_object_blob_store("files", db_path, true)});
      auto app = make_app(std::move(document));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));

      auto baseline = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      auto baseline_blobs = handle.blobs().join(baseline);
      content = forge::asio::blocking::run(app->runtime(), baseline_blobs.put(bytes("retained revision payload")));
      forge::asio::blocking::run(app->runtime(),
                                 baseline_blobs.retain(content, forge::db::blob::owner_ref{"file:retained"}));
      forge::asio::blocking::run(app->runtime(), baseline.commit());

      auto revision = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.revisions().join(revision)).id() == 1U);
      auto revision_blobs = handle.blobs().join(revision);
      forge::asio::blocking::run(app->runtime(),
                                 revision_blobs.release(content, forge::db::blob::owner_ref{"file:retained"}));
      forge::asio::blocking::run(app->runtime(), revision.commit());

      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().ref_count(content)) == 0U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().collect_unreferenced()).removed == 0U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().has(content)));

      forge::asio::blocking::run(app->runtime(), api->flush_all(true));
      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }

   {
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{configured_object_blob_store("files", db_path, true)});
      auto app = make_app(std::move(document));
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      auto handle = forge::asio::blocking::run(app->runtime(), api->store("files"));

      const auto state =
          forge::asio::blocking::run(app->runtime(), handle.objects().get(forge::db::revision::state_id));
      BOOST_REQUIRE(state.head.has_value());
      BOOST_TEST(*state.head == 1U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().collect_unreferenced()).removed == 0U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().has(content)));

      auto revert = forge::asio::blocking::run(app->runtime(), handle.begin_transaction());
      forge::asio::blocking::run(app->runtime(), handle.revisions().revert(revert, 1U));
      forge::asio::blocking::run(app->runtime(), revert.commit());

      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().ref_count(content)) == 1U);
      BOOST_TEST(forge::asio::blocking::run(app->runtime(), handle.blobs().get(content)).size() == 25U);

      forge::asio::blocking::run(app->runtime(), app->shutdown());
   }
}
#endif

#if FORGE_HAS_MDBX
BOOST_AUTO_TEST_CASE(store_open_prerequisite_rejects_the_whole_invalid_graph_before_native_open) {
   auto root = root_guard{};
   for (auto mode = 0U; mode < 8U; ++mode) {
      const auto first = root.root / ("first-" + std::to_string(mode));
      const auto second = root.root / ("second-" + std::to_string(mode));
      auto calls = 0U;
      const auto check = [&](forge::db::object::store&) -> boost::asio::awaitable<void> {
         ++calls;
         co_return;
      };
      auto options = store_plugin::plugin::options{};
      switch (mode) {
      case 0:
         options.prerequisites = {{"missing", {"second"}, check}};
         break;
      case 1:
         options.prerequisites = {{"first", {"missing"}, check}};
         break;
      case 2:
         options.prerequisites = {{"first", {"first"}, check}};
         break;
      case 3:
         options.prerequisites = {{"first", {"second"}, check}, {"second", {"first"}, check}};
         break;
      case 4:
         options.prerequisites = {{"first", {"second"}, check}, {"first", {"second"}, check}};
         break;
      case 5:
         options.prerequisites = {{"first", {"second", "second"}, check}};
         break;
      case 6:
         options.prerequisites = {{"first", {"second"}, {}}};
         break;
      case 7:
         options.prerequisites = {{"first", {"second"}, check}};
         break;
      }
      auto first_config = configured_mdbx_store("first", first, true, false);
      if (mode == 7U) {
         std::get<forge::config::core::value::object_type>(first_config.storage).erase("object");
      }
      auto document = forge::config::core::document{};
      document.set("plugins.db.store.stores",
                   forge::config::core::value::array_type{std::move(first_config),
                                                          configured_mdbx_store("second", second, false, false)});
      auto app = make_open_prerequisite_app(std::move(document), std::move(options));
      auto cleanup = boost::scope::scope_exit{[&] {
         try {
            forge::asio::blocking::run(app->runtime(), app->shutdown());
         } catch (...) {
            std::terminate();
         }
      }};
      BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), app->startup()),
                        store_plugin::exceptions::invalid_config);
      BOOST_TEST(calls == 0U);
      BOOST_TEST(!std::filesystem::exists(first));
      BOOST_TEST(!std::filesystem::exists(second));
   }
}

BOOST_AUTO_TEST_CASE(store_open_prerequisite_checks_a_single_store_before_startup) {
   auto root = root_guard{};
   const auto path = root.root / "compute";
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store("compute", path, true, false)});
   auto calls = 0U;
   auto app = make_open_prerequisite_app(std::move(document), {{{
       .store = "compute",
       .check = [&](forge::db::object::store& objects) -> boost::asio::awaitable<void> {
          auto active = co_await objects.begin_transaction();
          ++calls;
          co_await active.rollback();
       },
   }}});
   forge::asio::blocking::run(app->runtime(), app->startup());
   BOOST_TEST(calls == 1U);
   forge::asio::blocking::run(app->runtime(), app->shutdown());
}

BOOST_AUTO_TEST_CASE(store_open_prerequisite_keeps_the_same_native_and_schema_owner_until_ready) {
   auto root = root_guard{};
   const auto prerequisite = root.root / "prerequisite";
   const auto protected_path = root.root / "protected";
   auto calls = 0U;
   auto options = store_plugin::plugin::options{};
   options.prerequisites.push_back({
       .store = "first",
       .before = {"second"},
       .check = [&](forge::db::object::store& actual) -> boost::asio::awaitable<void> {
          ++calls;
          BOOST_TEST(!std::filesystem::exists(protected_path));
          actual.register_object<account_object>();
          auto active = co_await actual.begin_transaction();
          co_await active.insert(make_account(7U, "continuous-owner", 71U));
          co_await active.commit();
          BOOST_TEST(!std::filesystem::exists(protected_path));
       },
   });
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store("second", protected_path, false, false),
                                                       configured_mdbx_store("first", prerequisite, false, false)});
   {
      auto app = make_open_prerequisite_app(std::move(document), std::move(options));
      auto retiring = false;
      auto retired = false;
      const auto close = [&] {
         if (retired) {
            return;
         }
         if (retiring) {
            std::terminate();
         }
         retiring = true;
         forge::asio::blocking::run(app->runtime(), app->shutdown());
         retired = true;
      };
      auto cleanup = boost::scope::scope_exit{[&] {
         try {
            close();
         } catch (...) {
            std::terminate();
         }
      }};
      forge::asio::blocking::run(app->runtime(), app->startup());
      auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
      const auto first = forge::asio::blocking::run(app->runtime(), api->store("first"));
      // No second registration: a replacement Object owner would lack it.
      const auto loaded = forge::asio::blocking::run(app->runtime(), first.objects().get(account::id_t{7U}));
      BOOST_TEST(loaded.name == "continuous-owner");
      BOOST_TEST(loaded.balance == 71U);
      BOOST_TEST(std::filesystem::exists(protected_path));
      forge::asio::blocking::run(app->runtime(), app->startup());
      BOOST_TEST(calls == 1U);
      close();
   }
   auto reopen = forge::config::core::document{};
   reopen.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                             "first", prerequisite, false, false, "durable-sync", {}, false)});
   auto app = make_app(std::move(reopen));
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         forge::asio::blocking::run(app->runtime(), app->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto first = forge::asio::blocking::run(app->runtime(), api->store("first"));
   first.objects().register_object<account_object>();
   const auto loaded = forge::asio::blocking::run(app->runtime(), first.objects().get(account::id_t{7U}));
   BOOST_TEST(loaded.name == "continuous-owner");
   BOOST_TEST(loaded.balance == 71U);
}

BOOST_AUTO_TEST_CASE(store_open_prerequisite_failure_preserves_identity_and_closes_only_owned_backends) {
   auto root = root_guard{};
   const auto prerequisite = root.root / "prerequisite";
   const auto protected_path = root.root / "protected";
   const auto failure = std::make_exception_ptr(forge::asio::exceptions::invalid_state{"exact prerequisite failure"});
   auto calls = 0U;
   auto custom_calls = 0U;
   auto custom = std::make_shared<memory_driver>();
   auto options = store_plugin::plugin::options{};
   options.prerequisites = {
       {"accounts",
        {"first"},
        [&](forge::db::object::store&) -> boost::asio::awaitable<void> {
           ++custom_calls;
           co_return;
        }},
       {"first",
        {"second"},
        [&](forge::db::object::store& actual) -> boost::asio::awaitable<void> {
           ++calls;
           actual.register_object<account_object>();
           auto active = co_await actual.begin_transaction();
           co_await active.insert(make_account(9U, "failure-retained", 91U));
           co_await active.commit();
           BOOST_TEST(!std::filesystem::exists(protected_path));
           std::rethrow_exception(failure);
        }},
   };
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store("second", protected_path, false, false),
                                                       configured_mdbx_store("first", prerequisite, false, false)});
   {
      auto app = make_open_prerequisite_app(std::move(document), std::move(options), custom);
      auto observed = std::exception_ptr{};
      try {
         forge::asio::blocking::run(app->runtime(), app->startup());
      } catch (...) {
         observed = std::current_exception();
      }
      // A failed App rollback must not be retried/destructed as if proven safe.
      if (observed != failure) {
         std::terminate();
      }
      auto cleanup = boost::scope::scope_exit{[&] {
         try {
            forge::asio::blocking::run(app->runtime(), app->shutdown());
         } catch (...) {
            std::terminate();
         }
      }};
      BOOST_CHECK(observed == failure);
      BOOST_TEST(calls == 1U);
      BOOST_TEST(custom_calls == 1U);
      BOOST_TEST(!std::filesystem::exists(protected_path));
      BOOST_TEST(custom->close_calls() == 0U);
      BOOST_CHECK_THROW(forge::asio::blocking::run(app->runtime(), app->startup()), forge::exceptions::base);
      BOOST_TEST(calls == 1U);
   }
   auto custom_active = forge::asio::runtime{};
   auto transaction = forge::asio::blocking::run(custom_active, custom->begin_transaction());
   forge::asio::blocking::run(custom_active, transaction.rollback());
   BOOST_TEST(custom->close_calls() == 0U);
   auto reopen = forge::config::core::document{};
   reopen.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                             "first", prerequisite, false, false, "durable-sync", {}, false)});
   auto app = make_app(std::move(reopen));
   auto cleanup = boost::scope::scope_exit{[&] {
      try {
         forge::asio::blocking::run(app->runtime(), app->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   auto api = app->apis().get<store_plugin::api>(store_plugin::api::ref());
   auto first = forge::asio::blocking::run(app->runtime(), api->store("first"));
   first.objects().register_object<account_object>();
   const auto loaded = forge::asio::blocking::run(app->runtime(), first.objects().get(account::id_t{9U}));
   BOOST_TEST(loaded.name == "failure-retained");
   BOOST_TEST(loaded.balance == 91U);
}

BOOST_AUTO_TEST_CASE(store_open_prerequisite_callback_owned_await_cancellation_keeps_protected_path_absent) {
   using namespace std::chrono_literals;
   auto root = root_guard{};
   const auto prerequisite = root.root / "prerequisite";
   const auto protected_path = root.root / "protected";
   auto entered = std::promise<std::shared_ptr<boost::asio::steady_timer>>{};
   auto entering = entered.get_future();
   auto callback_failure = std::exception_ptr{};
   auto calls = 0U;
   auto options = store_plugin::plugin::options{};
   options.prerequisites = {
       {"first",
        {"second"},
        [&](forge::db::object::store&) -> boost::asio::awaitable<void> {
           ++calls;
           auto timer = std::make_shared<boost::asio::steady_timer>(co_await boost::asio::this_coro::executor);
           timer->expires_after(5s); // Finite test-only gate, not a product limit.
           entered.set_value(timer);
           try {
              co_await timer->async_wait(boost::asio::use_awaitable);
           } catch (...) {
              callback_failure = std::current_exception();
              throw;
           }
        }},
   };
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store("first", prerequisite, false, false),
                                                       configured_mdbx_store("second", protected_path, false, false)});
   auto app = make_open_prerequisite_app(std::move(document), std::move(options));
   auto startup = boost::asio::co_spawn(app->runtime().context(), app->startup(), boost::asio::use_future);
   auto timer = std::shared_ptr<boost::asio::steady_timer>{};
   const auto cancel_wait = [&] {
      if (timer) {
         boost::asio::post(app->runtime().context(), [timer] {
            try {
               static_cast<void>(timer->cancel());
            } catch (...) {
               std::terminate();
            }
         });
      }
   };
   auto cleanup = boost::scope::scope_exit{[&] {
      if (startup.valid()) {
         cancel_wait();
         if (startup.wait_for(10s) != std::future_status::ready) {
            std::terminate();
         }
         auto pending_failure = std::exception_ptr{};
         try {
            startup.get();
         } catch (...) {
            pending_failure = std::current_exception();
         }
         if (pending_failure && pending_failure != callback_failure) {
            std::terminate();
         }
      }
      try {
         forge::asio::blocking::run(app->runtime(), app->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   BOOST_REQUIRE(entering.wait_for(10s) == std::future_status::ready);
   timer = entering.get();
   // The fixture has ONE App worker: this post runs after the callback has
   // suspended and installed its SAME timer wait. Cancel that owned await, not
   // upstream startup cancellation after preceding affine/gate operations.
   cancel_wait();
   if (startup.wait_for(10s) != std::future_status::ready) {
      std::terminate();
   }
   auto observed = std::exception_ptr{};
   try {
      startup.get();
   } catch (...) {
      observed = std::current_exception();
   }
   if (!callback_failure || observed != callback_failure) {
      std::terminate();
   }
   BOOST_TEST(calls == 1U);
   BOOST_CHECK(observed == callback_failure);
   BOOST_CHECK_EXCEPTION(std::rethrow_exception(observed), boost::system::system_error,
                         [](const auto& error) { return error.code() == boost::asio::error::operation_aborted; });
   BOOST_TEST(!std::filesystem::exists(protected_path));
   // Existing App rollback has completed. A second real App can acquire the
   // same native path; cancellation did not leave its lane/backend owner live.
   auto reopen = forge::config::core::document{};
   reopen.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                             "first", prerequisite, false, false, "durable-sync", {}, false)});
   auto next = make_app(std::move(reopen));
   auto close_next = boost::scope::scope_exit{[&] {
      try {
         forge::asio::blocking::run(next->runtime(), next->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
}
BOOST_AUTO_TEST_CASE(store_open_prerequisite_actual_await_cancellation_keeps_protected_path_absent) {
   using namespace std::chrono_literals;
   auto root = root_guard{};
   const auto prerequisite = root.root / "prerequisite";
   const auto protected_path = root.root / "protected";
   auto entered = std::promise<void>{};
   auto entering = entered.get_future();
   auto callback_failure = std::exception_ptr{};
   auto calls = 0U;
   auto options = store_plugin::plugin::options{};
   options.prerequisites = {
       {"first",
        {"second"},
        [&](forge::db::object::store&) -> boost::asio::awaitable<void> {
           ++calls;
           auto timer = boost::asio::steady_timer{co_await boost::asio::this_coro::executor};
           timer.expires_after(5s); // Finite test-only gate, not a product limit.
           entered.set_value();
           try {
              co_await timer.async_wait(boost::asio::use_awaitable);
           } catch (...) {
              callback_failure = std::current_exception();
              throw;
           }
        }},
   };
   auto document = forge::config::core::document{};
   document.set("plugins.db.store.stores",
                forge::config::core::value::array_type{configured_mdbx_store("first", prerequisite, false, false),
                                                       configured_mdbx_store("second", protected_path, false, false)});
   auto app = make_open_prerequisite_app(std::move(document), std::move(options));
   auto cancel = boost::asio::cancellation_signal{};
   auto startup = boost::asio::co_spawn(app->runtime().context(), app->startup(),
                                        boost::asio::bind_cancellation_slot(cancel.slot(), boost::asio::use_future));
   auto cleanup = boost::scope::scope_exit{[&] {
      if (startup.valid()) {
         boost::asio::post(app->runtime().context(), [&] { cancel.emit(boost::asio::cancellation_type::all); });
         if (startup.wait_for(10s) != std::future_status::ready) {
            std::terminate();
         }
         auto pending_failure = std::exception_ptr{};
         try {
            startup.get();
         } catch (...) {
            pending_failure = std::current_exception();
         }
         if (pending_failure && pending_failure != callback_failure) {
            std::terminate();
         }
      }
      try {
         forge::asio::blocking::run(app->runtime(), app->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
   BOOST_REQUIRE(entering.wait_for(10s) == std::future_status::ready);
   entering.get();
   boost::asio::post(app->runtime().context(), [&] { cancel.emit(boost::asio::cancellation_type::all); });
   if (startup.wait_for(10s) != std::future_status::ready) {
      std::terminate();
   }
   auto observed = std::exception_ptr{};
   try {
      startup.get();
   } catch (...) {
      observed = std::current_exception();
   }
   if (!callback_failure || observed != callback_failure) {
      std::terminate();
   }
   BOOST_TEST(calls == 1U);
   BOOST_CHECK(observed == callback_failure);
   BOOST_TEST(!std::filesystem::exists(protected_path));
   // Existing App rollback has completed. A second real App can acquire the
   // same native path; cancellation did not leave its lane/backend owner live.
   auto reopen = forge::config::core::document{};
   reopen.set("plugins.db.store.stores", forge::config::core::value::array_type{configured_mdbx_store(
                                             "first", prerequisite, false, false, "durable-sync", {}, false)});
   auto next = make_app(std::move(reopen));
   auto close_next = boost::scope::scope_exit{[&] {
      try {
         forge::asio::blocking::run(next->runtime(), next->shutdown());
      } catch (...) {
         std::terminate();
      }
   }};
}
#endif

BOOST_AUTO_TEST_SUITE_END()
