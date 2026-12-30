// copyright (c) 2026 K10-K10

#ifndef SRC_UI_WINDOW_H_
#define SRC_UI_WINDOW_H_

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <string>

namespace sandpiper::ui {
class Window {
 public:
  explicit Window(int width, int height, const char* title)
      : width_(width), height_(height), title_(title) {}
  ~Window() { close_window(); }
  bool running() { return !glfwWindowShouldClose(this->window_); }

  int open_window();
  int close_window();

  static void begin_frame();
  void end_frame();
  void change_window_title(const std::string& ntitle) {
    title_ = ntitle.data();
    glfwSetWindowTitle(this->window_, title_);
  };

  void change_icon_name(const std::string& nname) { icon_ = nname.data(); }

  void change_current_dir(const std::string& s) { current_dir = s; }
  std::string get_current_dir() { return current_dir; }

  GLFWwindow* window() { return this->window_; }

 private:
  int width_, height_;
  const char* title_;
  const char* icon_;
  std::string current_dir;
  GLFWwindow* window_ = nullptr;
};

// TODO (K10-K10): set default size
inline Window window(1000, 1000, "sandpiper");

}  // namespace sandpiper::ui

#endif  // SRC_UI_WINDOW_H_
