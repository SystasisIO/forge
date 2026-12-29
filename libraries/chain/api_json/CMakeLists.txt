add_library(forge_chain_api_json STATIC abi.cpp)
forge_target_modules_at(forge_chain_api_json chain/api)
target_include_directories(forge_chain_api_json PUBLIC ${FORGE_PUBLIC_INCLUDE_DIRS})
target_link_libraries(
   forge_chain_api_json
   PUBLIC
      forge_chain_protocol
      forge_exceptions
      forge_variant
   PRIVATE
      forge_codec_hex
      forge_codec_json
      forge_crypto_asymmetric
      forge_crypto_digest
      forge_raw
      forge_schema
)
