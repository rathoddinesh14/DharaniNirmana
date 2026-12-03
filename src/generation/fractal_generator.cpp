#include "dharaninirmana/generation/fractal_generator.hpp"

#include <random>

namespace dharaninirmana::generation {

FractalGenerator::RandomEngine FractalGenerator::makeEngine(std::uint64_t seed) {
    return RandomEngine{seed};
}

double FractalGenerator::randomDisplacement(RandomEngine& engine, double amplitude) {
    std::uniform_real_distribution<double> distribution(-amplitude, amplitude);
    return distribution(engine);
}

} // namespace dharaninirmana::generation
