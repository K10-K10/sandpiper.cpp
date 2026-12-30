// copyright (c) 2026 K10-K10

#ifndef SRC_UI_RENDER_H_
#define SRC_UI_RENDER_H_

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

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
    if (glfwGetCurrentContext() != nullptr) {
      cleanup();
    } else {
      for (auto& [cp, g] : glyphs_) g.texture_id = 0;
      if (face_) {
        FT_Done_Face(face_);
        face_ = nullptr;
      }
      if (ft_) {
        FT_Done_FreeType(ft_);
        ft_ = nullptr;
      }
      vbo_ = vao_ = shader_ = 0;
    }
  }

  Render(const Render&) = delete;
  Render& operator=(const Render&) = delete;
  bool setup(const std::string& font_path, uint8_t font_size,
             uint16_t win_width, uint16_t win_height);
  void update_projection(uint16_t win_width, uint16_t win_height);

  bool resize(uint16_t win_width, uint16_t win_height,
              const sandpiper::terminal::Screen& screen);

  void render(const std::vector<sandpiper::terminal::Cell>& screen,
              std::uint16_t x, std::uint16_t y);
  void render(const sandpiper::terminal::Screen& screen,
              std::size_t scrollback_offset = 0);
  void set_selection(std::size_t start_row, std::size_t start_col,
                     std::size_t end_row, std::size_t end_col,
                     bool enabled = true);
  void clear_selection();
  void draw_line(float x1, float y1, float x2, float y2, uint32_t color,
                 float line_width = 1.0f) const;

  void change_font(const std::string& font_path);
  uint8_t cell_height() { return this->cell_height_; }
  uint16_t cell_width() { return this->cell_width_; }

 private:
  void cleanup();
  void draw_char(const sandpiper::terminal::Cell& cell, uint16_t col,
                 uint16_t row, bool is_cursor_cell = false,
                 bool is_selected = false);
  const Glyph& get_glyph(char32_t c);
  void begin_frame_batch();
  void flush_frame_batch();
  void append_background(uint16_t col, uint16_t row, uint32_t color);
  void append_text(const Glyph& glyph, uint16_t col, uint16_t row,
                   uint32_t color, bool wide);
  void record_cursor(uint16_t col, uint16_t row);
  void draw_pending_cursor();

 public:
  std::uint64_t get_avg() const {
    if (this->frame_cnt_ == 0) {
      return 0;
    }
    return (this->elapsed_cnt_ + (this->frame_cnt_ / 2)) / this->frame_cnt_;
  }
  std::uint64_t get_max_elapsed() const { return this->max_elapsed_; }
  std::uint64_t get_frame_count() const { return this->frame_cnt_; }

 private:
  FT_Library ft_ = nullptr;
  FT_Face face_ = nullptr;
  std::unordered_map<char32_t, Glyph> glyphs_;
  GLuint shader_ = 0, vao_ = 0, vbo_ = 0;
  GLint projection_location_ = -1;
  GLint text_location_ = -1;
  GLint text_color_location_ = -1;
  GLint bg_color_location_ = -1;
  GLint is_background_location_ = -1;
  std::string font_path_;
  uint8_t font_size_;
  uint16_t win_width_, win_height_;
  uint16_t cell_width_ = 0;
  uint8_t cell_height_ = 0, ascender_ = 0;
  uint8_t cursor_width_ = 1, cursor_height_ = 0;
  sandpiper::terminal::CursorStyle cursor_style_ =
      sandpiper::terminal::CursorStyle::BAR;
  bool has_selection_ = false;
  std::size_t selection_start_row_ = 0, selection_start_col_ = 0;
  std::size_t selection_end_row_ = 0, selection_end_col_ = 0;
  bool pending_cursor_ = false;
  uint16_t pending_cursor_col_ = 0, pending_cursor_row_ = 0;

  std::uint64_t elapsed_cnt_ = 0;
  std::uint64_t max_elapsed_ = 0;
  std::uint64_t frame_cnt_ = 0;

  struct TextBatchKey {
    GLuint texture_id;
    uint32_t fg;
    bool operator==(const TextBatchKey& other) const {
      return texture_id == other.texture_id && fg == other.fg;
    }
  };
  struct TextBatchHash {
    size_t operator()(const TextBatchKey& key) const {
      return static_cast<size_t>(key.texture_id) * 16777619u ^
             static_cast<size_t>(key.fg);
    }
  };
  std::unordered_map<uint32_t, std::vector<float>> background_batches_;
  std::unordered_map<TextBatchKey, std::vector<float>, TextBatchHash>
      text_batches_;
};
}  // namespace sandpiper::ui

#endif  // SRC_UI_RENDER_H_
