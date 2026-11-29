#pragma once
#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/processing/normalization_parameters.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace dharaninirmana::processing {
[[nodiscard]] core::Result<terrain::HeightField>
normalize(const terrain::HeightField& input,
          const NormalizationParameters& parameters = {});
} // namespace dharaninirmana::processing
