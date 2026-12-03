#pragma once

#include <cstdint>
#include <random>

#include "dharaninirmana/generation/terrain_generator.hpp"

namespace dharaninirmana::generation {

class FractalGenerator : public TerrainGenerator {
protected:
    using RandomEngine = std::mt19937_64;

    [[nodiscard]] static RandomEngine makeEngine(std::uint64_t seed);
    [[nodiscard]] static double randomDisplacement(RandomEngine& engine, double amplitude);
};

} // namespace dharaninirmana::generation
