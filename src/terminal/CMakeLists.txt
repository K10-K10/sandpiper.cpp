cmake_minimum_required(VERSION 3.13)
project(terminal CXX)

add_library(terminal STATIC
    read_rc.cc
    screen.cc
)

target_include_directories(terminal PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)
