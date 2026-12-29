// copyright (c) 2026 K10-K10

#ifndef SRC_UI_POPUP_H_
#define SRC_UI_POPUP_H_

// clang-format off
#include "terminal/screen.h"
#include "ui/render.h"
#include <GLFW/glfw3.h>
// clang-format on

#include <cstdint>
#include <memory>
#include <string>

#include "support/config.h"

namespace sandpiper::ui {

class Popup {
 public:
  Popup(GLFWwindow* parent, const config::Config& config,
        const std::string& title, const std::string& message,
        std::uint16_t width = 400, std::uint16_t height = 160)
      : parent_(parent),
        width_(width),
        height_(height),
        title_(title),
        message_(message),
        font_path_(config.font.path),
        font_size_(config.font.size) {}
  ~Popup();

  Popup(const Popup&) = delete;
  Popup& operator=(const Popup&) = delete;

  bool open();
  void close();

  bool is_open() const { return window_ != nullptr; }
  bool confirmed() const { return confirmed_; }

  bool render_frame();

 private:
  static void key_callback(GLFWwindow* w, int key, int scancode, int action,
                           int mods);
  static void mouse_button_callback(GLFWwindow* w, int button, int action,
                                    int mods);
  static void refresh_callback(GLFWwindow* w);
  bool needs_redraw_ = true;

  GLFWwindow* window_ = nullptr;
  GLFWwindow* parent_ = nullptr;
  std::uint16_t width_;
  std::uint16_t height_;
  std::string title_;
  std::string message_;
  std::string font_path_;
  std::uint16_t font_size_;
  std::unique_ptr<Render> render_;
  std::unique_ptr<terminal::Screen> screen_;
  bool confirmed_ = false;
  bool should_close_ = false;
};

}  // namespace sandpiper::ui

#endif  // SRC_UI_POPUP_H_
