module;

#include <array>
#include <boost/describe.hpp>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <span>
#include <string>
#include <string_view>

export module forge.crypto.digest.blake3;

export namespace forge::crypto::digest {

// Unkeyed BLAKE3 digest with the default 256-bit output length.
struct blake3 {
   // Raw output in digest order, also used for serialization.
   std::array<std::uint8_t, 32> bytes{};

   // Returns the 64 lowercase hexadecimal digits without a prefix.
   [[nodiscard]] std::string str() const;
   [[nodiscard]] auto operator<=>(const blake3&) const = default;
   // Rejects non-hexadecimal input and lengths other than 64 digits.
   [[nodiscard]] static blake3 from_hex(std::string_view input);
   // Consumes the input immediately, including an empty message.
   [[nodiscard]] static blake3 hash(std::span<const std::byte> input);
   // Returns an owning copy for fixed-byte index keys.
   [[nodiscard]] constexpr std::array<std::uint8_t, 32> extract_as_byte_array() const noexcept {
      return bytes;
   }

   // Accumulates one message without retaining the caller's buffers.
   class encoder {
    public:
      encoder();
      ~encoder();

      // Appends the next bytes in message order.
      void write(std::span<const std::byte> input) noexcept;
      // Discards all input and starts an empty message.
      void reset() noexcept;
      // Snapshots the digest without ending the message or resetting the encoder.
      [[nodiscard]] blake3 result() const noexcept;

    private:
      struct impl;
      std::unique_ptr<impl> _state;
   };
};

BOOST_DESCRIBE_STRUCT(blake3, (), (bytes))

} // namespace forge::crypto::digest
