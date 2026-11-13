cmake_minimum_required(VERSION 3.13)
project(sandpiper C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(src/pty)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)

add_executable(sandpiper
    src/main.cc
    external/glad/src/gl.c
)

target_link_libraries(sandpiper PRIVATE pty)

target_include_directories(sandpiper PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
    ${CMAKE_CURRENT_SOURCE_DIR}/external/glad/include
    ${FREETYPE_INCLUDE_DIRS}
)

# External dependencies
target_link_libraries(sandpiper PRIVATE
    OpenGL::GL
    glfw
    ${FREETYPE_LIBRARIES}
    util
    dl
)
