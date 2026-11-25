cmake_minimum_required(VERSION 3.25)

project(fix_parser VERSION 0.1.0 LANGUAGES CXX)

add_library(fix INTERFACE)
add_library(fix::fix ALIAS fix)
target_include_directories(fix INTERFACE include)
target_compile_features(fix INTERFACE cxx_std_20)

if(NOT CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    return()
endif()

set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_library(fix_warnings INTERFACE)
add_library(fix::warnings ALIAS fix_warnings)
target_compile_options(fix_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Werror
    -Wshadow -Wconversion -Wsign-conversion -Wold-style-cast -Wcast-align
    -Wnon-virtual-dtor -Woverloaded-virtual -Wnull-dereference
    -Wdouble-promotion -Wimplicit-fallthrough)

option(FIX_BUILD_TESTS "Build unit tests" ON)

if(FIX_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE
        SYSTEM)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    set(BUILD_GMOCK   OFF CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()
    add_subdirectory(tests)
endif()
