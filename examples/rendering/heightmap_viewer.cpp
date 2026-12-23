#include <cmath>
#include <cstddef>
#include <iostream>
#include <utility>
#include <vector>

#include "dharaninirmana/generation/heightmap_generator.hpp"
#include "terrain_viewer_support.hpp"

int main() {
    using namespace dharaninirmana;

    constexpr std::size_t width = 257;
    constexpr std::size_t depth = 193;
    constexpr double pi = 3.14159265358979323846;

    generation::HeightmapData source;
    source.width = width;
    source.depth = depth;
    source.samples.resize(width * depth);

    // A deterministic synthetic heightmap: two ridges plus a shallow basin.
    for (std::size_t z = 0; z < depth; ++z) {
        for (std::size_t x = 0; x < width; ++x) {
            const double u = static_cast<double>(x) / static_cast<double>(width - 1U);
            const double v = static_cast<double>(z) / static_cast<double>(depth - 1U);

            const double ridgeA = std::sin(4.0 * pi * u) * 0.5 + 0.5;
            const double ridgeB = std::cos(3.0 * pi * v) * 0.5 + 0.5;
            const double basin =
                std::exp(-35.0 * ((u - 0.52) * (u - 0.52) + (v - 0.48) * (v - 0.48)));

            source.samples[z * width + x] = 5.0 * ridgeA + 3.0 * ridgeB - 4.0 * basin;
        }
    }

    auto generator = generation::HeightmapGenerator::create(
        std::move(source),
        generation::HeightmapParameters{.verticalScale = 2.0, .verticalOffset = 0.0});
    if (!generator) {
        std::cerr << "Heightmap generator creation failed: " << generator.error().message() << '\n';
        return 1;
    }

    generation::GenerationParameters parameters{.width = width,
                                                .depth = depth,
                                                .spacingX = 1.0,
                                                .spacingZ = 1.0,
                                                .origin = {-128.0, -96.0},
                                                .seed = 0U};

    auto field = generator.value().generate(parameters);
    if (!field) {
        std::cerr << "Heightmap terrain generation failed: " << field.error().message() << '\n';
        return 1;
    }
    return terrain_viewer::run(field.value(), "DharaniNirmana - Heightmap");
}
