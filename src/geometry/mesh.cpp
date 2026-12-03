#include "dharaninirmana/geometry/mesh.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <string>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::geometry {
namespace {
using Wide = long double;
constexpr Wide angularTolerance = static_cast<Wide>(64.0 * std::numeric_limits<double>::epsilon());

bool finiteVector(const aryabhatta::math::DVec3& v) noexcept {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}

core::Result<void> invalid(const char* message) {
    return core::Result<void>::failure(core::Error{core::ErrorCode::InvalidData, message});
}

bool validTriangle(const Vertex& a, const Vertex& b, const Vertex& c) noexcept {
    const Wide e1x = static_cast<Wide>(b.position.x) - static_cast<Wide>(a.position.x);
    const Wide e1y = static_cast<Wide>(b.position.y) - static_cast<Wide>(a.position.y);
    const Wide e1z = static_cast<Wide>(b.position.z) - static_cast<Wide>(a.position.z);
    const Wide e2x = static_cast<Wide>(c.position.x) - static_cast<Wide>(a.position.x);
    const Wide e2y = static_cast<Wide>(c.position.y) - static_cast<Wide>(a.position.y);
    const Wide e2z = static_cast<Wide>(c.position.z) - static_cast<Wide>(a.position.z);
    const Wide s1 = std::max({std::abs(e1x), std::abs(e1y), std::abs(e1z)});
    const Wide s2 = std::max({std::abs(e2x), std::abs(e2y), std::abs(e2z)});
    if (s1 == 0.0L || s2 == 0.0L || !std::isfinite(s1) || !std::isfinite(s2))
        return false;
    const Wide ax = e1x / s1, ay = e1y / s1, az = e1z / s1;
    const Wide bx = e2x / s2, by = e2y / s2, bz = e2z / s2;
    const Wide cx = ay * bz - az * by;
    const Wide cy = az * bx - ax * bz;
    const Wide cz = ax * by - ay * bx;
    const Wide crossLength = std::hypot(cx, cy, cz);
    const Wide lengthA = std::hypot(ax, ay, az);
    const Wide lengthB = std::hypot(bx, by, bz);
    if (!std::isfinite(crossLength) || !std::isfinite(lengthA) || !std::isfinite(lengthB) ||
        lengthA == 0.0L || lengthB == 0.0L)
        return false;
    const Wide sine = crossLength / (lengthA * lengthB);
    return std::isfinite(sine) && sine > angularTolerance;
}
} // namespace

core::Result<void> validate(const Mesh& mesh) {
    if (mesh.vertexCount() == 0 || mesh.indexCount() == 0 || mesh.indexCount() % 3 != 0) {
        return invalid("Mesh must contain vertices and a triangle-aligned index buffer.");
    }
    for (const auto& vertex : mesh.vertices()) {
        if (!finiteVector(vertex.position))
            return invalid("Mesh contains a non-finite vertex position.");
        if (!finiteVector(vertex.normal))
            return invalid("Mesh contains a non-finite vertex normal.");
        const double length = std::hypot(vertex.normal.x, vertex.normal.y, vertex.normal.z);
        if (!std::isfinite(length) || length == 0.0 ||
            std::abs(length - 1.0) > 128.0 * std::numeric_limits<double>::epsilon()) {
            return invalid("Mesh vertex normals must be finite, non-zero, and normalized.");
        }
    }
    const auto vertices = mesh.vertices();
    const auto indices = mesh.indices();
    for (std::size_t i = 0; i < indices.size(); i += 3) {
        const auto ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
        if (ia >= vertices.size() || ib >= vertices.size() || ic >= vertices.size()) {
            return invalid("Mesh contains an index outside the vertex buffer.");
        }
        if (!validTriangle(vertices[ia], vertices[ib], vertices[ic])) {
            return invalid("Mesh contains a degenerate or numerically unstable triangle.");
        }
    }
    return core::Result<void>::success();
}

core::Result<Mesh> Mesh::create(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices) {
    Mesh candidate{std::move(vertices), std::move(indices)};
    auto check = validate(candidate);
    if (!check)
        return core::Result<Mesh>::failure(check.error());
    return core::Result<Mesh>::success(std::move(candidate));
}
} // namespace dharaninirmana::geometry
