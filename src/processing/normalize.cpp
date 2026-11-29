#include "dharaninirmana/processing/normalize.hpp"

#include <algorithm>
#include <cmath>
#include <new>
#include <stdexcept>
#include <vector>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::processing {
namespace {
core::Result<terrain::HeightField> failure(core::ErrorCode code, const char* message) {
    return core::Result<terrain::HeightField>::failure(core::Error{code, message});
}
} // namespace

core::Result<terrain::HeightField> normalize(const terrain::HeightField& input,
                                             const NormalizationParameters& parameters) {
    if (!std::isfinite(parameters.targetMinimum) || !std::isfinite(parameters.targetMaximum) ||
        parameters.targetMinimum > parameters.targetMaximum) {
        return failure(core::ErrorCode::InvalidArgument,
                       "Normalization target bounds must be finite and ordered.");
    }

    const auto samples = input.heights();
    const auto [minimumIt, maximumIt] = std::minmax_element(samples.begin(), samples.end());
    const double minimum = *minimumIt;
    const double maximum = *maximumIt;
    try {
        std::vector<double> output;
        output.reserve(samples.size());
        if (minimum == maximum) {
            output.assign(samples.size(), parameters.targetMinimum);
        } else {
            const bool sameSign =
                (minimum >= 0.0 && maximum >= 0.0) || (minimum <= 0.0 && maximum <= 0.0);
            const double scale = std::max(std::abs(minimum), std::abs(maximum));
            double denominator{};
            if (sameSign) {
                denominator = maximum - minimum;
            } else {
                denominator = maximum / scale - minimum / scale;
            }
            if (!std::isfinite(denominator) || denominator <= 0.0) {
                return failure(core::ErrorCode::InvalidData,
                               "Normalization input range cannot be represented safely.");
            }

            for (double value : samples) {
                const double numerator =
                    sameSign ? value - minimum : value / scale - minimum / scale;
                double unit = numerator / denominator;
                if (!std::isfinite(unit)) {
                    return failure(core::ErrorCode::InvalidData,
                                   "Normalization produced a non-finite normalized coordinate.");
                }
                // Only constrain round-off at the mathematically bounded endpoints.
                unit = std::clamp(unit, 0.0, 1.0);
                const double mapped =
                    std::lerp(parameters.targetMinimum, parameters.targetMaximum, unit);
                if (!std::isfinite(mapped)) {
                    return failure(core::ErrorCode::InvalidData,
                                   "Normalization produced a non-finite elevation.");
                }
                output.push_back(mapped);
            }
        }
        return terrain::HeightField::create(input.width(), input.depth(), input.spacingX(),
                                            input.spacingZ(), input.origin(), std::move(output));
    } catch (const std::bad_alloc&) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Normalization could not allocate output storage.");
    } catch (const std::length_error&) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Normalization output exceeds container limits.");
    }
}
} // namespace dharaninirmana::processing
