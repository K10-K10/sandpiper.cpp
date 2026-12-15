cmake_minimum_required(VERSION 3.13)
project(terminal CXX)

add_library(terminal
  screen.cc
  parser.cc
)

target_include_directories(terminal PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(terminal PRIVATE support)
target_link_libraries(terminal PRIVATE ui pty)
