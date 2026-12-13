#pragma once

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "dharaninirmana/generation/terrain_generator.hpp"

namespace dharaninirmana_test {
using namespace dharaninirmana;
using namespace dharaninirmana::generation;

inline int checks = 0;
inline int failures = 0;

inline void check(bool condition, std::string_view message) {
    ++checks;
    if (!condition) {
        ++failures;
        std::cerr << "[FAIL] " << message << '\n';
    }
}

inline GenerationParameters request(std::size_t width = 9U,
                                    std::size_t depth = 7U,
                                    std::uint64_t seed = 0xC0FFEEULL) {
    return GenerationParameters{
        width, depth, 2.0, 3.0, terrain::TerrainOrigin{10.0, -5.0}, seed};
}

inline bool finite(const terrain::HeightField& field) {
    for (const double sample : field.heights()) {
        if (!std::isfinite(sample)) return false;
    }
    return true;
}

inline bool sameField(const terrain::HeightField& lhs,
                      const terrain::HeightField& rhs) {
    if (lhs.width() != rhs.width() || lhs.depth() != rhs.depth()) return false;
    for (std::size_t i = 0; i < lhs.sampleCount(); ++i) {
        if (lhs.heights()[i] != rhs.heights()[i]) return false;
    }
    return true;
}

inline bool differs(const terrain::HeightField& lhs,
                    const terrain::HeightField& rhs) {
    if (lhs.width() != rhs.width() || lhs.depth() != rhs.depth()) return true;
    for (std::size_t i = 0; i < lhs.sampleCount(); ++i) {
        if (lhs.heights()[i] != rhs.heights()[i]) return true;
    }
    return false;
}

inline void checkMetadata(const terrain::HeightField& field,
                          const GenerationParameters& parameters,
                          std::string_view label) {
    check(field.width() == parameters.width, std::string(label) + ": width");
    check(field.depth() == parameters.depth, std::string(label) + ": depth");
    check(field.sampleCount() == parameters.width * parameters.depth,
          std::string(label) + ": sample count");
    check(field.spacingX() == parameters.spacingX, std::string(label) + ": spacingX");
    check(field.spacingZ() == parameters.spacingZ, std::string(label) + ": spacingZ");
    check(field.origin().x == parameters.origin.x, std::string(label) + ": origin.x");
    check(field.origin().z == parameters.origin.z, std::string(label) + ": origin.z");
}

inline int finish() {
    if (failures != 0) {
        std::cerr << failures << " of " << checks << " checks failed.\n";
        return 1;
    }
    std::cout << "All " << checks << " checks passed.\n";
    return 0;
}
}  // namespace dharaninirmana_test
