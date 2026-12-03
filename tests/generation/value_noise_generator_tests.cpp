#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "dharaninirmana/generation/value_noise_generator.hpp"

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    } else {
        std::cout << "[PASS] " << message << '\n';
    }
}
using namespace dharaninirmana::generation;

void testConfiguration() {
    check(static_cast<bool>(ValueNoiseGenerator::create({0.25, 12.0})),
          "accept valid value-noise configuration");
    check(!ValueNoiseGenerator::create({0.0, 1.0}), "reject zero frequency");
    check(!ValueNoiseGenerator::create({-1.0, 1.0}), "reject negative frequency");
    check(!ValueNoiseGenerator::create({std::numeric_limits<double>::infinity(), 1.0}),
          "reject non-finite frequency");
    check(!ValueNoiseGenerator::create({1.0, -1.0}), "reject negative amplitude");
}
void testDeterministicGeneration() {
    auto generator = ValueNoiseGenerator::create({0.25, 8.0});
    check(static_cast<bool>(generator), "create generator for deterministic tests");
    if (!generator)
        return;
    GenerationParameters request{12, 9, 1.0, 1.5, {10.0, -4.0}, 123456};
    auto first = generator.value().generate(request);
    auto second = generator.value().generate(request);
    check(first && second, "generate valid terrain");
    if (first && second) {
        check(first.value().heights().size() == 108, "generated sample count");
        bool equal = true;
        for (std::size_t i = 0; i < first.value().sampleCount(); ++i)
            equal = equal && first.value().heights()[i] == second.value().heights()[i];
        check(equal, "same seed and parameters produce identical samples");
        check(first.value().origin().x == 10.0 && first.value().origin().z == -4.0,
              "generation preserves requested origin");
        check(first.value().spacingZ() == 1.5, "generation preserves spacing");
        bool bounded = true;
        for (double h : first.value().heights())
            bounded &= std::isfinite(h) && std::abs(h) <= 8.0;
        check(bounded, "generated elevations are finite and amplitude-bounded");
    }
    request.seed += 1;
    auto otherSeed = generator.value().generate(request);
    if (first && otherSeed) {
        bool differs = false;
        for (std::size_t i = 0; i < first.value().sampleCount(); ++i)
            differs = differs || first.value().heights()[i] != otherSeed.value().heights()[i];
        check(differs, "different seeds change representative terrain samples");
    } else
        check(false, "generate terrain with alternate seed");
}
void testInvalidRequests() {
    auto generator = ValueNoiseGenerator::create({0.1, 1.0});
    if (!generator) {
        check(false, "create generator for request validation");
        return;
    }
    GenerationParameters request{};
    request.width = 1;
    check(!generator.value().generate(request), "reject width below two");
    request.width = std::numeric_limits<std::size_t>::max();
    request.depth = 2;
    check(!generator.value().generate(request), "reject sample-count overflow");
    request.width = 2;
    request.depth = 2;
    request.spacingX = 0.0;
    check(!generator.value().generate(request), "reject invalid spacing");
    request.spacingX = 1.0;
    request.origin.x = std::numeric_limits<double>::max();
    request.spacingX = std::numeric_limits<double>::max();
    check(!generator.value().generate(request), "reject non-finite spatial extent");
    request.origin.x = 1e300;
    request.spacingX = 1.0;
    auto outOfRange = generator.value().generate(request);
    check(!outOfRange, "reject unsupported noise lattice coordinates");
}
} // namespace
int main() {
    testConfiguration();
    testDeterministicGeneration();
    testInvalidRequests();
    if (failures) {
        std::cerr << failures << " generation test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Generation tests passed.\n";
    return EXIT_SUCCESS;
}
