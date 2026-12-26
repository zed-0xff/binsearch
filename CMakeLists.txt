cmake_minimum_required(VERSION 3.14)
project(binsearch VERSION 1.0 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(OpenSSL REQUIRED)

set(COMMON_SOURCES
    units.cpp
    file_or_dev_size.cpp
    hash/lookup3.c
    hash/vcrc32.c
)

add_executable(binsearch main.cpp ${COMMON_SOURCES})
target_link_libraries(binsearch PRIVATE OpenSSL::SSL OpenSSL::Crypto)
target_compile_options(binsearch PRIVATE -O2)

# Tests
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(binsearch_tests
    tests/test_units.cpp
    tests/test_finder.cpp
    tests/test_reader.cpp
    units.cpp
    file_or_dev_size.cpp
)
target_include_directories(binsearch_tests PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(binsearch_tests PRIVATE GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(binsearch_tests)
