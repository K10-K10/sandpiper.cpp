# Sandpiper.cpp

Sandpiper.cpp is a work-in-progress terminal emulator written in C++.
It connects a shell through a POSIX PTY, parses VT/ANSI escape sequences,
maintains a terminal screen buffer, and renders text with OpenGL.

> [!NOTE]
> Sandpiper is under active development. Some features and configuration
> options are not implemented yet.

## Main Features

- POSIX PTY-based shell integration
- VT/ANSI terminal escape parsing
- Active screen and scrollback buffer
- Wide-character support
- Text selection and clipboard integration
- Mouse scrolling and window resizing
- OpenGL rendering with FreeType glyphs
- Built-in `sand-cli` commands

## Installation

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install -y build-essential cmake libgl1-mesa-dev libglfw3-dev \
  libfreetype6-dev fonts-dejavu-core
```

GLAD is included in the repository at [`external/glad`](./external/glad).

## Build

```bash
cmake -S . -B build
cmake --build build -j
```

### Build Options

#### Debug mode

Debug mode is enabled by default. Logs are written to
`~/.config/sandpiper/log.txt`. To disable debug mode:

```bash
cmake -S . -B build -DENABLE_DEBUG=OFF
cmake --build build
```

#### Tests

Tests are enabled by default. To explicitly configure test support:

```bash
cmake -S . -B build -DENABLE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Run

```bash
./build/sandpiper
```

## Built-in commands

In the terminal window, run `sand-cli` to see the available commands:

```text
sand-cli help
sand-cli version
sand-cli logo
```

## Third-party libraries

- [CMake](https://cmake.org/)
- [OpenGL](https://www.opengl.org/)
- [GLAD](https://github.com/Dav1dde/glad)
- [GLFW](https://www.glfw.org/)
- [FreeType](https://freetype.org/)

See [the documentation index](./docs/README.md) for configuration and
architecture details.
