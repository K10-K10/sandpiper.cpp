cmake_minimum_required(VERSION 3.13)
project(pty CXX)

add_library(pty STATIC
    pty_session.cc
)

target_include_directories(pty PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(pty PRIVATE support ui)
