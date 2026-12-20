cmake_minimum_required(VERSION 3.25)
project(opengui VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(OG_BUILD_TESTS "Build opengui tests" ON)
option(OG_BUILD_EXAMPLES "Build opengui examples" ON)

# ---------------------------------------------------------------------------
# Core library
# ---------------------------------------------------------------------------
file(GLOB_RECURSE OG_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(FILTER OG_SOURCES EXCLUDE REGEX "/platform/")

# Platform backends are selected per-OS so headers stay macro-free.
if(WIN32)
    file(GLOB_RECURSE OG_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/win32/*.cpp")
else()
    file(GLOB_RECURSE OG_PLATFORM_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/null/*.cpp")
endif()

add_library(og STATIC ${OG_SOURCES} ${OG_PLATFORM_SOURCES})
add_library(og::og ALIAS og)

target_include_directories(og
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>)

target_compile_features(og PUBLIC cxx_std_20)

if(WIN32)
    target_link_libraries(og PUBLIC user32 gdi32)
endif()

if(MSVC)
    target_compile_options(og PRIVATE /W4 /permissive-)
else()
    target_compile_options(og PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------
if(OG_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# ---------------------------------------------------------------------------
# Examples
# ---------------------------------------------------------------------------
if(OG_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()
