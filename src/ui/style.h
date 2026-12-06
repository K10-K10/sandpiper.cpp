#ifndef SRC_UI_STYLE_H_
#define SRC_UI_STYLE_H_

#include <array>
#include <cstdint>

namespace ui::style {
enum class BaseColour : uint8_t {
  Black,
  Red,
  Green,
  Yellow,
  Blue,
  Magenta,
  Cyan,
  White,
};  // Size : 8

constexpr std::array<uint32_t, 8> default_base_colour{
    0x1C1C1C, 0xEE0000, 0x00FF00, 0xFFFF00,
    0x0000FF, 0xFF00FF, 0x00FFFF, 0x000000,
};
std::array<uint32_t, 8> user_base_colour = default_base_colour;

}  // namespace ui::style

#endif  // SRC_UI_STYLE_H_
