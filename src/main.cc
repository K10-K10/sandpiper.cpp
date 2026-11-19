// SPDX-FileCopyrightText: 2026 K10-K10
// SPDX-License-Identifier: MIT

#include <iostream>

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include "ui/window.h"

int main() {
  sandpiper::ui::Window window(600, 200, "test");
  if (window.open_window() != 0) {
    return 1;
  }

  // FT_Library ft;
  // if (FT_Init_FreeType(&ft)) {
  //   std::cerr << "Failed to initialize FreeType" << std::endl;
  //   return -1;
  // }
  // FT_Done_FreeType(ft);

  // 頂点シェーダー（位置をそのまま渡す最小構成）
  const char* vertex_shader_src = R"(
#version 330 core
layout (location = 0) in vec2 aPos;
void main() {
  gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);
}
)";

  // フラグメントシェーダー（赤色を出力）
  const char* fragment_shader_src = R"(
#version 330 core
out vec4 FragColor;
void main() {
  FragColor = vec4(1.0, 0.0, 0.0, 1.0);
}
)";

  // シェーダーのコンパイルとリンク
  GLuint vs = glCreateShader(GL_VERTEX_SHADER);
  glShaderSource(vs, 1, &vertex_shader_src, nullptr);
  glCompileShader(vs);

  GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
  glShaderSource(fs, 1, &fragment_shader_src, nullptr);
  glCompileShader(fs);

  GLuint shader_program = glCreateProgram();
  glAttachShader(shader_program, vs);
  glAttachShader(shader_program, fs);
  glLinkProgram(shader_program);
  glDeleteShader(vs);
  glDeleteShader(fs);

  // 四角形の頂点データ（OpenGLの正規化デバイス座標は -1.0 〜 +1.0）
  // 三角形2つ（6頂点）で四角形を作る（Core Profile では GL_QUADS
  // も廃止されているため）
  float vertices[] = {
      -0.5f, 0.5f,   // 左上
      -0.5f, -0.5f,  // 左下
      0.5f,  -0.5f,  // 右下

      -0.5f, 0.5f,   // 左上
      0.5f,  -0.5f,  // 右下
      0.5f,  0.5f    // 右上
  };

  GLuint vao, vbo;
  glGenVertexArrays(1, &vao);
  glGenBuffers(1, &vbo);

  glBindVertexArray(vao);
  glBindBuffer(GL_ARRAY_BUFFER, vbo);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

  glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
  glEnableVertexAttribArray(0);

  while (window.running()) {
    window.begin_frame();

    glUseProgram(shader_program);
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);

    window.end_frame();
  }
  window.close_window();
  return 0;
}
