#ifndef SANDPIPER_UI_WINDOW_H
#define SANDPIPER_UI_WINDOW_H

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

namespace sandpiper::ui {
class Window {
 public:
  Window(int length, int width, const char* title)
      : width_(width), length_(length), title_(title) {};
  ~Window() { close_window(); };
  bool runnning() { return !glfwWindowShouldClose(this->window_); };

  int open_window();
  int close_window();

  void begin_frame();
  void end_frame();

 private:
  int width_, length_;
  const char* title_;
  GLFWwindow* window_ = nullptr;
};
}  // namespace sandpiper::ui

#endif
