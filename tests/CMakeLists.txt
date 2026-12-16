include("${CMAKE_CURRENT_LIST_DIR}/crypto_exchange.cmake")
find_package(Python3 REQUIRED COMPONENTS Interpreter)
include("${CMAKE_CURRENT_LIST_DIR}/expression.cmake")

if(TARGET forge_db_mdbx)
   add_subdirectory(api_chain)
endif()

add_executable(test_forge_auth_attestation unit/main.cpp test_auth_attestation.cpp)
target_link_libraries(test_forge_auth_attestation PRIVATE
   forge_auth_attestation forge_codec_json forge_variant Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_attestation COMMAND test_forge_auth_attestation)

add_executable(test_forge_api_attestation unit/main.cpp test_api_attestation.cpp)
target_link_libraries(test_forge_api_attestation PRIVATE
   forge_auth_api forge_api_core forge_codec_json Boost::included_unit_test_framework)
add_test(NAME test_forge_api_attestation COMMAND test_forge_api_attestation)

add_executable(test_forge_schema_attestation unit/main.cpp test_schema_attestation.cpp)
target_link_libraries(test_forge_schema_attestation PRIVATE
   forge_schema forge_variant forge_codec_json forge_api_http Boost::included_unit_test_framework)
add_test(NAME test_forge_schema_attestation COMMAND test_forge_schema_attestation)

add_executable(test_forge_json_strict unit/main.cpp test_json_strict.cpp)
target_link_libraries(test_forge_json_strict PRIVATE
   forge_codec_json forge_variant Boost::included_unit_test_framework)
add_test(NAME test_forge_json_strict COMMAND test_forge_json_strict)

if(TARGET forge_crypto_jose)
   add_executable(test_forge_crypto_jose unit/main.cpp test_crypto_jose.cpp)
   target_link_libraries(test_forge_crypto_jose PRIVATE
      forge_crypto_jose forge_codec_base64 forge_codec_hex forge_codec_json
      Boost::included_unit_test_framework)
   add_test(NAME test_forge_crypto_jose COMMAND test_forge_crypto_jose)
   add_executable(test_forge_attestation_policy unit/main.cpp attestation_boundary/policy_tests.cpp)
   target_link_libraries(test_forge_attestation_policy PRIVATE
      forge_crypto_jose forge_auth_attestation forge_codec_json forge_codec_base64 forge_codec_hex
      forge_schema forge_variant Boost::included_unit_test_framework)
   add_test(NAME test_forge_attestation_policy COMMAND test_forge_attestation_policy)
   add_executable(forge_attestation_interop attestation_interop/driver.cpp)
   target_link_libraries(forge_attestation_interop PRIVATE
      forge_crypto_jose forge_auth_attestation forge_codec_json forge_codec_base64 forge_codec_hex)
   add_test(NAME test_forge_attestation_emit COMMAND forge_attestation_interop
      emit "${CMAKE_CURRENT_BINARY_DIR}/attestation-emit-smoke")
   add_test(NAME test_forge_attestation_schema_export COMMAND forge_attestation_interop
      schema "${CMAKE_CURRENT_BINARY_DIR}/attestation-schema-smoke")
   add_executable(forge_attestation_benchmark attestation_boundary/benchmark.cpp)
   target_link_libraries(forge_attestation_benchmark PRIVATE
      forge_asio forge_crypto_jose forge_auth_attestation forge_codec_json forge_codec_hex forge_variant)
endif()

add_executable(test_forge_swarm_core
   swarm_core/main.cpp
   swarm_core/descriptor_tests.cpp
   swarm_core/merkle_tests.cpp
   swarm_core/checkpoint_tests.cpp
   swarm_core/transfer_tests.cpp
)
target_link_libraries(test_forge_swarm_core PRIVATE forge_swarm_core Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_core COMMAND test_forge_swarm_core)
set_tests_properties(test_forge_swarm_core PROPERTIES TIMEOUT 60)

add_executable(test_forge_swarm_protocol
   swarm_protocol/main.cpp
   swarm_protocol/metadata_tests.cpp
   swarm_protocol/message_tests.cpp
)
target_link_libraries(test_forge_swarm_protocol PRIVATE forge_swarm_protocol forge_codec_hex Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_protocol COMMAND test_forge_swarm_protocol)
set_tests_properties(test_forge_swarm_protocol PROPERTIES TIMEOUT 120)

add_executable(test_forge_swarm_conversion
   swarm_conversion/main.cpp
   swarm_conversion/conversion_tests.cpp
)
target_link_libraries(test_forge_swarm_conversion PRIVATE forge_swarm_conversion Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_conversion COMMAND test_forge_swarm_conversion)
set_tests_properties(test_forge_swarm_conversion PROPERTIES TIMEOUT 60)

add_executable(test_forge_swarm_api unit/main.cpp swarm_api/peer_tests.cpp)
target_link_libraries(test_forge_swarm_api PRIVATE forge_swarm_api forge_api_transport forge_api_stream forge_net_tcp
   forge_asio forge_raw Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_api COMMAND test_forge_swarm_api)
set_tests_properties(test_forge_swarm_api PROPERTIES TIMEOUT 90)
add_executable(test_forge_swarm_runtime
   swarm_runtime/main.cpp
   swarm_runtime/quota_tests.cpp
   swarm_runtime/runtime_tests.cpp
)
target_link_libraries(test_forge_swarm_runtime PRIVATE
   forge_swarm_runtime forge_swarm_storage Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_runtime COMMAND test_forge_swarm_runtime)
set_tests_properties(test_forge_swarm_runtime PROPERTIES TIMEOUT 120)
add_executable(test_forge_swarm_runtime_integration unit/main.cpp swarm_runtime_integration/transfer_tests.cpp)
target_link_libraries(test_forge_swarm_runtime_integration PRIVATE
   forge_swarm_runtime forge_swarm_storage forge_api_transport forge_api_stream forge_net_tcp
   Boost::included_unit_test_framework)
add_test(NAME test_forge_swarm_runtime_integration COMMAND test_forge_swarm_runtime_integration)
set_tests_properties(test_forge_swarm_runtime_integration PROPERTIES TIMEOUT 120)
add_subdirectory(swarm_plugin)
add_test(NAME test_forge_package_dependency_boundary
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/package_dependency_boundary_tests.py)
set_tests_properties(test_forge_package_dependency_boundary PROPERTIES TIMEOUT 60)

add_executable(test_forge_swarm_allocation swarm_core/allocation_probe.cpp)
target_link_libraries(test_forge_swarm_allocation PRIVATE forge_swarm_core)
add_test(NAME test_forge_swarm_allocation COMMAND test_forge_swarm_allocation)
set_tests_properties(test_forge_swarm_allocation PROPERTIES TIMEOUT 30)

add_executable(test_forge_swarm_storage
   swarm_storage/main.cpp
   swarm_storage/file_store_tests.cpp
   swarm_storage/io_faults.cpp
   swarm_storage/fault_tests.cpp
   swarm_storage/concurrency_tests.cpp
)
target_link_libraries(test_forge_swarm_storage PRIVATE forge_swarm_storage Boost::included_unit_test_framework ${CMAKE_DL_LIBS})
add_test(NAME test_forge_swarm_storage COMMAND test_forge_swarm_storage)
set_tests_properties(test_forge_swarm_storage PROPERTIES TIMEOUT 180)

add_executable(test_forge_swarm_metadata swarm_storage/main.cpp swarm_storage/catalog_tests.cpp)
if(TARGET forge_db_mdbx OR TARGET forge_db_rocksdb)
   target_sources(test_forge_swarm_metadata PRIVATE swarm_storage/metadata_crash_tests.cpp)
   add_executable(forge_swarm_metadata_crash_helper swarm_storage/metadata_crash_helper.cpp)
   target_link_libraries(forge_swarm_metadata_crash_helper PRIVATE forge_swarm_storage)
   target_compile_definitions(test_forge_swarm_metadata PRIVATE FORGE_SWARM_METADATA_CRASH_HELPER="$<TARGET_FILE:forge_swarm_metadata_crash_helper>")
   add_dependencies(test_forge_swarm_metadata forge_swarm_metadata_crash_helper)
endif()
target_link_libraries(test_forge_swarm_metadata PRIVATE forge_swarm_storage Boost::included_unit_test_framework)
if(TARGET forge_db_mdbx)
   target_link_libraries(test_forge_swarm_metadata PRIVATE forge_db_mdbx)
   target_compile_definitions(test_forge_swarm_metadata PRIVATE FORGE_TEST_HAS_MDBX)
   target_link_libraries(forge_swarm_metadata_crash_helper PRIVATE forge_db_mdbx)
   target_compile_definitions(forge_swarm_metadata_crash_helper PRIVATE FORGE_TEST_HAS_MDBX)
endif()
if(TARGET forge_db_rocksdb)
   target_link_libraries(test_forge_swarm_metadata PRIVATE forge_db_rocksdb)
   target_compile_definitions(test_forge_swarm_metadata PRIVATE FORGE_TEST_HAS_ROCKSDB)
   target_link_libraries(forge_swarm_metadata_crash_helper PRIVATE forge_db_rocksdb)
   target_compile_definitions(forge_swarm_metadata_crash_helper PRIVATE FORGE_TEST_HAS_ROCKSDB)
endif()
add_test(NAME test_forge_swarm_metadata COMMAND test_forge_swarm_metadata)
set_tests_properties(test_forge_swarm_metadata PROPERTIES TIMEOUT 180)

set(FORGE_SWARM_LIBTORRENT_DONOR_ROOT "" CACHE PATH "Pinned libtorrent source used only by Swarm algorithm acceptance")
if(FORGE_SWARM_LIBTORRENT_DONOR_ROOT)
   execute_process(
      COMMAND git -C "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}" rev-parse HEAD
      OUTPUT_VARIABLE _swarm_donor_sha OUTPUT_STRIP_TRAILING_WHITESPACE
      RESULT_VARIABLE _swarm_donor_status
   )
   if(NOT _swarm_donor_status EQUAL 0 OR NOT _swarm_donor_sha STREQUAL "b4e9e2471e7abce2a58585a7d7fbc4e8d1edc47e")
      message(FATAL_ERROR "Swarm donor probe requires libtorrent b4e9e2471e7abce2a58585a7d7fbc4e8d1edc47e")
   endif()
   execute_process(
      COMMAND git -C "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}" diff --quiet HEAD -- include src
      RESULT_VARIABLE _swarm_donor_dirty
   )
   if(NOT _swarm_donor_dirty EQUAL 0)
      message(FATAL_ERROR "Swarm donor probe requires unchanged libtorrent source and headers")
   endif()
   add_executable(test_forge_swarm_libtorrent
      swarm_core/libtorrent_probe.cpp
      swarm_core/libtorrent_picker_probe.cpp
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/piece_picker.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/performance_counters.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/random.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/error_code.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/string_util.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/parse_url.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/cpuid.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/merkle.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/hasher.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/sha1.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/sha256.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/sha1_hash.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/hex.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/bitfield.cpp"
      "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/src/ffs.cpp"
   )
   target_include_directories(test_forge_swarm_libtorrent PRIVATE "${FORGE_SWARM_LIBTORRENT_DONOR_ROOT}/include")
   target_compile_definitions(test_forge_swarm_libtorrent PRIVATE TORRENT_STATIC_LINK)
   target_link_libraries(test_forge_swarm_libtorrent PRIVATE forge_swarm_core Boost::headers)
   add_test(NAME test_forge_swarm_libtorrent COMMAND test_forge_swarm_libtorrent)
   set_tests_properties(test_forge_swarm_libtorrent PROPERTIES TIMEOUT 60)
endif()

if(FORGE_ENABLE_S3)
   add_subdirectory(net_s3)
endif()

set(FORGE_VM_WASM_INTERPRET_DONOR_ROOT "" CACHE PATH "Pinned EOS VM checkout used to verify the native interpreter test port")
add_subdirectory(vm_wasm)
add_subdirectory(vm_wasm_execution)
if(TARGET forge_vm_wasm_optimizing)
   add_subdirectory(vm_wasm_optimizing)
endif()
add_subdirectory(api_wasm)

set(FORGE_STRUCTURE_CHECK ${CMAKE_CURRENT_SOURCE_DIR}/structure/check_structure.py)
add_custom_target(
   test_forge_structure
   COMMAND ${Python3_EXECUTABLE} ${FORGE_STRUCTURE_CHECK} ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)
add_test(
   NAME test_forge_structure
   COMMAND ${Python3_EXECUTABLE} ${FORGE_STRUCTURE_CHECK} ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_net_plugin_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/net_plugins_tests.py
)
add_test(
   NAME test_forge_crypto_family_rules
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/crypto_family_tests.py
)
add_test(
   NAME test_forge_swarm_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/swarm_boundaries_tests.py
)
add_test(
   NAME test_forge_app_lifecycle_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/app_lifecycle_tests.py
)
add_test(
   NAME test_forge_plugin_impl_ownership_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/plugin_impl_ownership_tests.py
)
add_test(
   NAME test_forge_vm_wasm_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/vm_wasm_tests.py
)
add_test(
   NAME test_forge_wasm_family_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/structure/wasm_family_tests.py
)
add_test(
   NAME test_forge_contract_sdk_cmake_runtime_policy
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_CONTRACT_RUNTIME_POLICY=${CMAKE_SOURCE_DIR}/guest/cmake/ContractSDKRuntimeDependencies.cmake
      -P ${CMAKE_SOURCE_DIR}/guest/tests/tooling/check_runtime_bundle_policy.cmake
)
add_test(
   NAME test_forge_contract_sdk_relocation_runtime_policy
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/guest/tests/tooling/test_runtime_bundle_policy.py
)
add_test(
   NAME test_forge_contract_sdk_dependencies
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_CONTRACT_SDK_CMAKE=${CMAKE_SOURCE_DIR}/guest/CMakeLists.txt
      -P ${CMAKE_SOURCE_DIR}/guest/tests/tooling/check_sdk_dependencies.cmake
)
add_test(
   NAME test_forge_contract_sdk_guest_runtime_archive
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_CONTRACT_STAGE_SYSROOT=${CMAKE_SOURCE_DIR}/guest/cmake/stage_sysroot.cmake
      -DFORGE_CONTRACT_SDK_CMAKE=${CMAKE_SOURCE_DIR}/guest/CMakeLists.txt
      -DFORGE_CONTRACT_LIBRARIES_CMAKE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractLibraries.cmake
      -DFORGE_CONTRACT_BUILD_CMAKE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractBuild.cmake
      -DFORGE_CONTRACT_FOUNDATION_CMAKE=${CMAKE_SOURCE_DIR}/guest/cmake/foundation-build/CMakeLists.txt
      -DFORGE_CONTRACT_CONFIG_TEMPLATE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractConfig.cmake.in
      -DFORGE_CONTRACT_GUEST_COMPONENTS=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractGuestComponents.cmake
      -P ${CMAKE_SOURCE_DIR}/guest/tests/tooling/check_guest_runtime_archive.cmake
)
add_test(
   NAME test_forge_contract_sdk_package_prefix
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_CONTRACT_CONFIG_TEMPLATE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractConfig.cmake.in
      -DFORGE_CONTRACT_PATHS_TEMPLATE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractPaths.cmake.in
      -DFORGE_CONTRACT_TOOLCHAIN_TEMPLATE=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractToolchain.cmake.in
      -DFORGE_CONTRACT_FUNCTIONS=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractFunctions.cmake
      -DFORGE_CONTRACT_LIBRARIES=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractLibraries.cmake
      -DFORGE_CONTRACT_BUILD=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractBuild.cmake
      -DFORGE_CONTRACT_GUEST_COMPONENTS=${CMAKE_SOURCE_DIR}/guest/cmake/ForgeContractGuestComponents.cmake
      -DFORGE_CONTRACT_TEST_ROOT=${CMAKE_BINARY_DIR}/tests/contract-package-prefix
      -P ${CMAKE_SOURCE_DIR}/guest/tests/tooling/check_package_prefix.cmake
)
add_test(
   NAME test_forge_contract_sdk_developer_toolchain
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_CONTRACT_TOOLCHAIN_SELECTOR=${CMAKE_SOURCE_DIR}/guest/cmake/select_developer_toolchain.cmake
      -DFORGE_CONTRACT_TEST_ROOT=${CMAKE_BINARY_DIR}/tests/contract-developer-toolchain
      -P ${CMAKE_SOURCE_DIR}/guest/tests/tooling/check_developer_toolchain.cmake
)
get_property(_forge_test_generator_is_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
set(_forge_vendor_compile_policy_configuration_options)
if(_forge_test_generator_is_multi_config)
   list(APPEND _forge_vendor_compile_policy_configuration_options --multi-config)
endif()

add_test(
   NAME test_forge_vendor_compile_policy
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/tests/vendor_compile_policy/check_compile_policy.py
      --cmake ${CMAKE_COMMAND}
      --source ${CMAKE_SOURCE_DIR}/tests/vendor_compile_policy
      --binary ${CMAKE_BINARY_DIR}/tests/vendor-compile-policy
      --forge-source ${CMAKE_SOURCE_DIR}
      --generator ${CMAKE_GENERATOR}
      ${_forge_vendor_compile_policy_configuration_options}
      --c-compiler ${CMAKE_C_COMPILER}
      --cxx-compiler ${CMAKE_CXX_COMPILER}
)
add_test(
   NAME test_forge_vendor_compile_policy_multi_config
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_SOURCE_DIR}/tests/vendor_compile_policy/check_compile_policy.py
      --cmake ${CMAKE_COMMAND}
      --source ${CMAKE_SOURCE_DIR}/tests/vendor_compile_policy
      --binary ${CMAKE_BINARY_DIR}/tests/vendor-compile-policy-multi-config
      --forge-source ${CMAKE_SOURCE_DIR}
      --generator "Ninja Multi-Config"
      --multi-config
      --c-compiler ${CMAKE_C_COMPILER}
      --cxx-compiler ${CMAKE_CXX_COMPILER}
)

add_executable(
   test_forge
   unit/main.cpp
   core/test_escape_str.cpp
   variant/test_static_variant.cpp
   variant/test_variant.cpp
   variant/test_variant_dynamic_bitset.cpp
   variant/test_variant_estimated_size.cpp
   raw/test_raw.cpp
   json/test_json.cpp
   json/document_tests.cpp
   crypto/test_base32.cpp
   crypto/test_blake2.cpp
   crypto/test_bls_legacy.cpp
   crypto/test_contract_primitives.cpp
   crypto/test_cypher_suites.cpp
   crypto/test_hash_functions.cpp
   crypto/test_secp256k1_recover.cpp
   crypto/test_modular_arithmetic.cpp
   crypto/test_symmetric.cpp
   crypto/test_webauthn.cpp
)
target_sources(
   test_forge
   PRIVATE
      FILE_SET CXX_MODULES
      FILES json/exact_types.cppm
)

target_link_libraries(test_forge forge Boost::included_unit_test_framework)
target_include_directories(test_forge PRIVATE ${CMAKE_SOURCE_DIR}/libraries/crypto/symmetric)
add_test(NAME test_forge COMMAND test_forge WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_chrono unit/main.cpp chrono/test_chrono.cpp)
target_link_libraries(test_forge_chrono forge_chrono Boost::included_unit_test_framework)
add_test(NAME test_forge_chrono COMMAND test_forge_chrono WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_variant
   unit/main.cpp
   variant/diagnostic_tests.cpp
   variant/test_static_variant.cpp
   variant/test_variant.cpp
   variant/test_variant_dynamic_bitset.cpp
   variant/test_variant_estimated_size.cpp
)
target_link_libraries(
   test_forge_variant
   forge_codec_base64
   forge_variant
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_variant COMMAND test_forge_variant WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_exceptions
   unit/main.cpp
   exceptions/exception_tests.cpp
)
target_link_libraries(test_forge_exceptions forge_exceptions Boost::included_unit_test_framework)
add_test(NAME test_forge_exceptions COMMAND test_forge_exceptions WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_log
   unit/main.cpp
   log/log_tests.cpp
   log/log_disabled_tests.cpp
   log/concurrency_tests.cpp
   log/async_tests.cpp
)
target_link_libraries(test_forge_log forge_log Boost::included_unit_test_framework)
add_executable(test_forge_log_shutdown log/shutdown_helper.cpp)
target_link_libraries(test_forge_log_shutdown forge_log)
add_dependencies(test_forge_log test_forge_log_shutdown)
add_test(NAME test_forge_log_shutdown
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/log/check_shutdown.py
      $<TARGET_FILE:test_forge_log_shutdown>
)
set_tests_properties(test_forge_log_shutdown PROPERTIES TIMEOUT 15)
add_test(NAME test_forge_log COMMAND test_forge_log WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_log PROPERTIES TIMEOUT 60)

add_executable(test_forge_log_configured_delivery log/configured_delivery_helper.cpp)
target_link_libraries(test_forge_log_configured_delivery PRIVATE forge_log forge_net_http forge_asio)
add_test(NAME test_forge_log_configured_delivery
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/log/check_configured_delivery.py
      $<TARGET_FILE:test_forge_log_configured_delivery>)
set_tests_properties(test_forge_log_configured_delivery PROPERTIES TIMEOUT 65)

add_executable(test_forge_log_configuration_lifecycle unit/main.cpp log/configuration_lifecycle_tests.cpp)
target_link_libraries(test_forge_log_configuration_lifecycle PRIVATE forge_log Boost::included_unit_test_framework)
add_test(NAME test_forge_log_configuration_lifecycle COMMAND test_forge_log_configuration_lifecycle)
set_tests_properties(test_forge_log_configuration_lifecycle PROPERTIES TIMEOUT 35)

add_executable(
   test_forge_otlp
   unit/main.cpp
   otlp/otlp_tests.cpp
   otlp/concurrency_tests.cpp
   otlp/controlled_collector.cpp
)
target_link_libraries(test_forge_otlp forge_otlp Boost::included_unit_test_framework)
add_executable(forge_otlp_crash_helper otlp/crash_helper.cpp)
target_link_libraries(forge_otlp_crash_helper forge_otlp)
add_dependencies(test_forge_otlp forge_otlp_crash_helper)
target_compile_definitions(test_forge_otlp PRIVATE FORGE_OTLP_CRASH_HELPER="$<TARGET_FILE:forge_otlp_crash_helper>")
add_test(NAME test_forge_otlp COMMAND test_forge_otlp WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_otlp PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_codec_json
   unit/main.cpp
   json/test_json.cpp
   json/document_tests.cpp
)
target_sources(
   test_forge_codec_json
   PRIVATE
      FILE_SET CXX_MODULES
      FILES json/exact_types.cppm
)
target_link_libraries(test_forge_codec_json
   forge_codec_json forge_chain_protocol forge_crypto_digest forge_raw
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_codec_json COMMAND test_forge_codec_json WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_http_sse unit/main.cpp http/sse_tests.cpp)
target_link_libraries(test_forge_http_sse PRIVATE forge_net_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_sse COMMAND test_forge_http_sse)

add_executable(test_forge_http_wire unit/main.cpp http/wire_tests.cpp)
target_link_libraries(test_forge_http_wire PRIVATE forge_net_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_wire COMMAND test_forge_http_wire)

foreach(_codec IN ITEMS base64 base58 hex)
   add_executable(test_forge_codec_${_codec} unit/main.cpp codec/${_codec}_tests.cpp)
   target_link_libraries(test_forge_codec_${_codec} forge_codec_${_codec} Boost::included_unit_test_framework)
   add_test(
      NAME test_forge_codec_${_codec}
      COMMAND test_forge_codec_${_codec}
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
   )
endforeach()

add_executable(
   test_forge_raw
   unit/main.cpp
   raw/test_raw.cpp
)
target_link_libraries(
   test_forge_raw
   forge_api_core_values
   forge_codec_hex
   forge_crypto_digest
   forge_net_http_values
   forge_raw
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_raw COMMAND test_forge_raw WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_wire_values_codec_only
   unit/main.cpp
   api/wire_values_baseline_tests.cpp
)
target_link_libraries(test_forge_wire_values_codec_only
   forge_api_core_values forge_raw forge_codec_hex Boost::included_unit_test_framework
)
add_test(NAME test_forge_wire_values_codec_only
   COMMAND test_forge_wire_values_codec_only
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(test_forge_openapi_wire_baseline
   unit/main.cpp
   api/openapi_wire_baseline_tests.cpp
)
target_link_libraries(test_forge_openapi_wire_baseline
   forge_api_http forge_codec_json Boost::included_unit_test_framework
)
add_test(NAME test_forge_openapi_wire_baseline
   COMMAND test_forge_openapi_wire_baseline
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(test_forge_openapi_parity_fixture api/openapi_parity.cpp)
target_link_libraries(test_forge_openapi_parity_fixture PRIVATE forge_api_http forge_codec_json)
set(FORGE_OPENAPI_PARITY_PYTHON "" CACHE FILEPATH
   "Python with pinned OpenAPI qualification dependencies (optional; never auto-installed)")
if(FORGE_OPENAPI_PARITY_PYTHON)
   add_test(NAME test_forge_openapi_python_harness
      COMMAND ${FORGE_OPENAPI_PARITY_PYTHON} -B -m unittest discover
         -s ${CMAKE_CURRENT_SOURCE_DIR}/api/openapi_python -p test_*.py
   )
   add_test(NAME test_forge_openapi_python_parity
      COMMAND ${FORGE_OPENAPI_PARITY_PYTHON} -B
         ${CMAKE_CURRENT_SOURCE_DIR}/api/openapi_python/qualify.py
         --fixture $<TARGET_FILE:test_forge_openapi_parity_fixture>
         --work-dir ${CMAKE_BINARY_DIR}/openapi-python-parity
   )
   set_tests_properties(test_forge_openapi_python_parity PROPERTIES
      TIMEOUT 180 FIXTURES_SETUP forge_openapi_generated_models)
   set_tests_properties(test_forge_openapi_python_harness PROPERTIES
      TIMEOUT 120 FIXTURES_REQUIRED forge_openapi_generated_models
      ENVIRONMENT "FORGE_OPENAPI_TEST_ARTIFACTS=${CMAKE_BINARY_DIR}/openapi-python-parity")
endif()

add_executable(
   test_forge_db_ids
   unit/main.cpp
   db_ids/db_ids_tests.cpp
)
target_link_libraries(test_forge_db_ids forge_db_ids forge Boost::included_unit_test_framework)
add_test(NAME test_forge_db_ids COMMAND test_forge_db_ids WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_chain_core
   unit/main.cpp
   chain_core/merkle_tests.cpp
)
target_link_libraries(test_forge_chain_core forge_chain_core forge Boost::included_unit_test_framework)
add_test(NAME test_forge_chain_core COMMAND test_forge_chain_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_chain_protocol
   unit/main.cpp
   chain_protocol/producer_schedule_tests.cpp
   chain_protocol/protocol_tests.cpp
)
target_link_libraries(
   test_forge_chain_protocol
   forge_chain_protocol
   forge_codec_json
   forge
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_chain_protocol COMMAND test_forge_chain_protocol WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_chain_protocol_query
   unit/main.cpp
   chain_protocol/query_tests.cpp
)
target_link_libraries(
   test_forge_chain_protocol_query
   forge_chain_protocol
   forge_codec_json
   Boost::included_unit_test_framework
)
add_test(
   NAME test_forge_chain_protocol_query
   COMMAND test_forge_chain_protocol_query
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_chain_transaction
   unit/main.cpp
   chain_transaction/transaction_tests.cpp
)
target_link_libraries(
   test_forge_chain_transaction
   forge_asio
   forge_chain_transaction
   forge_codec_hex
   forge_raw
   Boost::included_unit_test_framework
)
add_test(
   NAME test_forge_chain_transaction
   COMMAND test_forge_chain_transaction
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_chain_api
   unit/main.cpp
   chain_api/abi_tests.cpp
   chain_api/json_document_tests.cpp
   chain_api/chain_api_tests.cpp
)
target_link_libraries(
   test_forge_chain_api
   forge_codec_json
   forge_chain_api
   forge_api_http
   forge_codec_xml
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_chain_api COMMAND test_forge_chain_api WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(FORGE_ENABLE_TOOLING)
   add_executable(test_forge_abi_metadata_artifact chain_api/abi_metadata_artifact.cpp)
   target_link_libraries(test_forge_abi_metadata_artifact forge_chain_api forge_codec_json)
endif()

add_executable(
   test_forge_chain_portable_verified_client
   unit/main.cpp
   chain_api/portable_verified_client_tests.cpp
   chain_api/contract_commitment_compatibility_tests.cpp
)
target_link_libraries(
   test_forge_chain_portable_verified_client
   forge_chain_api
   forge_codec_hex
   forge_db_authenticated
   forge_raw
   Boost::included_unit_test_framework
)
add_test(
   NAME test_forge_chain_portable_verified_client
   COMMAND test_forge_chain_portable_verified_client
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)
add_test(
   NAME test_forge_chain_api_spring_manifest
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/chain_api/check_spring_api_manifest.py
      ${CMAKE_SOURCE_DIR}
      --manifest-only
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
set_tests_properties(test_forge_chain_api_spring_manifest PROPERTIES SKIP_RETURN_CODE 125)
add_test(
   NAME test_forge_chain_api_typed_state_surface
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/chain_api/check_typed_state_surface.py
      ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_chain_api_portable_verified_client
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/chain_api/check_portable_verified_client.py
      ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_chain_api_typed_control_surfaces
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/chain_api/check_typed_control_surfaces.py
      ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)

add_executable(
   test_forge_plugins_net_http_server
   unit/main.cpp
   http_server_auth/bearer_auth_tests.cpp
   http_server_auth/invocation_tests.cpp
   http_server_auth/routes_tests.cpp
)
target_link_libraries(
   test_forge_plugins_net_http_server
   forge_plugins_net_http_server
   Boost::included_unit_test_framework
)
add_test(
   NAME test_forge_plugins_net_http_server
   COMMAND test_forge_plugins_net_http_server
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_http_server_lifecycle
   unit/main.cpp
   plugins/http_server_tests.cpp
   plugins/config_assertions.cpp
   quic_p2p/libp2p_identity_fixture.cpp
)
target_link_libraries(test_forge_http_server_lifecycle PRIVATE
   forge_plugins_net_http_server forge_plugins_crypto_secrets forge_net_p2p
   forge_log Boost::included_unit_test_framework OpenSSL::SSL)
add_test(NAME test_forge_http_server_lifecycle COMMAND test_forge_http_server_lifecycle
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_http_server_lifecycle PROPERTIES TIMEOUT 180)

add_executable(test_forge_http_server_observability
   unit/main.cpp
   http/server_observability_tests.cpp)
target_link_libraries(test_forge_http_server_observability PRIVATE
   forge_net_http forge_log Boost::included_unit_test_framework)
add_test(NAME test_forge_http_server_observability COMMAND test_forge_http_server_observability
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_http_server_observability PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_plugins_descriptor_surfaces
   package_plugins_descriptor_surfaces/main.cpp
)
target_link_libraries(
   test_forge_plugins_descriptor_surfaces PRIVATE
      forge_plugins_crypto_secrets
      forge_plugins_crypto_wallet
      forge_plugins_chain_signer
      forge_plugins_db_store
      forge_plugins_log_otlp
      forge_plugins_net_http_server
      forge_plugins_net_p2p_node
      forge_plugins_net_p2p_resolver
)
add_test(
   NAME test_forge_plugins_descriptor_surfaces
   COMMAND test_forge_plugins_descriptor_surfaces
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_chain_quorum
   unit/main.cpp
   chain_quorum/quorum_tests.cpp
)
target_link_libraries(test_forge_chain_quorum forge_chain_quorum forge Boost::included_unit_test_framework)
add_test(NAME test_forge_chain_quorum COMMAND test_forge_chain_quorum WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_chain_fork
   unit/main.cpp
   chain_fork/fork_tests.cpp
)
target_link_libraries(test_forge_chain_fork forge_chain_fork forge Boost::included_unit_test_framework)
add_test(NAME test_forge_chain_fork COMMAND test_forge_chain_fork WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_chain_savanna
   unit/main.cpp
   chain_savanna/savanna_tests.cpp
   chain_savanna/hardening_tests.cpp
)
target_link_libraries(
   test_forge_chain_savanna
   forge_chain_savanna
   forge_raw
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_chain_savanna COMMAND test_forge_chain_savanna WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(FORGE_ENABLE_TOOLING)
   add_executable(
      test_forge_tooling
      unit/main.cpp
      tooling/contract_tests.cpp
      tooling/validation_tests.cpp
   )
   target_link_libraries(
      test_forge_tooling
      forge_tooling_abi
      forge_tooling_attributes
      forge_tooling_validation
      forge_tooling_manifest
      Boost::included_unit_test_framework
   )
   add_test(NAME test_forge_tooling COMMAND test_forge_tooling WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

add_executable(
   test_forge_db_core
   unit/main.cpp
   db_core/db_tests.cpp
)
target_link_libraries(test_forge_db_core forge_db_core forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_db_core COMMAND test_forge_db_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_compression
   unit/main.cpp
   compression/zlib_tests.cpp
)
target_link_libraries(test_forge_compression forge_compression forge Boost::included_unit_test_framework)
add_test(NAME test_forge_compression COMMAND test_forge_compression WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_db_object
   unit/main.cpp
   db_object/db_object_tests.cpp
)
target_link_libraries(test_forge_db_object forge_db_object forge_chain_protocol Boost::included_unit_test_framework)
target_compile_definitions(test_forge_db_object PRIVATE FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>)
if(FORGE_HAS_ROCKSDB)
   target_link_libraries(test_forge_db_object forge_db_rocksdb)
endif()

if(FORGE_HAS_MDBX)
   add_executable(
      test_forge_db_mdbx
      unit/main.cpp
      db_mdbx/mdbx_crash_tests.cpp
      db_mdbx/mdbx_tests.cpp
      db_mdbx/mdbx_layers_tests.cpp
      db_mdbx/logging_tests.cpp
      db_mdbx/native_diagnostics_tests.cpp
      auth/auth_mdbx_integration_tests.cpp
   )
   add_executable(
      forge_db_mdbx_crash_helper
      db_mdbx/mdbx_crash_helper.cpp
   )
   target_link_libraries(forge_db_mdbx_crash_helper forge_db_mdbx)
   add_dependencies(test_forge_db_mdbx forge_db_mdbx_crash_helper)
   target_compile_definitions(
      test_forge_db_mdbx PRIVATE
      FORGE_DB_MDBX_CRASH_HELPER="$<TARGET_FILE:forge_db_mdbx_crash_helper>"
   )
   target_link_libraries(
      test_forge_db_mdbx
      forge_db_mdbx
      forge_db_core
      forge_db_object
      forge_db_blob
      forge_db_revision
      forge_auth_pairing
      forge_log
      mdbx-internal
      Boost::included_unit_test_framework
   )
   add_test(NAME test_forge_db_mdbx COMMAND test_forge_db_mdbx WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
   target_include_directories(test_forge_db_mdbx PRIVATE "${PROJECT_SOURCE_DIR}/vendor/libmdbx")

   add_executable(
      test_forge_db_authenticated
      unit/main.cpp
      db_authenticated/authenticated_benchmark_options_tests.cpp
      db_authenticated/authenticated_crash_tests.cpp
      db_authenticated/db_authenticated_tests.cpp
      db_authenticated/ranked_range_proof_adversarial_tests.cpp
   )
   add_executable(
      forge_db_authenticated_crash_helper
      db_authenticated/authenticated_crash_helper.cpp
   )
   target_link_libraries(
      forge_db_authenticated_crash_helper
      forge_asio
      forge_db_authenticated
      forge_db_mdbx
      forge_db_object
      forge_db_revision
   )
   add_dependencies(test_forge_db_authenticated forge_db_authenticated_crash_helper)
   target_compile_definitions(
      test_forge_db_authenticated PRIVATE
      FORGE_DB_AUTHENTICATED_CRASH_HELPER="$<TARGET_FILE:forge_db_authenticated_crash_helper>"
   )
   target_link_libraries(
      test_forge_db_authenticated
      forge_asio
      forge_db_authenticated
      forge_db_mdbx
      forge_db_object
      forge_db_revision
      Boost::included_unit_test_framework
   )
   add_test(NAME test_forge_db_authenticated COMMAND test_forge_db_authenticated WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

   add_executable(
      benchmark_forge_db_authenticated
      db_authenticated/authenticated_benchmark.cpp
   )
   target_link_libraries(
      benchmark_forge_db_authenticated
      forge_asio
      forge_db_authenticated
      forge_db_mdbx
   )
   add_test(
      NAME test_forge_db_authenticated_benchmark_cli
      COMMAND
         ${Python3_EXECUTABLE}
         ${CMAKE_CURRENT_SOURCE_DIR}/db_authenticated/check_authenticated_benchmark.py
         $<TARGET_FILE:benchmark_forge_db_authenticated>
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
   )
   set_tests_properties(
      test_forge_db_authenticated_benchmark_cli
      PROPERTIES
         LABELS "db_authenticated;benchmark;smoke"
         TIMEOUT 60
   )

   option(
      FORGE_DB_AUTHENTICATED_ENABLE_1M_PERFORMANCE_TEST
      "Register the provisional authenticated DB 1M-key performance gate"
      OFF
   )
   option(
      FORGE_DB_AUTHENTICATED_ENABLE_10M_PERFORMANCE_TEST
      "Register the provisional authenticated DB 10M-key performance gate"
      OFF
   )
   if(FORGE_DB_AUTHENTICATED_ENABLE_1M_PERFORMANCE_TEST)
      add_test(
         NAME test_forge_db_authenticated_performance_1m
         COMMAND
            $<TARGET_FILE:benchmark_forge_db_authenticated>
            --baseline 1m
            --machine-label ${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}-$<CONFIG>
      )
      set_tests_properties(
         test_forge_db_authenticated_performance_1m
         PROPERTIES
            LABELS "db_authenticated;performance;provisional"
            RESOURCE_LOCK forge_db_authenticated_performance
            RUN_SERIAL TRUE
            TIMEOUT 5400
      )
   endif()
   if(FORGE_DB_AUTHENTICATED_ENABLE_10M_PERFORMANCE_TEST)
      add_test(
         NAME test_forge_db_authenticated_performance_10m
         COMMAND
            $<TARGET_FILE:benchmark_forge_db_authenticated>
            --baseline 10m
            --machine-label ${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}-$<CONFIG>
      )
      set_tests_properties(
         test_forge_db_authenticated_performance_10m
         PROPERTIES
            LABELS "db_authenticated;performance;provisional"
            RESOURCE_LOCK forge_db_authenticated_performance
            RUN_SERIAL TRUE
            TIMEOUT 43200
      )
   endif()

   option(FORGE_DB_AUTHENTICATED_ENABLE_FUZZ_TESTS "Build authenticated proof libFuzzer target" OFF)
   if(FORGE_DB_AUTHENTICATED_ENABLE_FUZZ_TESTS)
      add_executable(forge_db_authenticated_fuzz db_authenticated/fuzz_driver.cpp)
      target_link_libraries(forge_db_authenticated_fuzz PRIVATE forge_db_authenticated)
      target_compile_options(
         forge_db_authenticated_fuzz
         PRIVATE -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer
      )
      target_link_options(forge_db_authenticated_fuzz PRIVATE -fsanitize=fuzzer,address,undefined)
   endif()

   if(FORGE_HAS_ROCKSDB)
      add_executable(
         benchmark_forge_db_backends
         db_mdbx/mdbx_rocksdb_benchmark.cpp
      )
      target_link_libraries(
         benchmark_forge_db_backends
         forge_db_mdbx
         forge_db_rocksdb
         forge_db_object
      )
   endif()
endif()

option(FORGE_DB_AUTHENTICATED_ENABLE_GO_VECTOR_TESTS "Run authenticated proof cross-language Go vectors" OFF)
if(FORGE_DB_AUTHENTICATED_ENABLE_GO_VECTOR_TESTS)
   find_program(FORGE_GO_EXECUTABLE NAMES go REQUIRED)
   add_test(
      NAME test_forge_db_authenticated_go_vectors
      COMMAND
         ${CMAKE_COMMAND} -E env GOWORK=off
         ${FORGE_GO_EXECUTABLE} test -mod=readonly ./...
      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/db_authenticated/ics23_harness
   )
   set_tests_properties(
      test_forge_db_authenticated_go_vectors
      PROPERTIES LABELS "db_authenticated;cross_language"
   )
endif()

add_test(NAME test_forge_db_object COMMAND test_forge_db_object WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_db_blob
   unit/main.cpp
   db_blob/db_blob_tests.cpp
)
target_link_libraries(test_forge_db_blob forge_db_blob forge_db_object forge_db_core Boost::included_unit_test_framework)
add_test(NAME test_forge_db_blob COMMAND test_forge_db_blob WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_db_revision
   unit/main.cpp
   db_revision/db_revision_tests.cpp
)
target_link_libraries(
   test_forge_db_revision
   forge_db_revision
   forge_db_blob
   forge_db_object
   forge_db_core
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_db_revision COMMAND test_forge_db_revision WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(FORGE_HAS_ROCKSDB)
   add_executable(
      test_forge_db_rocksdb
      unit/main.cpp
      db_rocksdb/rocksdb_tests.cpp
   )
   target_link_libraries(test_forge_db_rocksdb forge_db_rocksdb forge_rocksdb forge_db_core forge_asio Boost::included_unit_test_framework)
   add_test(NAME test_forge_db_rocksdb COMMAND test_forge_db_rocksdb WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
endif()

add_executable(test_forge_codec_base32 unit/main.cpp crypto/test_base32.cpp)
target_link_libraries(test_forge_codec_base32 forge_codec_base32 Boost::included_unit_test_framework)
add_test(NAME test_forge_codec_base32 COMMAND test_forge_codec_base32 WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_core unit/main.cpp crypto/test_core.cpp)
target_link_libraries(test_forge_crypto_core forge_crypto_core Boost::included_unit_test_framework)
add_test(NAME test_forge_crypto_core COMMAND test_forge_crypto_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_auth_credential unit/main.cpp auth/credential_tests.cpp auth/credential_legacy_writer_tests.cpp)
target_link_libraries(test_forge_auth_credential
   forge_auth_credential forge_auth_pairing forge_auth_session forge_codec_hex Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_credential COMMAND test_forge_auth_credential WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_auth_pairing unit/main.cpp auth/pairing_tests.cpp)
target_link_libraries(test_forge_auth_pairing forge_auth_pairing Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_pairing COMMAND test_forge_auth_pairing WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_auth_session unit/main.cpp auth/session_tests.cpp)
target_link_libraries(test_forge_auth_session forge_auth_session Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_session COMMAND test_forge_auth_session WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_auth_http unit/main.cpp auth/http_auth_tests.cpp)
target_link_libraries(test_forge_auth_http forge_auth_http Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_http COMMAND test_forge_auth_http WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_auth_token_verifier unit/main.cpp auth/token_verifier_tests.cpp)
target_link_libraries(test_forge_auth_token_verifier forge_auth_oauth2 Boost::included_unit_test_framework)
add_test(NAME test_forge_auth_token_verifier COMMAND test_forge_auth_token_verifier WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(TARGET forge_auth_liboauth2)
   add_subdirectory(auth/liboauth2_qualification)
   add_executable(test_forge_auth_liboauth2 unit/main.cpp auth/liboauth2_tests.cpp)
   target_link_libraries(test_forge_auth_liboauth2
      forge_auth_liboauth2 forge_net_http forge_net_tls oauth2-internal Boost::included_unit_test_framework)
   add_test(NAME test_forge_auth_liboauth2 COMMAND test_forge_auth_liboauth2 WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
   set_tests_properties(test_forge_auth_liboauth2 PROPERTIES TIMEOUT 180)
endif()

add_executable(test_forge_client_auth unit/main.cpp auth/client_auth_tests.cpp)
target_link_libraries(
   test_forge_client_auth
   forge_auth_oauth2
   forge_auth_workload
   Boost::included_unit_test_framework
)
if(TARGET forge_auth_appauth)
   target_sources(test_forge_client_auth PRIVATE auth/appauth_request_tests.mm)
   set_source_files_properties(
      auth/appauth_request_tests.mm PROPERTIES
      COMPILE_OPTIONS "-fobjc-arc"
   )
   target_link_libraries(test_forge_client_auth forge_auth_appauth AppAuth::AppAuth)
endif()
add_test(NAME test_forge_client_auth COMMAND test_forge_client_auth WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(APPLE)
   add_test(
      NAME test_forge_auth_oidc_agent_rejects_explicit_on
      COMMAND
         ${CMAKE_COMMAND}
         -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
         -DFORGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/tests/oidc-agent-explicit-on
         -DFORGE_TEST_GENERATOR=${CMAKE_GENERATOR}
         -DFORGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
         -DFORGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
         -DFORGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
         -P ${CMAKE_CURRENT_SOURCE_DIR}/auth/oidc_agent_platform_config_test.cmake
   )
endif()

add_test(
   NAME test_forge_auth_oidc_agent_rejects_non_linux_unix
   COMMAND
      ${CMAKE_COMMAND}
      -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
      -DFORGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/tests/oidc-agent-freebsd-explicit-on
      -DFORGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_TEST_SYSTEM_NAME=FreeBSD
      -DFORGE_TEST_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
      -P ${CMAKE_CURRENT_SOURCE_DIR}/auth/oidc_agent_platform_config_test.cmake
)

if(TARGET forge_auth_oidc_agent)
   add_executable(test_forge_auth_oidc_agent unit/main.cpp auth/oidc_agent_tests.cpp)
   target_link_libraries(
      test_forge_auth_oidc_agent
      forge_auth_oidc_agent
      OIDCAgent::client
      Boost::included_unit_test_framework
   )
   add_test(
      NAME test_forge_auth_oidc_agent
      COMMAND test_forge_auth_oidc_agent
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
   )
endif()

add_executable(test_forge_chain_signer unit/main.cpp chain_signer/signer_tests.cpp)
target_link_libraries(
   test_forge_chain_signer
   forge_plugins_chain_signer
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_chain_signer COMMAND test_forge_chain_signer WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_signer unit/main.cpp crypto/test_signer.cpp)
target_link_libraries(
   test_forge_crypto_signer
   forge_asio
   forge_crypto_signer
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_signer COMMAND test_forge_crypto_signer WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_crypto_digest
   unit/main.cpp
   crypto/test_blake2.cpp
   crypto/test_hash_functions.cpp
)
target_link_libraries(test_forge_crypto_digest forge_crypto_digest Boost::included_unit_test_framework)
add_test(NAME test_forge_crypto_digest COMMAND test_forge_crypto_digest WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_symmetric unit/main.cpp crypto/test_symmetric.cpp)
target_link_libraries(
   test_forge_crypto_symmetric
   forge_crypto_symmetric
   forge_crypto_digest
   forge_raw
   Boost::included_unit_test_framework
)
target_include_directories(test_forge_crypto_symmetric PRIVATE ${CMAKE_SOURCE_DIR}/libraries/crypto/symmetric)
add_test(NAME test_forge_crypto_symmetric COMMAND test_forge_crypto_symmetric WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(
   NAME test_forge_crypto_symmetric_xsalsa20_structure
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/crypto/check_xsalsa20_structure.py
      --source ${CMAKE_SOURCE_DIR}
      --archive $<TARGET_FILE:forge_crypto_symmetric>
)

add_executable(test_forge_crypto_asymmetric_values unit/main.cpp crypto/test_asymmetric_values.cpp)
target_link_libraries(
   test_forge_crypto_asymmetric_values
   forge_crypto_asymmetric_values
   forge_raw
   Boost::included_unit_test_framework
)
add_test(
   NAME test_forge_crypto_asymmetric_values
   COMMAND test_forge_crypto_asymmetric_values
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_crypto_asymmetric
   unit/main.cpp
   crypto/test_asymmetric_serialization.cpp
   crypto/test_cypher_suites.cpp
   crypto/test_secp256k1_recover.cpp
   crypto/test_webauthn.cpp
)
target_link_libraries(
   test_forge_crypto_asymmetric
   forge_codec_json
   forge_crypto_asymmetric
   forge_crypto_symmetric
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_asymmetric COMMAND test_forge_crypto_asymmetric WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_keystore unit/main.cpp crypto/test_keystore.cpp)
target_link_libraries(
   test_forge_crypto_keystore
   forge_asio
   forge_crypto_keystore
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_keystore COMMAND test_forge_crypto_keystore WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(UNIX)
   find_package(Python3 REQUIRED COMPONENTS Interpreter)
   add_executable(forge_password_input_helper crypto/password_input_helper.cpp)
   target_link_libraries(forge_password_input_helper PRIVATE forge_crypto_keystore)
   add_test(NAME test_forge_crypto_password_cancellation COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/crypto/password_cancellation.py --binary $<TARGET_FILE:forge_password_input_helper>)
   set_tests_properties(test_forge_crypto_password_cancellation PROPERTIES TIMEOUT 30)
   add_test(NAME test_forge_crypto_password_unread_prompt_cancellation COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/crypto/password_cancellation.py
      --binary $<TARGET_FILE:forge_password_input_helper> --gate unread-prompt)
   set_tests_properties(test_forge_crypto_password_unread_prompt_cancellation PROPERTIES TIMEOUT 10)
   add_test(NAME test_forge_crypto_password_unread_entry_cancellation COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/crypto/password_cancellation.py
      --binary $<TARGET_FILE:forge_password_input_helper> --gate unread-entry)
   set_tests_properties(test_forge_crypto_password_unread_entry_cancellation PROPERTIES TIMEOUT 10)
   add_test(NAME test_forge_crypto_password_fifo COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/crypto/password_cancellation.py
      --binary $<TARGET_FILE:forge_password_input_helper> --gate fifo)
   set_tests_properties(test_forge_crypto_password_fifo PROPERTIES TIMEOUT 10)
endif()

add_executable(test_forge_crypto_wallet unit/main.cpp crypto_wallet/wallet_tests.cpp crypto_wallet/composition_tests.cpp)
target_link_libraries(test_forge_crypto_wallet forge_plugins_crypto_wallet forge_plugins_chain_signer Boost::included_unit_test_framework)
add_test(NAME test_forge_crypto_wallet COMMAND test_forge_crypto_wallet WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_crypto_wallet PROPERTIES TIMEOUT 90)
if(UNIX)
   add_executable(test_forge_crypto_wallet_faults unit/main.cpp crypto_wallet/fault_tests.cpp crypto_wallet/fsync_failure.cpp)
   target_link_libraries(test_forge_crypto_wallet_faults forge_plugins_crypto_wallet Boost::included_unit_test_framework ${CMAKE_DL_LIBS})
   add_test(NAME test_forge_crypto_wallet_faults COMMAND test_forge_crypto_wallet_faults WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
   set_tests_properties(test_forge_crypto_wallet_faults PROPERTIES TIMEOUT 30)
endif()

add_executable(test_forge_crypto_pki unit/main.cpp crypto/test_pki.cpp)
target_link_libraries(test_forge_crypto_pki forge_crypto_pki Boost::included_unit_test_framework)
add_test(NAME test_forge_crypto_pki COMMAND test_forge_crypto_pki WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_math unit/main.cpp crypto/test_modular_arithmetic.cpp)
target_link_libraries(test_forge_crypto_math forge_crypto_math Boost::included_unit_test_framework)
add_test(NAME test_forge_crypto_math COMMAND test_forge_crypto_math WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_crypto_bls
   unit/main.cpp
   crypto/test_bls.cpp
   crypto/test_bls_legacy.cpp
   crypto/test_contract_primitives.cpp
)
target_link_libraries(
   test_forge_crypto_bls
   forge_codec_hex
   forge_codec_json
   forge_crypto_bls
   bls12-381
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_bls COMMAND test_forge_crypto_bls WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_bn256 unit/main.cpp crypto/test_bn256.cpp)
target_link_libraries(
   test_forge_crypto_bn256
   forge_codec_hex
   forge_crypto_bn256
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_bn256 COMMAND test_forge_crypto_bn256 WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_multiformats
   unit/main.cpp
   multiformats/multiformats_tests.cpp
)
target_link_libraries(test_forge_multiformats forge Boost::included_unit_test_framework)
add_test(NAME test_forge_multiformats COMMAND test_forge_multiformats WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_asio
   unit/main.cpp
   asio/affine_tests.cpp
   asio/cancellation_scope_tests.cpp
   asio/compute_tests.cpp
   asio/gate_tests.cpp
   asio/notification_tests.cpp
   asio/task_tests.cpp
)
target_link_libraries(test_forge_asio forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_asio COMMAND test_forge_asio WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(APPLE AND (FORGE_ENABLE_VM_WASM_OPTIMIZING OR FORGE_ENABLE_TLSNOTARY))
   find_package(Boost 1.90 REQUIRED CONFIG COMPONENTS process)
   add_executable(test_forge_asio_child_signal_registration unit/main.cpp asio/child_signal_registration_tests.cpp)
   target_link_libraries(test_forge_asio_child_signal_registration PRIVATE
      forge_asio Boost::process Boost::included_unit_test_framework)
   add_test(NAME test_forge_asio_child_signal_registration COMMAND test_forge_asio_child_signal_registration)
   set_tests_properties(test_forge_asio_child_signal_registration PROPERTIES TIMEOUT 30)
endif()

# Keep replaceable allocation symbols out of the general Asio test executable.
add_executable(test_forge_asio_task_admission asio/task_admission_tests.cpp)
target_link_libraries(test_forge_asio_task_admission forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_asio_task_admission COMMAND test_forge_asio_task_admission
         WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_asio_task_admission PROPERTIES TIMEOUT 30)

add_executable(
   test_forge_cli
   unit/main.cpp
   cli/cli_tests.cpp
)
target_link_libraries(test_forge_cli forge_cli forge_codec_json Boost::included_unit_test_framework)
add_test(NAME test_forge_cli COMMAND test_forge_cli WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
add_test(
   NAME test_forge_cli_boundary
   COMMAND
      ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/cli/check_cli_boundary.py
      ${CMAKE_SOURCE_DIR}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
option(FORGE_CLI_ENABLE_FUZZ_TESTS "Build the Forge CLI argv libFuzzer target" OFF)
if(FORGE_CLI_ENABLE_FUZZ_TESTS)
   if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
      message(FATAL_ERROR "FORGE_CLI_ENABLE_FUZZ_TESTS requires Clang libFuzzer")
   endif()
   add_executable(forge_cli_fuzz cli/fuzz_driver.cpp)
   target_link_libraries(forge_cli_fuzz PRIVATE forge_cli)
   target_compile_options(forge_cli_fuzz PRIVATE -fsanitize=fuzzer,address -fno-omit-frame-pointer)
   target_link_options(forge_cli_fuzz PRIVATE -fsanitize=fuzzer,address)
endif()

add_executable(
   test_forge_transport
   unit/main.cpp
   transport/transport_tests.cpp
   transport/datagram_io_tests.cpp
)
target_link_libraries(test_forge_transport forge_net_transport forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_transport COMMAND test_forge_transport WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_tcp
   unit/main.cpp
   tcp/tcp_tests.cpp
)
target_link_libraries(test_forge_tcp forge_net_tcp Boost::included_unit_test_framework)
add_test(NAME test_forge_tcp COMMAND test_forge_tcp WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_stcp
   unit/main.cpp
   stcp/stcp_tests.cpp
)
target_link_libraries(test_forge_stcp forge_net_stcp forge_asio forge_crypto_pki Boost::included_unit_test_framework OpenSSL::SSL)
add_test(NAME test_forge_stcp COMMAND test_forge_stcp WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_tls
   unit/main.cpp
   tls/tls_tests.cpp
   tls/http_server_tests.cpp
)
target_link_libraries(test_forge_tls forge Boost::included_unit_test_framework OpenSSL::Crypto)
add_test(NAME test_forge_tls COMMAND test_forge_tls WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_http_stop_retry
   unit/main.cpp
   http/server_stop_retry_tests.cpp
)
target_link_libraries(test_forge_http_stop_retry forge_net_http forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_http_stop_retry COMMAND test_forge_http_stop_retry WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_http_stop_retry PROPERTIES TIMEOUT 60)

add_executable(test_forge_http_response_body_limit unit/main.cpp http/response_body_limit_tests.cpp)
target_link_libraries(test_forge_http_response_body_limit PRIVATE forge_net_http forge_net_tls forge_asio
   Boost::included_unit_test_framework OpenSSL::Crypto)
add_test(NAME test_forge_http_response_body_limit COMMAND test_forge_http_response_body_limit
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_http_response_body_limit PROPERTIES TIMEOUT 60)

add_executable(test_forge_http_multipart_stream unit/main.cpp http/multipart_stream_tests.cpp)
target_link_libraries(test_forge_http_multipart_stream PRIVATE forge_net_http forge_asio
   Boost::included_unit_test_framework)
add_test(NAME test_forge_http_multipart_stream COMMAND test_forge_http_multipart_stream)
set_tests_properties(test_forge_http_multipart_stream PROPERTIES TIMEOUT 60)

add_executable(test_forge_http_api_response_limit unit/main.cpp api/http_response_limit_tests.cpp)
target_link_libraries(test_forge_http_api_response_limit PRIVATE forge_api_http forge_net_http forge_asio
   Boost::included_unit_test_framework)
add_test(NAME test_forge_http_api_response_limit COMMAND test_forge_http_api_response_limit)
set_tests_properties(test_forge_http_api_response_limit PROPERTIES TIMEOUT 60)

add_executable(
   test_forge_yamux
   unit/main.cpp
   yamux/yamux_tests.cpp
)
target_link_libraries(test_forge_yamux forge_net_yamux forge_asio Boost::included_unit_test_framework)
add_test(NAME test_forge_yamux COMMAND test_forge_yamux WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_quic
   unit/main.cpp
   quic/quic_transport_tests.cpp
)
target_link_libraries(test_forge_quic forge Boost::included_unit_test_framework)
add_test(NAME test_forge_quic COMMAND test_forge_quic WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_app
   unit/main.cpp
   app/app_tests.cpp
   app/plugin_lifecycle_tests.cpp
   app/application_environment_tests.cpp
   app/application_shell_lifecycle_tests.cpp
   app/application_cancellation_tests.cpp
   app/application_shutdown_policy_tests.cpp
   app/diagnostics_tests.cpp
   app/app_observability_tests.cpp
)
target_link_libraries(test_forge_app forge_app Boost::included_unit_test_framework)
add_test(NAME test_forge_app COMMAND test_forge_app WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_app PROPERTIES TIMEOUT 120)

add_executable(test_forge_app_daemon_logging app/daemon_logging_helper.cpp)
target_link_libraries(test_forge_app_daemon_logging PRIVATE forge_app forge_log forge_asio)
add_test(NAME test_forge_app_daemon_logging
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/app/check_daemon_logging.py
      $<TARGET_FILE:test_forge_app_daemon_logging>)
set_tests_properties(test_forge_app_daemon_logging PROPERTIES TIMEOUT 180)

# App README example: compile the documented program and test its real factory.
add_executable(forge_app_readme_example app/readme_example.cpp app/readme_example_main.cpp)
target_link_libraries(forge_app_readme_example PRIVATE forge_app)

add_executable(test_forge_app_readme_example unit/main.cpp app/readme_example.cpp app/readme_example_tests.cpp)
target_link_libraries(test_forge_app_readme_example PRIVATE forge_app Boost::included_unit_test_framework)
add_test(NAME test_forge_app_readme_example COMMAND test_forge_app_readme_example WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_app_readme_example PROPERTIES TIMEOUT 30)
add_test(
   NAME test_forge_app_readme_correspondence
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/app/check_readme_example.py ${PROJECT_SOURCE_DIR}
)

add_executable(
   test_forge_schema
   unit/main.cpp
   schema/schema_tests.cpp
)
target_link_libraries(test_forge_schema
   forge_schema forge_crypto_core forge_crypto_digest forge_crypto_asymmetric
   forge_crypto_bls forge_variant forge_codec_json forge_raw
   Boost::included_unit_test_framework)
add_test(NAME test_forge_schema COMMAND test_forge_schema WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_schema PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_config_core
   unit/main.cpp
   config/config_tests.cpp
)
target_link_libraries(test_forge_config_core forge_config_core Boost::included_unit_test_framework)
add_test(NAME test_forge_config_core COMMAND test_forge_config_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_config_core PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_codec_yaml
   unit/main.cpp
   yaml/yaml_tests.cpp
)
target_sources(
   test_forge_codec_yaml
   PRIVATE
      FILE_SET CXX_MODULES
      FILES yaml/schema_types.cppm
)
target_link_libraries(test_forge_codec_yaml forge_codec_yaml Boost::included_unit_test_framework)
add_test(NAME test_forge_codec_yaml COMMAND test_forge_codec_yaml WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_codec_xml
   unit/main.cpp
   xml/xml_tests.cpp
)
target_link_libraries(test_forge_codec_xml forge_codec_xml Boost::included_unit_test_framework)
add_test(NAME test_forge_codec_xml COMMAND test_forge_codec_xml WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_config_program_options
   unit/main.cpp
   program_options/program_options_tests.cpp
)
target_link_libraries(test_forge_config_program_options forge Boost::included_unit_test_framework)
add_test(NAME test_forge_config_program_options COMMAND test_forge_config_program_options WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_config_env
   unit/main.cpp
   env/env_tests.cpp
)
target_link_libraries(test_forge_config_env forge Boost::included_unit_test_framework)
add_test(NAME test_forge_config_env COMMAND test_forge_config_env WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_api_core
   unit/main.cpp
   api/api_tests.cpp
   api/api_module_smoke_tests.cpp
   api/stream_decoder_tests.cpp
)
target_link_libraries(test_forge_api_core
   forge_api_core forge_asio forge_crypto_digest forge_raw forge_reflect forge_variant
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_api_core COMMAND test_forge_api_core WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_api_transport
   unit/main.cpp
   api/transport_api_tests.cpp
)
target_link_libraries(test_forge_api_transport
   forge_api_core forge_api_stream forge_api_transport forge_api_websocket forge_asio
   forge_net_http forge_net_transport forge_net_websocket forge_raw Boost::included_unit_test_framework
)
add_test(NAME test_forge_api_transport COMMAND test_forge_api_transport WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_http_error_renderer unit/main.cpp api/http_error_renderer_tests.cpp)
target_link_libraries(test_forge_http_error_renderer forge_api_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_error_renderer COMMAND test_forge_http_error_renderer WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_http_parameters unit/main.cpp api/http_parameters_tests.cpp)
target_link_libraries(test_forge_http_parameters forge_api_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_parameters COMMAND test_forge_http_parameters WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_http_strict_json unit/main.cpp api/http_strict_json_tests.cpp)
target_link_libraries(test_forge_http_strict_json PRIVATE forge_api_http forge_net_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_strict_json COMMAND test_forge_http_strict_json WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_http_strict_json PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_http_websocket
   unit/main.cpp
   http_websocket/api_live_stream_tests.cpp
   http_websocket/network_tests.cpp
)
target_link_libraries(test_forge_http_websocket PRIVATE
   forge_api_core
   forge_api_core_values
   forge_api_auth
   forge_api_http
   forge_api_websocket
   forge_asio
   forge_net_http
   forge_net_transport
   forge_net_tls
   forge_net_websocket
   forge_codec_json
   forge_codec_xml
   forge_raw
   forge_schema
   forge_variant
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_http_websocket COMMAND test_forge_http_websocket WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_http_client_preparation unit/main.cpp http_websocket/client_preparation_tests.cpp)
target_link_libraries(test_forge_http_client_preparation forge_api_http forge_net_http Boost::included_unit_test_framework)
add_test(NAME test_forge_http_client_preparation COMMAND test_forge_http_client_preparation WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_api_trusted_subject unit/main.cpp http_websocket/trusted_subject_tests.cpp)
target_link_libraries(test_forge_api_trusted_subject
   forge_api_auth forge_api_http forge_api_websocket forge_auth_oauth2 Boost::included_unit_test_framework)
add_test(NAME test_forge_api_trusted_subject COMMAND test_forge_api_trusted_subject WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_quic_p2p
   unit/main.cpp
   fixtures/local_dns_server.cpp
   fixtures/local_dns_server.hxx
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/dht_record_store_fixture.cpp
   quic_p2p/dht_record_store_tests.cpp
   quic_p2p/dht_profile_tests.cpp
   quic_p2p/dht_provider_registry_tests.cpp
   quic_p2p/dht_query_tests.cpp
   quic_p2p/dht_routing_refresh_tests.cpp
   quic_p2p/dht_time_tests.cpp
   quic_p2p/ipns_tests.cpp
   quic_p2p/mdns_codec_tests.cpp
   quic_p2p/mdns_policy_tests.cpp
   quic_p2p/mdns_registry_tests.cpp
   quic_p2p/mdns_service_tests.cpp
   quic_p2p/mdns_wire_tests.cpp
   quic_p2p/interface_state_tests.cpp
   quic_p2p/interface_watcher_tests.cpp
   quic_p2p/quic_tests.cpp
   quic_p2p/quic_stream_eof_tests.cpp
   quic_p2p/quic_connector_cleanup_tests.cpp
   quic_p2p/quic_send_drain_tests.cpp
   quic_p2p/quic_cid_registry_tests.cpp
   quic_p2p/coordinated_transport_tests.cpp
   quic_p2p/connection_gater_tests.cpp
   quic_p2p/resource_manager_tests.cpp
   quic_p2p/p2p_lifecycle_tests.cpp
   quic_p2p/host_event_tests.cpp
   quic_p2p/reachability_state_tests.cpp
   quic_p2p/reachability_manager_tests.cpp
   quic_p2p/node_reachability_tests.cpp
   quic_p2p/node_autorelay_tests.cpp
   quic_p2p/autorelay_manager_tests.cpp
   quic_p2p/autorelay_manager_fixture.cpp
   quic_p2p/node_autonat_service_tests.cpp
   quic_p2p/autonat_exchange_tests.cpp
   quic_p2p/net_p2p_observed_address_tests.cpp
   p2p_reachability_codec_tests.cpp
   p2p_inline_muxer_tests.cpp
   quic_p2p/path_manager_tests.cpp
   quic_p2p/path_session_tests.cpp
   quic_p2p/p2p_tests.cpp
   quic_p2p/host_policy_tests.cpp
   quic_p2p/gossipsub_test_shutdown.cpp
   quic_p2p/gossipsub_test_shutdown_fixture.cpp
   quic_p2p/gossipsub_test_shutdown_tests.cpp
   quic_p2p/gossipsub_test_receipts.cpp
   quic_p2p/gossipsub_validation_tests.cpp
   quic_p2p/gossipsub_validation_tests.hxx
   quic_p2p/gossipsub_control_tests.cpp
   quic_p2p/gossipsub_control_tests.hxx
   quic_p2p/gossipsub_outbound_tests.cpp
   quic_p2p/gossipsub_outbound_tests.hxx
   quic_p2p/stream_security_tests.cpp
   quic_p2p/pubsub_score_tests.cpp
   quic_p2p/pubsub_codec_tests.cpp
   quic_p2p/pubsub_router_tests.cpp
   quic_p2p/pubsub_router_fixture.cpp
   quic_p2p/pubsub_router_fixture_resources.cpp
   quic_p2p/chain_signer_tests.cpp
   quic_p2p/chain_signer_fixture.cpp
   quic_p2p/direct_transport_tests.cpp
   quic_p2p/address_resolution_tests.cpp
   quic_p2p/dialing_tests.cpp
   quic_p2p/dial_scheduler_tests.cpp
   quic_p2p/session_teardown_tests.cpp
   quic_p2p/node_session_tests.cpp
   quic_p2p/node_policy_tests.cpp
   quic_p2p/node_addressing_tests.cpp
   quic_p2p/node_bootstrap_addressing_tests.cpp
   quic_p2p/topology_tests.cpp
   quic_p2p/rendezvous_unregister_tests.cpp
)
target_sources(
   test_forge_quic_p2p
   PRIVATE
      FILE_SET CXX_MODULES
      FILES quic_p2p/dht_record_store_fixture.cppm
)
target_link_libraries(
   test_forge_quic_p2p
   forge_api_p2p
   forge_api_transport
   forge_plugins_chain_signer
   forge_net_p2p
   forge_log
   Boost::included_unit_test_framework
)
target_compile_definitions(test_forge_quic_p2p PRIVATE FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>)
add_test(NAME test_forge_quic_p2p COMMAND test_forge_quic_p2p WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_quic_p2p PROPERTIES TIMEOUT 300)

add_executable(test_forge_p2p_identity_codecs
   unit/main.cpp
   quic_p2p/identity_codec_tests.cpp
)
target_link_libraries(test_forge_p2p_identity_codecs forge_net_p2p_identity forge_variant forge_schema forge_raw
   Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_identity_codecs COMMAND test_forge_p2p_identity_codecs
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_identity_codecs PROPERTIES TIMEOUT 30)

add_executable(test_forge_p2p_lifecycle
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/p2p_lifecycle_tests.cpp
)
target_link_libraries(test_forge_p2p_lifecycle forge_net_p2p forge_log Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_lifecycle COMMAND test_forge_p2p_lifecycle WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_lifecycle PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_p2p_pubsub_codec
   unit/main.cpp
   quic_p2p/pubsub_codec_tests.cpp
)
target_link_libraries(test_forge_p2p_pubsub_codec forge_net_p2p Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_pubsub_codec COMMAND test_forge_p2p_pubsub_codec WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_pubsub_codec PROPERTIES TIMEOUT 60)

add_executable(
   test_forge_p2p_pubsub_score
   unit/main.cpp
   quic_p2p/pubsub_score_tests.cpp
)
target_link_libraries(test_forge_p2p_pubsub_score forge_net_p2p Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_pubsub_score COMMAND test_forge_p2p_pubsub_score WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_pubsub_score PROPERTIES TIMEOUT 60)

add_executable(
   test_forge_p2p_pubsub_router
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/pubsub_router_fixture.cpp
   quic_p2p/pubsub_router_fixture_resources.cpp
   quic_p2p/pubsub_router_tests.cpp
   quic_p2p/gossipsub_test_shutdown.cpp
   quic_p2p/gossipsub_test_shutdown_fixture.cpp
   quic_p2p/gossipsub_test_shutdown_tests.cpp
   quic_p2p/gossipsub_test_receipts.cpp
   quic_p2p/gossipsub_validation_tests.cpp
   quic_p2p/gossipsub_validation_tests.hxx
   quic_p2p/gossipsub_control_tests.cpp
   quic_p2p/gossipsub_control_tests.hxx
   quic_p2p/gossipsub_outbound_tests.cpp
   quic_p2p/gossipsub_outbound_tests.hxx
)
target_link_libraries(test_forge_p2p_pubsub_router forge_net_p2p forge_log Boost::included_unit_test_framework)
if(UNIX)
   target_compile_definitions(test_forge_quic_p2p PRIVATE
      FORGE_GOSSIPSUB_TEST_EXECUTABLE="$<TARGET_FILE:test_forge_quic_p2p>")
   target_compile_definitions(test_forge_p2p_pubsub_router PRIVATE
      FORGE_GOSSIPSUB_TEST_EXECUTABLE="$<TARGET_FILE:test_forge_p2p_pubsub_router>")
endif()
add_test(NAME test_forge_p2p_pubsub_router COMMAND test_forge_p2p_pubsub_router WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_pubsub_router PROPERTIES TIMEOUT 90)

# The existing node friend has a separate coherent owner here; never link it with the terminal fixture.
if(UNIX)
add_executable(
   test_forge_p2p_pubsub_control_queue
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/pubsub_router_fixture.cpp
   quic_p2p/gossipsub_test_shutdown.cpp
   quic_p2p/control/node_session_fixture.hxx
   quic_p2p/control/node_session_fixture.cpp
   quic_p2p/control/node_session_fixture_native.cpp
   quic_p2p/control/node_session_fixture_dispatch.cpp
   quic_p2p/control/node_session_fixture_extensions.cpp
   quic_p2p/control/node_session_fixture_partial.cpp
   quic_p2p/control/pubsub_control_allocation.hxx
   quic_p2p/control/pubsub_control_allocation.cpp
)
target_link_libraries(test_forge_p2p_pubsub_control_queue forge_net_p2p Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_pubsub_control_queue COMMAND test_forge_p2p_pubsub_control_queue
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_pubsub_control_queue PROPERTIES TIMEOUT 90)
endif()

if(UNIX)
   # Keep the private node_session_fixture and claim allocation symbols out of other native targets.
   add_executable(
      test_forge_p2p_pubsub_terminal
      unit/main.cpp
      quic_p2p/libp2p_identity_fixture.cpp
      quic_p2p/node_session_fixture.hxx
      quic_p2p/node_session_fixture.cpp
      quic_p2p/node_session_fixture_retention.cpp
      quic_p2p/node_session_fixture_claim.cpp
      quic_p2p/node_session_fixture_validation.cpp
      quic_p2p/pubsub_router_fixture.cpp
      quic_p2p/gossipsub_test_shutdown.cpp
      quic_p2p/pubsub_claim_allocation.hxx
      quic_p2p/pubsub_claim_allocation.cpp
   )
   target_link_libraries(test_forge_p2p_pubsub_terminal forge_net_p2p Boost::included_unit_test_framework)
   add_test(NAME test_forge_p2p_pubsub_terminal COMMAND test_forge_p2p_pubsub_terminal
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
   set_tests_properties(test_forge_p2p_pubsub_terminal PROPERTIES TIMEOUT 60)

   # Isolate replaceable allocation symbols from every native/router aggregate test.
   add_executable(
      test_forge_p2p_pubsub_write_allocation
      unit/main.cpp
      quic_p2p/libp2p_identity_fixture.cpp
      quic_p2p/libp2p_identity_fixture.hxx
      quic_p2p/pubsub_write_allocation_fixture.cpp
      quic_p2p/pubsub_write_allocation_fixture.hxx
      quic_p2p/pubsub_write_allocation_tests.cpp
   )
   target_link_libraries(test_forge_p2p_pubsub_write_allocation forge_net_p2p Boost::included_unit_test_framework)
   add_test(NAME test_forge_p2p_pubsub_write_allocation COMMAND test_forge_p2p_pubsub_write_allocation
      WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
   set_tests_properties(test_forge_p2p_pubsub_write_allocation PROPERTIES TIMEOUT 30)
endif()

add_executable(
   test_forge_p2p_autorelay
   unit/main.cpp
   fixtures/local_dns_server.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/autorelay_manager_fixture.cpp
   quic_p2p/autorelay_manager_tests.cpp
   quic_p2p/node_autorelay_tests.cpp
   quic_p2p/node_session_tests.cpp
)
target_link_libraries(test_forge_p2p_autorelay forge_net_p2p Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_autorelay COMMAND test_forge_p2p_autorelay WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_autorelay PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_p2p_path_management
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   quic_p2p/stream_security_tests.cpp
   quic_p2p/coordinated_transport_tests.cpp
   quic_p2p/coordinated_node_tests.cpp
   quic_p2p/quic_connector_cleanup_tests.cpp
   quic_p2p/quic_send_drain_tests.cpp
   quic_p2p/quic_cid_registry_tests.cpp
   p2p_inline_muxer_tests.cpp
   quic_p2p/path_manager_tests.cpp
   quic_p2p/path_session_tests.cpp
)
target_link_libraries(test_forge_p2p_path_management forge_net_p2p Boost::included_unit_test_framework)
add_test(NAME test_forge_p2p_path_management COMMAND test_forge_p2p_path_management WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_p2p_path_management PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_net_pnet
   unit/main.cpp
   net_pnet/pnet_tests.cpp
)
target_link_libraries(
   test_forge_net_pnet
   forge_asio
   forge_net_pnet
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_net_pnet COMMAND test_forge_net_pnet WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_net_dns
   unit/main.cpp
   fixtures/local_dns_server.cpp
   fixtures/local_dns_server.hxx
   net_dns/dns_tests.cpp
   net_dns/resolver_socket_registry_tests.cpp
   net_dns/resolver_query_failure_tests.cpp
)
target_link_libraries(
   test_forge_net_dns
   forge_asio
   forge_net_dns
   Boost::included_unit_test_framework
)
target_include_directories(
   test_forge_net_dns
   PRIVATE
      "${PROJECT_SOURCE_DIR}/libraries/net/dns"
      "${PROJECT_SOURCE_DIR}/vendor/c-ares"
      "${PROJECT_SOURCE_DIR}/vendor/c-ares/include"
      "${CMAKE_BINARY_DIR}/vendor/c-ares"
)
add_test(NAME test_forge_net_dns COMMAND test_forge_net_dns WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

set(FORGE_CARES_STRUCTURE_CHECK ${CMAKE_CURRENT_SOURCE_DIR}/net_dns/check_cares_structure.py)
add_custom_target(
   test_forge_net_dns_cares_structure
   COMMAND ${Python3_EXECUTABLE} ${FORGE_CARES_STRUCTURE_CHECK} --source ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_net_dns_cares_structure
   COMMAND ${Python3_EXECUTABLE} ${FORGE_CARES_STRUCTURE_CHECK} --source ${CMAKE_SOURCE_DIR}
)

set(FORGE_INTEROP_PROVENANCE ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/provenance.py)
set(FORGE_INTEROP_ARTIFACT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/libp2p_interop)
get_property(_forge_interop_multi_config GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(_forge_interop_multi_config)
   set(FORGE_INTEROP_ARTIFACT_DIRECTORY ${FORGE_INTEROP_ARTIFACT_DIRECTORY}/$<CONFIG>)
   set(FORGE_INTEROP_BUILD_PROFILE "$<CONFIG>")
elseif(CMAKE_BUILD_TYPE)
   set(FORGE_INTEROP_BUILD_PROFILE "${CMAKE_BUILD_TYPE}")
else()
   set(FORGE_INTEROP_BUILD_PROFILE "default")
endif()
set(FORGE_INTEROP_BUILD_INFO_DIRECTORY ${FORGE_INTEROP_ARTIFACT_DIRECTORY})
set(FORGE_INTEROP_BUILD_INFO_HEADER ${FORGE_INTEROP_BUILD_INFO_DIRECTORY}/forge_interop_build_info.hxx)
set(FORGE_INTEROP_BUILD_INFO_STAMP ${FORGE_INTEROP_BUILD_INFO_DIRECTORY}/forge_interop_build_info.json)
add_custom_target(
   forge_interop_fixture_build_info
   COMMAND ${CMAKE_COMMAND} -E make_directory ${FORGE_INTEROP_BUILD_INFO_DIRECTORY}
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_INTEROP_PROVENANCE}
      emit-build-info
      --forge-root ${CMAKE_SOURCE_DIR}
      --output-header ${FORGE_INTEROP_BUILD_INFO_HEADER}
      --output-stamp ${FORGE_INTEROP_BUILD_INFO_STAMP}
      --compiler-path ${CMAKE_CXX_COMPILER}
      --compiler-id ${CMAKE_CXX_COMPILER_ID}
      --compiler-version ${CMAKE_CXX_COMPILER_VERSION}
      --build-profile ${FORGE_INTEROP_BUILD_PROFILE}
   BYPRODUCTS ${FORGE_INTEROP_BUILD_INFO_HEADER} ${FORGE_INTEROP_BUILD_INFO_STAMP}
   DEPENDS ${FORGE_INTEROP_PROVENANCE}
   VERBATIM
)
add_executable(
   forge_interop_fixture
   libp2p_interop/forge_interop_fixture.cpp
   libp2p_interop/dht_value_fixture.hxx
   libp2p_interop/dht_value_fixture.cpp
   libp2p_interop/libp2p_identity.cpp
   libp2p_interop/forge_autonat_fixture.cpp
   libp2p_interop/forge_autorelay_fixture.cpp
   libp2p_interop/forge_connection_fixture.cpp
   libp2p_interop/forge_coordinated_fixture.cpp
   libp2p_interop/forge_path_fixture.cpp
   libp2p_interop/forge_pubsub_fixture.cpp
   libp2p_interop/forge_pubsub_fixture_extensions.cpp
   libp2p_interop/forge_pubsub_fixture_partial.cpp
   libp2p_interop/forge_pubsub_fixture_tests.cpp
   libp2p_interop/forge_pubsub_partial.cpp
   libp2p_interop/forge_private_profile_fixture.cpp
   libp2p_interop/forge_mdns_fixture.hxx
   libp2p_interop/forge_mdns_fixture.cpp
)
add_dependencies(forge_interop_fixture forge_interop_fixture_build_info)
target_include_directories(forge_interop_fixture PRIVATE ${FORGE_INTEROP_BUILD_INFO_DIRECTORY})
target_link_libraries(forge_interop_fixture forge_net_p2p forge_codec_hex forge_codec_json forge_crypto_digest)

add_executable(
   forge_plugin_interop_fixture
   libp2p_interop/libp2p_identity.cpp
   libp2p_interop/forge_plugin_interop_fixture.cpp
   libp2p_interop/forge_plugin_interop_fixture_config.cpp
   libp2p_interop/forge_plugin_interop_fixture_protocol.cpp
   libp2p_interop/forge_plugin_interop_fixture_pubsub.cpp
   libp2p_interop/forge_plugin_interop_fixture_relay.cpp
   libp2p_interop/forge_plugin_interop_fixture_autonat.cpp
   libp2p_interop/forge_autonat_fixture.cpp
   libp2p_interop/forge_plugin_interop_fixture_dht.cpp
   libp2p_interop/dht_value_fixture.hxx
   libp2p_interop/dht_value_fixture.cpp
)
add_dependencies(forge_plugin_interop_fixture forge_interop_fixture_build_info)
target_include_directories(forge_plugin_interop_fixture PRIVATE ${FORGE_INTEROP_BUILD_INFO_DIRECTORY})
target_link_libraries(forge_plugin_interop_fixture PRIVATE
   forge_app forge_plugins_net_p2p_node forge_plugins_crypto_secrets forge_plugins_db_store
   forge_codec_hex forge_codec_json forge_codec_yaml forge_crypto_digest OpenSSL::Crypto
)
target_compile_definitions(forge_plugin_interop_fixture PRIVATE
   FORGE_HAS_MDBX=$<BOOL:${FORGE_HAS_MDBX}>
   FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>
)
add_test(
   NAME test_forge_p2p_plugin_autonat_fixture
   COMMAND forge_plugin_interop_fixture autonat-self-test
)
set_tests_properties(test_forge_p2p_plugin_autonat_fixture PROPERTIES TIMEOUT 15)

add_test(
   NAME test_forge_libp2p_wire_fixture
   COMMAND forge_interop_fixture --self-test
)
set_tests_properties(test_forge_libp2p_wire_fixture PROPERTIES TIMEOUT 45)

add_test(
   NAME test_forge_p2p_pubsub_fixture
   COMMAND forge_interop_fixture --pubsub-self-test
)
set_tests_properties(test_forge_p2p_pubsub_fixture PROPERTIES TIMEOUT 45)

add_test(
   NAME test_forge_p2p_plugin_pubsub_fixture
   COMMAND forge_plugin_interop_fixture pubsub-self-test
)
set_tests_properties(test_forge_p2p_plugin_pubsub_fixture PROPERTIES TIMEOUT 45)
add_test(
   NAME test_forge_p2p_plugin_relay_fixture
   COMMAND forge_plugin_interop_fixture relay-self-test
)
set_tests_properties(test_forge_p2p_plugin_relay_fixture PROPERTIES TIMEOUT 30)

set(_forge_libp2p_interop_enabled 0)
if(FORGE_ENABLE_LIBP2P_INTEROP)
   set(_forge_libp2p_interop_enabled 1)
endif()

add_custom_target(
   test_forge_libp2p_interop
   COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --enabled ${_forge_libp2p_interop_enabled}
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_INTEROP_ARTIFACT_DIRECTORY}
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
   DEPENDS forge_interop_fixture
)
add_test(
   NAME test_forge_libp2p_interop
   COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --enabled ${_forge_libp2p_interop_enabled}
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_INTEROP_ARTIFACT_DIRECTORY}
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
)
set_tests_properties(test_forge_libp2p_interop PROPERTIES SKIP_REGULAR_EXPRESSION "^SKIP:")

add_test(
   NAME test_forge_libp2p_fixture_provenance
   COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --enabled ${_forge_libp2p_interop_enabled}
      --provenance-only
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_INTEROP_ARTIFACT_DIRECTORY}
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
)

add_test(
   NAME test_forge_libp2p_worktree_fingerprint
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/test_provenance.py
)

add_test(
   NAME test_forge_libp2p_donor_matrix
   COMMAND ${Python3_EXECUTABLE}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/check_donor_matrix.py
      ${CMAKE_SOURCE_DIR}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/donor_cases.json
      ${FORGE_LIBP2P_DONORS_ROOT}
)

set(FORGE_P2P_INVENTORY_CHECK ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/check_p2p_feature_inventory.py)
set(FORGE_P2P_STAGE6_ACCEPTANCE_CHECK
   ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/check_stage6_acceptance.py
)
set(FORGE_P2P_STAGE6_PROMOTION_WRAPPER
   ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/promote_stage6_acceptance.py
)
set(
   FORGE_P2P_STAGE6_PROMOTION_DIRECTORY
   "${CMAKE_CURRENT_BINARY_DIR}/libp2p_interop-stage6-promotion"
   CACHE PATH
   "Build directory created by the CMake-owned Stage 6 canonical runner promotion"
)
if(_forge_interop_multi_config)
   set(
      FORGE_P2P_STAGE6_PROMOTION_DIRECTORY
      ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/$<CONFIG>
   )
endif()
add_custom_target(
   test_forge_p2p_inventory
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_INVENTORY_CHECK}
      ${CMAKE_SOURCE_DIR}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_feature_inventory.json
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/donor_cases.json
      ${FORGE_LIBP2P_DONORS_ROOT}
   COMMAND ${Python3_EXECUTABLE} ${FORGE_P2P_STAGE6_ACCEPTANCE_CHECK} --self-test
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)
add_test(
   NAME test_forge_p2p_inventory
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_INVENTORY_CHECK}
      ${CMAKE_SOURCE_DIR}
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_feature_inventory.json
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/donor_cases.json
      ${FORGE_LIBP2P_DONORS_ROOT}
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_p2p_stage6_acceptance_checker
   COMMAND ${Python3_EXECUTABLE} ${FORGE_P2P_STAGE6_ACCEPTANCE_CHECK} --self-test
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
)
add_test(
   NAME test_forge_libp2p_dns_fixture
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_dns_fixture
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_dns_fixture PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_process_lifecycle
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_process_lifecycle
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_process_lifecycle PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_autonat_network
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_autonat_network
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_autonat_network PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_autonat_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_autonat_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_autonat_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_autonat_cases
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_autonat_cases
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_autonat_cases PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_autonat_acceptance
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_autonat_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_autonat_acceptance PROPERTIES TIMEOUT 120)
add_test(
   NAME test_forge_libp2p_mdns_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_mdns_acceptance
      test_mdns_cases
      test_mdns_churn_cases
      test_mdns_evidence
      test_mdns_isolation_cases
      test_mdns_network
      test_mdns_staged_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_mdns_evidence PROPERTIES TIMEOUT 120)
add_test(
   NAME test_forge_libp2p_provider_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_provider_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_provider_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_identify_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_identify_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_identify_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_upgrade_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_upgrade_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_upgrade_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_rust_upgrade_evidence
   COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/test_rust_upgrade_evidence.py
)
set_tests_properties(test_forge_libp2p_rust_upgrade_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_relay_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest test_relay_evidence
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_relay_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_path_wire
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_path_wire test_path_network test_path_cases test_path_evidence test_path_acceptance test_path_registration
      test_coordinated_network
      test_coordinated_cases test_coordinated_evidence test_coordinated_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_path_wire PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_pubsub_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_pubsub_wire test_pubsub_cases test_pubsub_evidence test_pubsub_acceptance
      test_pubsub_quic_proof test_rust_quic_observer
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_pubsub_evidence PROPERTIES TIMEOUT 120)
add_test(
   NAME test_forge_libp2p_pubsub_extension_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_partial_fixture test_pubsub_extension_events test_pubsub_extension_evidence
      test_pubsub_extension_validation test_pubsub_extension_cases test_pubsub_extension_acceptance
      test_pubsub_extension_registration
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_pubsub_extension_evidence PROPERTIES TIMEOUT 30)
add_test(
   NAME test_forge_libp2p_private_profile_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_private_profile_evidence test_private_profile_cases test_private_profile_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_private_profile_evidence PROPERTIES TIMEOUT 10)
add_test(
   NAME test_forge_libp2p_plugin_node_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_plugin_node_cases test_plugin_node_evidence test_plugin_node_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_plugin_node_evidence PROPERTIES TIMEOUT 30)
add_test(
   NAME test_forge_libp2p_plugin_dht_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_plugin_dht_cases test_plugin_dht_evidence test_plugin_dht_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_plugin_dht_evidence PROPERTIES TIMEOUT 30)
add_test(
   NAME test_forge_libp2p_plugin_pubsub_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_plugin_pubsub_cases test_plugin_pubsub_evidence test_plugin_pubsub_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_plugin_pubsub_evidence PROPERTIES TIMEOUT 30)
add_test(
   NAME test_forge_libp2p_plugin_relay_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_plugin_relay_cases test_plugin_relay_evidence test_plugin_relay_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_plugin_relay_evidence PROPERTIES TIMEOUT 45)
add_test(
   NAME test_forge_libp2p_plugin_autonat_evidence
   COMMAND ${Python3_EXECUTABLE} -B -m unittest
      test_plugin_autonat_cases test_plugin_autonat_evidence test_plugin_autonat_acceptance
   WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
)
set_tests_properties(test_forge_libp2p_plugin_autonat_evidence PROPERTIES TIMEOUT 45)

execute_process(
   COMMAND git -C ${CMAKE_SOURCE_DIR} rev-parse HEAD
   RESULT_VARIABLE _forge_p2p_stage6_git_result
   OUTPUT_VARIABLE _forge_p2p_stage6_expected_head
   OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT _forge_p2p_stage6_git_result EQUAL 0)
   message(FATAL_ERROR "Cannot resolve exact git HEAD for Stage 6 acceptance artifact validation")
endif()
add_custom_target(
   test_forge_p2p_stage6_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_custom_target(
   test_forge_p2p_autonat_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --suite autonat
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/autonat
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_custom_target(
   test_forge_p2p_autorelay_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --suite autorelay
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/autorelay
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_custom_target(
   test_forge_p2p_pubsub_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --suite pubsub-scoring
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/pubsub
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_custom_target(
   test_forge_p2p_pubsub_extensions_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --suite pubsub-extensions
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/pubsub-extensions
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_custom_target(
   test_forge_p2p_mdns_acceptance
   COMMAND ${Python3_EXECUTABLE}
      ${FORGE_P2P_STAGE6_PROMOTION_WRAPPER}
      --suite mdns
      --runner ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/runner.py
      --forge-fixture $<TARGET_FILE:forge_interop_fixture>
      --source-dir ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop
      --build-dir ${FORGE_P2P_STAGE6_PROMOTION_DIRECTORY}/mdns
      --forge-root ${CMAKE_SOURCE_DIR}
      --donors-root ${FORGE_LIBP2P_DONORS_ROOT}
      --acceptance-manifest ${CMAKE_CURRENT_SOURCE_DIR}/libp2p_interop/p2p_donor_capabilities.json
      --expected-head ${_forge_p2p_stage6_expected_head}
   DEPENDS forge_interop_fixture test_forge_p2p_inventory
   WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}
   VERBATIM
)

add_executable(
   test_forge_plugins
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   plugins/plugins_tests.cpp
   plugins/p2p_dht_api_tests.cpp
   plugins/p2p_configuration_api_tests.cpp
   plugins/p2p_resource_config_tests.cpp
   plugins/p2p_host_config_tests.cpp
   plugins/p2p_transport_config_tests.cpp
   plugins/p2p_private_network_config_tests.cpp
   plugins/p2p_dial_config_tests.cpp
   plugins/p2p_service_config_tests.cpp
   plugins/p2p_lifecycle_config_tests.cpp
   plugins/p2p_dht_config_tests.cpp
   plugins/p2p_pubsub_config_tests.cpp
   plugins/p2p_pubsub_scoring_config_tests.cpp
   plugins/p2p_protocol_api_tests.cpp
   plugins/p2p_peer_api_tests.cpp
   plugins/p2p_peer_contribution_tests.cpp
   plugins/p2p_protocol_registry_tests.cpp
   plugins/publication_stop_tests.cpp
   plugins/protocol_registry_fixture.cpp
   plugins/details/protocol_registry_fixture.hxx
   plugins/p2p_host_event_api_tests.cpp
   plugins/p2p_shutdown_tests.cpp
   plugins/p2p_pubsub_shutdown_tests.cpp
   plugins/p2p_pubsub_lifecycle_tests.cpp
   plugins/pubsub_service_fixture.cpp
   plugins/details/pubsub_service_fixture.hxx
   plugins/p2p_pubsub_partial_tests.cpp
   plugins/http_server_tests.cpp
   plugins/net_identity_tests.cpp
   plugins/config_assertions.cpp
   plugins/details/config_assertions.hxx
   plugins/resolver_publication_race.cpp
   plugins/log_otlp_tests.cpp
   otlp/controlled_collector.cpp
   plugins/details/resolver_publication_race.hxx
)
target_link_libraries(
   test_forge_plugins
   forge_app
   forge_codec_yaml
   forge_codec_json
   forge_api_http
   forge_api_p2p
   forge_api_transport
   forge_config_env
   forge_config_program_options
   forge_crypto_bls
   forge_plugins_crypto_secrets
   forge_plugins_net_http_server
   forge_plugins_log_otlp
   forge_plugins_db_store
   forge_plugins_net_p2p_node
   forge_plugins_net_p2p_resolver
   forge_log
   Boost::included_unit_test_framework
)
target_compile_definitions(test_forge_plugins PRIVATE
   FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>
   FORGE_HAS_MDBX=$<BOOL:${FORGE_HAS_MDBX}>
)
add_test(NAME test_forge_plugins COMMAND test_forge_plugins WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_plugins_log_otlp
   unit/main.cpp
   plugins/log_otlp_tests.cpp
   otlp/controlled_collector.cpp
)
target_link_libraries(
   test_forge_plugins_log_otlp
   forge_plugins_log_otlp
   forge_plugins_db_store
   forge_plugins_crypto_secrets
   forge_codec_json
   Boost::included_unit_test_framework
)
target_compile_definitions(test_forge_plugins_log_otlp PRIVATE
   FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>
   FORGE_HAS_MDBX=$<BOOL:${FORGE_HAS_MDBX}>
)
add_test(NAME test_forge_plugins_log_otlp COMMAND test_forge_plugins_log_otlp
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
set_tests_properties(test_forge_plugins_log_otlp PROPERTIES TIMEOUT 120)

add_executable(
   test_forge_p2p_managed_remote
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   plugins/p2p_managed_remote_tests.cpp
)
target_link_libraries(
   test_forge_p2p_managed_remote
   forge_plugins_net_p2p_resolver
   forge_plugins_net_p2p_node
   forge_plugins_crypto_secrets
   forge_asio
   Boost::included_unit_test_framework
)
target_include_directories(test_forge_p2p_managed_remote PRIVATE ${CMAKE_SOURCE_DIR}/plugins/net/p2p/resolver)
add_test(
   NAME test_forge_p2p_managed_remote
   COMMAND test_forge_p2p_managed_remote
   WORKING_DIRECTORY ${CMAKE_BINARY_DIR}
)

add_executable(
   test_forge_plugins_db_store
   unit/main.cpp
   quic_p2p/libp2p_identity_fixture.cpp
   fixtures/local_dns_server.cpp
   fixtures/local_dns_server.hxx
   plugins_db_store/db_store_tests.cpp
   plugins_db_store/activation_tests.cpp
   plugins_db_store/p2p_peer_state_persistence_tests.cpp
   plugins_db_store/p2p_private_network_tests.cpp
   plugins_db_store/secure_node_fixture.cpp
   plugins_db_store/details/secure_node_fixture.hxx
   plugins_db_store/p2p_dial_tests.cpp
   plugins_db_store/p2p_dial_configuration_tests.cpp
   plugins_db_store/p2p_service_policy_tests.cpp
   plugins_db_store/p2p_discovery_policy_tests.cpp
   plugins_db_store/p2p_pubsub_policy_tests.cpp
   plugins_db_store/p2p_dht_policy_tests.cpp
)
add_test(
   NAME test_forge_p2p_plugin_host_events_live
   COMMAND test_forge_plugins_db_store
      --run_test=p2p_plugin_service_policies/configured_host_events_coalesce_and_resync
      --log_level=message
)
set_tests_properties(test_forge_p2p_plugin_host_events_live PROPERTIES
   TIMEOUT 45
   SKIP_REGULAR_EXPRESSION "NOT_RUN: host-event runtime proof requires FORGE_TEST_P2P_LAN_ADDRESS"
)
add_test(
   NAME test_forge_p2p_plugin_mdns_live
   COMMAND test_forge_plugins_db_store
      --run_test=p2p_plugin_discovery_policies/configured_private_mdns_discovers_without_seed_and_retires_observations
      --log_level=message
)
set_tests_properties(test_forge_p2p_plugin_mdns_live PROPERTIES
   TIMEOUT 60
   SKIP_REGULAR_EXPRESSION "NOT_RUN: mDNS runtime proof requires FORGE_TEST_P2P_LAN_ADDRESS"
)
target_link_libraries(
   test_forge_plugins_db_store
   forge_plugins_db_store
   forge_plugins_crypto_secrets
   forge_plugins_net_p2p_node
   Boost::included_unit_test_framework
   ${CMAKE_DL_LIBS}
)
target_include_directories(test_forge_plugins_db_store PRIVATE ${PROJECT_SOURCE_DIR}/plugins/net/p2p/node)
target_compile_definitions(test_forge_plugins_db_store PRIVATE FORGE_HAS_ROCKSDB=$<BOOL:${FORGE_HAS_ROCKSDB}>)
target_compile_definitions(test_forge_plugins_db_store PRIVATE FORGE_HAS_MDBX=$<BOOL:${FORGE_HAS_MDBX}>)
if(FORGE_HAS_ROCKSDB)
   target_link_libraries(test_forge_plugins_db_store forge_db_rocksdb)
endif()
if(FORGE_HAS_MDBX)
   target_link_libraries(test_forge_plugins_db_store forge_db_mdbx)
endif()
add_test(NAME test_forge_plugins_db_store COMMAND test_forge_plugins_db_store WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(
   test_forge_crypto_secrets
   unit/main.cpp
   plugins/crypto/secrets_tests.cpp
)
target_link_libraries(test_forge_crypto_secrets forge Boost::included_unit_test_framework)
target_include_directories(test_forge_crypto_secrets PRIVATE ${PROJECT_SOURCE_DIR}/plugins/crypto/secrets)
add_test(NAME test_forge_crypto_secrets COMMAND test_forge_crypto_secrets WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

add_executable(test_forge_crypto_secrets_versions
   unit/main.cpp
   plugins/crypto/secrets_versions_tests.cpp
   plugins/crypto/secrets_schema_consumer_tests.cpp
   plugins/crypto/secrets_faults.cpp
)
target_link_libraries(test_forge_crypto_secrets_versions PRIVATE
   ${CMAKE_DL_LIBS}
   OpenSSL::Crypto
   forge_plugins_crypto_secrets
   forge_crypto_keystore
   forge_crypto_symmetric
   forge_config_env
   forge_config_program_options
   forge_codec_base64
   forge_codec_json
   Boost::included_unit_test_framework
)
add_test(NAME test_forge_crypto_secrets_versions
   COMMAND test_forge_crypto_secrets_versions WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

if(FORGE_HAS_ROCKSDB)
   add_executable(
      test_forge_rocksdb
      unit/main.cpp
      rocksdb/rocksdb_tests.cpp
      rocksdb/logging_tests.cpp
      rocksdb/native_diagnostics_tests.cpp
   )
   target_link_libraries(test_forge_rocksdb forge_rocksdb forge_log RocksDB::rocksdb Boost::included_unit_test_framework)
   add_test(NAME test_forge_rocksdb COMMAND test_forge_rocksdb WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

else()
   message(STATUS "Skipping test_forge_rocksdb: RocksDB is not available")
endif()

if(TARGET forge_tui)
   add_executable(
      test_forge_tui
      unit/main.cpp
      tui/tui_tests.cpp
   )
   target_link_libraries(test_forge_tui forge forge_tui Boost::included_unit_test_framework)
   add_test(NAME test_forge_tui COMMAND test_forge_tui WORKING_DIRECTORY ${CMAKE_BINARY_DIR})
else()
   message(STATUS "Skipping test_forge_tui: forge_tui is not available")
endif()

set(FORGE_PACKAGE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/forge-package-install")
set(_forge_package_metadata_test
   ${CMAKE_COMMAND}
   -DFORGE_PACKAGE_TEST_SOURCE_ROOT=${CMAKE_SOURCE_DIR}
   -DFORGE_PACKAGE_TEST_BUILD_ROOT=${CMAKE_BINARY_DIR}
   -DFORGE_PACKAGE_TEST_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}
   -DFORGE_PACKAGE_TEST_INSTALL_DATADIR=${CMAKE_INSTALL_DATADIR}
   -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
   -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
   -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
   -P ${CMAKE_CURRENT_SOURCE_DIR}/package_metadata/verify_layout.cmake
)
add_custom_target(test_forge_package_metadata COMMAND ${_forge_package_metadata_test})
add_test(NAME test_forge_package_metadata COMMAND ${_forge_package_metadata_test})
set(FORGE_PACKAGE_DIR "${FORGE_PACKAGE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/cmake/Forge")
set(FORGE_PACKAGE_CONSUMER_PREFIX_PATH ${CMAKE_PREFIX_PATH})
list(REMOVE_DUPLICATES FORGE_PACKAGE_CONSUMER_PREFIX_PATH)
set(FORGE_PACKAGE_OPENSSL_CACHE_CONTENT "")
# Consumer discovery must not mix a different OpenSSL ABI with the producer's
# headers and native crypto dependencies.
foreach(FORGE_PACKAGE_OPENSSL_VARIABLE IN ITEMS
   OPENSSL_INCLUDE_DIR OPENSSL_SSL_LIBRARY OPENSSL_CRYPTO_LIBRARY OPENSSL_ROOT_DIR
)
   if(${FORGE_PACKAGE_OPENSSL_VARIABLE})
      set(FORGE_PACKAGE_OPENSSL_CACHE_TYPE PATH)
      if(FORGE_PACKAGE_OPENSSL_VARIABLE MATCHES "_LIBRARY$")
         set(FORGE_PACKAGE_OPENSSL_CACHE_TYPE FILEPATH)
      endif()
      string(APPEND FORGE_PACKAGE_OPENSSL_CACHE_CONTENT
         "set(${FORGE_PACKAGE_OPENSSL_VARIABLE} [==[${${FORGE_PACKAGE_OPENSSL_VARIABLE}}]==] CACHE ${FORGE_PACKAGE_OPENSSL_CACHE_TYPE} \"Exact producer OpenSSL dependency\" FORCE)\n"
      )
   endif()
endforeach()
set(FORGE_PACKAGE_BOOST_CACHE_CONTENT "")
# Reuse the producer's selected Boost packages instead of mixing host installations.
foreach(FORGE_PACKAGE_BOOST_VARIABLE IN ITEMS
   Boost_DIR boost_headers_DIR boost_stacktrace_basic_DIR
)
   if(DEFINED ${FORGE_PACKAGE_BOOST_VARIABLE} AND ${FORGE_PACKAGE_BOOST_VARIABLE})
      string(APPEND FORGE_PACKAGE_BOOST_CACHE_CONTENT
         "set(${FORGE_PACKAGE_BOOST_VARIABLE} [==[${${FORGE_PACKAGE_BOOST_VARIABLE}}]==] CACHE PATH \"Exact producer Boost dependency\" FORCE)\n"
      )
   endif()
endforeach()
set(FORGE_PACKAGE_TOOLCHAIN_CACHE "${CMAKE_BINARY_DIR}/tests/ForgePackageToolchainCache.cmake")
set(FORGE_PACKAGE_TOOLCHAIN_CACHE_CONTENT "# Parent toolchain only; never package roots or dependency hints.\n")
set(_forge_package_toolchain_fields
   CMAKE_C_COMPILER CMAKE_CXX_COMPILER CMAKE_BUILD_TYPE CMAKE_CONFIGURATION_TYPES
   CMAKE_C_FLAGS CMAKE_CXX_FLAGS
   CMAKE_EXE_LINKER_FLAGS CMAKE_SHARED_LINKER_FLAGS CMAKE_MODULE_LINKER_FLAGS CMAKE_STATIC_LINKER_FLAGS
   CMAKE_OSX_SYSROOT CMAKE_OSX_DEPLOYMENT_TARGET CMAKE_OSX_ARCHITECTURES
   CMAKE_CXX_COMPILER_CLANG_SCAN_DEPS CMAKE_AR CMAKE_RANLIB CMAKE_NM CMAKE_STRIP CMAKE_LINKER
   CMAKE_C_COMPILER_AR CMAKE_C_COMPILER_RANLIB CMAKE_CXX_COMPILER_AR CMAKE_CXX_COMPILER_RANLIB
   CMAKE_EXPORT_COMPILE_COMMANDS)
set(_forge_package_configurations DEBUG RELEASE RELWITHDEBINFO MINSIZEREL)
foreach(configuration IN LISTS CMAKE_CONFIGURATION_TYPES)
   string(TOUPPER "${configuration}" _forge_package_configuration)
   list(APPEND _forge_package_configurations "${_forge_package_configuration}")
endforeach()
if(CMAKE_BUILD_TYPE)
   string(TOUPPER "${CMAKE_BUILD_TYPE}" _forge_package_current_configuration)
   list(APPEND _forge_package_configurations "${_forge_package_current_configuration}")
endif()
list(REMOVE_DUPLICATES _forge_package_configurations)
foreach(configuration IN LISTS _forge_package_configurations)
   foreach(flags IN ITEMS CMAKE_C_FLAGS CMAKE_CXX_FLAGS CMAKE_EXE_LINKER_FLAGS
      CMAKE_SHARED_LINKER_FLAGS CMAKE_MODULE_LINKER_FLAGS CMAKE_STATIC_LINKER_FLAGS)
      list(APPEND _forge_package_toolchain_fields "${flags}_${configuration}")
   endforeach()
endforeach()
foreach(field IN LISTS _forge_package_toolchain_fields)
   if(DEFINED ${field})
      string(APPEND FORGE_PACKAGE_TOOLCHAIN_CACHE_CONTENT
         "set(${field} [==[${${field}}]==] CACHE STRING \"Parent toolchain value\" FORCE)\n")
   endif()
endforeach()
file(GENERATE OUTPUT "${FORGE_PACKAGE_TOOLCHAIN_CACHE}"
   CONTENT "${FORGE_PACKAGE_TOOLCHAIN_CACHE_CONTENT}")
set(FORGE_PACKAGE_CONSUMER_CACHE "${CMAKE_BINARY_DIR}/tests/ForgePackageConsumerCache.cmake")
string(
   CONCAT FORGE_PACKAGE_CONSUMER_CACHE_CONTENT
   "set(Forge_DIR [==[${FORGE_PACKAGE_DIR}]==] CACHE PATH \"Exact Forge test package\" FORCE)\n"
   "set(CMAKE_PREFIX_PATH [==[${FORGE_PACKAGE_CONSUMER_PREFIX_PATH}]==] CACHE STRING \"Package dependency prefixes\" FORCE)\n"
   "set(glaze_DIR [==[${glaze_DIR}]==] CACHE PATH \"Exact Glaze package\" FORCE)\n"
   "${FORGE_PACKAGE_OPENSSL_CACHE_CONTENT}"
   "${FORGE_PACKAGE_BOOST_CACHE_CONTENT}"
   "set(FORGE_EXPECTED_PACKAGE_DIR [==[${FORGE_PACKAGE_DIR}]==] CACHE PATH \"Expected Forge test package\" FORCE)\n"
   "set(FORGE_EXPECTED_GLAZE_DIR [==[${glaze_DIR}]==] CACHE PATH \"Expected Glaze package\" FORCE)\n"
   "include([==[${FORGE_PACKAGE_TOOLCHAIN_CACHE}]==])\n"
)
file(
   GENERATE
   OUTPUT "${FORGE_PACKAGE_CONSUMER_CACHE}"
   CONTENT "${FORGE_PACKAGE_CONSUMER_CACHE_CONTENT}"
)

set(FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_PREFIX_PATH ${CMAKE_PREFIX_PATH})
list(REMOVE_DUPLICATES FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_PREFIX_PATH)
set(
   FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_CACHE
   "${CMAKE_BINARY_DIR}/tests/ForgePackageExplicitGlazeDirCache.cmake"
)
string(
   CONCAT FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_CACHE_CONTENT
   "set(Forge_DIR [==[${FORGE_PACKAGE_DIR}]==] CACHE PATH \"Exact Forge test package\" FORCE)\n"
   "set(CMAKE_PREFIX_PATH [==[${FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_PREFIX_PATH}]==] CACHE STRING \"Shared dependency prefixes\" FORCE)\n"
   "set(glaze_DIR [==[${glaze_DIR}]==] CACHE PATH \"Explicit Glaze package hint\" FORCE)\n"
   "${FORGE_PACKAGE_OPENSSL_CACHE_CONTENT}"
   "${FORGE_PACKAGE_BOOST_CACHE_CONTENT}"
   "set(FORGE_EXPECTED_PREFIX_PATH [==[${FORGE_PACKAGE_CONSUMER_PREFIX_PATH}]==] CACHE STRING \"Expected shared dependency prefixes\" FORCE)\n"
   "set(FORGE_EXPECTED_PACKAGE_DIR [==[${FORGE_PACKAGE_DIR}]==] CACHE PATH \"Expected Forge test package\" FORCE)\n"
   "set(FORGE_EXPECTED_GLAZE_DIR [==[${glaze_DIR}]==] CACHE PATH \"Expected Glaze package\" FORCE)\n"
   "include([==[${FORGE_PACKAGE_TOOLCHAIN_CACHE}]==])\n"
)
file(
   GENERATE
   OUTPUT "${FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_CACHE}"
   CONTENT "${FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_CACHE_CONTENT}"
)
set(
   FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS
   -C${FORGE_PACKAGE_CONSUMER_CACHE}
   -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
   -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
   -DCMAKE_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
)
set(_forge_package_openssl_root_argument)
if(DEFINED OPENSSL_ROOT_DIR AND NOT "${OPENSSL_ROOT_DIR}" STREQUAL "")
   set(_forge_package_openssl_root_argument
      "-DFORGE_PACKAGE_TEST_OPENSSL_ROOT_DIR=${OPENSSL_ROOT_DIR}")
endif()

if(TARGET forge_auth_oidc_agent)
   add_library(
      forge_test_oidc_agent_package_stub STATIC
      package_auth_oidc_agent/oidc_agent_stub.cpp
   )
   target_link_libraries(forge_test_oidc_agent_package_stub PRIVATE OIDCAgent::client)
   set_target_properties(
      forge_test_oidc_agent_package_stub
      PROPERTIES
         ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/tests/oidc-agent-package-lib"
   )
   get_target_property(
      FORGE_OIDC_AGENT_PACKAGE_INCLUDE_DIRS
      OIDCAgent::client
      INTERFACE_INCLUDE_DIRECTORIES
   )
   list(GET FORGE_OIDC_AGENT_PACKAGE_INCLUDE_DIRS 0 FORGE_OIDC_AGENT_PACKAGE_INCLUDE_DIR)
   set(FORGE_OIDC_AGENT_PACKAGE_CONFIG_DIR "${CMAKE_BINARY_DIR}/tests/oidc-agent-pkgconfig")
   file(MAKE_DIRECTORY "${FORGE_OIDC_AGENT_PACKAGE_CONFIG_DIR}")
   file(
      GENERATE
      OUTPUT "${FORGE_OIDC_AGENT_PACKAGE_CONFIG_DIR}/liboidc-agent.pc"
      CONTENT
         "Name: liboidc-agent\nDescription: Forge package-test oidc-agent ABI\nVersion: ${OIDCAgent_VERSION}\nLibs: -L$<TARGET_FILE_DIR:forge_test_oidc_agent_package_stub> -lforge_test_oidc_agent_package_stub\nCflags: -I${FORGE_OIDC_AGENT_PACKAGE_INCLUDE_DIR}\n"
   )
endif()

add_test(
   NAME test_forge_package_explicit_glaze_dir
   COMMAND
      ${CMAKE_COMMAND}
      --fresh
      -S ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_json_component
      -B ${CMAKE_BINARY_DIR}/forge-package-codec-json-explicit-glaze-dir
      -G ${CMAKE_GENERATOR}
      -C${FORGE_PACKAGE_EXPLICIT_GLAZE_DIR_CACHE}
      -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
      -DCMAKE_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
)
set_tests_properties(
   test_forge_package_explicit_glaze_dir
   PROPERTIES DEPENDS test_forge_package_install
)

add_custom_target(
   test_forge_package_install
   COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --prefix ${FORGE_PACKAGE_INSTALL_PREFIX} --component dev
   DEPENDS forge
)
if(TARGET forge_expression_worker)
   add_dependencies(test_forge_package_install forge_expression_worker)
endif()
if(TARGET wasm_compiler)
   add_dependencies(test_forge_package_install wasm_compiler)
endif()

if(TARGET forge_expression)
   set(FORGE_EXPRESSION_PACKAGE_TEST_ROOT "" CACHE PATH
      "Nonexistent external directory for installed expression acceptance; empty creates a fresh temporary directory")
   set(_forge_expression_package_test
      "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/package_expression_component/verify_relocation.py"
      --source-root "${CMAKE_SOURCE_DIR}"
      --build-root "${CMAKE_BINARY_DIR}"
      --toolchain-cache "${FORGE_PACKAGE_TOOLCHAIN_CACHE}"
      --worker "$<TARGET_FILE:forge_expression_worker>"
      --generator "${CMAKE_GENERATOR}"
      --cmake "${CMAKE_COMMAND}"
      --configuration "$<CONFIG>"
      --libdir "${CMAKE_INSTALL_LIBDIR}"
      --datadir "${CMAKE_INSTALL_DATADIR}"
      "--boost-dir=${Boost_DIR}")
   foreach(_forge_expression_dependency_prefix IN LISTS CMAKE_PREFIX_PATH)
      list(APPEND _forge_expression_package_test --dependency-prefix "${_forge_expression_dependency_prefix}")
   endforeach()
   if(FORGE_EXPRESSION_PACKAGE_TEST_ROOT)
      list(APPEND _forge_expression_package_test --work-root "${FORGE_EXPRESSION_PACKAGE_TEST_ROOT}")
   endif()
   add_custom_target(test_forge_package_expression_component
      COMMAND ${_forge_expression_package_test} DEPENDS forge forge_expression_worker VERBATIM)
   if(TARGET wasm_compiler)
      add_dependencies(test_forge_package_expression_component wasm_compiler)
   endif()
   add_test(NAME test_forge_package_expression_component COMMAND ${_forge_expression_package_test})
   set_tests_properties(test_forge_package_expression_component PROPERTIES
      DEPENDS test_forge_package_install RUN_SERIAL TRUE TIMEOUT 1800 LABELS "package;expression;macos")
endif()

if(TARGET forge_vm_wasm_compiler AND TARGET wasm_compiler AND UNIX AND FORGE_WAMR_COMPILER_TEST_AS_BYTES)
   set(_forge_package_optimizing_test
      ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_SOURCE_ROOT=${CMAKE_SOURCE_DIR}
      -DFORGE_PACKAGE_TEST_BUILD_ROOT=${CMAKE_BINARY_DIR}/forge-package-vm-wasm-optimizing-component
      -DFORGE_PACKAGE_TEST_CONSUMER_CACHE=${FORGE_PACKAGE_CONSUMER_CACHE}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_BUILD_TYPE=${CMAKE_BUILD_TYPE}
      -DFORGE_PACKAGE_TEST_CTEST_COMMAND=${CMAKE_CTEST_COMMAND}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -DFORGE_PACKAGE_TEST_HELPER=${FORGE_PACKAGE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/forge-wasm-compiler
      -DFORGE_PACKAGE_TEST_AS_BYTES=${FORGE_WAMR_COMPILER_TEST_AS_BYTES}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_optimizing_component/verify_installed.cmake
   )
   add_custom_target(test_forge_package_vm_wasm_optimizing_component
      COMMAND ${_forge_package_optimizing_test}
      DEPENDS test_forge_package_install
   )
   add_test(NAME test_forge_package_vm_wasm_optimizing_component
      COMMAND ${_forge_package_optimizing_test}
   )
   set_tests_properties(test_forge_package_vm_wasm_optimizing_component PROPERTIES
      DEPENDS test_forge_package_install RUN_SERIAL TRUE TIMEOUT 3600 LABELS "package;wamr;optimizing")
else()
   message(STATUS "Skipping installed optimizing/session package test: compiler, UNIX and explicit helper AS limit required")
endif()
add_custom_target(
   test_forge_package_consumer
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_consumer
      ${CMAKE_BINARY_DIR}/forge-package-consumer
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_consumer
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_core_lightweight
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_core_lightweight
      ${CMAKE_BINARY_DIR}/forge-package-core-lightweight
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_core_lightweight
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_asio_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_asio_component
      ${CMAKE_BINARY_DIR}/forge-package-asio-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_asio_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_log_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_log_component
      ${CMAKE_BINARY_DIR}/forge-package-log-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_log_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_cli_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_cli_component
      ${CMAKE_BINARY_DIR}/forge-package-cli-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_cli_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_config_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_core_component
      ${CMAKE_BINARY_DIR}/forge-package-config-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_core_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_config_env_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_env_component
      ${CMAKE_BINARY_DIR}/forge-package-config-env-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_env_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_config_program_options_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_program_options_component
      ${CMAKE_BINARY_DIR}/forge-package-config-program-options-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_program_options_component
   DEPENDS test_forge_package_install
)
set(execution_package_command ${CMAKE_CTEST_COMMAND}
   --build-and-test
   ${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_execution_component
   ${CMAKE_BINARY_DIR}/forge-package-execution-wasm-component
   --build-generator ${CMAKE_GENERATOR}
   --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      -DCMAKE_DISABLE_FIND_PACKAGE_Clang=ON
)
if(FORGE_ENABLE_VM_WASM_LLVM_JIT)
   list(APPEND execution_package_command
      -DCMAKE_DISABLE_FIND_PACKAGE_LLVM=OFF "-DLLVM_DIR=${LLVM_DIR}")
else()
   list(APPEND execution_package_command -DCMAKE_DISABLE_FIND_PACKAGE_LLVM=ON)
endif()
list(APPEND execution_package_command --test-command forge_package_vm_wasm_execution_component)
add_custom_target(test_forge_package_vm_wasm_execution_component
   COMMAND ${execution_package_command} DEPENDS test_forge_package_install)
add_test(NAME test_forge_package_vm_wasm_execution_component COMMAND ${execution_package_command})
set_tests_properties(test_forge_package_vm_wasm_execution_component PROPERTIES DEPENDS test_forge_package_install)

foreach(values_component IN ITEMS api_core_values net_http_values api_wasm)
   set(values_package_command ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_${values_component}_component
      ${CMAKE_BINARY_DIR}/forge-package-${values_component}-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_${values_component}_component
   )
   add_custom_target(test_forge_package_${values_component}_component
      COMMAND ${values_package_command}
      DEPENDS test_forge_package_install
   )
   add_test(NAME test_forge_package_${values_component}_component COMMAND ${values_package_command})
   set_tests_properties(test_forge_package_${values_component}_component PROPERTIES DEPENDS test_forge_package_install)
endforeach()

add_custom_target(
   test_forge_package_api_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_core_component
      ${CMAKE_BINARY_DIR}/forge-package-api-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_api_core_component
   DEPENDS test_forge_package_install
)
# Installed public consumer for true unary void responses. The only supplied
# boundary is in-memory transport; invocation uses the actual Core dispatcher.
set(forge_api_void_response_package_command
   ${CMAKE_CTEST_COMMAND}
   --build-and-test
   ${CMAKE_CURRENT_SOURCE_DIR}/package_api_void_response_component
   ${CMAKE_BINARY_DIR}/forge-package-api-void-response-component
   --build-generator ${CMAKE_GENERATOR}
   --build-options
      ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
      -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
      -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
   --test-command forge_package_api_void_response_component
)
add_custom_target(test_forge_package_api_void_response_component
   COMMAND ${forge_api_void_response_package_command}
   DEPENDS test_forge_package_install
)
add_test(NAME test_forge_package_api_void_response_component
   COMMAND ${forge_api_void_response_package_command})
set_tests_properties(test_forge_package_api_void_response_component PROPERTIES
   DEPENDS test_forge_package_install)

add_custom_target(
   test_forge_package_net_transport_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_transport_component
      ${CMAKE_BINARY_DIR}/forge-package-net-transport-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_transport_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_tcp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tcp_component
      ${CMAKE_BINARY_DIR}/forge-package-net-tcp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_tcp_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_tls_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tls_component
      ${CMAKE_BINARY_DIR}/forge-package-net-tls-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_tls_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_stcp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_stcp_component
      ${CMAKE_BINARY_DIR}/forge-package-net-stcp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_stcp_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_yamux_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_yamux_component
      ${CMAKE_BINARY_DIR}/forge-package-net-yamux-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_yamux_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_http_component
      ${CMAKE_BINARY_DIR}/forge-package-net-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_http_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_websocket_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_websocket_component
      ${CMAKE_BINARY_DIR}/forge-package-net-websocket-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_websocket_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_quic_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_quic_component
      ${CMAKE_BINARY_DIR}/forge-package-net-quic-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_quic_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_p2p_identity_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_p2p_identity_component
      ${CMAKE_BINARY_DIR}/forge-package-net-p2p-identity-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_p2p_identity_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_p2p_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_p2p_component
      ${CMAKE_BINARY_DIR}/forge-package-net-p2p-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_p2p_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_pnet_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_pnet_component
      ${CMAKE_BINARY_DIR}/forge-package-net-pnet-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_pnet_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_net_dns_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_dns_component
      ${CMAKE_BINARY_DIR}/forge-package-net-dns-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_dns_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_otlp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_otlp_component
      ${CMAKE_BINARY_DIR}/forge-package-otlp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_otlp_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_api_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_http_component
      ${CMAKE_BINARY_DIR}/forge-package-api-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_http_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_api_stream_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_stream_component
      ${CMAKE_BINARY_DIR}/forge-package-api-stream-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_stream_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_api_quic_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_quic_component
      ${CMAKE_BINARY_DIR}/forge-package-api-quic-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_quic_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_api_websocket_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_websocket_component
      ${CMAKE_BINARY_DIR}/forge-package-api-websocket-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_websocket_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_api_p2p_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_p2p_component
      ${CMAKE_BINARY_DIR}/forge-package-api-p2p-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_p2p_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_ids_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_ids_component
      ${CMAKE_BINARY_DIR}/forge-package-db-ids-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_ids_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_base32_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base32_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base32-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_codec_base32_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chrono_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chrono_component
      ${CMAKE_BINARY_DIR}/forge-package-chrono-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_chrono_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_core_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_core_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_auth_credential_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_credential_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-credential-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_credential_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_auth_pairing_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_pairing_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-pairing-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_pairing_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_auth_session_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_session_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-session-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_session_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_auth_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_http_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_http_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_digest_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_digest_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-digest-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command ${CMAKE_CTEST_COMMAND} --output-on-failure
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_symmetric_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_symmetric_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-symmetric-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_sodium=ON
      --test-command forge_package_crypto_symmetric_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_signer_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_signer_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-signer-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_signer_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_keystore_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_keystore_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-keystore-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_keystore_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_asymmetric_values_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_asymmetric_values_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-asymmetric-values-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_crypto_asymmetric_values_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_asymmetric_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_asymmetric_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-asymmetric-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_asymmetric_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_pki_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_pki_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-pki-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_pki_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_math_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_math_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-math-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_math_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_bls_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_bls_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-bls-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_bls_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_bn256_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_bn256_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-bn256-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_crypto_bn256_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_crypto_removed_component
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-crypto-removed-component
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_removed_component/expect_configure_failure.cmake
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_compression_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_compression_component
      ${CMAKE_BINARY_DIR}/forge-package-compression-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_compression_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_core_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_core_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_swarm_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_core_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_core_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_swarm_storage_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_storage_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-storage-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_storage_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_swarm_db_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_db_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-db-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_db_component
   DEPENDS test_forge_package_install
)
foreach(swarm_component IN ITEMS protocol conversion api runtime)
   add_custom_target(test_forge_package_swarm_${swarm_component}_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_${swarm_component}_component
         ${CMAKE_BINARY_DIR}/forge-package-swarm-${swarm_component}-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_swarm_${swarm_component}_component
      DEPENDS test_forge_package_install
   )
endforeach()
add_custom_target(
   test_forge_package_chain_protocol_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_protocol_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-protocol-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_protocol_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_transaction_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_transaction_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-transaction-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_transaction_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_api_component
   COMMAND
      ${CMAKE_COMMAND} -E env CMAKE_BUILD_PARALLEL_LEVEL=4
      ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_api_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-api-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_api_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_quorum_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_quorum_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-quorum-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_quorum_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_fork_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_fork_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-fork-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_fork_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_savanna_values_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_savanna_values_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-savanna-values-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_savanna_values_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_chain_savanna_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_savanna_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-savanna-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_savanna_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_vm_wasm_interpret_component
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_INSTALL_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}
      -DFORGE_PACKAGE_TEST_INCLUDEDIR=${CMAKE_INSTALL_INCLUDEDIR}
      -DFORGE_PACKAGE_TEST_RELOCATED_PREFIX=${CMAKE_BINARY_DIR}/forge-package-vm-wasm-interpret-relocated
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_interpret_component
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-vm-wasm-interpret-component
      -DFORGE_PACKAGE_TEST_SOURCE_ROOT=${PROJECT_SOURCE_DIR}
      -DFORGE_PACKAGE_TEST_BUILD_ROOT=${CMAKE_BINARY_DIR}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      "-DFORGE_PACKAGE_TEST_TOOLCHAIN_CACHE=${FORGE_PACKAGE_TOOLCHAIN_CACHE}"
      ${_forge_package_openssl_root_argument}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_WITH_JIT=${FORGE_ENABLE_VM_WASM_LLVM_JIT}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_interpret_component/verify_relocation.cmake
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_core_component
      ${CMAKE_BINARY_DIR}/forge-package-db-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_core_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_authenticated_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_authenticated_component
      ${CMAKE_BINARY_DIR}/forge-package-db-authenticated-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_authenticated_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_object_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_object_component
      ${CMAKE_BINARY_DIR}/forge-package-db-object-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_object_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_blob_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_blob_component
      ${CMAKE_BINARY_DIR}/forge-package-db-blob-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_blob_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_db_revision_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_revision_component
      ${CMAKE_BINARY_DIR}/forge-package-db-revision-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_revision_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_base64_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base64_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base64-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_base64_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_base58_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base58_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base58-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_base58_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_hex_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_hex_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-hex-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_hex_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_json_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_json_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-json-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_json_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_yaml_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_yaml_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-yaml-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_yaml_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_xml_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_xml_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-xml-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
      --test-command forge_package_codec_xml_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_codec_xml_add_subdirectory
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_xml_add_subdirectory
      ${CMAKE_BINARY_DIR}/forge-package-codec-xml-add-subdirectory
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
      --build-target forge_codec_xml_add_subdirectory
      --test-command forge_codec_xml_add_subdirectory
)
add_custom_target(
   test_forge_package_api_transport_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_transport_component
      ${CMAKE_BINARY_DIR}/forge-package-api-transport-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_transport_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_descriptor_surfaces
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_descriptor_surfaces
      ${CMAKE_BINARY_DIR}/forge-package-plugins-descriptor-surfaces
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_descriptor_surfaces
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_net_p2p_node
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_p2p_node
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-p2p-node
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_p2p_node
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_net_p2p_resolver
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_p2p_resolver
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-p2p-resolver
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_p2p_resolver
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_chain_signer
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_chain_signer
      ${CMAKE_BINARY_DIR}/forge-package-plugins-chain-signer
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_chain_signer
   DEPENDS test_forge_package_install
)
if(TARGET forge_auth_appauth)
   add_custom_target(
      test_forge_package_auth_clients
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_clients
         ${CMAKE_BINARY_DIR}/forge-package-auth-clients
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_clients
      DEPENDS test_forge_package_install
   )
endif()
if(TARGET forge_auth_oidc_agent)
   add_custom_target(
      test_forge_package_auth_oidc_agent
      COMMAND
         ${CMAKE_COMMAND} -E env
         "PKG_CONFIG_PATH=${FORGE_OIDC_AGENT_PACKAGE_CONFIG_DIR}"
         ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_oidc_agent
         ${CMAKE_BINARY_DIR}/forge-package-auth-oidc-agent
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_oidc_agent
      DEPENDS test_forge_package_install forge_test_oidc_agent_package_stub
   )
endif()
add_custom_target(
   test_forge_package_plugins_crypto_secrets
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_secrets
      ${CMAKE_BINARY_DIR}/forge-package-plugins-crypto-secrets
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_crypto_secrets
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_net_http_server
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_http_server
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-http-server
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_http_server
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_log_otlp
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_log_otlp
      ${CMAKE_BINARY_DIR}/forge-package-plugins-log-otlp
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_log_otlp
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_app_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_app_component
      ${CMAKE_BINARY_DIR}/forge-package-app
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_app
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_db_store
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_db_store
      ${CMAKE_BINARY_DIR}/forge-package-plugins-db-store
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_db_store
   DEPENDS test_forge_package_install
)
if(FORGE_HAS_MDBX)
   add_custom_target(
      test_forge_package_db_mdbx_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_mdbx_component
         ${CMAKE_BINARY_DIR}/forge-package-db-mdbx-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_db_mdbx_component
      DEPENDS test_forge_package_install
   )
   add_custom_target(
      test_forge_package_db_mdbx_add_subdirectory
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_mdbx_add_subdirectory
         ${CMAKE_BINARY_DIR}/forge-package-db-mdbx-add-subdirectory
         --build-generator ${CMAKE_GENERATOR}
         --build-options
            ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
            -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
         --build-target forge_db_mdbx_add_subdirectory
         --test-command forge_db_mdbx_add_subdirectory
   )
else()
   add_custom_target(
      test_forge_package_db_mdbx_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_mdbx_component: MDBX is not available"
   )
   add_custom_target(
      test_forge_package_db_mdbx_add_subdirectory
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_mdbx_add_subdirectory: MDBX is not available"
   )
endif()
if(FORGE_HAS_ROCKSDB)
   add_custom_target(
      test_forge_package_db_rocksdb_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_rocksdb_component
         ${CMAKE_BINARY_DIR}/forge-package-db-rocksdb-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_db_rocksdb_component
      DEPENDS test_forge_package_install
   )

   add_custom_target(
      test_forge_package_rocksdb_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_rocksdb_component
         ${CMAKE_BINARY_DIR}/forge-package-rocksdb-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_rocksdb_component
      DEPENDS test_forge_package_install
   )

else()
   add_custom_target(
      test_forge_package_db_rocksdb_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_rocksdb_component: RocksDB is not available"
   )
   add_custom_target(
      test_forge_package_rocksdb_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_rocksdb_component: RocksDB is not available"
   )
endif()
add_custom_target(
   test_forge_package_plugins_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_component
      ${CMAKE_BINARY_DIR}/forge-package-plugins-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_component
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_all_missing_dependency
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_all_missing_dependency
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-all-missing-dependency
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_CLANG_DIR=${Clang_DIR}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -DFORGE_PACKAGE_TEST_BUILT_WITH_TUI=${FORGE_HAS_TUI}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_all_missing_dependency/expect_configure_failure.cmake
   DEPENDS test_forge_package_install
)
add_custom_target(
   test_forge_package_plugins_crypto_signer_removed
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_signer_removed
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-plugins-crypto-signer-removed
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_CLANG_DIR=${Clang_DIR}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_signer_removed/expect_configure_failure.cmake
   DEPENDS test_forge_package_install
)

add_test(
   NAME test_forge_package_install
   COMMAND ${CMAKE_COMMAND} --install ${CMAKE_BINARY_DIR} --prefix ${FORGE_PACKAGE_INSTALL_PREFIX} --component dev
)
add_test(
   NAME test_forge_package_consumer
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_consumer
      ${CMAKE_BINARY_DIR}/forge-package-consumer
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_consumer
)
set_tests_properties(test_forge_package_consumer PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_core_lightweight
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_core_lightweight
      ${CMAKE_BINARY_DIR}/forge-package-core-lightweight
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_core_lightweight
)
set_tests_properties(test_forge_package_core_lightweight PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_asio_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_asio_component
      ${CMAKE_BINARY_DIR}/forge-package-asio-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_asio_component
)
set_tests_properties(test_forge_package_asio_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_log_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_log_component
      ${CMAKE_BINARY_DIR}/forge-package-log-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_log_component
)
set_tests_properties(test_forge_package_log_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_cli_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_cli_component
      ${CMAKE_BINARY_DIR}/forge-package-cli-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_cli_component
)
set_tests_properties(test_forge_package_cli_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_config_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_core_component
      ${CMAKE_BINARY_DIR}/forge-package-config-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_core_component
)
set_tests_properties(test_forge_package_config_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_config_env_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_env_component
      ${CMAKE_BINARY_DIR}/forge-package-config-env-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_env_component
)
set_tests_properties(test_forge_package_config_env_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_config_program_options_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_config_program_options_component
      ${CMAKE_BINARY_DIR}/forge-package-config-program-options-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_config_program_options_component
)
set_tests_properties(test_forge_package_config_program_options_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_core_component
      ${CMAKE_BINARY_DIR}/forge-package-api-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Ngtcp2=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
         -DCMAKE_DISABLE_FIND_PACKAGE_Notcurses=ON
      --test-command forge_package_api_core_component
)
set_tests_properties(test_forge_package_api_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_transport_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_transport_component
      ${CMAKE_BINARY_DIR}/forge-package-net-transport-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_transport_component
)
set_tests_properties(test_forge_package_net_transport_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_tcp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tcp_component
      ${CMAKE_BINARY_DIR}/forge-package-net-tcp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_tcp_component
)
set_tests_properties(test_forge_package_net_tcp_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_tls_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tls_component
      ${CMAKE_BINARY_DIR}/forge-package-net-tls-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_tls_component
)
set_tests_properties(test_forge_package_net_tls_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_stcp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_stcp_component
      ${CMAKE_BINARY_DIR}/forge-package-net-stcp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_stcp_component
)
set_tests_properties(test_forge_package_net_stcp_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_yamux_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_yamux_component
      ${CMAKE_BINARY_DIR}/forge-package-net-yamux-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_yamux_component
)
set_tests_properties(test_forge_package_net_yamux_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_http_component
      ${CMAKE_BINARY_DIR}/forge-package-net-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_http_component
)
set_tests_properties(test_forge_package_net_http_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_websocket_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_websocket_component
      ${CMAKE_BINARY_DIR}/forge-package-net-websocket-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_websocket_component
)
set_tests_properties(test_forge_package_net_websocket_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_quic_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_quic_component
      ${CMAKE_BINARY_DIR}/forge-package-net-quic-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_quic_component
)
set_tests_properties(test_forge_package_net_quic_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_p2p_identity_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_p2p_identity_component
      ${CMAKE_BINARY_DIR}/forge-package-net-p2p-identity-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_p2p_identity_component
)
set_tests_properties(test_forge_package_net_p2p_identity_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_p2p_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_p2p_component
      ${CMAKE_BINARY_DIR}/forge-package-net-p2p-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_p2p_component
)
set_tests_properties(test_forge_package_net_p2p_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_pnet_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_pnet_component
      ${CMAKE_BINARY_DIR}/forge-package-net-pnet-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_pnet_component
)
set_tests_properties(test_forge_package_net_pnet_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_net_dns_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_net_dns_component
      ${CMAKE_BINARY_DIR}/forge-package-net-dns-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_net_dns_component
)
set_tests_properties(test_forge_package_net_dns_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_otlp_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_otlp_component
      ${CMAKE_BINARY_DIR}/forge-package-otlp-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_otlp_component
)
set_tests_properties(test_forge_package_otlp_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_http_component
      ${CMAKE_BINARY_DIR}/forge-package-api-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_http_component
)
set_tests_properties(test_forge_package_api_http_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_stream_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_stream_component
      ${CMAKE_BINARY_DIR}/forge-package-api-stream-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_stream_component
)
set_tests_properties(test_forge_package_api_stream_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_quic_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_quic_component
      ${CMAKE_BINARY_DIR}/forge-package-api-quic-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_quic_component
)
set_tests_properties(test_forge_package_api_quic_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_websocket_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_websocket_component
      ${CMAKE_BINARY_DIR}/forge-package-api-websocket-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_websocket_component
)
set_tests_properties(test_forge_package_api_websocket_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_api_p2p_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_p2p_component
      ${CMAKE_BINARY_DIR}/forge-package-api-p2p-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_p2p_component
)
set_tests_properties(test_forge_package_api_p2p_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_db_ids_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_ids_component
      ${CMAKE_BINARY_DIR}/forge-package-db-ids-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_ids_component
)
set_tests_properties(test_forge_package_db_ids_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_base32_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base32_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base32-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_codec_base32_component
)
set_tests_properties(test_forge_package_codec_base32_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chrono_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chrono_component
      ${CMAKE_BINARY_DIR}/forge-package-chrono-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_chrono_component
)
set_tests_properties(test_forge_package_chrono_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_core_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_core_component
)
set_tests_properties(test_forge_package_crypto_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_auth_credential_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_credential_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-credential-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_credential_component
)
set_tests_properties(test_forge_package_auth_credential_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_auth_pairing_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_pairing_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-pairing-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_pairing_component
)
set_tests_properties(test_forge_package_auth_pairing_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_auth_session_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_session_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-session-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_session_component
)
set_tests_properties(test_forge_package_auth_session_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_auth_http_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_http_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-http-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_http_component
)
set_tests_properties(test_forge_package_auth_http_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_digest_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_digest_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-digest-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command ${CMAKE_CTEST_COMMAND} --output-on-failure
)
set_tests_properties(test_forge_package_crypto_digest_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_symmetric_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_symmetric_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-symmetric-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_sodium=ON
      --test-command forge_package_crypto_symmetric_component
)
set_tests_properties(test_forge_package_crypto_symmetric_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_signer_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_signer_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-signer-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_signer_component
)
set_tests_properties(test_forge_package_crypto_signer_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_keystore_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_keystore_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-keystore-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_keystore_component
)
set_tests_properties(test_forge_package_crypto_keystore_component PROPERTIES DEPENDS test_forge_package_install)

foreach(wallet_component IN ITEMS crypto_wallet_component plugins_crypto_wallet)
   add_custom_target(test_forge_package_${wallet_component}
      COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_${wallet_component}
         ${CMAKE_BINARY_DIR}/forge-package-${wallet_component}
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_${wallet_component}
      DEPENDS test_forge_package_install)
   add_test(NAME test_forge_package_${wallet_component}
      COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_${wallet_component}
         ${CMAKE_BINARY_DIR}/forge-package-${wallet_component}
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_${wallet_component})
   set_tests_properties(test_forge_package_${wallet_component} PROPERTIES DEPENDS test_forge_package_install)
endforeach()
add_test(
   NAME test_forge_package_crypto_asymmetric_values_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_asymmetric_values_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-asymmetric-values-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_crypto_asymmetric_values_component
)
set_tests_properties(test_forge_package_crypto_asymmetric_values_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_asymmetric_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_asymmetric_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-asymmetric-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_asymmetric_component
)
set_tests_properties(test_forge_package_crypto_asymmetric_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_pki_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_pki_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-pki-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_pki_component
)
set_tests_properties(test_forge_package_crypto_pki_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_math_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_math_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-math-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_math_component
)
set_tests_properties(test_forge_package_crypto_math_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_bls_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_bls_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-bls-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_crypto_bls_component
)
set_tests_properties(test_forge_package_crypto_bls_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_bn256_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_bn256_component
      ${CMAKE_BINARY_DIR}/forge-package-crypto-bn256-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_OpenSSL=ON
      --test-command forge_package_crypto_bn256_component
)
set_tests_properties(test_forge_package_crypto_bn256_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_crypto_removed_component
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-crypto-removed-component
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_crypto_removed_component/expect_configure_failure.cmake
)
set_tests_properties(test_forge_package_crypto_removed_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_compression_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_compression_component
      ${CMAKE_BINARY_DIR}/forge-package-compression-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_compression_component
)
set_tests_properties(test_forge_package_compression_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_core_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_core_component
)
set_tests_properties(test_forge_package_chain_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_swarm_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_core_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_core_component
)
set_tests_properties(test_forge_package_swarm_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_swarm_storage_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_storage_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-storage-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_storage_component
)
set_tests_properties(test_forge_package_swarm_storage_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_swarm_db_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_db_component
      ${CMAKE_BINARY_DIR}/forge-package-swarm-db-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_swarm_db_component
)
set_tests_properties(test_forge_package_swarm_db_component PROPERTIES DEPENDS test_forge_package_install)
foreach(swarm_component IN ITEMS protocol conversion api runtime)
   add_test(NAME test_forge_package_swarm_${swarm_component}_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_swarm_${swarm_component}_component
         ${CMAKE_BINARY_DIR}/forge-package-swarm-${swarm_component}-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_swarm_${swarm_component}_component
   )
   set_tests_properties(test_forge_package_swarm_${swarm_component}_component PROPERTIES DEPENDS test_forge_package_install)
endforeach()
add_test(
   NAME test_forge_package_chain_protocol_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_protocol_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-protocol-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_protocol_component
)
set_tests_properties(test_forge_package_chain_protocol_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_transaction_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_transaction_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-transaction-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_transaction_component
)
set_tests_properties(test_forge_package_chain_transaction_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_api_component
   COMMAND
      ${CMAKE_COMMAND} -E env CMAKE_BUILD_PARALLEL_LEVEL=4
      ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_api_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-api-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_api_component
)
set_tests_properties(test_forge_package_chain_api_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_quorum_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_quorum_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-quorum-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_quorum_component
)
set_tests_properties(test_forge_package_chain_quorum_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_fork_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_fork_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-fork-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_fork_component
)
set_tests_properties(test_forge_package_chain_fork_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_savanna_values_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_savanna_values_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-savanna-values-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_savanna_values_component
)
set_tests_properties(test_forge_package_chain_savanna_values_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_chain_savanna_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_chain_savanna_component
      ${CMAKE_BINARY_DIR}/forge-package-chain-savanna-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_chain_savanna_component
)
set_tests_properties(test_forge_package_chain_savanna_component PROPERTIES DEPENDS test_forge_package_install)
if(FORGE_ENABLE_TOOLING)
   add_test(
      NAME test_forge_package_tooling_abi_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_tooling_abi_component
         ${CMAKE_BINARY_DIR}/forge-package-tooling-abi-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options
            ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
            -DClang_DIR=${Clang_DIR}
            -DLLVM_DIR=${LLVM_DIR}
         --test-command forge_package_tooling_abi_component
   )
   set_tests_properties(test_forge_package_tooling_abi_component PROPERTIES DEPENDS test_forge_package_install)
   add_test(
      NAME test_forge_package_tooling_attributes_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_tooling_attributes_component
         ${CMAKE_BINARY_DIR}/forge-package-tooling-attributes-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options
            ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
            -DClang_DIR=${Clang_DIR}
            -DLLVM_DIR=${LLVM_DIR}
            -DCMAKE_DISABLE_FIND_PACKAGE_Boost=TRUE
         --test-command forge_package_tooling_attributes_component
   )
   set_tests_properties(test_forge_package_tooling_attributes_component PROPERTIES DEPENDS test_forge_package_install)
   add_test(
      NAME test_forge_package_tooling_validation_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_tooling_validation_component
         ${CMAKE_BINARY_DIR}/forge-package-tooling-validation-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_tooling_validation_component
   )
   set_tests_properties(test_forge_package_tooling_validation_component PROPERTIES DEPENDS test_forge_package_install)
   add_test(
      NAME test_forge_package_tooling_manifest_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_tooling_manifest_component
         ${CMAKE_BINARY_DIR}/forge-package-tooling-manifest-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_tooling_manifest_component
   )
   set_tests_properties(test_forge_package_tooling_manifest_component PROPERTIES DEPENDS test_forge_package_install)
endif()
add_test(
   NAME test_forge_package_vm_wasm_interpret_component
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_INSTALL_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_INSTALL_LIBDIR=${CMAKE_INSTALL_LIBDIR}
      -DFORGE_PACKAGE_TEST_INCLUDEDIR=${CMAKE_INSTALL_INCLUDEDIR}
      -DFORGE_PACKAGE_TEST_RELOCATED_PREFIX=${CMAKE_BINARY_DIR}/forge-package-vm-wasm-interpret-relocated
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_interpret_component
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-vm-wasm-interpret-component
      -DFORGE_PACKAGE_TEST_SOURCE_ROOT=${PROJECT_SOURCE_DIR}
      -DFORGE_PACKAGE_TEST_BUILD_ROOT=${CMAKE_BINARY_DIR}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      "-DFORGE_PACKAGE_TEST_TOOLCHAIN_CACHE=${FORGE_PACKAGE_TOOLCHAIN_CACHE}"
      ${_forge_package_openssl_root_argument}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_WITH_JIT=${FORGE_ENABLE_VM_WASM_LLVM_JIT}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_vm_wasm_interpret_component/verify_relocation.cmake
)
set_tests_properties(test_forge_package_vm_wasm_interpret_component PROPERTIES DEPENDS test_forge_package_install)
if(FORGE_ENABLE_VM_WASM_LLVM_JIT)
   set_tests_properties(test_forge_package_vm_wasm_interpret_component PROPERTIES
      LABELS "vm_wasm_interpret;package;jit;instruction_profile" RUN_SERIAL TRUE)
endif()
add_test(
   NAME test_forge_package_db_core_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_core_component
      ${CMAKE_BINARY_DIR}/forge-package-db-core-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_core_component
)
set_tests_properties(test_forge_package_db_core_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_db_authenticated_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_authenticated_component
      ${CMAKE_BINARY_DIR}/forge-package-db-authenticated-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_authenticated_component
)
set_tests_properties(test_forge_package_db_authenticated_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_db_object_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_object_component
      ${CMAKE_BINARY_DIR}/forge-package-db-object-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_object_component
)
set_tests_properties(test_forge_package_db_object_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_db_blob_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_blob_component
      ${CMAKE_BINARY_DIR}/forge-package-db-blob-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_blob_component
)
set_tests_properties(test_forge_package_db_blob_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_db_revision_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_db_revision_component
      ${CMAKE_BINARY_DIR}/forge-package-db-revision-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_db_revision_component
)
set_tests_properties(test_forge_package_db_revision_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_base64_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base64_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base64-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_base64_component
)
set_tests_properties(test_forge_package_codec_base64_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_base58_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_base58_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-base58-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_base58_component
)
set_tests_properties(test_forge_package_codec_base58_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_hex_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_hex_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-hex-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_hex_component
)
set_tests_properties(test_forge_package_codec_hex_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_json_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_json_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-json-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_json_component
)
set_tests_properties(test_forge_package_codec_json_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_yaml_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_yaml_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-yaml-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_codec_yaml_component
)
set_tests_properties(test_forge_package_codec_yaml_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_xml_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_xml_component
      ${CMAKE_BINARY_DIR}/forge-package-codec-xml-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DCMAKE_DISABLE_FIND_PACKAGE_glaze=ON
      --test-command forge_package_codec_xml_component
)
set_tests_properties(test_forge_package_codec_xml_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_codec_xml_add_subdirectory
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_codec_xml_add_subdirectory
      ${CMAKE_BINARY_DIR}/forge-package-codec-xml-add-subdirectory
      --build-generator ${CMAKE_GENERATOR}
      --build-options
         ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
      --build-target forge_codec_xml_add_subdirectory
      --test-command forge_codec_xml_add_subdirectory
)
add_test(
   NAME test_forge_package_api_transport_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_api_transport_component
      ${CMAKE_BINARY_DIR}/forge-package-api-transport-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_api_transport_component
)
set_tests_properties(test_forge_package_api_transport_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_descriptor_surfaces
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_descriptor_surfaces
      ${CMAKE_BINARY_DIR}/forge-package-plugins-descriptor-surfaces
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_descriptor_surfaces
)
set_tests_properties(test_forge_package_plugins_descriptor_surfaces PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_net_p2p_node
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_p2p_node
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-p2p-node
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_p2p_node
)
set_tests_properties(test_forge_package_plugins_net_p2p_node PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_net_p2p_resolver
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_p2p_resolver
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-p2p-resolver
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_p2p_resolver
)
set_tests_properties(test_forge_package_plugins_net_p2p_resolver PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_chain_signer
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_chain_signer
      ${CMAKE_BINARY_DIR}/forge-package-plugins-chain-signer
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_chain_signer
)
set_tests_properties(test_forge_package_plugins_chain_signer PROPERTIES DEPENDS test_forge_package_install)
if(TARGET forge_auth_appauth)
   add_test(
      NAME test_forge_package_auth_clients
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_clients
         ${CMAKE_BINARY_DIR}/forge-package-auth-clients
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_clients
   )
   set_tests_properties(test_forge_package_auth_clients PROPERTIES DEPENDS test_forge_package_install)
endif()
if(TARGET forge_auth_oidc_agent)
   add_test(
      NAME test_forge_package_auth_oidc_agent
      COMMAND
         ${CMAKE_COMMAND} -E env
         "PKG_CONFIG_PATH=${FORGE_OIDC_AGENT_PACKAGE_CONFIG_DIR}"
         ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_oidc_agent
         ${CMAKE_BINARY_DIR}/forge-package-auth-oidc-agent
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_oidc_agent
   )
   set_tests_properties(test_forge_package_auth_oidc_agent PROPERTIES DEPENDS test_forge_package_install)
endif()
add_test(
   NAME test_forge_package_plugins_crypto_secrets
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_secrets
      ${CMAKE_BINARY_DIR}/forge-package-plugins-crypto-secrets
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_crypto_secrets
)
set_tests_properties(test_forge_package_plugins_crypto_secrets PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_net_http_server
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_net_http_server
      ${CMAKE_BINARY_DIR}/forge-package-plugins-net-http-server
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_net_http_server
)
set_tests_properties(test_forge_package_plugins_net_http_server PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_log_otlp
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_log_otlp
      ${CMAKE_BINARY_DIR}/forge-package-plugins-log-otlp
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_log_otlp
)
set_tests_properties(test_forge_package_plugins_log_otlp PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_app_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_app_component
      ${CMAKE_BINARY_DIR}/forge-package-app
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_app
)
set_tests_properties(test_forge_package_app_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_db_store
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_db_store
      ${CMAKE_BINARY_DIR}/forge-package-plugins-db-store
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_db_store
)
set_tests_properties(test_forge_package_plugins_db_store PROPERTIES DEPENDS test_forge_package_install)
if(FORGE_HAS_MDBX)
   add_test(
      NAME test_forge_package_db_mdbx_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_mdbx_component
         ${CMAKE_BINARY_DIR}/forge-package-db-mdbx-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_db_mdbx_component
   )
   set_tests_properties(
      test_forge_package_db_mdbx_component
      PROPERTIES DEPENDS test_forge_package_install
   )
   add_test(
      NAME test_forge_package_db_mdbx_add_subdirectory
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_mdbx_add_subdirectory
         ${CMAKE_BINARY_DIR}/forge-package-db-mdbx-add-subdirectory
         --build-generator ${CMAKE_GENERATOR}
         --build-options
            ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
            -DFORGE_SOURCE_DIR=${CMAKE_SOURCE_DIR}
         --build-target forge_db_mdbx_add_subdirectory
         --test-command forge_db_mdbx_add_subdirectory
   )
else()
   add_test(
      NAME test_forge_package_db_mdbx_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_mdbx_component: MDBX is not available"
   )
   add_test(
      NAME test_forge_package_db_mdbx_add_subdirectory
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_mdbx_add_subdirectory: MDBX is not available"
   )
endif()
if(FORGE_HAS_ROCKSDB)
   add_test(
      NAME test_forge_package_db_rocksdb_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_db_rocksdb_component
         ${CMAKE_BINARY_DIR}/forge-package-db-rocksdb-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_db_rocksdb_component
   )
   set_tests_properties(test_forge_package_db_rocksdb_component PROPERTIES DEPENDS test_forge_package_install)

   add_test(
      NAME test_forge_package_rocksdb_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_rocksdb_component
         ${CMAKE_BINARY_DIR}/forge-package-rocksdb-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_rocksdb_component
   )
   set_tests_properties(test_forge_package_rocksdb_component PROPERTIES DEPENDS test_forge_package_install)

else()
   add_test(
      NAME test_forge_package_db_rocksdb_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_db_rocksdb_component: RocksDB is not available"
   )
   add_test(
      NAME test_forge_package_rocksdb_component
      COMMAND ${CMAKE_COMMAND} -E echo "Skipping test_forge_package_rocksdb_component: RocksDB is not available"
   )
endif()
add_test(
   NAME test_forge_package_plugins_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_component
      ${CMAKE_BINARY_DIR}/forge-package-plugins-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_plugins_component
)
set_tests_properties(test_forge_package_plugins_component PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_all_missing_dependency
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_all_missing_dependency
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-all-missing-dependency
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_CLANG_DIR=${Clang_DIR}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -DFORGE_PACKAGE_TEST_BUILT_WITH_TUI=${FORGE_HAS_TUI}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_all_missing_dependency/expect_configure_failure.cmake
)
set_tests_properties(test_forge_package_all_missing_dependency PROPERTIES DEPENDS test_forge_package_install)
add_test(
   NAME test_forge_package_plugins_crypto_signer_removed
   COMMAND ${CMAKE_COMMAND}
      -DFORGE_PACKAGE_TEST_SOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_signer_removed
      -DFORGE_PACKAGE_TEST_BINARY_DIR=${CMAKE_BINARY_DIR}/forge-package-plugins-crypto-signer-removed
      -DFORGE_PACKAGE_TEST_PREFIX=${FORGE_PACKAGE_INSTALL_PREFIX}
      -DFORGE_PACKAGE_TEST_GENERATOR=${CMAKE_GENERATOR}
      -DFORGE_PACKAGE_TEST_CXX_COMPILER=${CMAKE_CXX_COMPILER}
      -DFORGE_PACKAGE_TEST_C_COMPILER=${CMAKE_C_COMPILER}
      -DFORGE_PACKAGE_TEST_OSX_SYSROOT=${CMAKE_OSX_SYSROOT}
      -DFORGE_PACKAGE_TEST_CLANG_DIR=${Clang_DIR}
      -DFORGE_PACKAGE_TEST_LLVM_DIR=${LLVM_DIR}
      -P ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_crypto_signer_removed/expect_configure_failure.cmake
)
set_tests_properties(test_forge_package_plugins_crypto_signer_removed PROPERTIES DEPENDS test_forge_package_install)
add_custom_target(
   test_forge_package_auth_oauth2_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_oauth2_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-oauth2-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_oauth2_component
   DEPENDS test_forge_package_install
)
add_test(
   NAME test_forge_package_auth_oauth2_component
   COMMAND ${CMAKE_CTEST_COMMAND}
      --build-and-test
      ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_oauth2_component
      ${CMAKE_BINARY_DIR}/forge-package-auth-oauth2-component
      --build-generator ${CMAKE_GENERATOR}
      --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
      --test-command forge_package_auth_oauth2_component
)
set_tests_properties(test_forge_package_auth_oauth2_component PROPERTIES DEPENDS test_forge_package_install)

option(FORGE_BUILD_AUTH_LIVE_TESTS "Build opt-in authentication acceptance drivers" OFF)
if(FORGE_BUILD_AUTH_LIVE_TESTS)
   add_subdirectory(auth/live)
   if(TARGET forge_auth_liboauth2)
      add_executable(forge_auth_live_resource integration/auth/resource_driver.cpp)
      target_link_libraries(forge_auth_live_resource PRIVATE
         forge_auth_liboauth2 forge_api_auth forge_api_http forge_api_websocket
         forge_net_http forge_net_websocket forge_codec_json forge_raw forge_asio)
   endif()
endif()

if(TARGET forge_auth_liboauth2)
   add_custom_target(
      test_forge_package_auth_liboauth2_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_liboauth2_component
         ${CMAKE_BINARY_DIR}/forge-package-auth-liboauth2-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_liboauth2_component
      DEPENDS test_forge_package_install
   )
   add_test(
      NAME test_forge_package_auth_liboauth2_component
      COMMAND ${CMAKE_CTEST_COMMAND}
         --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_auth_liboauth2_component
         ${CMAKE_BINARY_DIR}/forge-package-auth-liboauth2-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_auth_liboauth2_component
   )
   set_tests_properties(test_forge_package_auth_liboauth2_component PROPERTIES DEPENDS test_forge_package_install)
endif()

if(TARGET forge_net_tlsnotary_values)
   add_test(NAME test_forge_package_net_tlsnotary_values_component
      COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tlsnotary_values_component
         ${CMAKE_BINARY_DIR}/forge-package-net-tlsnotary-values-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_net_tlsnotary_values_component)
   set_tests_properties(test_forge_package_net_tlsnotary_values_component PROPERTIES
      DEPENDS test_forge_package_install TIMEOUT 180)
endif()

if(TARGET forge_net_tlsnotary)
   add_executable(forge_tlsnotary_fault_worker tlsnotary/worker_fault.cpp)
   add_executable(test_forge_net_tlsnotary tlsnotary/runtime_tests.cpp)
   target_link_libraries(test_forge_net_tlsnotary PRIVATE forge_net_tlsnotary forge_net_tcp forge_crypto_pki forge_log OpenSSL::SSL)
   target_compile_definitions(test_forge_net_tlsnotary PRIVATE
      FORGE_TLSNOTARY_WORKER_PATH="${FORGE_TLSNOTARY_WORKER}"
      FORGE_TLSNOTARY_FAULT_WORKER="$<TARGET_FILE:forge_tlsnotary_fault_worker>"
      FORGE_TLSNOTARY_TEST_OUTPUT="${CMAKE_CURRENT_BINARY_DIR}")
   add_dependencies(test_forge_net_tlsnotary forge_tlsnotary_fault_worker)
   add_test(NAME test_forge_net_tlsnotary COMMAND test_forge_net_tlsnotary)
   set_tests_properties(test_forge_net_tlsnotary PROPERTIES TIMEOUT 450)
   add_executable(test_forge_net_tlsnotary_exchange tlsnotary/exchange_tests.cpp)
   target_link_libraries(test_forge_net_tlsnotary_exchange PRIVATE
      forge_net_tlsnotary forge_net_tcp forge_crypto_pki forge_crypto_asymmetric
      forge_crypto_exchange forge_raw OpenSSL::SSL)
   target_compile_definitions(test_forge_net_tlsnotary_exchange PRIVATE
      FORGE_TLSNOTARY_WORKER_PATH="${FORGE_TLSNOTARY_WORKER}")
   add_test(NAME test_forge_net_tlsnotary_exchange COMMAND test_forge_net_tlsnotary_exchange)
   set_tests_properties(test_forge_net_tlsnotary_exchange PROPERTIES TIMEOUT 180)
   add_executable(test_forge_net_tlsnotary_evidence tlsnotary/evidence_tests.cpp)
   target_link_libraries(test_forge_net_tlsnotary_evidence PRIVATE
      forge_net_tlsnotary forge_net_tcp forge_crypto_pki forge_crypto_asymmetric forge_raw OpenSSL::SSL)
   target_compile_definitions(test_forge_net_tlsnotary_evidence PRIVATE
      FORGE_TLSNOTARY_WORKER_PATH="${FORGE_TLSNOTARY_WORKER}"
      FORGE_TLSNOTARY_FAULT_WORKER="$<TARGET_FILE:forge_tlsnotary_fault_worker>"
      FORGE_TLSNOTARY_TEST_OUTPUT="${CMAKE_CURRENT_BINARY_DIR}")
   add_dependencies(test_forge_net_tlsnotary_evidence forge_tlsnotary_fault_worker)
   add_test(NAME test_forge_net_tlsnotary_evidence COMMAND test_forge_net_tlsnotary_evidence)
   set_tests_properties(test_forge_net_tlsnotary_evidence PROPERTIES TIMEOUT 180)
   add_executable(test_forge_plugins_net_tlsnotary_session tlsnotary/plugin_tests.cpp)
   target_link_libraries(test_forge_plugins_net_tlsnotary_session PRIVATE forge_plugins_net_tlsnotary_session forge_net_tcp forge_crypto_pki OpenSSL::SSL)
   target_compile_definitions(test_forge_plugins_net_tlsnotary_session PRIVATE FORGE_TLSNOTARY_WORKER_PATH="${FORGE_TLSNOTARY_WORKER}")
   add_test(NAME test_forge_plugins_net_tlsnotary_session COMMAND test_forge_plugins_net_tlsnotary_session)
   set_tests_properties(test_forge_plugins_net_tlsnotary_session PROPERTIES TIMEOUT 120)
   add_test(NAME test_forge_package_net_tlsnotary_component
      COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tlsnotary_component
         ${CMAKE_BINARY_DIR}/forge-package-net-tlsnotary-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
         --test-command forge_package_net_tlsnotary_component
            "${FORGE_PACKAGE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBEXECDIR}/forge/forge-tlsnotary-worker")
   set_tests_properties(test_forge_package_net_tlsnotary_component PROPERTIES DEPENDS test_forge_package_install TIMEOUT 180)
   add_test(NAME test_forge_package_net_tlsnotary_leaf_component
      COMMAND ${CMAKE_CTEST_COMMAND} --build-and-test
         ${CMAKE_CURRENT_SOURCE_DIR}/package_net_tlsnotary_component
         ${CMAKE_BINARY_DIR}/forge-package-net-tlsnotary-leaf-component
         --build-generator ${CMAKE_GENERATOR}
         --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS} -DFORGE_TLSNOTARY_TEST_PLUGIN=OFF
         --test-command forge_package_net_tlsnotary_component
            "${FORGE_PACKAGE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBEXECDIR}/forge/forge-tlsnotary-worker")
   set_tests_properties(test_forge_package_net_tlsnotary_leaf_component PROPERTIES DEPENDS test_forge_package_install TIMEOUT 180)
endif()

set(_forge_swarm_plugin_consumer
   ${CMAKE_CTEST_COMMAND} --build-and-test
   ${CMAKE_CURRENT_SOURCE_DIR}/package_plugins_swarm_node_component
   ${CMAKE_BINARY_DIR}/forge-package-plugins-swarm-node-component
   --build-generator ${CMAKE_GENERATOR}
   --build-options ${FORGE_PACKAGE_CONSUMER_BUILD_OPTIONS}
   --test-command forge_package_plugins_swarm_node_component)
add_custom_target(test_forge_package_plugins_swarm_node_component
   COMMAND ${_forge_swarm_plugin_consumer} DEPENDS test_forge_package_install)
add_test(NAME test_forge_package_plugins_swarm_node_component COMMAND ${_forge_swarm_plugin_consumer})
set_tests_properties(test_forge_package_plugins_swarm_node_component PROPERTIES
   DEPENDS test_forge_package_install TIMEOUT 900)
