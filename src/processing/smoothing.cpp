#include "dharaninirmana/processing/smoothing.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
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

double stableMean(const std::vector<double>& values, std::size_t width, std::size_t depth,
                  std::size_t x, std::size_t z, std::size_t radius) {
    const std::size_t x0 = x > radius ? x - radius : 0;
    const std::size_t z0 = z > radius ? z - radius : 0;
    const std::size_t x1 = radius > width - 1 - x ? width - 1 : x + radius;
    const std::size_t z1 = radius > depth - 1 - z ? depth - 1 : z + radius;

    double magnitude = 0.0;
    for (std::size_t j = z0; j <= z1; ++j) {
        for (std::size_t i = x0; i <= x1; ++i) {
            magnitude = std::max(magnitude, std::abs(values[j * width + i]));
        }
    }
    if (magnitude == 0.0)
        return 0.0;

    long double scaledSum = 0.0L;
    std::size_t count = 0;
    for (std::size_t j = z0; j <= z1; ++j) {
        for (std::size_t i = x0; i <= x1; ++i) {
            scaledSum += static_cast<long double>(values[j * width + i] / magnitude);
            ++count;
        }
    }
    const long double average = scaledSum / static_cast<long double>(count);
    return static_cast<double>(static_cast<long double>(magnitude) * average);
}
} // namespace

core::Result<terrain::HeightField> smooth(const terrain::HeightField& input,
                                          const SmoothingParameters& parameters) {
    if (parameters.iterations == 0) {
        return failure(core::ErrorCode::InvalidArgument,
                       "Smoothing iterations must be at least one.");
    }
    if (parameters.radius > (std::numeric_limits<std::size_t>::max() - 1) / 2) {
        return failure(core::ErrorCode::InvalidArgument,
                       "Smoothing radius is too large to represent its neighborhood.");
    }
    try {
        std::vector<double> current(input.heights().begin(), input.heights().end());
        std::vector<double> next(current.size());
        const auto width = input.width();
        const auto depth = input.depth();
        for (std::size_t iteration = 0; iteration < parameters.iterations; ++iteration) {
            for (std::size_t z = 0; z < depth; ++z) {
                for (std::size_t x = 0; x < width; ++x) {
                    const double value = stableMean(current, width, depth, x, z, parameters.radius);
                    if (!std::isfinite(value)) {
                        return failure(core::ErrorCode::InvalidData,
                                       "Smoothing produced a non-finite elevation.");
                    }
                    next[z * width + x] = value;
                }
            }
            current.swap(next);
        }
        return terrain::HeightField::create(width, depth, input.spacingX(), input.spacingZ(),
                                            input.origin(), std::move(current));
    } catch (const std::bad_alloc&) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Smoothing could not allocate its working buffers.");
    } catch (const std::length_error&) {
        return failure(core::ErrorCode::ResourceExhausted,
                       "Smoothing working buffers exceed container limits.");
    }
}
} // namespace dharaninirmana::processing
