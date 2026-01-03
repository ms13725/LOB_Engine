cmake_minimum_required(VERSION 3.20)
project(LOB_Engine)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include_directories(include)

enable_testing()
include(FetchContent)
FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/heads/main.zip
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(LOB_Engine src/main.cpp)
add_executable(LOB_Tests tests/tests.cpp)

target_link_libraries(LOB_Tests PRIVATE GTest::gtest_main)