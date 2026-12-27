cmake_minimum_required(VERSION 3.13)
project(sandpiper VERSION 26.12.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_DEBUG "Enable debug mode" ON)
if(ENABLE_DEBUG)
    message(STATUS "Debug mode enabled")
endif()

add_subdirectory(src/support)
add_subdirectory(src/ui)
add_subdirectory(src/pty)
add_subdirectory(src/terminal)
add_subdirectory(src/sand-cli)

option(ENABLE_TESTS "Enable tests" ON)
if (ENABLE_TESTS)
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

target_compile_definitions(support PUBLIC
    SANDPIPER_VERSION="${PROJECT_VERSION}"
    CMAKE_VERSION_STR="${CMAKE_VERSION}"
    GIT_SHORT_HASH="${GIT_SHORT_HASH}"
)

target_compile_definitions(support PUBLIC
    SANDPIPER_VERSION="${PROJECT_VERSION}"
    CMAKE_VERSION_STR="${CMAKE_VERSION}"
    GIT_SHORT_HASH="${GIT_SHORT_HASH}"
)

if (ENABLE_TESTS)
    target_compile_definitions(support PUBLIC ENABLE_TESTS)
endif()
if (ENABLE_DEBUG)
    target_compile_definitions(support PUBLIC ENABLE_DEBUG)
endif()

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
