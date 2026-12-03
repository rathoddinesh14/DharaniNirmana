#pragma once

#include <vector>

#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/rendering/render_parameters.hpp"

namespace dharaninirmana::rendering::detail {
[[nodiscard]] core::Result<std::vector<float>> convertMesh(const geometry::Mesh& mesh,
                                                           const RenderColor& color);
} // namespace dharaninirmana::rendering::detail
