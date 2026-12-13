#include "dharaninirmana/generation/heightmap_generator.hpp"

#include <cmath>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::generation {
namespace {
template <typename T>
core::Result<T> fail(core::ErrorCode code, const char* message) {
    return core::Result<T>::failure(core::Error{code, message});
}

bool validDimensions(std::size_t width, std::size_t depth) {
    return width >= 2 && depth >= 2 &&
           width <= std::numeric_limits<std::size_t>::max() / depth;
}
} // namespace

core::Result<HeightmapGenerator>
HeightmapGenerator::create(HeightmapData source, HeightmapParameters parameters) {
    if (!validDimensions(source.width, source.depth)) {
        return fail<HeightmapGenerator>(core::ErrorCode::InvalidArgument,
                                        "Heightmap dimensions must be at least 2 and must not overflow.");
    }
    if (source.samples.size() != source.width * source.depth) {
        return fail<HeightmapGenerator>(core::ErrorCode::InvalidData,
                                        "Heightmap sample count must equal width * depth.");
    }
    if (!std::isfinite(parameters.verticalScale) ||
        !std::isfinite(parameters.verticalOffset)) {
        return fail<HeightmapGenerator>(core::ErrorCode::InvalidArgument,
                                        "Heightmap scale and offset must be finite.");
    }
    for (double sample : source.samples) {
        if (!std::isfinite(sample)) {
            return fail<HeightmapGenerator>(core::ErrorCode::InvalidData,
                                            "Heightmap samples must all be finite.");
        }
    }
    return core::Result<HeightmapGenerator>::success(
        HeightmapGenerator{std::move(source), parameters});
}

core::Result<terrain::HeightField>
HeightmapGenerator::generate(const GenerationParameters& request) const {
    if (request.width != source_.width || request.depth != source_.depth) {
        return fail<terrain::HeightField>(
            core::ErrorCode::InvalidArgument,
            "Generation dimensions must match the supplied heightmap dimensions.");
    }
    try {
        std::vector<double> heights;
        heights.reserve(source_.samples.size());
        for (double sample : source_.samples) {
            const double value = sample * parameters_.verticalScale +
                                 parameters_.verticalOffset;
            if (!std::isfinite(value)) {
                return fail<terrain::HeightField>(core::ErrorCode::InvalidData,
                                                  "Heightmap transform produced a non-finite elevation.");
            }
            heights.push_back(value);
        }
        return terrain::HeightField::create(
            request.width, request.depth, request.spacingX, request.spacingZ,
            request.origin, std::move(heights));
    } catch (const std::bad_alloc&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Heightmap generation could not allocate elevation storage.");
    } catch (const std::length_error&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Heightmap elevation storage exceeds container limits.");
    }
}

} // namespace dharaninirmana::generation
