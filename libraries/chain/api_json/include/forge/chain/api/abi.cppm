module;

#include <forge/exceptions/macros.hpp>

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <limits>
#include <optional>
#include <span>
#include <string>
#include <string_view>

export module forge.chain.api.abi;

export import forge.chain.protocol.abi;
export import forge.chain.protocol.abi_metadata;
export import forge.chain.protocol.transaction;
export import forge.exceptions;
export import forge.variant.value;

export namespace forge::chain::api {

// Stable failure categories for ABI validation, conversion and resource limits.
enum class abi_error_code : std::uint8_t {
   invalid_abi = 1,
   duplicate_definition = 2,
   circular_definition = 3,
   unknown_type = 4,
   invalid_json = 5,
   invalid_binary = 6,
   missing_field = 7,
   unexpected_field = 8,
   invalid_variant = 9,
   recursion_limit = 10,
   deadline_exceeded = 11,
   size_limit = 12,
   trailing_bytes = 13,
};

FORGE_DECLARE_EXCEPTION_CATEGORY(abi_error_code, "forge.chain.api.abi")

// The converter captures the failing location before unwinding the traversal.
struct abi_diagnostic {
   // Machine-readable reason for rejecting the value or definition.
   abi_error_code code = abi_error_code::invalid_abi;
   // Human-readable detail that may contain input values.
   std::string message;
   // ABI type or definition under examination at the failure.
   std::string type;
   // Logical location of the failing field, metadata entry or account.
   std::string path;
   // Byte position in the binary stream, zero for checks before traversal.
   std::size_t offset = 0;

   // Compare the complete diagnostic, including the location and message.
   bool operator==(const abi_diagnostic&) const = default;
};

// Conversion failure with an owned diagnostic that survives the input buffers.
class abi_serialization_error final : public forge::exceptions::runtime_coded_exception<abi_error_code> {
 public:
   // Use the supplied failure code and retain the full diagnostic.
   explicit abi_serialization_error(abi_diagnostic diagnostic);

   // The returned reference remains valid for the lifetime of this exception.
   [[nodiscard]] const abi_diagnostic& diagnostic() const noexcept;

 private:
   abi_diagnostic diagnostic_;
};

// Per-value traversal budgets. Exceeding a budget raises abi_serialization_error.
struct abi_serialization_limits {
   // Maximum nesting depth, including type modifiers and alias resolution.
   std::size_t max_recursion_depth = 32;
   // Elapsed time budget measured on the steady clock and checked during traversal.
   std::chrono::microseconds max_serialization_time{1'000'000};
   // Maximum byte count of a binary input, encoded result or action payload.
   std::size_t max_binary_bytes = 8U << 20U;
   // Byte limit for an individual string, byte sequence or metadata text field.
   std::size_t max_string_bytes = 1U << 20U;
   // Element limit for each array, authorization list or transaction action list.
   std::size_t max_container_elements = 1U << 20U;
   // Combined byte limit for metadata text supplied with the ABI.
   std::size_t max_metadata_bytes = 1U << 20U;
   // Maximum number of metadata entries, including named enum values.
   std::size_t max_metadata_entries = 1U << 16U;
   // Cumulative element limit across all fixed and dynamic arrays in one traversal.
   std::size_t max_total_container_elements = std::numeric_limits<std::size_t>::max();
};

// Exact mode requires matching JSON scalar kinds and representable numeric values.
enum class abi_json_scalar_policy : std::uint8_t { compatible = 0, exact = 1 };

// The caller supplies an account lookup. An empty result means no ABI is available.
using abi_resolver = std::function<std::optional<protocol::abi_def>(protocol::account_name)>;

/**
 * Encode one value using compatible scalar conversions. The caller supplies the ABI and root type.
 * All conversion overloads report invalid inputs and exhausted budgets through abi_serialization_error.
 */
[[nodiscard]] protocol::bytes abi_json_to_bin(const protocol::abi_def& abi, std::string_view type,
                                              const forge::variant& value, abi_serialization_limits limits = {});

// Apply the requested scalar policy while preserving the ABI field order and binary layout.
[[nodiscard]] protocol::bytes abi_json_to_bin(const protocol::abi_def& abi, std::string_view type,
                                              const forge::variant& value, abi_serialization_limits limits,
                                              abi_json_scalar_policy policy);

// Decode exactly one value of the requested type. Trailing bytes fail the conversion.
[[nodiscard]] forge::variant abi_bin_to_json(const protocol::abi_def& abi, std::string_view type,
                                             std::span<const std::uint8_t> binary,
                                             abi_serialization_limits limits = {});

// Validate metadata against the ABI and encode named enum values with compatible scalar conversions.
[[nodiscard]] protocol::bytes abi_json_to_bin(const protocol::abi_def& abi, const protocol::abi_metadata& metadata,
                                              std::string_view type, const forge::variant& value,
                                              abi_serialization_limits limits = {});

// Validate metadata and apply the requested scalar policy to the supplied value.
[[nodiscard]] protocol::bytes abi_json_to_bin(const protocol::abi_def& abi, const protocol::abi_metadata& metadata,
                                              std::string_view type, const forge::variant& value,
                                              abi_serialization_limits limits, abi_json_scalar_policy policy);

// Decode a complete payload using validated metadata for named enum values and JSON aliases.
[[nodiscard]] forge::variant abi_bin_to_json(const protocol::abi_def& abi, const protocol::abi_metadata& metadata,
                                             std::string_view type, std::span<const std::uint8_t> binary,
                                             abi_serialization_limits limits = {});

/**
 * Resolve the account ABI synchronously and always retain the original payload as hex_data.
 * Missing definitions and ordinary decode failures leave data in hex. Lookup errors and resource
 * exhaustion propagate as abi_serialization_error.
 */
[[nodiscard]] forge::variant action_to_variant(const protocol::action& action, const abi_resolver& resolve,
                                               abi_serialization_limits limits = {});

/**
 * Check both action lists before invoking the resolver, then project each action with its own budget.
 * Unsupported, duplicate or malformed transaction extensions raise abi_serialization_error.
 */
[[nodiscard]] forge::variant transaction_to_variant(const protocol::transaction& transaction,
                                                    const abi_resolver& resolve, abi_serialization_limits limits = {});

} // namespace forge::chain::api
