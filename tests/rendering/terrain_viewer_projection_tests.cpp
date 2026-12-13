#include <cmath>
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

void testElevationColourStream() {
    using aryabhatta::math::DVec3;
    using dharaninirmana::geometry::Mesh;
    using dharaninirmana::geometry::Vertex;

    std::vector<Vertex> vertices{
        {DVec3{0.0, 0.0, 0.0}, DVec3{0.0, 1.0, 0.0}},
        {DVec3{1.0, 5.0, 0.0}, DVec3{0.0, 1.0, 0.0}},
        {DVec3{0.0, 10.0, 1.0}, DVec3{0.0, 1.0, 0.0}}
    };
    auto mesh = Mesh::create(std::move(vertices), {0, 1, 2});
    check(static_cast<bool>(mesh), "create a valid indexed terrain triangle");
    if (!mesh) {
        return;
    }

    const auto stream = terrain_viewer::makeTerrainVertexStream(mesh.value());
    check(stream.size() == 21U, "expand one indexed triangle to three xyz+rgba vertices");
    if (stream.size() != 21U) {
        return;
    }

    const bool positionsPreserved = stream[0] == 0.0F && stream[7] == 1.0F &&
                                    stream[14] == 0.0F && stream[16] == 1.0F;
    check(positionsPreserved, "preserve world-space vertex positions");

    const bool coloursDiffer = stream[3] != stream[10] || stream[4] != stream[11] ||
                               stream[5] != stream[12];
    check(coloursDiffer, "assign different colours to different elevations");

    bool finiteAndNormalized = true;
    for (const float component : stream) {
        finiteAndNormalized = finiteAndNormalized && std::isfinite(component);
    }
    check(finiteAndNormalized, "produce finite position and colour components");
}
} // namespace

int main() {
    testElevationColourStream();
    if (failures != 0) {
        std::cerr << failures << " terrain viewer test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All terrain viewer tests passed.\n";
    return EXIT_SUCCESS;
}
