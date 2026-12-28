# Libraries and Dependencies

Sandpiper uses the following third-party libraries and system APIs.
For source-level relationships, see [Architecture](./architecture.md).

## Runtime Libraries

| Library or API | Purpose | Main locations |
| --- | --- | --- |
| [OpenGL](https://www.opengl.org/) | Terminal, text, and cursor rendering | `src/ui/window.cc`, `src/ui/render.cc` |
| [GLFW](https://www.glfw.org/) | Window creation, input events, and OpenGL context | `src/ui/window.cc`, `src/main.cc` |
| [GLAD](https://github.com/Dav1dde/glad) | OpenGL function loading | `external/glad/`, `src/ui/` |
| [FreeType](https://freetype.org/) | Font loading and glyph generation | `src/ui/render.cc` |
| POSIX PTY API | Shell process and pseudo-terminal management | `src/pty/pty_session.cc` |
| POSIX system APIs | Process management, polling, and I/O | `src/pty/pty_session.cc` |
| C++ standard library | Containers, strings, files, and utilities | `src/` |

## Build Tools

| Tool | Purpose |
| --- | --- |
| CMake 3.13 or newer | Build configuration and test registration |
| C++17 | Project language standard |
| C/C++ compiler | Compiles the application and GLAD sources |
| CTest | Runs the test suite |

## CMake Dependencies

The `ui` target detects the graphics packages in
[`src/ui/CMakeLists.txt`](../src/ui/CMakeLists.txt):

```cmake
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)
find_package(Freetype REQUIRED)
```

It links:

- `OpenGL::GL`
- `glfw`
- FreeType
- `util`
- `dl`

GLAD is vendored in [`external/glad`](../external/glad) and is compiled as
part of the `ui` target.

## POSIX APIs

The current implementation primarily targets Linux/POSIX:

| Header or function | Purpose |
| --- | --- |
| `<pty.h>`, `forkpty()` | Create a pseudo-terminal and start the shell |
| `<poll.h>`, `poll()` | Check for PTY output |
| `<sys/ioctl.h>`, `TIOCSWINSZ` | Update terminal dimensions |
| `<sys/wait.h>`, `waitpid()` | Reap the shell process |
| `<unistd.h>` | Process control and low-level I/O |
| `<csignal>` | Send `SIGHUP` or `SIGKILL` |

## Ubuntu/Debian Installation

```bash
sudo apt update
sudo apt install -y build-essential cmake libgl1-mesa-dev libglfw3-dev \
  libfreetype6-dev fonts-dejavu-core
```
