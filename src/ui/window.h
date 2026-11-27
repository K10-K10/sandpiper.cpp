#ifndef SANDPIPER_UI_WINDOW_H
#define SANDPIPER_UI_WINDOW_H

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

namespace sandpiper::ui {
class Window {
 public:
  Window(int width, int height, const char* title)
      : width_(width), height_(height), title_(title) {};
  ~Window() { close_window(); };
  bool running() { return !glfwWindowShouldClose(this->window_); };

  int open_window();
  int close_window();

  void begin_frame();
  void end_frame();
  GLFWwindow* window() { return this->window_; }

 private:
  int width_, height_;
  const char* title_;
  GLFWwindow* window_ = nullptr;
};
}  // namespace sandpiper::ui

#endif
