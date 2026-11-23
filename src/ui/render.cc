#include "ui/render.h"

#include <vector>

#include "terminal/screen.h"

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <cstdint>
#include <iostream>
#include <string>
#include <unordered_map>

bool sandpiper::ui::Render::setup(const std::string& font_path,
                                  uint8_t font_size, uint16_t win_width,
                                  uint16_t win_height) {
  if (FT_Init_FreeType(&ft_)) {
    std::cerr << "Failed to init FreeType\n";
    return false;
  }
  if (FT_New_Face(ft_, font_path.c_str(), 0, &face_)) {
    std::cerr << "Failed to load font: " << font_path << "\n";
    return false;
  }
  FT_Set_Pixel_Sizes(face_, 0, font_size);

  if (FT_Load_Char(face_, 'M', FT_LOAD_RENDER) == 0) {
    cell_width_ = static_cast<int>(face_->glyph->advance.x >> 6);
  }
  cell_height_ = static_cast<int>(face_->size->metrics.height >> 6);
  ascender_ = static_cast<int>(face_->size->metrics.ascender >> 6);

  glEnable(GL_BLEND);
  glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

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
      void main() {
        float alpha = texture(uText, TexCoords).r;
        FragColor = vec4(uTextColor, alpha);
      }
    )";

  GLuint vs = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vs, 1, &vs_src, nullptr);
  glCompileShader(vs);

  GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fs, 1, &fs_src, nullptr);
  glCompileShader(fs);

  shader_ = glCreateProgram();
  glAttachShader(shader_, vs);
  glAttachShader(shader_, fs);
  glLinkProgram(shader_);
  glDeleteShader(vs);
  glDeleteShader(fs);

  glGenVertexArrays(1, &vao_);
  glGenBuffers(1, &vbo_);
  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, nullptr,
               GL_DYNAMIC_DRAW);
  glEnableVertexAttribArray(0);
  glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  glBindVertexArray(0);

  this->font_path_ = font_path;
  this->font_size_ = font_size;
  this->win_width_ = win_width;
  this->win_height_ = win_height;
  return true;
}

void sandpiper::ui::Render::render(
    const std::vector<sandpiper::terminal::Cell>& screen) {
  for (uint16_t y = 0; y < win_height_; ++y) {
    for (uint16_t x = 0; x < win_width_; ++x) {
      const auto& cell = screen[y * this->win_width_ + x];
      if (!cell.has_flag(sandpiper::terminal::CellFlags::WIDE_CHAR_SPACER) &&
          !cell.has_flag(sandpiper::terminal::CellFlags::NONE)) {
        this->draw_char(cell, x, y);
      }
    }
  }
};

void sandpiper::ui::Render::draw_char(const sandpiper::terminal::Cell& cell,
                                      uint16_t col, uint16_t row) {
  if (cell.c == U' ' || cell.c == 0 ||
      cell.has_flag(sandpiper::terminal::CellFlags::WIDE_CHAR_SPACER) ||
      cell.has_flag(sandpiper::terminal::CellFlags::NONE))
    return;

  const Glyph& g = get_glyph(cell.c);
  if (g.texture_id == 0) return;

  float xpos = static_cast<float>(col + g.bearing_x);
  float ypos = static_cast<float>(row + ascender_ - g.bearing_y);
  float w = static_cast<float>(g.width);
  float h = static_cast<float>(g.height);

  float vertices[6][4] = {
      {xpos, ypos + h, 0.0f, 1.0f}, {xpos, ypos, 0.0f, 0.0f},
      {xpos + w, ypos, 1.0f, 0.0f}, {xpos, ypos + h, 0.0f, 1.0f},
      {xpos + w, ypos, 1.0f, 0.0f}, {xpos + w, ypos + h, 1.0f, 1.0f},
  };

  glUseProgram(this->shader_);

  float L = 0.0f, R = static_cast<float>(this->win_width_);
  float T = 0.0f, B = static_cast<float>(this->win_height_);
  float ortho[16] = {
      2.0f / (R - L),
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      2.0f / (T - B),
      0.0f,
      0.0f,
      0.0f,
      0.0f,
      -1.0f,
      0.0f,
      -(R + L) / (R - L),
      -(T + B) / (T - B),
      0.0f,
      1.0f,
  };
  glUniformMatrix4fv(glGetUniformLocation(shader_, "uProjection"), 1, GL_FALSE,
                     ortho);

  float fr = ((cell.fg >> 16) & 0xFF) / 255.0f;
  float fgr = ((cell.fg >> 8) & 0xFF) / 255.0f;
  float fb = (cell.fg & 0xFF) / 255.0f;
  glUniform3f(glGetUniformLocation(shader_, "uTextColor"), fr, fgr, fb);

  float br = ((cell.bg >> 16) & 0xFF) / 255.0f;
  float bgr = ((cell.bg >> 8) & 0xFF) / 255.0f;
  float bb = (cell.bg & 0xFF) / 255.0f;
  glUniform3f(glGetUniformLocation(shader_, "uBgColor"), br, bgr, bb);

  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, g.texture_id);

  glBindVertexArray(vao_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
  glDrawArrays(GL_TRIANGLES, 0, 6);
}

const sandpiper::ui::Glyph& sandpiper::ui::Render::get_glyph(char32_t cp) {
  auto it = glyphs_.find(cp);
  if (it != glyphs_.end()) return it->second;

  Glyph g;
  if (FT_Load_Char(face_, cp, FT_LOAD_RENDER) == 0) {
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

// void sandpiper::ui::Render::render();
