#include "dharaninirmana/generation/fault_formation_generator.hpp"

#include <cmath>
#include <new>
#include <random>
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
} // namespace

core::Result<FaultFormationGenerator>
FaultFormationGenerator::create(FaultFormationParameters parameters) {
    if (!std::isfinite(parameters.initialDisplacement) || parameters.initialDisplacement < 0.0) {
        return fail<FaultFormationGenerator>(core::ErrorCode::InvalidArgument,
                                             "Fault displacement must be finite and non-negative.");
    }
    if (!std::isfinite(parameters.displacementDecay) || parameters.displacementDecay < 0.0 ||
        parameters.displacementDecay > 1.0) {
        return fail<FaultFormationGenerator>(
            core::ErrorCode::InvalidArgument,
            "Fault displacement decay must be finite and in [0, 1].");
    }
    return core::Result<FaultFormationGenerator>::success(FaultFormationGenerator{parameters});
}

core::Result<terrain::HeightField>
FaultFormationGenerator::generate(const GenerationParameters& request) const {
    if (request.width < 2 || request.depth < 2) {
        return fail<terrain::HeightField>(core::ErrorCode::InvalidArgument,
                                          "Fault terrain dimensions must both be at least 2.");
    }
    if (request.width > static_cast<std::size_t>(-1) / request.depth) {
        return fail<terrain::HeightField>(core::ErrorCode::InvalidArgument,
                                          "Fault terrain sample count overflows size_t.");
    }

    try {
        const std::size_t count = request.width * request.depth;
        std::vector<double> heights(count, 0.0);
        std::mt19937_64 engine{request.seed};
        std::uniform_real_distribution<double> angleDistribution(0.0, 6.2831853071795864769);
        std::uniform_real_distribution<double> offsetDistribution(-1.0, 1.0);

        const double centerX = static_cast<double>(request.width - 1) * 0.5;
        const double centerZ = static_cast<double>(request.depth - 1) * 0.5;
        const double radius = std::hypot(centerX, centerZ);
        double displacement = parameters_.initialDisplacement;

        for (std::size_t iteration = 0; iteration < parameters_.iterations; ++iteration) {
            const double angle = angleDistribution(engine);
            const double normalX = std::cos(angle);
            const double normalZ = std::sin(angle);
            const double offset = offsetDistribution(engine) * radius * 0.5;
            for (std::size_t z = 0; z < request.depth; ++z) {
                for (std::size_t x = 0; x < request.width; ++x) {
                    const double signedDistance = (static_cast<double>(x) - centerX) * normalX +
                                                  (static_cast<double>(z) - centerZ) * normalZ -
                                                  offset;
                    const std::size_t index = z * request.width + x;
                    heights[index] += signedDistance >= 0.0 ? displacement : -displacement;
                }
            }
            displacement *= parameters_.displacementDecay;
        }

        for (double value : heights) {
            if (!std::isfinite(value)) {
                return fail<terrain::HeightField>(
                    core::ErrorCode::InvalidData,
                    "Fault formation produced a non-finite elevation.");
            }
        }
        return terrain::HeightField::create(request.width, request.depth, request.spacingX,
                                            request.spacingZ, request.origin, std::move(heights));
    } catch (const std::bad_alloc&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Fault formation could not allocate elevation storage.");
    } catch (const std::length_error&) {
        return fail<terrain::HeightField>(core::ErrorCode::ResourceExhausted,
                                          "Fault formation storage exceeds container limits.");
    }
}

} // namespace dharaninirmana::generation
