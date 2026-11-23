#ifndef SANDPIPER_UI_RENDER_H
#define SANDPIPER_UI_RENDER_H

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <string>
#include <unordered_map>

#include "terminal/screen.h"

namespace sandpiper::ui {
struct Glyph {
  GLuint texture_id = 0;
  int width = 0;
  int height = 0;
  int bearing_x = 0;
  int bearing_y = 0;
  int advance = 0;
};

class Render {
 public:
  Render() = default;
  ~Render() {
    for (auto& [cp, g] : glyphs_) {
      if (g.texture_id) glDeleteTextures(1, &g.texture_id);
    }
    if (face_) FT_Done_Face(face_);
    if (ft_) FT_Done_FreeType(ft_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
    if (shader_) glDeleteProgram(shader_);
  };

  Render(const Render&) = delete;
  Render& operator=(const Render&) = delete;
  bool setup(const std::string& font_path, uint8_t font_size,
             uint16_t win_width, uint16_t win_height);

  bool resize(uint16_t win_width, uint16_t win_height,
              const sandpiper::terminal::Screen& screen);

  void render(const std::vector<sandpiper::terminal::Cell>& screen);

  void change_font(const std::string& font_path);

 private:
  void draw_char(const sandpiper::terminal::Cell& cell, uint16_t col,
                 uint16_t row);
  const Glyph& get_glyph(char32_t c);

 private:
  FT_Library ft_ = nullptr;
  FT_Face face_ = nullptr;
  std::unordered_map<char32_t, Glyph> glyphs_;
  GLuint shader_ = 0, vao_ = 0, vbo_ = 0;
  std::string font_path_;
  uint8_t font_size_;
  uint16_t win_width_, win_height_;
  uint8_t cell_width_ = 0, cell_height_ = 0, ascender_ = 0;
};
}  // namespace sandpiper::ui

#endif
