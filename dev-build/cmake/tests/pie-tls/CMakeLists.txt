# Reproducer for haikuports#4316: an executable built with
# CMAKE_POSITION_INDEPENDENT_CODE that uses thread-local variables must link
# and run, with and without PIE linking (CMP0083 + CheckPIESupported).
cmake_minimum_required(VERSION 3.16)
project(pie_tls CXX)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
add_executable(pie_tls main.cpp)
if(PIE_LINK)
  include(CheckPIESupported)
  check_pie_supported()
endif()
