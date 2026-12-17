# Reproducer for haikuports#13367: a CMake project that uses the exported
# miniupnpc::miniupnpc target. Configure fails when the exported
# INTERFACE_INCLUDE_DIRECTORIES names a directory that does not exist.
#   cmake -S <this dir> -B build && cmake --build build && build/consumer
cmake_minimum_required(VERSION 3.10)
project(miniupnpc_consumer C)
find_package(miniupnpc REQUIRED)
add_executable(consumer main.c)
target_link_libraries(consumer miniupnpc::miniupnpc)
