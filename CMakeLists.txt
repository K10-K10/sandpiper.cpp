cmake_minimum_required(VERSION 3.13)
project(sandpiper C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src/pty)
add_subdirectory(src/ui)
add_subdirectory(src/terminal)
add_subdirectory(src/support)

add_executable(sandpiper
    src/main.cc
)

target_link_libraries(sandpiper PRIVATE pty ui terminal support)

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)
