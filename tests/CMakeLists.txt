cmake_minimum_required(VERSION 3.13)
project(tests CXX)

add_executable(sandpiper_test
  test.cpp
)

target_link_libraries(sandpiper_test PRIVATE
  pty
  ui
  terminal
  support
)

add_test(NAME sandpiper_test COMMAND sandpiper_test)
