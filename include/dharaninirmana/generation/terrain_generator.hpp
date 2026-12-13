#pragma once

#include <string_view>

#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/generation/generation_parameters.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace dharaninirmana::generation {

class TerrainGenerator {
public:
    virtual ~TerrainGenerator() = default;

    [[nodiscard]] virtual core::Result<terrain::HeightField>
    generate(const GenerationParameters& request) const = 0;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;
};

} // namespace dharaninirmana::generation
