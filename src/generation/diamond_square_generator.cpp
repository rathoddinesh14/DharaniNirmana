#include "dharaninirmana/generation/diamond_square_generator.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::generation {
namespace {
template <typename T>
core::Result<T> fail(core::ErrorCode code, const char* message) {
    return core::Result<T>::failure(core::Error{code, message});
}

bool isPowerOfTwo(std::size_t value) {
    return value != 0 && (value & (value - 1)) == 0;
}
} // namespace

core::Result<DiamondSquareGenerator>
DiamondSquareGenerator::create(DiamondSquareParameters parameters) {
    if (!std::isfinite(parameters.roughness) || parameters.roughness < 0.0 ||
        parameters.roughness > 1.0) {
        return fail<DiamondSquareGenerator>(
            core::ErrorCode::InvalidArgument,
            "Diamond-Square roughness must be finite and in [0, 1].");
    }
    if (!std::isfinite(parameters.initialDisplacement) || parameters.initialDisplacement < 0.0) {
        return fail<DiamondSquareGenerator>(
            core::ErrorCode::InvalidArgument,
            "Diamond-Square initial displacement must be finite and non-negative.");
    }
    return core::Result<DiamondSquareGenerator>::success(DiamondSquareGenerator{parameters});
}

core::Result<terrain::HeightField>
DiamondSquareGenerator::generate(const GenerationParameters& request) const {
    if (request.width < 3 || request.depth < 3 || request.width != request.depth ||
        !isPowerOfTwo(request.width - 1)) {
        return fail<terrain::HeightField>(
            core::ErrorCode::InvalidArgument,
            "Diamond-Square requires a square grid whose side length is 2^n + 1 (minimum 3).");
    }
    if (request.width > std::numeric_limits<std::size_t>::max() / request.depth) {
        return fail<terrain::HeightField>(core::ErrorCode::InvalidArgument,
                                          "Diamond-Square sample count overflows size_t.");
    }

    try {
        const std::size_t side = request.width;
        std::vector<double> heights(side * side, 0.0);
        auto at = [&heights, side](std::size_t x, std::size_t z) -> double& {
            return heights[z * side + x];
        };

        auto engine = makeEngine(request.seed);
        const std::size_t last = side - 1;
        at(0, 0) = randomDisplacement(engine, parameters_.initialDisplacement);
        at(last, 0) = randomDisplacement(engine, parameters_.initialDisplacement);
        at(0, last) = randomDisplacement(engine, parameters_.initialDisplacement);
        at(last, last) = randomDisplacement(engine, parameters_.initialDisplacement);

        std::size_t step = last;
        double displacement = parameters_.initialDisplacement;
        while (step > 1) {
            const std::size_t half = step / 2;

            // Diamond step: square centres from the four square corners.
            for (std::size_t z = half; z < last; z += step) {
                for (std::size_t x = half; x < last; x += step) {
                    const double average = (at(x - half, z - half) + at(x + half, z - half) +
                                            at(x - half, z + half) + at(x + half, z + half)) *
                                           0.25;
                    at(x, z) = average + randomDisplacement(engine, displacement);
                }
            }

            // Square step: edge centres from available cardinal neighbours.
            for (std::size_t z = 0; z <= last; z += half) {
                const std::size_t startX = ((z / half) % 2 == 0) ? half : 0;
                for (std::size_t x = startX; x <= last; x += step) {
                    double sum = 0.0;
                    std::size_t count = 0;
                    if (x >= half) {
                        sum += at(x - half, z);
                        ++count;
                    }
                    if (x + half <= last) {
                        sum += at(x + half, z);
                        ++count;
                    }
                    if (z >= half) {
                        sum += at(x, z - half);
                        ++count;
                    }
                    if (z + half <= last) {
                        sum += at(x, z + half);
                        ++count;
                    }
                    at(x, z) =
                        sum / static_cast<double>(count) + randomDisplacement(engine, displacement);
                }
            }

            step = half;
            displacement *= parameters_.roughness;
            if (!std::isfinite(displacement)) {
                return fail<terrain::HeightField>(core::ErrorCode::InvalidData,
                                                  "Diamond-Square displacement became non-finite.");
            }
        }

        return terrain::HeightField::create(request.width, request.depth, request.spacingX,
                                            request.spacingZ, request.origin, std::move(heights));
    } catch (const std::bad_alloc&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Diamond-Square could not allocate elevation storage.");
    } catch (const std::length_error&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Diamond-Square storage exceeds container limits.");
    }
}

} // namespace dharaninirmana::generation
