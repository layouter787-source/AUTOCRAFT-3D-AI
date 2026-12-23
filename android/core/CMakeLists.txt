# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.22)
project(autocraft_core VERSION 0.1.0 LANGUAGES CXX)

option(AUTOCRAFT_BUILD_TESTS "Build host unit tests" ON)
option(AUTOCRAFT_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(AUTOCRAFT_SANITIZE "Enable ASan/UBSan (host builds only)" OFF)

add_library(autocraft_core STATIC
  src/command.cpp
  src/engine.cpp
  src/primitives.cpp
  src/project_io.cpp
  src/scene.cpp
  src/validation.cpp
)
target_include_directories(autocraft_core PUBLIC include)
target_compile_features(autocraft_core PUBLIC cxx_std_17)
set_target_properties(autocraft_core PROPERTIES
  POSITION_INDEPENDENT_CODE ON
  CXX_EXTENSIONS OFF
)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  target_compile_options(autocraft_core PRIVATE -Wall -Wextra -Wpedantic)
  if(AUTOCRAFT_WARNINGS_AS_ERRORS)
    target_compile_options(autocraft_core PRIVATE -Werror)
  endif()
endif()

if(NOT ANDROID)
  find_package(Threads REQUIRED)
  target_link_libraries(autocraft_core PUBLIC Threads::Threads)
  if(AUTOCRAFT_SANITIZE)
    set(_autocraft_san -fsanitize=address,undefined -fno-omit-frame-pointer)
    target_compile_options(autocraft_core PUBLIC ${_autocraft_san})
    target_link_options(autocraft_core PUBLIC ${_autocraft_san})
  endif()
endif()

if(AUTOCRAFT_BUILD_TESTS)
  enable_testing()
  add_executable(autocraft_core_tests tests/core_tests.cpp)
  target_link_libraries(autocraft_core_tests PRIVATE autocraft_core)
  if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(autocraft_core_tests PRIVATE -Wall -Wextra -Wpedantic)
    if(AUTOCRAFT_WARNINGS_AS_ERRORS)
      target_compile_options(autocraft_core_tests PRIVATE -Werror)
    endif()
  endif()
  add_test(NAME autocraft_core_tests COMMAND autocraft_core_tests)
endif()
