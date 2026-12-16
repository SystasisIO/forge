#include <algorithm>
#include <array>
#include <cstdint>
#include <iostream>
#include <string_view>

import forge.net.p2p.exceptions;
import forge.net.p2p.identity;
import forge.schema.input_value;
import forge.schema.value_kind;
import forge.variant.value;

namespace p2p = forge::net::p2p;

int main() {
   // The libp2p Ed25519 vector also covered by the full P2P suite.
   constexpr auto encoded_key = std::to_array<std::uint8_t>({
       0x08, 0x01, 0x12, 0x20, 0x1e, 0xd1, 0xe8, 0xfa, 0xe2, 0xc4, 0xa1, 0x44, 0xb8, 0xbe, 0x8f, 0xd4, 0xb4, 0x7b,
       0xf3, 0xd3, 0xb3, 0x4b, 0x87, 0x1c, 0x3c, 0xac, 0xf6, 0x01, 0x0f, 0x0e, 0x42, 0xd4, 0x74, 0xfc, 0xe2, 0x7e,
   });
   constexpr std::string_view peer_text = "12D3KooWBtg3aaRMjxwedh83aGiUkwSxDwUZkzuJcfaqUmo7R3pq";
   const auto key = p2p::decode_public_key(encoded_key);
   const auto peer = p2p::make_peer_id(key);
   if (key.type != p2p::public_key::type::ed25519 || !std::ranges::equal(p2p::encode_public_key(key), encoded_key) ||
       !p2p::valid_peer_id(peer) || peer.to_string() != peer_text || p2p::peer_id::from_string(peer_text) != peer ||
       p2p::peer_id::from_bytes(peer.to_bytes()) != peer || p2p::peer_id::from_string(peer.to_cid_string()) != peer) {
      std::cerr << "Unexpected libp2p key or peer identity encoding\n";
      return 1;
   }

   auto text = forge::variant{};
   p2p::to_variant(peer, text);
   auto decoded = p2p::peer_id{};
   p2p::from_variant(text, decoded);
   using schema_adapter = forge::schema::value_adapter<p2p::peer_id>;
   if (!text.is_string() || text.as_string() != peer_text || decoded != peer ||
       schema_adapter::decode(schema_adapter::encode(peer)) != peer) {
      std::cerr << "Unexpected peer identity variant or schema encoding\n";
      return 1;
   }

   try {
      static_cast<void>(p2p::peer_id::from_string("0"));
   } catch (const p2p::exceptions::invalid_identity& error) {
      if (error.code() == p2p::exceptions::make_error_code(p2p::exceptions::code::invalid_identity) &&
          std::string_view{error.code().category().name()} == "forge.net.p2p") {
         return 0;
      }
   }
   std::cerr << "Unexpected typed error for an invalid peer identity\n";
   return 1;
}
