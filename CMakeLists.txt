cmake_minimum_required(VERSION 3.13)
project(sandpiper VERSION 26.12.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(OPTIONS)

add_subdirectory(src/support)
add_subdirectory(src/ui)
add_subdirectory(src/pty)
add_subdirectory(src/terminal)
add_subdirectory(src/sand-cli)

option(ENABLE_TESTS "Enable tests" ON)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
    message(STATUS "Release build")
    set(OPTIONS ${OPTIONS} RELEASE)
    set(ENABLE_TESTS OFF)
elseif (CMAKE_BUILD_TYPE STREQUAL "Debug")
    message(STATUS "Debug build")
    set(OPTIONS ${OPTIONS} DEBUG)
else()
    message(STATUS "Default build")
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Build type" FORCE)
    set(OPTIONS ${OPTIONS} DEFAULT)
endif()

if (ENABLE_TESTS)
    set(OPTIONS ${OPTIONS} TEST)
    message(STATUS "Tests enabled")
    enable_testing()
    add_subdirectory(tests)
endif()

add_executable(sandpiper
    src/main.cc
)

target_link_libraries(sandpiper PRIVATE pty ui terminal support)

find_package(Git QUIET)

if(GIT_FOUND)
    execute_process(
        COMMAND ${GIT_EXECUTABLE} rev-parse --short HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE GIT_SHORT_HASH
        OUTPUT_STRIP_TRAILING_WHITESPACE
    )
endif()

if(NOT GIT_SHORT_HASH)
    set(GIT_SHORT_HASH "unknown")
endif()

list(JOIN OPTIONS " " OPTIONS_STR)

target_compile_definitions(support PUBLIC
    SANDPIPER_VERSION="${PROJECT_VERSION}"
    CMAKE_VERSION_STR="${CMAKE_VERSION}"
    GIT_SHORT_HASH="${GIT_SHORT_HASH}"
    OPTIONS="${OPTIONS_STR}"
)

target_compile_definitions(support PUBLIC
    SANDPIPER_VERSION="${PROJECT_VERSION}"
    CMAKE_VERSION_STR="${CMAKE_VERSION}"
    GIT_SHORT_HASH="${GIT_SHORT_HASH}"
)

if (CMAKE_BUILD_TYPE STREQUAL "Release")
    target_compile_options(sandpiper PRIVATE -O3)
    add_compile_definitions(RELEASE_MODE)
elseif(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_definitions(ENABLE_DEBUG)
    target_compile_options(sandpiper PRIVATE -O0 -g)
endif()

if (ENABLE_TESTS)
    target_compile_definitions(support PUBLIC ENABLE_TESTS)
endif()

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
