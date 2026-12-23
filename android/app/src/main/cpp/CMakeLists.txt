# SPDX-License-Identifier: GPL-2.0-or-later
cmake_minimum_required(VERSION 3.22.1)
project(autocraft_android LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Keep the mobile scene engine independent from Blender's desktop build.
set(AUTOCRAFT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../../../../core"
                 "${CMAKE_CURRENT_BINARY_DIR}/autocraft_core")

# NativeActivity glue is provided by the selected NDK.
if(DEFINED CMAKE_ANDROID_NDK AND NOT CMAKE_ANDROID_NDK STREQUAL "")
    set(AUTOCRAFT_NDK_ROOT "${CMAKE_ANDROID_NDK}")
elseif(DEFINED ANDROID_NDK AND NOT ANDROID_NDK STREQUAL "")
    set(AUTOCRAFT_NDK_ROOT "${ANDROID_NDK}")
else()
    set(AUTOCRAFT_NDK_ROOT "$ENV{ANDROID_NDK}")
endif()

set(NATIVE_APP_GLUE_DIR "${AUTOCRAFT_NDK_ROOT}/sources/android/native_app_glue")
if(NOT EXISTS "${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c")
    message(FATAL_ERROR "Android NDK native_app_glue missing: ${NATIVE_APP_GLUE_DIR}")
endif()

add_library(native_app_glue STATIC
    "${NATIVE_APP_GLUE_DIR}/android_native_app_glue.c"
)
target_include_directories(native_app_glue PUBLIC "${NATIVE_APP_GLUE_DIR}")

add_library(main SHARED native_main.cpp)
target_include_directories(main PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/third_party")
target_compile_features(main PRIVATE cxx_std_17)
target_compile_options(main PRIVATE
    -O2
    -fvisibility=hidden
    -ffunction-sections
    -fdata-sections
    -Wall
    -Wextra
)

find_library(ANDROID_LIB android)
find_library(LOG_LIB log)
find_library(EGL_LIB EGL)
find_library(GLES_LIB GLESv3)

target_link_libraries(main PRIVATE
    autocraft_core
    native_app_glue
    ${ANDROID_LIB}
    ${LOG_LIB}
    ${EGL_LIB}
    ${GLES_LIB}
)

# NativeActivity loads libmain.so and looks up ANativeActivity_onCreate.
target_link_options(main PRIVATE "-u" "ANativeActivity_onCreate")
