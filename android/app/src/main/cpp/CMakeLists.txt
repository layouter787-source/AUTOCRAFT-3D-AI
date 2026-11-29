# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.22.1)
project(autocraft_android LANGUAGES CXX)

# The core is platform-neutral C++17 and is unit-tested on the host (android/core/tests).
set(AUTOCRAFT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../../core" "${CMAKE_CURRENT_BINARY_DIR}/core")

add_library(autocraft_jni SHARED jni_bridge.cpp)
target_link_libraries(autocraft_jni PRIVATE autocraft_core)
target_compile_options(autocraft_jni PRIVATE -Wall -Wextra -fvisibility=hidden)
