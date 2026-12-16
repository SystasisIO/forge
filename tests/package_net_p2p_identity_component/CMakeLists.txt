cmake_minimum_required(VERSION 3.31)

project(forge-package-net-p2p-identity-component LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_DISABLE_FIND_PACKAGE_Ngtcp2 ON)
find_package(Forge CONFIG REQUIRED COMPONENTS net_p2p_identity)

include("${CMAKE_CURRENT_LIST_DIR}/../package_dependency_boundary.cmake")
set(forbidden_dependencies
   "^Forge::forge_(net_p2p$|net_(transport|tcp|stcp|quic|tls|pnet|yamux|dns|http|websocket)(_|$)|asio$|app$|api_transport$|plugins_|db_)")
forge_package_assert_dependency_boundary(Forge::forge_net_p2p_identity "${forbidden_dependencies}")

add_executable(forge_package_net_p2p_identity_component main.cpp)
target_link_libraries(forge_package_net_p2p_identity_component PRIVATE Forge::forge_net_p2p_identity)
