cmake_minimum_required(VERSION 3.25)

project(fix_parser VERSION 0.1.0 LANGUAGES CXX)

add_library(fix INTERFACE)
add_library(fix::fix ALIAS fix)
target_include_directories(fix INTERFACE "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>")
target_compile_features(fix INTERFACE cxx_std_20)

if(NOT PROJECT_IS_TOP_LEVEL)
    return()
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(FIX_WARNINGS_AS_ERRORS "Treat project warnings as errors" ON)
option(FIX_BUILD_TESTS "Build unit tests" ON)
option(FIX_BUILD_BENCHMARKS "Build benchmarks" OFF)

add_library(fix_warnings INTERFACE)
add_library(fix::warnings ALIAS fix_warnings)
if(MSVC OR CMAKE_CXX_COMPILER_FRONTEND_VARIANT STREQUAL "MSVC")
    target_compile_options(fix_warnings INTERFACE /W4 $<$<BOOL:${FIX_WARNINGS_AS_ERRORS}>:/WX>)
elseif(CMAKE_CXX_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(fix_warnings INTERFACE
        -Wall -Wextra -Wpedantic $<$<BOOL:${FIX_WARNINGS_AS_ERRORS}>:-Werror>
        -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wcast-align
        -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
        -Wdouble-promotion -Wimplicit-fallthrough)
endif()

if(FIX_BUILD_TESTS OR FIX_BUILD_BENCHMARKS)
    include(FetchContent)
endif()

if(FIX_BUILD_TESTS)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE
        SYSTEM
        FIND_PACKAGE_ARGS NAMES GTest)
    set(INSTALL_GTEST OFF)
    set(BUILD_GMOCK OFF)
    if(MSVC)
        set(gtest_force_shared_crt ON)
    endif()
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_subdirectory(tests)
endif()

if(FIX_BUILD_BENCHMARKS)
    set(benchmark_version 1.9.4)
    FetchContent_Declare(benchmark
        GIT_REPOSITORY https://github.com/google/benchmark.git
        GIT_TAG        v${benchmark_version}
        GIT_SHALLOW    TRUE
        SYSTEM
        FIND_PACKAGE_ARGS ${benchmark_version} EXACT)
    set(BENCHMARK_ENABLE_TESTING OFF)
    set(BENCHMARK_ENABLE_INSTALL OFF)
    FetchContent_MakeAvailable(benchmark)

    add_subdirectory(bench)
endif()
