#pragma once

#include <cstddef>

#include "dharaninirmana/generation/terrain_generator.hpp"

namespace dharaninirmana::generation {

struct FaultFormationParameters {
    std::size_t iterations{256};
    double initialDisplacement{1.0};
    // Multiplier applied after each fault. Must be in [0, 1].
    double displacementDecay{0.995};
};

class FaultFormationGenerator final : public TerrainGenerator {
public:
    [[nodiscard]] static core::Result<FaultFormationGenerator>
    create(FaultFormationParameters parameters = {});

    [[nodiscard]] core::Result<terrain::HeightField>
    generate(const GenerationParameters& request) const override;

    [[nodiscard]] std::string_view name() const noexcept override {
        return "Fault Formation";
    }

private:
    explicit FaultFormationGenerator(FaultFormationParameters parameters)
        : parameters_(parameters) {}

    FaultFormationParameters parameters_;
};

} // namespace dharaninirmana::generation
