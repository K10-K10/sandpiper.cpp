#ifndef SUPPORT_VERSION
#define SUPPORT_VERSION

// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on

#include <ft2build.h>
#include FT_FREETYPE_H

#include <string_view>

#define SANDPIPER_STR_HELPER(x) #x
#define SANDPIPER_STR(x) SANDPIPER_STR_HELPER(x)

namespace sandpiper::support {

#ifndef SANDPIPER_VERSION
#define SANDPIPER_VERSION "unknown"
#endif
inline constexpr std::string_view VERSION = SANDPIPER_VERSION;

inline constexpr long CPP_VERSION = __cplusplus;
inline constexpr std::string_view CPP_STANDARD_NAME =
#if __cplusplus >= 202302L
    "C++23";
#elif __cplusplus >= 202002L
    "C++20";
#elif __cplusplus >= 201703L
    "C++17";
#elif __cplusplus >= 201402L
    "C++14";
#elif __cplusplus >= 201103L
    "C++11";
#else
    "C++98/03";
#endif

#ifndef CMAKE_VERSION_STR
#define CMAKE_VERSION_STR "unknown"
#endif
inline constexpr std::string_view CMAKE_VERSION = CMAKE_VERSION_STR;

inline constexpr std::string_view GLFW_VERSION =
    SANDPIPER_STR(GLFW_VERSION_MAJOR) "." SANDPIPER_STR(
        GLFW_VERSION_MINOR) "." SANDPIPER_STR(GLFW_VERSION_REVISION);

#ifdef GLAD_GENERATOR_VERSION
inline constexpr std::string_view GLAD_VERSION =
    SANDPIPER_STR(GLAD_GENERATOR_VERSION);
#else
inline constexpr std::string_view GLAD_VERSION = "unknown";
#endif

inline constexpr std::string_view FREETYPE_VERSION =
    SANDPIPER_STR(FREETYPE_MAJOR) "." SANDPIPER_STR(
        FREETYPE_MINOR) "." SANDPIPER_STR(FREETYPE_PATCH);

#undef SANDPIPER_STR
#undef SANDPIPER_STR_HELPER

inline std::string_view get_glfw_version_string() {
  return glfwGetVersionString();
}

inline std::string_view get_opengl_version() {
  const GLubyte* ver = glGetString(GL_VERSION);
  if (!ver) return "unknown";
  return reinterpret_cast<const char*>(ver);
}

inline constexpr std::string_view AUTH_NAME = "K10-K10";
inline constexpr std::string_view LICENSE = "MIT";

}  // namespace sandpiper::support
#endif
