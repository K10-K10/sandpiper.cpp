cmake_minimum_required(VERSION 3.13)
project(commands C CXX)

add_library(commands STATIC
    command.cc
    execute.cc
)

target_include_directories(commands PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    terminal
    pty
    ui
    support
)
