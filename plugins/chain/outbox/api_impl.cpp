module;

#include <boost/asio/awaitable.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/scope/scope_exit.hpp>
#include <forge/exceptions/macros.hpp>

#include <atomic>
#include <functional>
#include <array>
#include <chrono>
#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <stop_token>
#include <utility>
#include <variant>
#include <vector>

module forge.plugins.chain.outbox.plugin;

import forge.api.chain.outbox;
import forge.api.chain.runtime;
import forge.plugins.chain.outbox.setup;
import forge.api.core.exceptions;
import forge.api.core.types;
import forge.asio.cancellation_scope;
import forge.asio.notification;
import forge.asio.task;
import forge.chain.api.verified_client_factory;
import forge.chain.protocol.block;
import forge.chain.protocol.info;
import forge.chain.transaction.builder;
import forge.db.object.transaction;
import forge.exceptions;

import forge.net.http.base_url;

#include "details/plugin_impl.hxx"
#include "details/api_impl.hxx"

namespace forge::plugins::chain::outbox {

api_impl::api_impl(std::shared_ptr<plugin::impl> state) : _plugin{std::move(state)} {}

void api_impl::configure(std::string store, forge::chain::api::verified_client_options verification,
                         decltype(forge::api::chain::outbox::options::prepare_first_send) prepare_first_send,
                         forge::api::chain::outbox::admission admit) {
   if (!_plugin->options.deferred_configuration || _plugin->initialized || _plugin->options.verification.finality ||
       !verification.finality || !verification.projections || store != _plugin->options.store) {
      FORGE_THROW_EXCEPTION(forge::api::core::exceptions::protocol_error, "Invalid deferred chain configuration");
   }
   _plugin->options.verification = std::move(verification);
   _plugin->options.delivery.prepare_first_send = std::move(prepare_first_send);
   _plugin->admit = std::move(admit);
}

void api_impl::configure_read(forge::api::core::api_ref contract, forge::api::chain::destination target,
                              forge::chain::api::verified_client_options verification, std::size_t max_calls,
                              std::chrono::milliseconds timeout, bool trust_execution) {
   if (!_plugin->options.deferred_configuration || _plugin->initialized || contract.id.value.empty() ||
       verification.chain == forge::chain::protocol::chain_id{} || verification.state_domain.empty() ||
       !verification.finality || !verification.projections || !max_calls ||
       timeout <= std::chrono::milliseconds::zero() || _plugin->profile_for(contract)) {
      FORGE_THROW_EXCEPTION(forge::api::core::exceptions::protocol_error, "Invalid chain read profile");
   }
   _plugin->read_profiles.push_back(
       {std::move(contract), std::move(target), std::move(verification), max_calls, timeout, trust_execution});
}

forge::api::chain::destination api_impl::read_target(const forge::api::core::api_ref& contract) const {
   _plugin->require_running();
   const auto* profile = _plugin->profile_for(contract);
   if (!profile) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::unavailable, "Chain read target is not configured");
   }
   return profile->target;
}

bool api_impl::same_read_profile(const std::optional<forge::api::core::api_ref>& requested,
                                 const forge::api::core::api_ref& contract) const {
   _plugin->require_running();
   return (requested ? _plugin->profile_for(*requested) : nullptr) == _plugin->profile_for(contract);
}

const forge::chain::api::verified_client_options&
api_impl::verification_for(const forge::api::chain::destination& target,
                           const plugin::impl::read_profile* profile) const {
   if (profile) {
      if (target != profile->target) {
         FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::unavailable,
                               "Chain read target differs from its profile");
      }
      return profile->verification;
   }
   if (!_plugin->options.verification.finality) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::unavailable, "Default chain profile is not configured");
   }
   return _plugin->options.verification;
}

boost::asio::awaitable<forge::chain::protocol::block_id> api_impl::finalized(forge::api::chain::destination target) {
   const auto state = _plugin;
   state->begin_call();
   auto finished = boost::scope::scope_exit{[&] { state->end_call(); }};
   const auto& verification = verification_for(target, nullptr);
   const auto parent = co_await boost::asio::this_coro::cancellation_state;
   auto cancellation = forge::asio::cancellation_scope{co_await boost::asio::this_coro::executor,
                                                       std::array{state->stop.get_token()}, parent};
   const auto info = co_await cancellation.run<forge::chain::protocol::info_response>(
       [&](std::stop_token stop) {
          state->require_running(stop);
          return state->info(std::move(target), verification);
       },
       state->options.delivery.timeout);
   state->require_running(cancellation.stop_token());
   co_return info.finalized;
}

boost::asio::awaitable<forge::chain::transaction::builder>
api_impl::begin(forge::api::chain::destination target, std::optional<forge::api::chain::action_options> options) {
   using namespace forge::chain;
   if (!options) {
      const auto block = co_await finalized(std::move(target));
      const auto now =
          protocol::time_point_sec{std::chrono::floor<std::chrono::seconds>(std::chrono::system_clock::now())};
      co_return transaction::builder{
          {.chain = _plugin->options.verification.chain, .reference_block = block, .reference_time = now}};
   }
   auto context = transaction::context{};
   co_await read(std::move(target), options->reference_block,
                 [&](const forge::api::chain::read_snapshot& snapshot) -> boost::asio::awaitable<void> {
                    context = {.chain = snapshot.anchor().chain,
                               .reference_block = snapshot.anchor().block,
                               .reference_time = snapshot.time()};
                    co_return;
                 });
   if (options->expiration.chrono() <= std::chrono::system_clock::now()) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::deadline_exceeded, "Chain action expired before signing");
   }
   co_return transaction::builder{context, {.expiration = options->expiration}};
}

boost::asio::awaitable<forge::chain::protocol::transaction_id>
api_impl::submit(forge::api::chain::destination target, forge::api::core::api_ref contract, std::string method,
                 forge::chain::transaction::unsigned_transaction transaction) {
   const auto state = _plugin;
   state->begin_call();
   auto finished = boost::scope::scope_exit{[&] { state->end_call(); }};
   if (!state->queue) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::unavailable, "Chain write profile is not configured");
   }
   const auto chain = transaction.chain;
   if (chain != state->options.verification.chain) {
      FORGE_THROW_EXCEPTION(forge::api::core::exceptions::protocol_error, "Unexpected chain for signing");
   }
   using outbox = forge::api::chain::outbox;
   const auto policy = state->options.policy ? state->options.policy(contract, method) : outbox::delivery_policy{};
   const auto expected = transaction.value.id();
   auto prepared = forge::chain::transaction::prepared_transaction{};
   {
      // Signing borrows the parent cancellation slot until the signer joins.
      // Release it before the outbox starts its own admission and delivery.
      auto cancellation = forge::asio::cancellation_scope{co_await boost::asio::this_coro::executor,
                                                          std::array{state->stop.get_token()},
                                                          co_await boost::asio::this_coro::cancellation_state};
      const auto timeout = state->options.delivery.timeout;
      const auto deadline = std::chrono::steady_clock::now() + timeout;
      prepared = co_await cancellation.run<forge::chain::transaction::prepared_transaction>(
          [state, transaction = std::move(transaction)](std::stop_token stop) mutable {
             state->require_running(stop);
             return state->sign(std::move(transaction));
          },
          timeout);
      state->require_running(cancellation.stop_token());
      if (std::chrono::steady_clock::now() >= deadline) {
         FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::deadline_exceeded, "Chain signing timed out");
      }
   }
   if (prepared.packed.id() != expected) {
      FORGE_THROW_EXCEPTION(forge::api::core::exceptions::protocol_error, "Signer returned another transaction");
   }
   auto admit = state->admit;
   if (state->options.admit) {
      admit = [state, contract = std::move(contract), method = std::move(method)](
                  forge::db::object::transaction& write, forge::chain::protocol::transaction_id id,
                  const forge::chain::protocol::packed_transaction& packed) {
         return state->options.admit(contract, method, write, id, packed);
      };
   }
   co_return co_await state->queue->submit(chain, std::move(target), std::move(prepared.packed), policy,
                                           std::move(admit), state->stop.get_token());
}

boost::asio::awaitable<void> api_impl::read(forge::api::chain::destination target,
                                            std::optional<forge::api::chain::block_reference> block,
                                            read_handler handler,
                                            std::optional<forge::api::core::api_ref> read_contract) {
   const auto state = _plugin;
   const auto* profile = state->begin_call(read_contract);
   auto finished = boost::scope::scope_exit{[&] { state->end_call(profile); }};
   const auto& verification = verification_for(target, profile);
   const auto parent = co_await boost::asio::this_coro::cancellation_state;
   auto cancellation = forge::asio::cancellation_scope{co_await boost::asio::this_coro::executor,
                                                       std::array{state->stop.get_token()}, parent};
   co_await cancellation.run<void>(
       [&](std::stop_token stop) -> boost::asio::awaitable<void> {
          state->require_running(stop);
          if (!block) {
             const auto floor = verification.finality->preferred_trust_anchor();
             const auto info = co_await state->info(target, verification);
             if (floor && info.finalized != *floor &&
                 info.finalized_num <= forge::chain::protocol::calculate_block_num_from_id(*floor)) {
                FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::invalid_finality,
                                      "Chain read target returned a historical finalized block");
             }
             state->require_running(stop);
             block = info.finalized;
          }
          auto client = co_await state->read_client(std::move(target), verification);
          auto request = forge::chain::protocol::block_request{.audit = forge::chain::protocol::audit_mode::required};
          if (const auto* id = std::get_if<forge::chain::protocol::block_id>(&*block)) {
             request.id = *id;
          } else {
             request.num = std::get<std::uint32_t>(*block);
          }
          state->require_running(stop);
          const auto header = co_await client.get_header(std::move(request));
          auto trusted = forge::api::chain::read_snapshot::contract_caller{};
          if (profile && profile->trust_execution) {
             trusted = [&](auto call) { return client.trusted_call(std::move(call)); };
          }
          const auto snapshot = forge::api::chain::read_snapshot{
              *header.context.anchor, forge::chain::protocol::time_point_sec{header.header.timestamp.to_time_point()},
              [&](auto request) { return client.get_table_rows(std::move(request)); },
              [&](auto request) { return client.get_code(std::move(request)); }, std::move(trusted)};
          state->require_running(stop);
          co_await handler(snapshot);
       },
       profile ? profile->timeout : state->options.delivery.timeout);
}

boost::asio::awaitable<forge::chain::protocol::block_response>
api_impl::get_block(forge::api::chain::destination target, forge::chain::protocol::block_id block) {
   const auto state = _plugin;
   state->begin_call();
   auto finished = boost::scope::scope_exit{[&] { state->end_call(); }};
   const auto& verification = verification_for(target, nullptr);
   auto cancellation =
       forge::asio::cancellation_scope{co_await boost::asio::this_coro::executor, std::array{state->stop.get_token()},
                                       co_await boost::asio::this_coro::cancellation_state};
   co_return co_await cancellation.run<forge::chain::protocol::block_response>(
       [&](std::stop_token stop) -> boost::asio::awaitable<forge::chain::protocol::block_response> {
          state->require_running(stop);
          auto client = co_await state->read_client(std::move(target), verification);
          state->require_running(stop);
          co_return co_await client.get_block({.id = block, .audit = forge::chain::protocol::audit_mode::required});
       },
       state->options.delivery.timeout);
}

boost::asio::awaitable<forge::chain::protocol::transaction_status_response>
api_impl::status(forge::api::chain::destination target, forge::chain::protocol::transaction_id id) {
   const auto state = _plugin;
   state->begin_call();
   auto finished = boost::scope::scope_exit{[&] { state->end_call(); }};
   if (!state->queue) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::unavailable, "Chain write profile is not configured");
   }
   auto result =
       co_await state->queue->result(state->options.verification.chain, std::move(target), id, state->stop.get_token());
   if (!result) {
      FORGE_THROW_EXCEPTION(forge::chain::api::exceptions::audit_not_supported,
                            "Transaction status is not yet verified");
   }
   co_return std::move(*result);
}

} // namespace forge::plugins::chain::outbox
