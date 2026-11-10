cmake_minimum_required(VERSION 3.13)
project(sandpiper CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src/pty)

add_executable(sandpiper
    src/main.cc
)

target_link_libraries(sandpiper PRIVATE pty)

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)
