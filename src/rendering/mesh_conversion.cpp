#include "mesh_conversion.hpp"

#include <array>
#include <cmath>
#include <limits>
#include <new>
#include <utility>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::rendering::detail {
namespace {
constexpr std::size_t floatsPerVertex = 7;

core::Result<std::vector<float>> failure(core::ErrorCode code, const char* message) {
    return core::Result<std::vector<float>>::failure(core::Error{code, message});
}

bool validColor(const RenderColor& color) noexcept {
    const std::array<float, 4> components{color.r, color.g, color.b, color.a};
    for (const float component : components) {
        if (!std::isfinite(component) || component < 0.0F || component > 1.0F)
            return false;
    }
    return true;
}

bool toFloat(double value, float& converted) noexcept {
    converted = static_cast<float>(value);
    return std::isfinite(converted);
}
} // namespace

core::Result<std::vector<float>> convertMesh(const geometry::Mesh& mesh, const RenderColor& color) {
    const auto validation = geometry::validate(mesh);
    if (!validation) {
        return core::Result<std::vector<float>>::failure(validation.error());
    }
    if (!validColor(color)) {
        return failure(core::ErrorCode::InvalidArgument,
                       "Render color components must be finite and within [0, 1].");
    }

    const auto indices = mesh.indices();
    if (indices.size() > std::vector<float>{}.max_size() / floatsPerVertex) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Expanded mesh vertex stream is too large.");
    }

    try {
        std::vector<float> stream;
        stream.reserve(indices.size() * floatsPerVertex);
        const auto vertices = mesh.vertices();
        for (const auto index : indices) {
            const auto& position = vertices[index].position;
            float x = 0.0F, y = 0.0F, z = 0.0F;
            if (!toFloat(position.x, x) || !toFloat(position.y, y) || !toFloat(position.z, z)) {
                return failure(core::ErrorCode::InvalidData,
                               "Mesh position cannot be represented as finite float values.");
            }
            stream.insert(stream.end(), {x, y, z, color.r, color.g, color.b, color.a});
        }
        return core::Result<std::vector<float>>::success(std::move(stream));
    } catch (const std::bad_alloc&) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Unable to allocate expanded mesh vertex stream.");
    }
}
} // namespace dharaninirmana::rendering::detail
