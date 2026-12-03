#pragma once
#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/processing/smoothing_parameters.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace dharaninirmana::processing {
[[nodiscard]] core::Result<terrain::HeightField> smooth(const terrain::HeightField& input,
                                                        const SmoothingParameters& parameters = {});
} // namespace dharaninirmana::processing
