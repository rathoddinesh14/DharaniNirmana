#pragma once
#include <cstddef>
#include <cstdint>

#include "dharaninirmana/terrain/terrain_origin.hpp"

namespace dharaninirmana::generation {
struct GenerationParameters {
    std::size_t width{2};
    std::size_t depth{2};
    double spacingX{1.0};
    double spacingZ{1.0};
    terrain::TerrainOrigin origin{};
    std::uint64_t seed{0};
};
} // namespace dharaninirmana::generation
