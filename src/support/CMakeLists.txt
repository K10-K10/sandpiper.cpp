cmake_minimum_required(VERSION 3.13)
project(support CXX)

add_library(support STATIC
    logger/logger.cc
    config.cc
)

target_include_directories(support PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
)
