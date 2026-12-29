module;

#include <boost/asio/awaitable.hpp>
#include <boost/asio/error.hpp>
#include <boost/asio/redirect_error.hpp>
#include <boost/asio/steady_timer.hpp>
#include <boost/asio/this_coro.hpp>
#include <boost/asio/use_awaitable.hpp>
#include <atomic>
#include <chrono>
#include <memory>
#include <stdexcept>
#include <utility>

module test.api_chain.counter_client;

import forge.chain.api.transaction_signer;
import forge.chain.transaction.signing;

namespace demo {
namespace protocol = forge::chain::protocol;

class signer final : public forge::chain::api::transaction_signer {
 public:
   forge::crypto::asymmetric::private_key key = forge::crypto::asymmetric::private_key::generate();
   std::shared_ptr<std::atomic_uint> calls = std::make_shared<std::atomic_uint>(0);
   std::shared_ptr<std::atomic_bool> wait_for_cancel = std::make_shared<std::atomic_bool>(false);

   boost::asio::awaitable<forge::chain::transaction::prepared_transaction>
   sign(forge::chain::transaction::unsigned_transaction unsigned_tx, forge::api::auth::authenticated_caller) override {
      ++*calls;
      protocol::signed_transaction signed_tx;
      static_cast<protocol::transaction&>(signed_tx) = std::move(unsigned_tx.value);
      signed_tx.context_free_data = std::move(unsigned_tx.context_free_data);
      signed_tx.signatures.push_back(
          key.sign_digest(protocol::signature_digest(unsigned_tx.chain, signed_tx, signed_tx.context_free_data)));
      auto prepared = forge::chain::transaction::pack(std::move(signed_tx), unsigned_tx.compression);
      if (wait_for_cancel->load()) {
         // A remote signer can finish before cancellation but return its valid packet too late.
         auto timer = boost::asio::steady_timer{co_await boost::asio::this_coro::executor, std::chrono::seconds{10}};
         auto error = boost::system::error_code{};
         co_await timer.async_wait(boost::asio::redirect_error(boost::asio::use_awaitable, error));
         if (error != boost::asio::error::operation_aborted) {
            throw std::runtime_error("Signing deadline did not cancel the pending signer");
         }
         wait_for_cancel->store(false);
      }
      co_return prepared;
   }
};

signer_fixture make_signer() {
   auto signing = std::make_shared<signer>();
   return {signing->key.get_public_key(), signing->calls, signing->wait_for_cancel,
           [signing](forge::app::application_context& ctx) {
              ctx.apis().install<forge::chain::api::transaction_signer>(signing);
           }};
}

} // namespace demo
