# Luma compiler (stage 0, written in C++)
#
#   cmake -B build && cmake --build build    build build/luma
#   ctest --test-dir build                   run all tests (or tests/run.sh [update] [folder | folder/test ...])

cmake_minimum_required(VERSION 3.20)
project(luma LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Debug)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)  # for the editor

file(GLOB_RECURSE SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(luma ${SOURCES})
target_include_directories(luma PRIVATE src)
target_compile_options(luma PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wmissing-declarations)

enable_testing()
add_test(NAME golden COMMAND tests/run.sh WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(golden PROPERTIES ENVIRONMENT LUMA=$<TARGET_FILE:luma>)
