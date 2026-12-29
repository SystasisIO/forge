# Chain ABI conversion moves to the chain_api_json package component

The host module `forge.chain.api.abi` now belongs to
[`chain_api_json`](../../libraries/chain/api_json/README.md).
The `chain_api` component and `Forge::forge_chain_api` target no longer provide
that module or its implementation. This breaks the CMake package contract.
The C++ module name, namespace, types, signatures, error behavior, JSON
conversion rules and binary encodings are unchanged. No wire or persisted
data migration is required.

## Consumer migration

For a library whose public module interface (`.cppm`) imports or re-exports
`forge.chain.api.abi`, declare the dependency directly and publicly.

```cmake
find_package(Forge CONFIG REQUIRED COMPONENTS chain_api_json)
target_link_libraries(my_library PUBLIC Forge::forge_chain_api_json)
```

Use `PRIVATE` for an executable or an implementation-only import in a
`.cpp` file. With Forge as a subdirectory, the native target is
`forge_chain_api_json`. Keep `chain_api` and `Forge::forge_chain_api` for
consumers of other Chain API modules. Code importing `forge.codec.json`
also requests `codec_json` and links `Forge::forge_codec_json` directly.

If a downstream package exports the library, resolve the new dependency
in its installed configuration before importing the exported targets.
This includes static libraries that forward a private link dependency.

```cmake
include(CMakeFindDependencyMacro)
find_dependency(Forge CONFIG COMPONENTS chain_api_json)
include("${CMAKE_CURRENT_LIST_DIR}/MyLibraryTargets.cmake")
```

Extend an existing Forge component list when present. Regenerate and
reinstall the package, then rebuild consumers against the matching Forge
installation. Verify a separate consumer can import the public module
using only the downstream package.

## Release policy

The package contract is Stable by default. This incompatible change
requires a MAJOR release. A MINOR release is possible only with explicit
maintainer approval of this specific pre-stabilization package break.
This note grants no such approval. A PATCH release cannot include it.
