cmake_minimum_required(VERSION 3.13)
project(sandpiper VERSION 26.12.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

option(ENABLE_DEBUG "Enable debug mode" ON)
if(ENABLE_DEBUG)
    message(STATUS "Debug mode enabled")
    add_compile_definitions(ENABLE_DEBUG)
endif()

add_subdirectory(src/pty)
add_subdirectory(src/ui)
add_subdirectory(src/terminal)
add_subdirectory(src/support)

option(ENABLE_TESTS "Enable tests" ON)
if (ENABLE_TESTS)
    message(STATUS "Tests enabled")
    enable_testing()
    add_subdirectory(tests)
endif()

add_executable(sandpiper
    src/main.cc
)

target_compile_definitions(sandpiper PRIVATE
    SANDPIPER_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(sandpiper PRIVATE pty ui terminal support)

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
