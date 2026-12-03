#include "dharaninirmana/generation/value_noise_generator.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <utility>
#include <vector>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::generation {
namespace {
using core::Error;
using core::ErrorCode;

template <typename T>
core::Result<T> fail(ErrorCode code, const char* message) {
    return core::Result<T>::failure(Error{code, message});
}

std::uint64_t mix(std::uint64_t x) noexcept {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30U)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27U)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31U);
}

double latticeValue(std::int64_t x, std::int64_t z, std::uint64_t seed) noexcept {
    const auto ux = static_cast<std::uint64_t>(x);
    const auto uz = static_cast<std::uint64_t>(z);
    const std::uint64_t h = mix(seed ^ mix(ux) ^ (mix(uz) + 0x517cc1b727220a95ULL));
    // Use the upper 53 bits to construct a deterministic value in [-1, 1).
    constexpr double inverse53 = 1.0 / 9007199254740992.0;
    return static_cast<double>(h >> 11U) * inverse53 * 2.0 - 1.0;
}

double fade(double t) noexcept {
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}

bool toLattice(double coordinate, std::int64_t& lower, double& fraction) noexcept {
    if (!std::isfinite(coordinate))
        return false;
    const double floored = std::floor(coordinate);
    // Leave room for the +1 neighboring lattice coordinate.
    constexpr double lowerBound = static_cast<double>(std::numeric_limits<std::int64_t>::min());
    constexpr double upperBound = static_cast<double>(std::numeric_limits<std::int64_t>::max());
    if (floored < lowerBound || floored >= upperBound)
        return false;
    lower = static_cast<std::int64_t>(floored);
    fraction = coordinate - floored;
    return std::isfinite(fraction) && fraction >= 0.0 && fraction < 1.0;
}

bool noiseAt(double x, double z, std::uint64_t seed, double& value) noexcept {
    std::int64_t ix{}, iz{};
    double tx{}, tz{};
    if (!toLattice(x, ix, tx) || !toLattice(z, iz, tz))
        return false;
    const double a = latticeValue(ix, iz, seed);
    const double b = latticeValue(ix + 1, iz, seed);
    const double c = latticeValue(ix, iz + 1, seed);
    const double d = latticeValue(ix + 1, iz + 1, seed);
    const double u = fade(tx);
    const double v = fade(tz);
    const double top = std::lerp(a, b, u);
    const double bottom = std::lerp(c, d, u);
    value = std::lerp(top, bottom, v);
    return std::isfinite(value);
}
} // namespace

core::Result<ValueNoiseGenerator>
ValueNoiseGenerator::create(const ValueNoiseParameters& parameters) {
    if (!std::isfinite(parameters.frequency) || parameters.frequency <= 0.0) {
        return fail<ValueNoiseGenerator>(
            ErrorCode::InvalidArgument,
            "ValueNoise frequency must be finite and strictly positive.");
    }
    if (!std::isfinite(parameters.amplitude) || parameters.amplitude < 0.0) {
        return fail<ValueNoiseGenerator>(ErrorCode::InvalidArgument,
                                         "ValueNoise amplitude must be finite and non-negative.");
    }
    return core::Result<ValueNoiseGenerator>::success(ValueNoiseGenerator{parameters});
}

core::Result<terrain::HeightField>
ValueNoiseGenerator::generate(const GenerationParameters& request) const {
    if (request.width < 2 || request.depth < 2) {
        return fail<terrain::HeightField>(ErrorCode::InvalidArgument,
                                          "Generation dimensions must both be at least 2.");
    }
    if (request.width > std::numeric_limits<std::size_t>::max() / request.depth) {
        return fail<terrain::HeightField>(
            ErrorCode::InvalidArgument, "Generation sample-count multiplication overflows size_t.");
    }
    const std::size_t count = request.width * request.depth;
    if (count > std::vector<double>{}.max_size()) {
        return fail<terrain::HeightField>(
            ErrorCode::ResourceExhausted,
            "Requested terrain exceeds the elevation container's maximum size.");
    }
    if (!std::isfinite(request.spacingX) || request.spacingX <= 0.0 ||
        !std::isfinite(request.spacingZ) || request.spacingZ <= 0.0) {
        return fail<terrain::HeightField>(
            ErrorCode::InvalidArgument, "Generation spacing must be finite and strictly positive.");
    }
    if (!std::isfinite(request.origin.x) || !std::isfinite(request.origin.z)) {
        return fail<terrain::HeightField>(ErrorCode::InvalidArgument,
                                          "Generation origin coordinates must be finite.");
    }
    const double lastX =
        request.origin.x + static_cast<double>(request.width - 1) * request.spacingX;
    const double lastZ =
        request.origin.z + static_cast<double>(request.depth - 1) * request.spacingZ;
    if (!std::isfinite(lastX) || !std::isfinite(lastZ)) {
        return fail<terrain::HeightField>(ErrorCode::InvalidArgument,
                                          "Generation spatial extent must remain finite.");
    }

    try {
        std::vector<double> heights;
        heights.reserve(count);
        for (std::size_t z = 0; z < request.depth; ++z) {
            const double worldZ = request.origin.z + static_cast<double>(z) * request.spacingZ;
            for (std::size_t x = 0; x < request.width; ++x) {
                const double worldX = request.origin.x + static_cast<double>(x) * request.spacingX;
                const double noiseX = worldX * parameters_.frequency;
                const double noiseZ = worldZ * parameters_.frequency;
                double noise{};
                if (!noiseAt(noiseX, noiseZ, request.seed, noise)) {
                    return fail<terrain::HeightField>(ErrorCode::InvalidData,
                                                      "ValueNoise coordinate is outside the "
                                                      "supported finite int64 lattice range.");
                }
                const double elevation = noise * parameters_.amplitude;
                if (!std::isfinite(elevation)) {
                    return fail<terrain::HeightField>(
                        ErrorCode::InvalidData, "ValueNoise produced a non-finite elevation.");
                }
                heights.push_back(elevation);
            }
        }
        return terrain::HeightField::create(request.width, request.depth, request.spacingX,
                                            request.spacingZ, request.origin, std::move(heights));
    } catch (const std::bad_alloc&) {
        return fail<terrain::HeightField>(ErrorCode::ResourceExhausted,
                                          "ValueNoise could not allocate terrain storage.");
    } catch (const std::length_error&) {
        return fail<terrain::HeightField>(ErrorCode::ResourceExhausted,
                                          "ValueNoise terrain storage exceeds container limits.");
    }
}
} // namespace dharaninirmana::generation
