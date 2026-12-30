// copyright (c) 2026 K10-K10
#include "ui/window.h"

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ui/style.h>

#include "support/logger/logger.h"

namespace sandpiper::ui {
int Window::open_window() {
  sandpiper::support::log.debug << "Opening window: title=\"" << title_
                                << "\", size=" << width_ << "x" << height_
                                << ", OpenGL=3.3 core" << '\n';

  if (glfwInit() == 0) {
    const char* description = nullptr;
    const int code = glfwGetError(&description);
    sandpiper::support::log.error
        << "GLFW initialization failed (code=" << code
        << "): " << ((description != nullptr) ? description : "no error details")
        << '\n';
    return -1;
  }
  sandpiper::support::log.debug << "GLFW initialized" << '\n';

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  this->window_ =
      glfwCreateWindow(this->width_, this->height_, title_, nullptr, nullptr);
  if (this->window_ == nullptr) {
    const char* description = nullptr;
    const int code = glfwGetError(&description);
    sandpiper::support::log.error
        << "Window creation failed (title=\"" << title_ << "\", size=" << width_
        << "x" << height_ << ", code=" << code
        << "): " << ((description != nullptr) ? description : "no error details")
        << '\n';
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(this->window_);
  sandpiper::support::log.debug << "OpenGL context made current" << '\n';

  int version = gladLoadGL(glfwGetProcAddress);
  if (version == 0) {
    sandpiper::support::log.error << "GLAD failed to load OpenGL functions"
                                  << '\n';
    return -1;
  }
  const auto* gl_version = glGetString(GL_VERSION);
  sandpiper::support::log.debug
      << "OpenGL loaded: "
      << ((gl_version != nullptr) ? reinterpret_cast<const char*>(gl_version)
                     : "version unavailable")
      << '\n';
  return 0;
}

int Window::close_window() {
  if (window_ == nullptr) {
    return -1;
  }
  sandpiper::support::log.debug << "Closing window" << '\n';
  glfwDestroyWindow(this->window_);
  glfwTerminate();
  this->window_ = nullptr;
  sandpiper::support::log.debug << "Window closed and GLFW terminated"
                                << '\n';
  return 0;
}

void Window::begin_frame() {
  glClearColor(((sandpiper::ui::style::default_bg >> 16) & 0xFF) / 255.0F,
               ((sandpiper::ui::style::default_bg >> 8) & 0xFF) / 255.0F,
               (sandpiper::ui::style::default_bg & 0xFF) / 255.0F, 1.0F);
  glClear(GL_COLOR_BUFFER_BIT);
}

void Window::end_frame() {
  glfwSwapBuffers(window_);
  glfwPollEvents();
}
}  // namespace sandpiper::ui
