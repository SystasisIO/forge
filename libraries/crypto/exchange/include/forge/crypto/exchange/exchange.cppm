module;

#include <boost/describe.hpp>
#include <array>
#include <cstdint>
#include <span>
#include <vector>
#if !defined(FORGE_CONTRACT_GUEST)
#include <forge/exceptions/macros.hpp>
#endif

export module forge.crypto.exchange;

export import forge.crypto.core.types;
export import forge.crypto.digest.sha256;
#if !defined(FORGE_CONTRACT_GUEST)
export import forge.exceptions;
#endif

export namespace forge::crypto::exchange {

inline constexpr std::uint32_t block_bytes = 2048;
inline constexpr std::uint32_t max_blocks = 16;
inline constexpr std::uint32_t blinder_bytes = 16;
inline constexpr std::uint32_t key_bytes = 32;
inline constexpr std::uint32_t word_stride = 65;

using key = std::array<std::uint8_t, key_bytes>;

class exceptions {
 public:
   enum class code : std::uint16_t { invalid_input = 1, invalid_delivery = 2 };
#if defined(FORGE_CONTRACT_GUEST)
   struct invalid_input final {};
   struct invalid_delivery final {};
#else
   using invalid_input = forge::exceptions::coded_exception<code, code::invalid_input>;
   using invalid_delivery = forge::exceptions::coded_exception<code, code::invalid_delivery>;
#endif
};

// Only the final block may contain fewer than block_bytes of source data.
struct block {
   // Source length in bytes before adding the blinder and padding.
   std::uint32_t size = 0;
   // Commits to the source bytes and blinder together, excluding padding.
   forge::crypto::digest::sha256 source;
   // Binds a dispute to the exact encrypted bytes offered for this block.
   forge::crypto::digest::sha256 ciphertext;
};

// The caller authenticates this ordered set of commitments before accepting delivery.
struct manifest {
   std::uint32_t version = 1;
   // Binds the offer to the operation selected by the caller.
   forge::crypto::digest::sha256 context;
   // Identifies the evidence for the committed source.
   forge::crypto::digest::sha256 evidence;
   // Checks the revealed key before any block is opened.
   forge::crypto::digest::sha256 key_hash;
   std::vector<block> blocks;
};

// A dispute presents the original ciphertext for one zero-based block index.
struct fault {
   std::uint32_t index = 0;
   forge::crypto::core::bytes ciphertext;
};

// Checks the bounded format without authenticating the offer.
void validate(const manifest& value);
// The opening contains the source followed by exactly blinder_bytes of blinding data.
[[nodiscard]] forge::crypto::core::bytes encrypt(const key& secret, std::uint32_t index,
                                                 std::span<const std::uint8_t> opening);
// Returns only the source bytes after verifying the opening against both commitments.
[[nodiscard]] forge::crypto::core::bytes open(const manifest& value, const key& secret, const fault& witness);
// A malformed witness raises invalid_input and cannot establish a delivery fault.
[[nodiscard]] bool proves_fault(const manifest& value, const key& secret, const fault& witness);

BOOST_DESCRIBE_STRUCT(block, (), (size, source, ciphertext))
BOOST_DESCRIBE_STRUCT(manifest, (), (version, context, evidence, key_hash, blocks))
BOOST_DESCRIBE_STRUCT(fault, (), (index, ciphertext))
#if !defined(FORGE_CONTRACT_GUEST)
FORGE_DECLARE_EXCEPTION_CATEGORY(exceptions::code, "forge.crypto.exchange")
#endif

} // namespace forge::crypto::exchange
