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

#### Build type

The default build type is `Release`. It uses `-O3`, disables tests, and does not
enable debug logging.

To configure a debug build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

Debug builds use `-O0 -g` and enable debug logging and the debug screen dump.
Log files are written to `~/.local/state/sandpiper/sandpiper.log`, or to
`$XDG_STATE_HOME/sandpiper/sandpiper.log` when `XDG_STATE_HOME` is set.

#### Tests

Tests are disabled for `Release` builds and enabled for `Debug` builds. To
explicitly configure and run tests:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug -DENABLE_TESTS=ON
cmake --build build -j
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

## License

This project is licensed under the [MIT License](./LICENSE).
