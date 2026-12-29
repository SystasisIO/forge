# Native SDK dependency update

Native Forge and its installed CMake consumers require Boost 1.91.0 exactly.
Rebuild all C++ modules and binaries using one Boost prefix, including the
libraries requested by optional components. Point Boost_DIR at the directory
containing BoostConfig.cmake in that prefix. Clear inherited compiler include
paths before configuring and compiling. Do not reuse modules built with 1.90.

Asio cancellation scopes require standard atomic waiting. On macOS set a
deployment target of 14.4 or later for both builds. Do not force the Asio
feature macro. The fallback strand allocator can fail before it has a service
for cleanup. The installed Asio component test now exercises the same
allocation failures as the source build, in a separate process.

The guest contract SDK still accepts its existing Boost header versions.
This dependency update requires no changes to guest payloads or stored records.
