cmake_minimum_required(VERSION 3.13)
project(commands C CXX)

add_library(commands
    command.cc
)

target_include_directories(commands PUBLIC
    ${CMAKE_SOURCE_DIR}/src
)
