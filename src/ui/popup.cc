#include "ui/popup.h"

// clang-format off
#include "ui/render.h"
#include "support/config.h"
#include "terminal/screen.h"
#include <GLFW/glfw3.h>
// clang-format on

#include <algorithm>
#include <cstdint>
#include <string>

bool sandpiper::ui::Popup::open() {
  if (window_ != nullptr) return true;
  if (parent_ == nullptr) return false;

  confirmed_ = false;
  should_close_ = false;
  glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  this->window_ =
      glfwCreateWindow(this->width_, this->height_, this->title_.c_str(),
                       nullptr, this->parent_);
  glfwDefaultWindowHints();

  if (!this->window_) return false;

  glfwSetWindowUserPointer(this->window_, this);
  glfwSetKeyCallback(this->window_, key_callback);
  glfwFocusWindow(this->window_);
  return;
}

bool sandpiper::ui::Popup::render_frame() {
  if (window_ == nullptr || parent_ == nullptr) {
    return false;
  }

  if (should_close_ || glfwWindowShouldClose(window_)) {
    close();
    return false;
  }

  glfwMakeContextCurrent(window_);

  glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT);

  if (screen_) {
    render_.render(*screen_);
  }
  glfwSwapBuffers(window_);
  glfwMakeContextCurrent(parent_);
  return true;
}

void sandpiper::ui::Popup::close() {
  glfwDestroyWindow(this->window_);
  glfwTerminate();
  return;
}

void sandpiper::ui::Popup::key_callback(GLFWwindow* w, int key, int scancode,
                                        int action, int mods) {
  (void)scancode;
  (void)mods;
  if (action != GLFW_PRESS) return;

  auto* self = static_cast<Popup*>(glfwGetWindowUserPointer(w));
  if (!self) return;

  if (key == GLFW_KEY_Y) {
    self->confirmed_ = true;
    self->should_close_ = true;
  } else if (key == GLFW_KEY_N || key == GLFW_KEY_ESCAPE) {
    self->confirmed_ = false;
    self->should_close_ = true;
  }
}

sandpiper::ui::Popup::~Popup() { this->close(); }
