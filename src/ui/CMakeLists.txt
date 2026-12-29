cmake_minimum_required(VERSION 3.13)
project(ui C CXX)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)

add_library(ui STATIC
    ${CMAKE_SOURCE_DIR}/external/glad/src/gl.c
    window.cc
    render.cc
    style.cc
    popup.cc
    button.cc
)

target_include_directories(ui PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/external/glad/include
    ${FREETYPE_INCLUDE_DIRS}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_SOURCE_DIR}
    terminal
)

target_link_libraries(ui PUBLIC
    OpenGL::GL
    glfw
    ${FREETYPE_LIBRARIES}
    util
    dl
)

target_link_libraries(ui PRIVATE support)
