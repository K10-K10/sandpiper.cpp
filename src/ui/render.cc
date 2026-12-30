// copyright (c) 2026 K10-K10

#include "ui/render.h"

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "support/logger/logger.h"
#include "terminal/screen.h"
#include "ui/style.h"

namespace {
constexpr auto kSlowRenderThreshold = std::chrono::milliseconds(16);
constexpr auto kSlowRenderLogInterval = std::chrono::seconds(1);
constexpr std::size_t kInitialVboBytes = sizeof(float) * 6 * 4 * 4096;

void ensure_vbo_capacity(GLuint vbo, std::size_t& capacity_bytes,
                         std::size_t needed_bytes) {
  if (needed_bytes <= capacity_bytes) { return;
}
  while (capacity_bytes < needed_bytes) {
    capacity_bytes *= 2;
  }
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(capacity_bytes),
               nullptr, GL_DYNAMIC_DRAW);
}
}  // namespace

bool sandpiper::ui::Render::setup(const std::string& font_path,
                                  uint8_t font_size, uint16_t win_width,
                                  uint16_t win_height) {
  if (FT_Init_FreeType(&ft_) != 0) {
    std::cerr << "Failed to init FreeType\n";
    return false;
  }
  if (FT_New_Face(ft_, font_path.c_str(), 0, &face_) != 0) {
    std::cerr << "Failed to load font: " << font_path << "\n";
    FT_Done_FreeType(ft_);
    ft_ = nullptr;
    return false;
  }

  FT_Select_Charmap(face_, FT_ENCODING_UNICODE);
  FT_Set_Pixel_Sizes(face_, 0, font_size);

  if (FT_Load_Char(face_, 'M', FT_LOAD_RENDER) == 0) {
    cell_width_ = std::max(1, static_cast<int>(face_->glyph->advance.x >> 6));
  } else {
    cell_width_ = std::max(1, static_cast<int>(font_size / 2));
  }

  int metrics_h = static_cast<int>(face_->size->metrics.height >> 6);
  int bbox_h = static_cast<int>(
      (face_->size->metrics.ascender - face_->size->metrics.descender) >> 6);
  cell_height_ = std::max({1, metrics_h, bbox_h});
  cursor_height_ = cell_height_;
  ascender_ = static_cast<int>(face_->size->metrics.ascender >> 6);

  glViewport(0, 0, win_width, win_height);
  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

  auto compile_shader = [](GLenum type, const char* src) -> GLuint {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char log[512];
      glGetShaderInfoLog(s, 512, nullptr, log);
      std::cerr << "Shader compile error: " << log << "\n";
      glDeleteShader(s);
      return 0;
    }
    return s;
  };

  const char* vs_src = R"(
    #version 330 core
    layout (location = 0) in vec4 aVertex;
    out vec2 TexCoords;
    uniform mat4 uProjection;
    void main() {
      gl_Position = uProjection * vec4(aVertex.xy, 0.0, 1.0);
      TexCoords = aVertex.zw;
    }
  )";

  const char* fs_src = R"(
    #version 330 core
    in vec2 TexCoords;
    out vec4 FragColor;
    uniform sampler2D uText;
    uniform vec3 uTextColor;
    uniform vec3 uBgColor;
    uniform int uIsBackground;
    void main() {
      if (uIsBackground == 1) {
        FragColor = vec4(uBgColor, 1.0);
      } else {
        float alpha = texture(uText, TexCoords).r;
        FragColor = vec4(uTextColor, alpha);
      }
    }
  )";

  GLuint vs = compile_shader(GL_VERTEX_SHADER, vs_src);
  GLuint fs = compile_shader(GL_FRAGMENT_SHADER, fs_src);
  if ((vs == 0u) || (fs == 0u)) {
    if (vs != 0u) { glDeleteShader(vs);
}
    if (fs != 0u) { glDeleteShader(fs);
}
    cleanup();
    return false;
  }

  shader_ = glCreateProgram();
  glAttachShader(shader_, vs);
  glAttachShader(shader_, fs);
  glLinkProgram(shader_);
  glDeleteShader(vs);
  glDeleteShader(fs);

  GLint linked = 0;
  glGetProgramiv(shader_, GL_LINK_STATUS, &linked);
  if (linked == 0) {
    char log[512];
    glGetProgramInfoLog(shader_, 512, nullptr, log);
    std::cerr << "Shader link error: " << log << "\n";
    cleanup();
    return false;
  }

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(kInitialVboBytes),
               nullptr, GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), nullptr);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  this->font_path_ = font_path;
  this->font_size_ = font_size;
  this->win_width_ = win_width;
  this->win_height_ = win_height;

  glUseProgram(shader_);
  projection_location_ = glGetUniformLocation(shader_, "uProjection");
  text_location_ = glGetUniformLocation(shader_, "uText");
  text_color_location_ = glGetUniformLocation(shader_, "uTextColor");
  bg_color_location_ = glGetUniformLocation(shader_, "uBgColor");
  is_background_location_ = glGetUniformLocation(shader_, "uIsBackground");
  glUniform1i(text_location_, 0);
  update_projection(win_width, win_height);

  return true;
}

void sandpiper::ui::Render::update_projection(uint16_t win_width,
                                              uint16_t win_height) {
  this->win_width_ = win_width;
  this->win_height_ = win_height;

  float L = 0.0f;
  float R = static_cast<float>(win_width);
  float T = 0.0f;
  float B = static_cast<float>(win_height);
  float ortho[16] = {
      2.0F / (R - L),
      0.0F,
      0.0F,
      0.0F,
      0.0F,
      2.0F / (T - B),
      0.0F,
      0.0F,
      0.0F,
      0.0F,
      -1.0F,
      0.0F,
      -(R + L) / (R - L),
      -(T + B) / (T - B),
      0.0F,
      1.0F,
  };

  glUseProgram(this->shader_);
  glUniformMatrix4fv(projection_location_, 1, GL_FALSE, ortho);
}

bool sandpiper::ui::Render::resize(uint16_t win_width, uint16_t win_height,
                                   const sandpiper::terminal::Screen& screen) {
  if (win_width == 0 || win_height == 0 || cell_width_ == 0 ||
      cell_height_ == 0) {
    return false;
  }

  glViewport(0, 0, win_width, win_height);
  update_projection(win_width, win_height);

  const uint16_t columns =
      static_cast<uint16_t>(std::max<uint32_t>(1, win_width / cell_width_));
  const uint16_t rows =
      static_cast<uint16_t>(std::max<uint32_t>(1, win_height / cell_height_));
  return columns != screen.width() || rows != screen.height();
}

void sandpiper::ui::Render::cleanup() {
  for (auto& [cp, g] : glyphs_) {
    if (g.texture_id != 0u) {
      glDeleteTextures(1, &g.texture_id);
      g.texture_id = 0;
    }
  }
  glyphs_.clear();
  background_batches_.clear();
  text_batches_.clear();

  if (vbo_ != 0u) {
    glDeleteBuffers(1, &vbo_);
    vbo_ = 0;
  }
  if (vao_ != 0u) {
    glDeleteVertexArrays(1, &vao_);
    vao_ = 0;
  }
  if (shader_ != 0u) {
    glDeleteProgram(shader_);
    shader_ = 0;
  }

  if (face_ != nullptr) {
    FT_Done_Face(face_);
    face_ = nullptr;
  }
  if (ft_ != nullptr) {
    FT_Done_FreeType(ft_);
    ft_ = nullptr;
  }
}

void sandpiper::ui::Render::set_selection(std::size_t start_row,
                                          std::size_t start_col,
                                          std::size_t end_row,
                                          std::size_t end_col, bool enabled) {
  has_selection_ = enabled;
  selection_start_row_ = start_row;
  selection_start_col_ = start_col;
  selection_end_row_ = end_row;
  selection_end_col_ = end_col;
}

void sandpiper::ui::Render::clear_selection() { has_selection_ = false; }

void sandpiper::ui::Render::render(
    const std::vector<sandpiper::terminal::Cell>& screen, uint16_t arg_x,
    uint16_t arg_y) {
  if (cell_width_ == 0 || cell_height_ == 0) { return;
}
  const uint16_t columns = static_cast<uint16_t>(
      std::min<uint32_t>(win_width_ / cell_width_, UINT16_MAX));
  const uint16_t rows = static_cast<uint16_t>(
      std::min<uint32_t>(win_height_ / cell_height_, UINT16_MAX));
  glUseProgram(this->shader_);
  begin_frame_batch();
  for (uint16_t y = 0; y < rows; ++y) {
    for (uint16_t x = 0; x < columns; ++x) {
      const uint32_t index = (static_cast<uint32_t>(y) * columns) + x;
      if (index >= screen.size()) { break;
}
      this->draw_char(screen[index], x, y);
    }
  }

  if (arg_x < columns && arg_y < rows) {
    const uint32_t cursor_index =
        (static_cast<uint32_t>(arg_y) * columns) + arg_x;
    if (cursor_index < screen.size()) {
      this->draw_char(screen[cursor_index], arg_x, arg_y, true);
    }
  }
  flush_frame_batch();
}

void sandpiper::ui::Render::render(const sandpiper::terminal::Screen& screen,
                                   std::size_t scrollback_offset) {
  const auto render_start = std::chrono::steady_clock::now();
  const auto& grid = screen.active_grid();
  const auto& scrollback = screen.scrollback_rows();
  const uint16_t columns = screen.width();
  const uint16_t rows = screen.height();
  cursor_style_ = screen.cursor_style();

  scrollback_offset = std::min(scrollback_offset, scrollback.size());
  const size_t first_line = scrollback.size() - scrollback_offset;
  auto is_selected = [&](std::size_t x, std::size_t y) {
    if (!has_selection_) { return false;
}
    std::size_t start_row = selection_start_row_;
    std::size_t start_col = selection_start_col_;
    std::size_t end_row = selection_end_row_;
    std::size_t end_col = selection_end_col_;
    if (end_row < start_row || (end_row == start_row && end_col < start_col)) {
      std::swap(start_row, end_row);
      std::swap(start_col, end_col);
    }
    if (y < start_row || y > end_row) { return false;
}
    if (y == start_row && x < start_col) { return false;
}
    if (y == end_row && x > end_col) { return false;
}
    return true;
  };
  begin_frame_batch();
  for (uint16_t y = 0; y < rows; ++y) {
    const size_t line = first_line + y;
    const std::vector<sandpiper::terminal::Cell>* cells = nullptr;
    if (line < scrollback.size()) {
      cells = &scrollback[line].row;
    } else {
      const size_t active_row = line - scrollback.size();
      const size_t start = active_row * columns;
      if (start < grid.size()) {
        const size_t end = std::min(start + columns, grid.size());
        for (size_t x = 0; x < end - start; ++x) {
          this->draw_char(grid[start + x], static_cast<uint16_t>(x), y, false,
                          is_selected(x, y));
        }
      }
      continue;
    }

    for (size_t x = 0; x < std::min<size_t>(columns, cells->size()); ++x) {
      this->draw_char((*cells)[x], static_cast<uint16_t>(x), y, false,
                      is_selected(x, y));
    }
  }

  if (scrollback_offset == 0 && screen.cursor_visible() && !grid.empty()) {
    const uint32_t cursor_index =
        (static_cast<uint32_t>(screen.cursor_y()) * columns) + screen.cursor_x();
    if (cursor_index < grid.size()) {
      this->draw_char(grid[cursor_index], screen.cursor_x(), screen.cursor_y(),
                      true);
    }
  }
  flush_frame_batch();
  const auto render_end = std::chrono::steady_clock::now();
  const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
      render_end - render_start);
  static auto last_slow_render_log =
      std::chrono::steady_clock::time_point::min();
  if (elapsed >= kSlowRenderThreshold &&
      (last_slow_render_log == std::chrono::steady_clock::time_point::min() ||
       render_end - last_slow_render_log >= kSlowRenderLogInterval)) {
    last_slow_render_log = render_end;
    sandpiper::support::log.warning << "Slow render: " << columns << "x" << rows
                                    << " cells took " << elapsed.count()
                                    << " us." << '\n';
  }
  this->elapsed_cnt_ += elapsed.count();
  ++this->frame_cnt_;
  this->max_elapsed_ = std::max<uint64_t>(elapsed.count(), this->max_elapsed_);
}

void sandpiper::ui::Render::draw_line(float x1, float y1, float x2, float y2,
                                      uint32_t color, float line_width) const {
  glUseProgram(this->shader_);

  float red = ((color >> 16) & 0xFF) / 255.0F;
  float green = ((color >> 8) & 0xFF) / 255.0F;
  float blue = (color & 0xFF) / 255.0F;
  glUniform3f(bg_color_location_, red, green, blue);
  glUniform1i(is_background_location_, 1);

  float vertices[2][4] = {
      {x1, y1, 0.0F, 0.0F},
      {x2, y2, 0.0F, 0.0F},
  };

  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
  glLineWidth(std::max(1.0F, line_width));
  glDrawArrays(GL_LINES, 0, 2);
  glLineWidth(1.0F);
}

void sandpiper::ui::Render::begin_frame_batch() {
  for (auto& [color, vertices] : background_batches_) {
    (void)color;
    vertices.clear();
  }
  for (auto& [key, vertices] : text_batches_) {
    (void)key;
    vertices.clear();
  }
  pending_cursor_ = false;
  pending_cursor_col_ = 0;
  pending_cursor_row_ = 0;
}

void sandpiper::ui::Render::append_background(uint16_t col, uint16_t row,
                                              uint32_t color) {
  auto& vertices = background_batches_[color];
  const auto left = static_cast<float>(col * cell_width_);
  const auto top = static_cast<float>(row * cell_height_);
  const float right = left + cell_width_;
  const float bottom = top + cell_height_;
  const float quad[24] = {
      left,  bottom, 0.0F, 1.0F, left,  top,    0.0F, 0.0F,
      right, top,    1.0F, 0.0F, left,  bottom, 0.0F, 1.0F,
      right, top,    1.0F, 0.0F, right, bottom, 1.0F, 1.0F,
  };
  vertices.insert(vertices.end(), std::begin(quad), std::end(quad));
}

void sandpiper::ui::Render::append_text(const Glyph& glyph, uint16_t col,
                                        uint16_t row, uint32_t color,
                                        bool wide) {
  auto& vertices = text_batches_[{glyph.texture_id, color}];
  const float cell_span =
      static_cast<float>(cell_width_) * (wide ? 2.0F : 1.0F);
  const float glyph_scale = glyph.advance > cell_span
                                ? cell_span / static_cast<float>(glyph.advance)
                                : 1.0F;
  const float xpos =
      static_cast<float>(col * cell_width_) + (glyph.bearing_x * glyph_scale);
  const float ypos = static_cast<float>((row * cell_height_) + ascender_) -
                     (glyph.bearing_y * glyph_scale);
  const float w = static_cast<float>(glyph.width) * glyph_scale;
  const float h = static_cast<float>(glyph.height) * glyph_scale;
  const float quad[24] = {
      xpos,     ypos + h, 0.0F, 1.0F, xpos,     ypos,     0.0F, 0.0F,
      xpos + w, ypos,     1.0F, 0.0F, xpos,     ypos + h, 0.0F, 1.0F,
      xpos + w, ypos,     1.0F, 0.0F, xpos + w, ypos + h, 1.0F, 1.0F,
  };
  vertices.insert(vertices.end(), std::begin(quad), std::end(quad));
}

void sandpiper::ui::Render::record_cursor(uint16_t col, uint16_t row) {
  pending_cursor_ = true;
  pending_cursor_col_ = col;
  pending_cursor_row_ = row;
}

void sandpiper::ui::Render::draw_pending_cursor() {
  if (!pending_cursor_) { return;
}
  const auto left = static_cast<float>(pending_cursor_col_ * cell_width_);
  const auto top = static_cast<float>(pending_cursor_row_ * cell_height_);
  const uint32_t color =
      sandpiper::ui::style::base_colour(sandpiper::ui::style::BaseColour::Cyan);
  if (cursor_style_ == sandpiper::terminal::CursorStyle::UNDERLINE) {
    draw_line(left + 1.0F, top + cursor_height_ - 2.0F,
              left + cell_width_ - 1.0F, top + cursor_height_ - 2.0F, color,
              cursor_width_);
  } else if (cursor_style_ == sandpiper::terminal::CursorStyle::BLOCK) {
    const float right = left + cell_width_ - 1.0F;
    const float bottom = top + cursor_height_ - 1.0F;
    draw_line(left + 1.0F, top + 1.0F, right, top + 1.0F, color);
    draw_line(left + 1.0F, bottom, right, bottom, color);
    draw_line(left + 1.0F, top + 1.0F, left + 1.0F, bottom, color);
    draw_line(right, top + 1.0F, right, bottom, color);
  } else {
    draw_line(left + 1.0F, top + 1.0F, left + 1.0F, top + cursor_height_ - 1.0F,
              color, cursor_width_);
  }
  pending_cursor_ = false;
}

void sandpiper::ui::Render::flush_frame_batch() {
  static std::size_t vbo_capacity_bytes = kInitialVboBytes;

  glUseProgram(shader_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);

  glUniform1i(is_background_location_, 1);
  for (const auto& [color, vertices] : background_batches_) {
    if (vertices.empty()) { continue;
}
    const float red = ((color >> 16) & 0xFF) / 255.0F;
    const float green = ((color >> 8) & 0xFF) / 255.0F;
    const float blue = (color & 0xFF) / 255.0F;
    glUniform3f(bg_color_location_, red, green, blue);
    const std::size_t bytes = vertices.size() * sizeof(float);
    ensure_vbo_capacity(vbo_, vbo_capacity_bytes, bytes);
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(bytes),
                    vertices.data());
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 4));
  }

  glUniform1i(is_background_location_, 0);
  glActiveTexture(GL_TEXTURE0);
  for (const auto& [key, vertices] : text_batches_) {
    if (vertices.empty()) { continue;
}
    const float red = ((key.fg >> 16) & 0xFF) / 255.0F;
    const float green = ((key.fg >> 8) & 0xFF) / 255.0F;
    const float blue = (key.fg & 0xFF) / 255.0F;
    glUniform3f(text_color_location_, red, green, blue);
    glBindTexture(GL_TEXTURE_2D, key.texture_id);
    const std::size_t bytes = vertices.size() * sizeof(float);
    ensure_vbo_capacity(vbo_, vbo_capacity_bytes, bytes);
    glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(bytes),
                    vertices.data());
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(vertices.size() / 4));
  }

  draw_pending_cursor();
}

void sandpiper::ui::Render::draw_char(const sandpiper::terminal::Cell& cell,
                                      uint16_t col, uint16_t row,
                                      bool is_cursor_cell, bool is_selected) {
  bool draw_background = cell.bg != 0;
  uint32_t background = cell.bg;
  if (is_selected) {
    background = (58U << 16) | (110U << 8) | 165U;
    draw_background = true;
  }
  if (draw_background) {
    append_background(col, row, background);
  }

  if (is_cursor_cell) { record_cursor(col, row);
}

  if (cell.c == U' ' || cell.c == 0 ||
      cell.has_flag(sandpiper::terminal::CellFlags::WIDE_CHAR_SPACER)) {
    return;
  }

  const Glyph& g = get_glyph(cell.c);
  if (g.texture_id == 0) {
    return;
  }
  append_text(g, col, row, cell.fg,
              cell.has_flag(sandpiper::terminal::CellFlags::WIDE_CHAR));
}

const sandpiper::ui::Glyph& sandpiper::ui::Render::get_glyph(char32_t cp) {
  auto it = glyphs_.find(cp);
  if (it != glyphs_.end()) { return it->second;
}

  Glyph g;
  if (FT_Load_Char(face_, cp, FT_LOAD_RENDER) == 0 &&
      face_->glyph->bitmap.width > 0 && face_->glyph->bitmap.rows > 0) {
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, face_->glyph->bitmap.width,
                 face_->glyph->bitmap.rows, 0, GL_RED, GL_UNSIGNED_BYTE,
                 face_->glyph->bitmap.buffer);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    g.texture_id = tex;
    g.width = face_->glyph->bitmap.width;
    g.height = face_->glyph->bitmap.rows;
    g.bearing_x = face_->glyph->bitmap_left;
    g.bearing_y = face_->glyph->bitmap_top;
    g.advance = static_cast<int>(face_->glyph->advance.x >> 6);
  }

  return glyphs_.emplace(cp, g).first->second;
}
