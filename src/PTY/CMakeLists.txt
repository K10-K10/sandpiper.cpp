cmake_minimum_required(VERSION 3.13)
project(PTY CXX)

add_library(pty STATIC
    Engine/execute.cc
)

target_include_directories(pty PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)
