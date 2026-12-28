# Sandpiper.cpp

`Sandpiper.cpp` is a terminal emulator under development in C++.
It implements reading and writing to a shell via PTY, parsing VT/ANSI escape sequences, and rendering with OpenGL.

> [!NOTE]
> Currently under development, some features and configuration files are not yet implemented.

## Main Features

## Installation

### Ubuntu / Debian

```bash
sudo apt update
sudo apt install -y build-essential cmake libgl1-mesa-dev libglfw3-dev libfreetype6-dev fonts-dejavu-core
```

GLAD is include in the repository at [external/glad](./external/glad).

## Build

```bash
cmake -S . -B build
cmake --build build
```

### Build options

#### Debug mode

Debug mode is enable by default. `~/.config/sandpiper/log.txt` will be created and log messages will be written to it.
To disable debug mode, specify the following option.

```bash
cmake -S . -B build -DENABLE_DEBUG=OFF
cmake --build build
```

#### Tests
Tests are disabled by default. To enable tests, specify the following option.

```bash
cmake -S . -B build -DENABLE_TESTS=ON
cmake --build build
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
