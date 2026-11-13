// SPDX-FileCopyrightText: 2026 K10-K10
// SPDX-License-Identifier: MIT

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-foramt on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <iostream>

void error_callback(int error, const char* description) {
  std::cerr << "GLFW Error (" << error << "): " << description << std::endl;
}

int main() {
  glfwSetErrorCallback(error_callback);

  if (!glfwInit()) {
    std::cerr << "Failed to initialize GLFW" << std::endl;
    return -1;
  }

  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

  GLFWwindow* window =
      glfwCreateWindow(800, 600, "Sandpiper Terminal", nullptr, nullptr);
  if (!window) {
    std::cerr << "Failed to create GLFW window" << std::endl;
    glfwTerminate();
    return -1;
  }
  glfwMakeContextCurrent(window);

  int version = gladLoadGL(glfwGetProcAddress);
  if (version == 0) {
    std::cerr << "Failed to initialize GLAD" << std::endl;
    return -1;
  }

  FT_Library ft;
  if (FT_Init_FreeType(&ft)) {
    std::cerr << "Failed to initialize FreeType" << std::endl;
    return -1;
  }
  FT_Done_FreeType(ft);

  while (!glfwWindowShouldClose(window)) {
    glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glfwSwapBuffers(window);
    glfwPollEvents();

    
  }

  glfwDestroyWindow(window);
  glfwTerminate();
  return 0;
}
