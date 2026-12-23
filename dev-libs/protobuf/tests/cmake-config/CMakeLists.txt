# SPDX-License-Identifier: MIT
# Test for haikuports#11718: protobuf_devel must provide the CMake package
# config (find_package(Protobuf CONFIG)) with working imported targets.
cmake_minimum_required(VERSION 3.16)
project(protobuf_cmake_config_test CXX)
find_package(Protobuf CONFIG REQUIRED)
message(STATUS "Protobuf_VERSION=${Protobuf_VERSION} from ${Protobuf_DIR}")
add_executable(hello main.cpp hello.proto)
target_link_libraries(hello PRIVATE protobuf::libprotobuf)
protobuf_generate(TARGET hello LANGUAGE cpp)
target_include_directories(hello PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
