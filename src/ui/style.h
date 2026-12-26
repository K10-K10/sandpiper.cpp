#ifndef SRC_UI_STYLE_H_
#define SRC_UI_STYLE_H_

#include <array>
#include <cstddef>
#include <cstdint>

namespace sandpiper::ui::style {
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
    0x4C4C4C, 0xEE0000, 0x00FF00, 0xFFFF00,
    0x0000FF, 0xFF00FF, 0x00FFFF, 0xFFFFFF,
};

// TODO(style): base 16 colour table
static constexpr std::uint32_t sys16[16] = {
    0x000000, 0xCD0000, 0x00CD00, 0xCDCD00, 0x0000EE, 0xCD00CD,
    0x00CDCD, 0xE5E5E5, 0x7F7F7F, 0xFF0000, 0x00FF00, 0xFFFF00,
    0x5C5CFF, 0xFF00FF, 0x00FFFF, 0xFFFFFF};

inline std::uint32_t default_fg = 0xFFFFFF;
inline std::uint32_t default_bg = 0x000000;

inline std::array<uint32_t, 8> user_base_colour = default_base_colour;
inline uint32_t base_colour(BaseColour c) {
  return user_base_colour.at(static_cast<std::size_t>(c));
}
}  // namespace sandpiper::ui::style

#endif  // SRC_UI_STYLE_H_
