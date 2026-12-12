#include <cmath>
#include <cstddef>
#include <iostream>
#include <vector>

#include "terrain_viewer_support.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

int main() {
    using namespace dharaninirmana;

    auto field = terrain::HeightField::create(
        65, 65, 1.0, 1.0, terrain::TerrainOrigin{-32.0, -32.0},
        [] {
            std::vector<double> heights(65U * 65U);
            for (std::size_t z = 0; z < 65U; ++z) {
                for (std::size_t x = 0; x < 65U; ++x) {
                    const double dx = (static_cast<double>(x) - 32.0) / 32.0;
                    const double dz = (static_cast<double>(z) - 32.0) / 32.0;
                    const double radius = dx * dx + dz * dz;
                    heights[z * 65U + x] = 8.0 * std::exp(-5.0 * radius) +
                                           1.2 * std::sin(8.0 * dx) * std::cos(7.0 * dz);
                }
            }
            return heights;
        }());
    if (!field) {
        std::cerr << "HeightField creation failed: " << field.error().message() << '\n';
        return 1;
    }
    return terrain_viewer::run(field.value(), "DharaniNirmana - 3D Terrain Viewer");
}
