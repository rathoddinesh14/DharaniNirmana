# DharaniNirmana

**A modular, graphics-independent C++20 terrain generation engine.**

DharaniNirmana provides validated terrain data, deterministic procedural
generation, non-mutating terrain processing, and CPU-side indexed mesh
construction. The core engine is designed for headless use. Rendering is a
separate optional integration boundary.

## Implemented Modules

| Module | Current capability |
|---|---|
| Core | `Error`, `ErrorCode`, `Result<T>`, `Result<void>` |
| Terrain | `TerrainOrigin`, validated row-major `HeightField` |
| Generation | Seeded value noise, heightmap conversion, Diamond-Square, and fault formation |
| Processing | Iterative box smoothing and elevation normalization |
| Geometry | Indexed triangle mesh construction, validation, area-weighted vertex normals |
| Rendering | Optional Vishwakarma mesh-submission adapter and seven-float vertex conversion |

## Architecture and Dependency Rules

```text
Aryabhatta::Math
       |
      Core
       |
     Terrain
    /   |    \
   v    v     v
Generation Processing Geometry
                         |
                         v
              Rendering (optional)
                         |
                    Vishwakarma
```

- **Core** uses Aryabhatta as its approved mathematical dependency.
- **Terrain, Generation, Processing, and Geometry** are graphics-independent.
- **Generation** produces `HeightField`; it does not depend on Processing or Geometry.
- **Processing** transforms `HeightField`; it does not depend on Generation or Geometry.
- **Geometry** converts `HeightField` to an indexed CPU mesh.
- **Rendering** is the only target that links Vishwakarma; it consumes indexed CPU meshes and expands them for triangle submission.
- **Vishwakarma** is not included by any Core, Terrain, Generation, Processing, or Geometry header or target.
- **No graphics context** is required for the core engine or its tests.

## Quick Start

This example generates terrain with value noise, smooths it, normalizes its
elevation range, and builds an indexed mesh.

```cpp
#include <iostream>

#include "dharaninirmana/generation/value_noise_generator.hpp"
#include "dharaninirmana/processing/smoothing.hpp"
#include "dharaninirmana/processing/normalize.hpp"
#include "dharaninirmana/geometry/mesh_builder.hpp"

int main() {
    using namespace dharaninirmana;

    auto generator = generation::ValueNoiseGenerator::create(
        generation::ValueNoiseParameters{
            .frequency = 0.015,
            .amplitude = 120.0
        });
    if (!generator) {
        std::cerr << generator.error().message() << '\n';
        return 1;
    }

    const generation::GenerationParameters request{
        .width = 256,
        .depth = 256,
        .spacingX = 2.0,
        .spacingZ = 2.0,
        .origin = terrain::TerrainOrigin{100.0, -50.0},
        .seed = 20261129
    };

    auto generated = generator.value().generate(request);
    if (!generated) {
        std::cerr << generated.error().message() << '\n';
        return 1;
    }

    auto smoothed = processing::smooth(generated.value(),
        processing::SmoothingParameters{.radius = 1, .iterations = 2});
    if (!smoothed) {
        std::cerr << smoothed.error().message() << '\n';
        return 1;
    }

    auto normalized = processing::normalize(smoothed.value(),
        processing::NormalizationParameters{.targetMinimum = 0.0,
                                             .targetMaximum = 1.0});
    if (!normalized) {
        std::cerr << normalized.error().message() << '\n';
        return 1;
    }

    auto mesh = geometry::MeshBuilder::build(normalized.value());
    if (!mesh) {
        std::cerr << mesh.error().message() << '\n';
        return 1;
    }

    std::cout << "Samples: " << normalized.value().sampleCount() << '\n'
              << "Vertices: " << mesh.value().vertexCount() << '\n'
              << "Triangles: " << mesh.value().triangleCount() << '\n';
    return 0;
}
```

## Build

Requirements: CMake 3.25+, a C++20 compiler, Git (when Aryabhatta must be
fetched), and Aryabhatta's documented dependencies.

```bash
cmake --preset debug
cmake --build --preset debug --parallel
ctest --preset debug
```

Manual configuration:

```bash
cmake -S . -B build \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDHARANINIRMANA_BUILD_TESTS=ON \
  -DDHARANINIRMANA_BUILD_RENDERING=OFF
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Aryabhatta is pinned to `04408d3f001c037364f98807a2dca097b693c012`;
Vishwakarma is pinned to `3614384d1d7594392798eb384ccc12c56922f0ac`.
Rendering is disabled by default and is not required for the core engine.

To build the optional adapter (requires OpenGL development files and
GLFW/X11 dependencies):

```bash
cmake --preset rendering-debug
cmake --build --preset rendering-debug --parallel
ctest --preset rendering-debug
./build/rendering/dharaninirmana_terrain_viewer
```

The rendering build also includes generator-specific viewers:
`dharaninirmana_diamond_square_viewer`,
`dharaninirmana_fault_formation_viewer`, and
`dharaninirmana_heightmap_viewer`.
The current Vishwakarma OpenGL backend consumes clip-space positions without
camera or view/projection transforms. These examples therefore use a
CPU-side isometric-like projection to fit terrain into the visible clip-space
range; it is a viewer workaround, not a general camera system.

### Raven Terrain Editor (Linux/X11)

The optional dockable Raven editor embeds Vishwakarma's OpenGL viewport into
Raven's native X11 child window using Vishwakarma's native-window API. The
pinned Vishwakarma revision includes the X11 embedding support; no local
Vishwakarma patch is needed. Raven's Vulkan/X11 development dependencies are
required:

```bash
cmake -S . -B build/editor \
  -DCMAKE_BUILD_TYPE=Debug \
  -DDHARANINIRMANA_BUILD_RENDERING=ON \
  -DDHARANINIRMANA_BUILD_TERRAIN_EDITOR=ON \
  -DDHARANINIRMANA_VISHWAKARMA_SOURCE_DIR=/path/to/vishwakarma
cmake --build build/editor --target dharaninirmana_terrain_editor --parallel
```

See [tools/terrain_editor/INTEGRATION_NOTES.md](tools/terrain_editor/INTEGRATION_NOTES.md)
for dependency and platform limitations. The editor remains disabled by
default and does not change the headless/core build.

For an existing local Vishwakarma checkout, set
`DHARANINIRMANA_VISHWAKARMA_SOURCE_DIR=/path/to/vishwakarma` to use that
checkout instead of the pinned revision. It must include the native-window
embedding API.

## Public Targets

| Target | Responsibility |
|---|---|
| `DharaniNirmana::Core` | Foundation and result/error types |
| `DharaniNirmana::Terrain` | HeightField representation |
| `DharaniNirmana::Generation` | Procedural and heightmap generation |
| `DharaniNirmana::Processing` | Terrain transformations |
| `DharaniNirmana::Geometry` | Indexed CPU mesh construction |
| `DharaniNirmana::Rendering` | Optional Vishwakarma mesh submission adapter (requires rendering option) |

## API Overview

### Generation

- `GenerationParameters` describes dimensions, spacing, origin, and request seed.
- `TerrainGenerator` defines the common interface; concrete generators return
  `core::Result<terrain::HeightField>` and preserve request spatial metadata.
- `ValueNoiseGenerator` produces seeded, deterministic 2D value noise.
- `HeightmapGenerator` accepts row-major `double` samples and applies
  `source * verticalScale + verticalOffset`. Image decoding is intentionally
  left to a separate I/O adapter.
- `DiamondSquareGenerator` alternates diamond and square displacement steps.
  It requires a square grid whose side length is `2^n + 1`; unsupported
  dimensions return `InvalidArgument`.
- `FaultFormationGenerator` applies seeded random fault lines and supports
  rectangular grids with width and depth of at least two.
- The generators produce elevation data only; mesh construction and rendering
  remain separate modules.
- `std::uniform_real_distribution` is deterministic within a given standard
  library implementation, but the C++ standard does not promise bit-identical
  distributions across different library implementations.

For example, Diamond-Square can be used directly when a `2^n + 1` grid is
appropriate:

```cpp
#include "dharaninirmana/generation/diamond_square_generator.hpp"

using namespace dharaninirmana::generation;

auto generator = DiamondSquareGenerator::create(
    DiamondSquareParameters{0.55, 25.0});
if (!generator) {
    // Handle generator.error()
    return;
}

GenerationParameters request;
request.width = 257;
request.depth = 257;
request.spacingX = 2.0;
request.spacingZ = 2.0;
request.seed = 20261204;

auto result = generator.value().generate(request);
if (!result) {
    // Handle result.error()
    return;
}

const terrain::HeightField& field = result.value();
```

### Processing

- `smooth()` applies a truncated, uniform box neighborhood. Boundary samples
  use only in-range neighbors; each iteration reads a complete previous buffer.
- `normalize()` maps the input minimum and maximum to a finite target range.
  Constant input maps to the target minimum.
- Both operations preserve dimensions and spatial metadata and leave the input
  unchanged.

### Geometry

- `MeshBuilder::build()` emits one vertex per HeightField sample and two indexed
  triangles per grid cell.
- Triangle winding is `v00, v01, v10` and `v10, v01, v11`, producing
  upward-facing normals for flat terrain.
- Vertex normals are area-weighted; degenerate triangles and invalid mesh data
  are rejected.
- `Mesh` owns its vertex and index storage and exposes read-only spans.

### Rendering

- `RenderColor` and `RenderParameters` are owned by DharaniNirmana and do not
  expose Vishwakarma types.
- `MeshRenderer::render()` validates and converts a canonical indexed `Mesh`,
  then calls `IDevice::drawTriangles()`.
- Each submitted vertex is `x, y, z, r, g, b, a`; source indices determine
  triangle order.
- The caller owns `Window`, `IDevice`, frame begin/end, event polling, and buffer
  swapping. The renderer owns neither device nor mesh.
- The adapter translates allocation, size-limit, invalid-state, and device
  exceptions into `Result<void>` errors.
- Current Vishwakarma draws clip-space positions directly and does not apply
  camera transforms. The generator viewers project meshes on the CPU to make
  their world-scale terrain visible; this is a demo workaround. Normals,
  shaders, indexed drawing, and GPU caching are outside this integration.

## Tests

CTest contains ten headless suites, plus three adapter suites when rendering is
enabled:

| Suite | Coverage |
|---|---|
| `DharaniNirmana.Core` | Result and error contracts |
| `DharaniNirmana.Terrain` | HeightField validation, access, mapping, ownership |
| `DharaniNirmana.Generation` | Value-noise configuration, request validation, determinism, numeric limits |
| `DharaniNirmana.TerrainGenerators` | Heightmap, Diamond-Square, and fault-formation behavior |
| `DharaniNirmana.diamond_square_generator_tests` | Diamond-Square parameters, dimensions, determinism, and metadata |
| `DharaniNirmana.fault_formation_generator_tests` | Fault Formation parameters, rectangular grids, and determinism |
| `DharaniNirmana.heightmap_generator_tests` | Heightmap validation, transforms, row-major samples, and metadata |
| `DharaniNirmana.terrain_generator_contract_tests` | Common generator interface, polymorphic generation, and names |
| `DharaniNirmana.Processing` | Smoothing, normalization, metadata, immutability, extreme values |
| `DharaniNirmana.Geometry` | Topology, winding, normals, validation, degeneracy |
| `DharaniNirmana.Rendering.MeshConversion` | Indexed expansion, ordering, color, float range, source immutability |
| `DharaniNirmana.Rendering.MeshRenderer` | Device submission, validation before submission, exception translation |
| `DharaniNirmana.Rendering.TerrainViewerProjection` | Clip-space bounds, mesh validity, and topology preservation |

## Design Documentation

- [Architecture overview](docs/architecture/ARCHITECTURE_OVERVIEW.md)
- [Component model](docs/architecture/COMPONENT_MODEL.md)
- [Module boundaries](docs/architecture/MODULE_BOUNDARIES.md)
- [Dependency rules](docs/architecture/DEPENDENCY_RULES.md)
- [Build system](docs/build-system/BUILD_SYSTEM.md)
- [Core API](docs/design/CORE_API.md)
- [Terrain data API](docs/design/TERRAIN_DATA_API.md)
- [Generation API](docs/design/GENERATION_API.md)
- [Processing API](docs/design/PROCESSING_API.md)
- [Geometry API](docs/design/GEOMETRY_API.md)
- [Rendering API](docs/design/RENDERING_API.md)

## Related Projects

- [Aryabhatta](https://github.com/rathoddinesh14/Aryabhatta) — mathematical foundation.
- [Vishwakarma](https://github.com/rathoddinesh14/vishwakarma) — optional graphics foundation used only by the Rendering adapter.

## License

MIT.
