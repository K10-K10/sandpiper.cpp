cmake_minimum_required(VERSION 3.20)
project(Sandpiper CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src/PTY)

add_executable(Sandpiper
    apps/main.cc
)

target_link_libraries(Sandpiper PRIVATE pty)

target_include_directories(Sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
