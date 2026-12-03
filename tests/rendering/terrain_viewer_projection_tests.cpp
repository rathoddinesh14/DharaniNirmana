#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <utility>
#include <vector>

#include "dharaninirmana/geometry/mesh.hpp"
#include "terrain_viewer_support.hpp"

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

    std::vector<Vertex> vertices{
        {DVec3{-100.0, 0.0, -100.0}, DVec3{0.0, 1.0, 0.0}},
        {DVec3{100.0, 10.0, -100.0}, DVec3{0.0, 1.0, 0.0}},
        {DVec3{-100.0, 5.0, 100.0}, DVec3{0.0, 1.0, 0.0}},
        {DVec3{100.0, 0.0, 100.0}, DVec3{0.0, 1.0, 0.0}},
    };
    auto mesh = Mesh::create(std::move(vertices), {0, 2, 1, 1, 2, 3});
    if (!mesh) {
        std::abort();
    }
    return std::move(mesh).value();
}

void testProjectionFitsClipSpaceAndPreservesTopology() {
    const auto source = makeMesh();
    const auto sourceIndices =
        std::vector<std::uint32_t>(source.indices().begin(), source.indices().end());
    const auto projected = terrain_viewer::makeClipSpaceMesh(source);
    check(static_cast<bool>(projected), "project valid terrain mesh");
    if (!projected) {
        return;
    }

    const auto& mesh = projected.value();
    const auto validation = dharaninirmana::geometry::validate(mesh);
    check(static_cast<bool>(validation), "projected mesh remains valid");
    check(mesh.vertexCount() == source.vertexCount() &&
              std::vector<std::uint32_t>(mesh.indices().begin(), mesh.indices().end()) ==
                  sourceIndices,
          "projection preserves mesh topology");

    bool fitsClipSpace = true;
    for (const auto& vertex : mesh.vertices()) {
        fitsClipSpace = fitsClipSpace &&
                        std::isfinite(vertex.position.x) &&
                        std::isfinite(vertex.position.y) &&
                        std::abs(vertex.position.x) <= 0.88 &&
                        std::abs(vertex.position.y) <= 0.88 &&
                        vertex.position.z == 0.0;
    }
    check(fitsClipSpace, "projected positions fit the visible clip-space footprint");
}
}  // namespace

int main() {
    testProjectionFitsClipSpaceAndPreservesTopology();
    if (failures != 0) {
        std::cerr << failures << " terrain viewer projection test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All terrain viewer projection tests passed.\n";
    return EXIT_SUCCESS;
}
