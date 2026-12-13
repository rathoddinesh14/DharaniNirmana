
# DharaniNirmana Build System

## Overview

DharaniNirmana uses CMake to configure, build, and test its modular C++20 terrain engine.

The build system provides:
- C++20 standard enforcement.
- Debug and Release configurations.
- Compiler-specific warning profiles.
- Optional unit-test builds.
- Optional rendering integration.
- Pinned Aryabhatta dependency management.
- Reusable CMake configure, build, and test presets.

## Requirements

- CMake 3.25 or later.
- GCC 10+ or a compatible C++20 compiler.
- Git.
- GLM (required by Aryabhatta).
- When rendering is enabled: OpenGL development libraries and GLFW platform dependencies (including X11 development packages on Linux).
- Make or another supported build tool.

## Build Options

| Option | Default | Description |
|---|---|---|
| DHARANINIRMANA_BUILD_TESTS | ON | Build unit tests |
| DHARANINIRMANA_BUILD_RENDERING | OFF | Enable rendering integration |
| DHARANINIRMANA_BUILD_RENDERING_EXAMPLE | OFF | Build the terrain viewer sample (requires rendering) |
| DHARANINIRMANA_BUILD_TERRAIN_EDITOR | OFF | Build the optional Raven editor (Linux/X11; requires rendering and Vishwakarma native-window support) |
| DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR | Empty | Use an existing Vishwakarma checkout instead of fetching the pinned revision |
| DHARANINIRMANA_FETCH_ARYABHATTA | ON | Fetch Aryabhatta if not installed |
| DHARANINIRMANA_ENABLE_WARNINGS | ON | Enable recommended compiler warnings |
| DHARANINIRMANA_WARNINGS_AS_ERRORS | OFF | Treat warnings as errors |

The core terrain modules are fully CPU-side. The optional Vishwakarma Rendering adapter is enabled with `DHARANINIRMANA_BUILD_RENDERING=ON`; this adds the pinned Vishwakarma dependency and the `DharaniNirmana::Rendering` target without changing core target dependencies. The option remains OFF by default.

## Configure and Build Using Presets

### Rendering Debug

```bash
cmake --preset rendering-debug
cmake --build --preset rendering-debug --parallel
ctest --preset rendering-debug
./build/rendering/dharaninirmana_terrain_viewer
```

This preset enables the optional adapter, rendering tests, and the sample viewer. It requires OpenGL/GLFW development dependencies and fetch access to the pinned Vishwakarma source unless `DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR` is supplied.

### Debug

```bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

### Release

```bash
cmake --preset release
cmake --build --preset release --parallel
ctest --preset release
```

## Configure Manually

Debug build:

```bash
cmake -S . -B build/debug \
  -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_CXX_STANDARD=20 \
  -DDHARANINIRMANA_BUILD_TESTS=ON \
  -DDHARANINIRMANA_BUILD_RENDERING=OFF
```

Release build:

```bash
cmake -S . -B build/release \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_CXX_STANDARD=20 \
  -DDHARANINIRMANA_BUILD_TESTS=ON \
  -DDHARANINIRMANA_BUILD_RENDERING=OFF
```

Build:

```bash
cmake --build build/debug --parallel
```

Run tests:

```bash
ctest --test-dir build/debug --output-on-failure
```

## Compiler Warnings

Warnings are enabled by default.

GCC and Clang:
- `-Wall`
- `-Wextra`
- `-Wpedantic`
- `-Wconversion`
- `-Wsign-conversion`

MSVC:
- `/W4`

To disable warnings:

```bash
-DHARANINIRMANA_ENABLE_WARNINGS=OFF
```

To treat warnings as errors:

```bash
-DHARANINIRMANA_WARNINGS_AS_ERRORS=ON
```

These options are applied privately to project-owned compiled targets.

## Dependency Management

Aryabhatta is the approved mathematical dependency.

CMake first attempts to locate an installed Aryabhatta package. If unavailable, FetchContent retrieves the revision pinned in the root CMakeLists.txt.

To disable automatic fetching:

```bash
-DHARANINIRMANA_FETCH_ARYABHATTA=OFF
```

In this case, install a compatible Aryabhatta package before configuring the project.

## Clean Build

When changing compilers or build configurations:

```bash
rm -rf build
```

Then configure again using the required preset.

## Build Outputs

Build artifacts are generated under:

```text
build/
├── debug/
└── release/
```

Compilation database:

```text
build/debug/compile_commands.json
```

## Testing

CTest is used to execute the available test suites.

Current suites:

- `DharaniNirmana.Core`
- `DharaniNirmana.Terrain`
- `DharaniNirmana.Generation`
- `DharaniNirmana.Processing`
- `DharaniNirmana.Geometry`

Run all tests:

```bash
ctest --test-dir build/debug --output-on-failure
```

## Build System Design Principles

- Keep compiler flags private to project-owned targets.
- Enforce the C++20 language standard.
- Keep external dependencies explicitly version-pinned.
- Keep rendering integration optional.
- Support reproducible Debug and Release builds.
- Keep build configuration logic centralized.
