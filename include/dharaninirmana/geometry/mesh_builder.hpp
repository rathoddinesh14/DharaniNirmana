#pragma once
#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace dharaninirmana::geometry {
class MeshBuilder {
public:
    [[nodiscard]] static core::Result<Mesh>
    build(const terrain::HeightField& heightField);
};
} // namespace dharaninirmana::geometry
