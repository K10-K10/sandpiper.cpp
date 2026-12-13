// copyright (c) 2026 K10-K10
#include "ui/window.h"

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ui/style.h>

#include <iostream>

namespace sandpiper::ui {
int Window::open_window() {
  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFW" << std::endl;
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  this->window_ =
      glfwCreateWindow(this->width_, this->height_, title_, nullptr, nullptr);
  if (!this->window_) {
    std::cerr << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(this->window_);

  int version = gladLoadGL(glfwGetProcAddress);
  if (version == 0) {
    std::cerr << "Failed to initialize GLAD" << std::endl;
    return -1;
  }
  return 0;
}

int Window::close_window() {
  if (window_ == nullptr) {
    return -1;
  }
  glfwDestroyWindow(this->window_);
  glfwTerminate();
  if (window_) {
    this->window_ = nullptr;
  }
  return 0;
}

void Window::begin_frame() {
  glClearColor(((sandpiper::ui::style::default_bg >> 16) & 0xFF) / 255.0f,
               ((sandpiper::ui::style::default_bg >> 8) & 0xFF) / 255.0f,
               (sandpiper::ui::style::default_bg & 0xFF) / 255.0f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);
}

void Window::end_frame() {
  glfwSwapBuffers(window_);
  glfwPollEvents();
}
}  // namespace sandpiper::ui
