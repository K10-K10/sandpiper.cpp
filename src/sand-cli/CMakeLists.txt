add_executable(sand-cli
    main.cc
    command.cc
)

find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)

target_include_directories(sand-cli PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/external/glad/include
    ${FREETYPE_INCLUDE_DIRS}
)

target_link_libraries(sand-cli PRIVATE
    support
    OpenGL::GL
    glfw
    ${FREETYPE_LIBRARIES}
)

target_compile_definitions(sand-cli PRIVATE SANDPIPER_WITH_GRAPHICS)

install(TARGETS sand-cli DESTINATION bin)
