#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/rendering/render_parameters.hpp"
#include "mesh_conversion.hpp"

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    } else {
        std::cout << "[PASS] " << message << '\n';
    }
}

dharaninirmana::geometry::Mesh makeMesh() {
    using aryabhatta::math::DVec3;
    using dharaninirmana::geometry::Mesh;
    using dharaninirmana::geometry::Vertex;
    std::vector<Vertex> vertices{{{0.0, 0.0, 0.0}, {0.0, 1.0, 0.0}},
                                 {{1.0, 0.0, 0.0}, {0.0, 1.0, 0.0}},
                                 {{0.0, 0.0, 1.0}, {0.0, 1.0, 0.0}},
                                 {{1.0, 0.0, 1.0}, {0.0, 1.0, 0.0}}};
    auto mesh = Mesh::create(std::move(vertices), {0, 2, 1, 1, 2, 3});
    if (!mesh)
        std::abort();
    return std::move(mesh).value();
}

void testIndexedExpansionAndColor() {
    const auto mesh = makeMesh();
    const auto originalIndices =
        std::vector<std::uint32_t>(mesh.indices().begin(), mesh.indices().end());
    const auto originalVertices = std::vector<dharaninirmana::geometry::Vertex>(
        mesh.vertices().begin(), mesh.vertices().end());
    const dharaninirmana::rendering::RenderColor color{0.2F, 0.4F, 0.6F, 0.8F};
    auto converted = dharaninirmana::rendering::detail::convertMesh(mesh, color);
    check(static_cast<bool>(converted), "convert valid indexed mesh");
    if (!converted)
        return;
    const auto& stream = converted.value();
    check(stream.size() == 6U * 7U, "expand two triangles into six seven-float vertices");
    const std::vector<float> expectedPositions{0, 0, 0, 0, 0, 1, 1, 0, 0,
                                               1, 0, 0, 0, 0, 1, 1, 0, 1};
    bool positionsMatch = true;
    for (std::size_t vertex = 0; vertex < 6; ++vertex) {
        for (std::size_t axis = 0; axis < 3; ++axis)
            positionsMatch &= stream[vertex * 7 + axis] == expectedPositions[vertex * 3 + axis];
        positionsMatch &= stream[vertex * 7 + 3] == color.r;
        positionsMatch &= stream[vertex * 7 + 4] == color.g;
        positionsMatch &= stream[vertex * 7 + 5] == color.b;
        positionsMatch &= stream[vertex * 7 + 6] == color.a;
    }
    check(positionsMatch, "preserve triangle index order and assign uniform RGBA color");
    bool unchanged =
        std::vector<std::uint32_t>(mesh.indices().begin(), mesh.indices().end()) == originalIndices;
    for (std::size_t i = 0; i < mesh.vertexCount(); ++i) {
        const auto& actual = mesh.vertices()[i];
        const auto& expected = originalVertices[i];
        unchanged &=
            actual.position.x == expected.position.x && actual.position.y == expected.position.y &&
            actual.position.z == expected.position.z && actual.normal.x == expected.normal.x &&
            actual.normal.y == expected.normal.y && actual.normal.z == expected.normal.z;
    }
    check(unchanged, "conversion leaves canonical mesh data unchanged");
}

void testInvalidColorAndFloatOverflow() {
    const auto mesh = makeMesh();
    using dharaninirmana::rendering::RenderColor;
    auto invalidColor =
        dharaninirmana::rendering::detail::convertMesh(mesh, RenderColor{1.1F, 0, 0, 1});
    check(!invalidColor &&
              invalidColor.error().code() == dharaninirmana::core::ErrorCode::InvalidArgument,
          "reject color components outside [0,1]");
    auto nanColor = dharaninirmana::rendering::detail::convertMesh(
        mesh, RenderColor{std::numeric_limits<float>::quiet_NaN(), 0, 0, 1});
    check(!nanColor, "reject non-finite color components");

    using aryabhatta::math::DVec3;
    using dharaninirmana::geometry::Mesh;
    using dharaninirmana::geometry::Vertex;
    std::vector<Vertex> vertices{{{1e100, 0, 0}, {0, 1, 0}},
                                 {{1e100 + 1e90, 0, 0}, {0, 1, 0}},
                                 {{1e100, 0, 1e90}, {0, 1, 0}}};
    auto hugeMesh = Mesh::create(std::move(vertices), {0, 1, 2});
    check(static_cast<bool>(hugeMesh), "create valid double-precision mesh outside float range");
    if (hugeMesh) {
        auto overflow =
            dharaninirmana::rendering::detail::convertMesh(hugeMesh.value(), RenderColor{});
        check(!overflow && overflow.error().code() == dharaninirmana::core::ErrorCode::InvalidData,
              "reject positions that cannot be represented as finite floats");
    }
}
} // namespace

int main() {
    testIndexedExpansionAndColor();
    testInvalidColorAndFloatOverflow();
    if (failures != 0) {
        std::cerr << failures << " rendering conversion test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All rendering conversion tests passed.\n";
    return EXIT_SUCCESS;
}
