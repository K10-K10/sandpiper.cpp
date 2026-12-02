#ifndef PTY_RENDER_CONFIG_H_
#define PTY_RENDER_CONFIG_H_

#include <array>
#include <cstdint>
#include <string>

namespace sandpiper::config {
struct params {
  // Themes
  std::uint32_t default_bg = 0x000000;
  std::uint32_t default_fg = 0xFFFFFF;
  std::string theme;

  // General
  std::string font_path;
  std::uint16_t window_width = 600;
  std::uint16_t window_height = 400;

  // Key Control
};

const params read_config();
}  // namespace sandpiper::config

#endif
