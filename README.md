# DharaniNirmana

**A modular, graphics-independent C++20 terrain generation engine.**

DharaniNirmana provides validated terrain data, deterministic procedural generation, non-mutating terrain processing, and CPU-side indexed mesh construction. The core engine is designed for headless use. Rendering is a separate optional integration boundary.

## Implemented Modules

| Module | Current capability |
|---|---|
| Core | `Error`, `ErrorCode`, `Result<T>`, `Result<void>` |
| Terrain | `TerrainOrigin`, validated row-major `HeightField` |
| Generation | Seeded deterministic 2D value-noise generation |
| Processing | Iterative box smoothing and elevation normalization |
| Geometry | Indexed triangle mesh construction, validation, area-weighted vertex normals |
| Rendering | Optional Vishwakarma adapter boundary; not part of this CPU-only increment |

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

Rendering adapter (optional follow-up)
       |
  Geometry + Vishwakarma
```

- **Core** uses Aryabhatta as its approved mathematical dependency.
- **Terrain, Generation, Processing, and Geometry** are graphics-independent.
- **Generation** produces `HeightField`; it does not depend on Processing or Geometry.
- **Processing** transforms `HeightField`; it does not depend on Generation or Geometry.
- **Geometry** converts `HeightField` to an indexed CPU mesh.
- **Vishwakarma** must only be consumed by a future Rendering adapter. No core header or target depends on it.
- **No graphics context** is required for the core engine or its tests.

## Quick Start

The following example creates a deterministic heightfield, smooths it, normalizes its elevation range, and builds an indexed mesh.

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

Requirements: CMake 3.25+, a C++20 compiler, Git (when Aryabhatta must be fetched), and Aryabhatta's documented dependencies.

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

Aryabhatta is pinned to a reviewed commit. Rendering is disabled by default and is not required for the core engine.

## Public Targets

| Target | Responsibility |
|---|---|
| `DharaniNirmana::Core` | Foundation and result/error types |
| `DharaniNirmana::Terrain` | HeightField representation |
| `DharaniNirmana::Generation` | Procedural generation |
| `DharaniNirmana::Processing` | Terrain transformations |
| `DharaniNirmana::Geometry` | Indexed CPU mesh construction |

## API Overview

### Generation

- `GenerationParameters` describes dimensions, spacing, origin, and request seed.
- `ValueNoiseParameters` describes algorithm frequency and amplitude.
- `ValueNoiseGenerator::create()` validates and owns immutable configuration.
- `generate()` returns an owned `HeightField`; the seed and lattice hash make repeated requests deterministic.

### Processing

- `smooth()` applies a truncated, uniform box neighborhood. Boundary samples use only in-range neighbors; each iteration reads a complete previous buffer.
- `normalize()` maps the input minimum and maximum to a finite target range. Constant input maps to the target minimum.
- Both operations preserve dimensions and spatial metadata and leave the input unchanged.

### Geometry

- `MeshBuilder::build()` emits one vertex per HeightField sample and two indexed triangles per grid cell.
- Triangle winding is `v00, v01, v10` and `v10, v01, v11`, producing upward-facing normals for flat terrain.
- Vertex normals are area-weighted; degenerate triangles and invalid mesh data are rejected.
- `Mesh` owns its vertex and index storage and exposes read-only spans.

## Tests

CTest contains five headless suites:

| Suite | Coverage |
|---|---|
| `DharaniNirmana.Core` | Result and error contracts |
| `DharaniNirmana.Terrain` | HeightField validation, access, mapping, ownership |
| `DharaniNirmana.Generation` | Configuration, request validation, determinism, numeric limits |
| `DharaniNirmana.Processing` | Smoothing, normalization, metadata, immutability, extreme values |
| `DharaniNirmana.Geometry` | Topology, winding, normals, validation, degeneracy |

## Design Documentation

- [Architecture overview](docs/architecture/ARCHITECTURE_OVERVIEW.md)
- [Module boundaries](docs/architecture/MODULE_BOUNDARIES.md)
- [Dependency rules](docs/architecture/DEPENDENCY_RULES.md)
- [Core API](docs/design/CORE_API.md)
- [Terrain data API](docs/design/TERRAIN_DATA_API.md)
- [Generation API](docs/design/GENERATION_API.md)
- [Processing API](docs/design/PROCESSING_API.md)
- [Geometry API](docs/design/GEOMETRY_API.md)
- [Rendering API and deferred adapter contract](docs/design/RENDERING_API.md)

## Related Projects

- [Aryabhatta](https://github.com/rathoddinesh14/Aryabhatta) — mathematical foundation.
- [Vishwakarma](https://github.com/rathoddinesh14/vishwakarma) — graphics library for a future optional rendering adapter.

## License

MIT.
