#pragma once

#include <cstddef>

#include "dharaninirmana/generation/fractal_generator.hpp"

namespace dharaninirmana::generation {

struct DiamondSquareParameters {
    // Must be finite and >= 0. Higher values retain more large-scale roughness.
    double roughness{0.5};
    double initialDisplacement{1.0};
};

class DiamondSquareGenerator final : public FractalGenerator {
public:
    [[nodiscard]] static core::Result<DiamondSquareGenerator>
    create(DiamondSquareParameters parameters = {});

    [[nodiscard]] core::Result<terrain::HeightField>
    generate(const GenerationParameters& request) const override;

    [[nodiscard]] std::string_view name() const noexcept override {
        return "Diamond-Square";
    }

private:
    explicit DiamondSquareGenerator(DiamondSquareParameters parameters)
        : parameters_(parameters) {}

    DiamondSquareParameters parameters_;
};

} // namespace dharaninirmana::generation
