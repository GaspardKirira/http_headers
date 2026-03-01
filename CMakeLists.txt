cmake_minimum_required(VERSION 3.20)
project(http_headers LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(http_headers INTERFACE)
add_library(http_headers::http_headers ALIAS http_headers)

target_include_directories(http_headers INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
  $<INSTALL_INTERFACE:include>
)

if (MSVC)
  target_compile_options(http_headers INTERFACE /W4 /permissive-)
else()
  target_compile_options(http_headers INTERFACE -Wall -Wextra -Wpedantic)
endif()

include(CTest)
enable_testing()

add_executable(http_headers_basic_test tests/test_basic.cpp)
target_link_libraries(http_headers_basic_test PRIVATE http_headers::http_headers)
add_test(NAME http_headers.basic COMMAND http_headers_basic_test)
