// copyright (c) 2026 K10-K10

#ifndef SRC_PTY_READ_CONFIG_H_
#define SRC_PTY_READ_CONFIG_H_

#include <array>
#include <cstdint>
#include <string>

namespace sandpiper::config {
struct FontConfig {
  std::string path = "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf";
  std::string fallback_path = "";
  uint16_t size = 16;
};

struct WindowConfig {
  std::uint16_t width = 1000;
  std::uint16_t height = 1000;
  std::string title = "Sandpiper";
};

struct TerminalConfig {
  std::string shell = "";
  size_t scrollback_lines = 10000;
};

struct ColorConfig {
  std::uint32_t default_bg = 0x000000;
  std::uint32_t default_fg = 0xFFFFFF;
  uint32_t cursor = 0x00FFFF;
  std::string theme;
};

struct Config {
  FontConfig font;
  WindowConfig window;
  TerminalConfig terminal;
  ColorConfig colors;

  static Config load();
};
}  // namespace sandpiper::config

#endif  // SRC_PTY_READ_CONFIG_H_
