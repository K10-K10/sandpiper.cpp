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
  if (window_ != nullptr) { return true;
}
  if (parent_ == nullptr) { return false;
}

  confirmed_ = false;
  should_close_ = false;
  needs_redraw_ = true;
  glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
  glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

  this->window_ =
      glfwCreateWindow(this->width_, this->height_, this->title_.c_str(),
                       nullptr, this->parent_);
  glfwDefaultWindowHints();

  if (this->window_ == nullptr) { return false;
}

  glfwSetWindowUserPointer(this->window_, this);
  glfwSetKeyCallback(this->window_, key_callback);
  glfwSetMouseButtonCallback(this->window_, mouse_button_callback);
  glfwSetWindowCloseCallback(this->window_, [](GLFWwindow* window) {
    auto* self = static_cast<Popup*>(glfwGetWindowUserPointer(window));
    if (!self) { return;
}
    self->confirmed_ = false;
    self->should_close_ = true;
    glfwSetWindowShouldClose(window, GLFW_FALSE);
  });

  glfwMakeContextCurrent(window_);
  int framebuffer_width = 0;
  int framebuffer_height = 0;
  glfwGetFramebufferSize(window_, &framebuffer_width, &framebuffer_height);
  render_ = std::make_unique<Render>();
  if (!render_->setup(font_path_, static_cast<std::uint8_t>(font_size_),
                      static_cast<std::uint16_t>(framebuffer_width),
                      static_cast<std::uint16_t>(framebuffer_height))) {
    close();
    return false;
  }

  const auto columns = static_cast<std::uint16_t>(
      std::max(1, framebuffer_width /
                      std::max(1, static_cast<int>(render_->cell_width()))));
  const auto rows = static_cast<std::uint16_t>(
      std::max(1, framebuffer_height /
                      std::max(1, static_cast<int>(render_->cell_height()))));
  screen_ = std::make_unique<terminal::Screen>(columns, rows);

  auto write_line = [this, columns, rows](std::size_t row,
                                          const std::string& text) {
    if (row >= rows) { return;
}
    auto& grid = screen_->active_grid();
    for (std::size_t col = 0; col < std::min<std::size_t>(text.size(), columns);
         ++col) {
      grid[(row * columns) + col].c = static_cast<unsigned char>(text[col]);
    }
  };
  write_line(1, message_);
  std::string choices(columns, ' ');
  const std::string yes = "[ Yes ]";
  const std::string no = "[ No ]";
  const std::size_t yes_col =
      columns / 4 > yes.size() / 2 ? (columns / 4) - (yes.size() / 2) : 0;
  const std::size_t no_col = std::min<std::size_t>(
      columns - std::min<std::size_t>(columns, no.size()),
      (columns * 3 / 4) - std::min<std::size_t>(columns * 3 / 4, no.size() / 2));
  choices.replace(yes_col, std::min(yes.size(), choices.size() - yes_col),
                  yes.substr(0, choices.size() - yes_col));
  choices.replace(no_col, std::min(no.size(), choices.size() - no_col),
                  no.substr(0, choices.size() - no_col));
  write_line(3, choices);
  write_line(4, "Press Y to confirm or N/Esc to cancel");

  glfwMakeContextCurrent(parent_);
  glfwFocusWindow(this->window_);
  return true;
}

void sandpiper::ui::Popup::refresh_callback(GLFWwindow* w) {
  auto* self = static_cast<Popup*>(glfwGetWindowUserPointer(w));
  if (self != nullptr) {
    self->needs_redraw_ = true;
  }
}

bool sandpiper::ui::Popup::render_frame() {
  if (window_ == nullptr || parent_ == nullptr) {
    return false;
  }

  if (should_close_ || (glfwWindowShouldClose(window_) != 0)) {
    close();
    return false;
  }

  if (!needs_redraw_) {
    return true;
  }

  glfwMakeContextCurrent(window_);
  glClearColor(0.15F, 0.15F, 0.15F, 1.0F);
  glClear(GL_COLOR_BUFFER_BIT);

  if (screen_) {
    render_->render(*screen_);
  }

  glfwSwapBuffers(window_);
  glfwMakeContextCurrent(parent_);

  needs_redraw_ = false;
  return true;
}

void sandpiper::ui::Popup::close() {
  if (window_ != nullptr) {
    glfwMakeContextCurrent(window_);
    screen_.reset();
    render_.reset();
    glfwDestroyWindow(window_);
    window_ = nullptr;
  }
  if (parent_ != nullptr) { glfwMakeContextCurrent(parent_);
}
}

void sandpiper::ui::Popup::key_callback(GLFWwindow* w, int key, int scancode,
                                        int action, int mods) {
  (void)scancode;
  (void)mods;
  if (action != GLFW_PRESS) { return;
}

  auto* self = static_cast<Popup*>(glfwGetWindowUserPointer(w));
  if (self == nullptr) { return;
}

  if (key == GLFW_KEY_Y) {
    self->confirmed_ = true;
    self->should_close_ = true;
  } else if (key == GLFW_KEY_N || key == GLFW_KEY_ESCAPE) {
    self->confirmed_ = false;
    self->should_close_ = true;
  }
}

void sandpiper::ui::Popup::mouse_button_callback(GLFWwindow* w, int button,
                                                 int action, int mods) {
  (void)mods;
  if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) { return;
}

  auto* self = static_cast<Popup*>(glfwGetWindowUserPointer(w));
  if (self == nullptr) { return;
}

  double x = 0.0;
  double y = 0.0;
  int width = 0;
  int height = 0;
  int framebuffer_width = 0;
  int framebuffer_height = 0;
  glfwGetCursorPos(w, &x, &y);
  glfwGetWindowSize(w, &width, &height);
  glfwGetFramebufferSize(w, &framebuffer_width, &framebuffer_height);
  const double scale_x =
      width > 0 ? static_cast<double>(framebuffer_width) / width : 1.0;
  const double scale_y =
      height > 0 ? static_cast<double>(framebuffer_height) / height : 1.0;
  const double choices_top =
      self->render_ ? 3.0 * self->render_->cell_height() / scale_y : 0.0;
  const double choices_height =
      self->render_ ? self->render_->cell_height() / scale_y : 0.0;
  if (y < choices_top || y > choices_top + choices_height) { return;
}

  self->confirmed_ = x * scale_x < framebuffer_width * 0.5;
  self->should_close_ = true;
}

sandpiper::ui::Popup::~Popup() { close(); }
