add_executable(sand-cli
    main.cc
    command.cc
)

target_include_directories(sand-cli PRIVATE
    ${CMAKE_SOURCE_DIR}/src
)

target_link_libraries(sand-cli PRIVATE
    support
)

install(TARGETS sand-cli DESTINATION bin)
