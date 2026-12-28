// copyright (c) 2026 K10-K10

#ifndef SRC_SUPPORT_VERSION_H_
#define SRC_SUPPORT_VERSION_H_

/*
Definition list

VERSION : application version (CalVer)
CPP_VERSION : C++ standard version (Predefined macro value)
CPP_STANDARD_NAME : C++ standard name (C++YY)
COMPILER : C++ compiler (string)
CMAKE_VERSION : CMake version (SemVer)
BUILD_OPTION : build option (DEFAULT / DEBUG / TESTS)
GLFW_VERSION : GLFW version (SemVer)
GLFW_VERSION_STRING : GLFW details (expands to get_glfw_version_string())
setenvwhen window opened.
GLAD_VERSION : GLAD version (SemVer) FREETYPE_VERSION
: FreeType version (SemVer) OPENGL_VERSION : OpenGL version (expands to
get_opengl_version()) AUTH_NAME : Author name ("K10-K10") LICENSE : License
("MIT") DATE : compiled date and time (string) COMMIT_HASH : git short commit
hash (string)
*/

#ifdef SANDPIPER_WITH_GRAPHICS
// clang-format off
#include <glad/gl.h>
#include <GLFW/glfw3.h>
// clang-format on
#include <ft2build.h>
#include FT_FREETYPE_H
#endif
#include <string_view>

#define SANDPIPER_STR_HELPER(x) #x
#define SANDPIPER_STR(x) SANDPIPER_STR_HELPER(x)

namespace sandpiper::support {

#ifndef SANDPIPER_VERSION
#define SANDPIPER_VERSION "unknown"
#endif
inline constexpr std::string_view VERSION = SANDPIPER_VERSION;

inline constexpr int16_t CPP_VERSION = __cplusplus;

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

#if defined(GLFW_VERSION_MAJOR) && defined(GLFW_VERSION_MINOR) && \
    defined(GLFW_VERSION_REVISION)
inline constexpr std::string_view GLFW_VERSION =
    SANDPIPER_STR(GLFW_VERSION_MAJOR) "." SANDPIPER_STR(
        GLFW_VERSION_MINOR) "." SANDPIPER_STR(GLFW_VERSION_REVISION);
#else
inline constexpr std::string_view GLFW_VERSION = "unknown";
#endif

#ifdef GLAD_GENERATOR_VERSION
inline constexpr std::string_view GLAD_VERSION = GLAD_GENERATOR_VERSION;
#else
inline constexpr std::string_view GLAD_VERSION = "unknown";
#endif

#if defined(FREETYPE_MAJOR) && defined(FREETYPE_MINOR) && \
    defined(FREETYPE_PATCH)
inline constexpr std::string_view FREETYPE_VERSION =
    SANDPIPER_STR(FREETYPE_MAJOR) "." SANDPIPER_STR(
        FREETYPE_MINOR) "." SANDPIPER_STR(FREETYPE_PATCH);
#else
inline constexpr std::string_view FREETYPE_VERSION = "unknown";
#endif

#undef SANDPIPER_STR
#undef SANDPIPER_STR_HELPER

#ifdef SANDPIPER_WITH_GRAPHICS
inline std::string_view get_glfw_version_string() {
  return glfwGetVersionString();
}

#ifndef GLFW_VERSION_STRING
#define GLFW_VERSION_STRING ::sandpiper::support::get_glfw_version_string()
#endif

inline std::string_view get_opengl_version() {
  const GLubyte* ver = glGetString(GL_VERSION);
  if (!ver) return "unknown";
  return reinterpret_cast<const char*>(ver);
}

#ifndef OPENGL_VERSION
#define OPENGL_VERSION ::sandpiper::support::get_opengl_version()
#endif
#endif

inline constexpr std::string_view AUTH_NAME = "K10-K10";
inline constexpr std::string_view LICENSE = "MIT";

#if defined(ENABLE_DEBUG) && defined(ENABLE_TESTS)
inline constexpr std::string_view BUILD_OPTION = "DEBUG TESTS";
#elif defined(ENABLE_DEBUG)
inline constexpr std::string_view BUILD_OPTION = "DEBUG";
#elif defined(ENABLE_TESTS)
inline constexpr std::string_view BUILD_OPTION = "TESTS";
#else
inline constexpr std::string_view BUILD_OPTION = "DEFAULT";
#endif

inline constexpr std::string_view COMPILER =
#if defined(__clang__)
    "Clang";
#elif defined(__GNUC__)
    "GCC";
#elif defined(_MSC_VER)
    "MSVC";
#else
    "Unknown";
#endif

inline constexpr std::string_view DATE = __DATE__ " " __TIME__;

#ifndef GIT_SHORT_HASH
#define GIT_SHORT_HASH "unknown"
#endif
inline constexpr std::string_view COMMIT_HASH = GIT_SHORT_HASH;

}  // namespace sandpiper::support

#endif  // SRC_SUPPORT_VERSION_H_
