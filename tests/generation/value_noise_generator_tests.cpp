#include <cstdlib>
#include <iostream>
#include <limits>
#include "dharaninirmana/generation/value_noise_generator.hpp"

#include "support/generation_test_utils.hpp"

using namespace dharaninirmana_test;

void testValueNoise() {
    // Configuration boundaries and invalid values.
    check(static_cast<bool>(ValueNoiseGenerator::create({1.0, 0.0})),
          "ValueNoise accepts zero amplitude");
    check(static_cast<bool>(ValueNoiseGenerator::create({1.0, 1.0})),
          "ValueNoise accepts unit frequency and amplitude");
    check(!ValueNoiseGenerator::create({0.0, 1.0}),
          "ValueNoise rejects zero frequency");
    check(!ValueNoiseGenerator::create({-1.0, 1.0}),
          "ValueNoise rejects negative frequency");
    check(!ValueNoiseGenerator::create(
              {std::numeric_limits<double>::quiet_NaN(), 1.0}),
          "ValueNoise rejects NaN frequency");
    check(!ValueNoiseGenerator::create(
              {std::numeric_limits<double>::infinity(), 1.0}),
          "ValueNoise rejects infinite frequency");
    check(!ValueNoiseGenerator::create({1.0, -1.0}),
          "ValueNoise rejects negative amplitude");
    check(!ValueNoiseGenerator::create(
              {1.0, std::numeric_limits<double>::quiet_NaN()}),
          "ValueNoise rejects NaN amplitude");
    check(!ValueNoiseGenerator::create(
              {1.0, std::numeric_limits<double>::infinity()}),
          "ValueNoise rejects infinite amplitude");

    auto generator = ValueNoiseGenerator::create({0.125, 7.5});
    check(static_cast<bool>(generator), "ValueNoise valid generator creation");
    if (generator) {
        const auto params = request(19U, 13U, 1001U);
        const auto first = generator.value().generate(params);
        const auto second = generator.value().generate(params);
        check(first && second, "ValueNoise generates non-square terrain");
        if (first && second) {
            checkMetadata(first.value(), params, "ValueNoise");
            check(finite(first.value()), "ValueNoise output is finite");
            check(sameField(first.value(), second.value()),
                  "ValueNoise is deterministic for same seed and request");

            bool bounded = true;
            bool nonConstant = false;
            const double initial = first.value().heights().front();
            for (const double sample : first.value().heights()) {
                bounded = bounded && sample >= -7.5 && sample <= 7.5;
                nonConstant = nonConstant || sample != initial;
            }
            check(bounded, "ValueNoise stays within amplitude bounds");
            check(nonConstant, "ValueNoise produces spatial variation");
        }

        auto changedSeedParams = params;
        ++changedSeedParams.seed;
        const auto changedSeed = generator.value().generate(changedSeedParams);
        check(first && changedSeed, "ValueNoise generates alternate seed");
        if (first && changedSeed) {
            check(differs(first.value(), changedSeed.value()),
                  "ValueNoise different seed changes terrain");
        }

        auto shiftedOriginParams = params;
        shiftedOriginParams.origin.x += 100.0;
        const auto shiftedOrigin = generator.value().generate(shiftedOriginParams);
        check(shiftedOrigin && first, "ValueNoise generates shifted world origin");
        if (shiftedOrigin && first) {
            check(differs(first.value(), shiftedOrigin.value()),
                  "ValueNoise samples depend on world-space origin");
        }
    }

    auto zeroAmplitude = ValueNoiseGenerator::create({0.5, 0.0});
    check(static_cast<bool>(zeroAmplitude), "ValueNoise zero-amplitude creation");
    if (zeroAmplitude) {
        const auto output = zeroAmplitude.value().generate(request(5U, 4U));
        check(static_cast<bool>(output), "ValueNoise zero-amplitude generation");
        if (output) {
            bool zero = true;
            for (const double sample : output.value().heights()) {
                zero = zero && sample == 0.0;
            }
            check(zero, "ValueNoise zero amplitude returns exactly zero field");
        }
    }

    auto tinyFrequency = ValueNoiseGenerator::create(
        {std::numeric_limits<double>::min(), 1.0});
    check(static_cast<bool>(tinyFrequency),
          "ValueNoise accepts the minimum positive normal frequency");
    if (tinyFrequency) {
        auto tinyRequest = request(3U, 3U);
        tinyRequest.origin = {0.0, 0.0};
        check(static_cast<bool>(tinyFrequency.value().generate(tinyRequest)),
              "ValueNoise handles very small positive frequency");
    }

    auto invalid = request(1U, 5U);
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects width below two");
    invalid = request(5U, 1U);
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects depth below two");
    invalid = request(std::numeric_limits<std::size_t>::max(), 2U);
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects sample-count overflow");
    invalid = request(2U, 2U);
    invalid.spacingX = 0.0;
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects zero X spacing");
    invalid.spacingX = -1.0;
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects negative X spacing");
    invalid.spacingX = std::numeric_limits<double>::infinity();
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects infinite X spacing");
    invalid = request(2U, 2U);
    invalid.spacingZ = std::numeric_limits<double>::quiet_NaN();
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects NaN Z spacing");
    invalid = request(2U, 2U);
    invalid.origin.x = std::numeric_limits<double>::infinity();
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects infinite origin");
    invalid = request(2U, 2U);
    invalid.origin.z = std::numeric_limits<double>::quiet_NaN();
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects NaN origin");
    invalid = request(2U, 2U);
    invalid.origin.x = std::numeric_limits<double>::max();
    invalid.spacingX = std::numeric_limits<double>::max();
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects non-finite world extent");
    invalid = request(2U, 2U);
    invalid.origin.x = 1.0e300;
    check(generator && !generator.value().generate(invalid),
          "ValueNoise rejects coordinates outside int64 lattice range");
}

int main() {
    testValueNoise();
    return finish();
}
