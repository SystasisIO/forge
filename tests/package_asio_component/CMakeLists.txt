cmake_minimum_required(VERSION 3.31)

project(forge-package-asio-component LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Forge CONFIG REQUIRED COMPONENTS asio)

add_executable(forge_package_asio_component main.cpp)
target_link_libraries(forge_package_asio_component PRIVATE Forge::forge_asio)

# Replacement allocation functions must stay in their own process.
add_executable(forge_package_asio_task_admission ../asio/task_admission_tests.cpp)
target_link_libraries(forge_package_asio_task_admission PRIVATE Forge::forge_asio)

enable_testing()
add_test(NAME asio_component COMMAND forge_package_asio_component)
add_test(NAME asio_task_admission COMMAND forge_package_asio_task_admission)
set_tests_properties(asio_task_admission PROPERTIES TIMEOUT 30)
