#pragma once
#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/generation/generation_parameters.hpp"
#include "dharaninirmana/generation/value_noise_parameters.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace dharaninirmana::generation {
class ValueNoiseGenerator {
public:
    [[nodiscard]] static core::Result<ValueNoiseGenerator>
    create(const ValueNoiseParameters& parameters);

    [[nodiscard]] core::Result<terrain::HeightField>
    generate(const GenerationParameters& parameters) const;

    [[nodiscard]] const ValueNoiseParameters& parameters() const noexcept {
        return parameters_;
    }

private:
    explicit ValueNoiseGenerator(ValueNoiseParameters parameters)
        : parameters_(parameters) {}
    ValueNoiseParameters parameters_;
};
} // namespace dharaninirmana::generation
