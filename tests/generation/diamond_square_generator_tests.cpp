#include <cstdlib>
#include <iostream>
#include <limits>
#include <type_traits>
#include "dharaninirmana/generation/diamond_square_generator.hpp"
#include "dharaninirmana/generation/fractal_generator.hpp"

#include "support/generation_test_utils.hpp"

using namespace dharaninirmana_test;

void testDiamondSquare() {
    using Generator = DiamondSquareGenerator;
    check(std::is_base_of_v<FractalGenerator, Generator>,
          "Diamond-Square derives from FractalGenerator");
    check(std::is_base_of_v<TerrainGenerator, Generator>,
          "Diamond-Square derives from TerrainGenerator");

    check(static_cast<bool>(Generator::create({0.0, 1.0})),
          "Diamond-Square accepts zero roughness");
    check(static_cast<bool>(Generator::create({1.0, 1.0})),
          "Diamond-Square accepts maximum roughness");
    check(static_cast<bool>(Generator::create({0.5, 0.0})),
          "Diamond-Square accepts zero displacement");
    check(!Generator::create({-0.01, 1.0}),
          "Diamond-Square rejects negative roughness");
    check(!Generator::create({1.01, 1.0}),
          "Diamond-Square rejects roughness above one");
    check(!Generator::create(
              {std::numeric_limits<double>::quiet_NaN(), 1.0}),
          "Diamond-Square rejects NaN roughness");
    check(!Generator::create(
              {std::numeric_limits<double>::infinity(), 1.0}),
          "Diamond-Square rejects infinite roughness");
    check(!Generator::create({0.5, -1.0}),
          "Diamond-Square rejects negative displacement");
    check(!Generator::create(
              {0.5, std::numeric_limits<double>::infinity()}),
          "Diamond-Square rejects infinite displacement");

    auto generator = Generator::create({0.55, 8.0});
    check(static_cast<bool>(generator), "Diamond-Square valid generator creation");
    if (!generator) {
        return;
    }

    for (const std::size_t side : {3U, 5U, 9U, 17U, 33U}) {
        const auto params = request(side, side, 55U);
        const auto output = generator.value().generate(params);
        check(static_cast<bool>(output), "Diamond-Square accepts valid 2^n+1 grid");
        if (output) {
            checkMetadata(output.value(), params, "Diamond-Square");
            check(finite(output.value()), "Diamond-Square output remains finite");
        }
    }

    check(!generator.value().generate(request(2U, 2U)),
          "Diamond-Square rejects dimensions below three");
    check(!generator.value().generate(request(4U, 4U)),
          "Diamond-Square rejects non-2^n+1 side");
    check(!generator.value().generate(request(6U, 6U)),
          "Diamond-Square rejects another invalid side");
    check(!generator.value().generate(request(5U, 3U)),
          "Diamond-Square rejects rectangular dimensions");
    check(!generator.value().generate(request(3U, 5U)),
          "Diamond-Square rejects transposed rectangular dimensions");
    check(!generator.value().generate(
              request(std::numeric_limits<std::size_t>::max(), 2U)),
          "Diamond-Square rejects overflowing/invalid extreme dimensions");

    const auto a = generator.value().generate(request(33U, 33U, 900U));
    const auto b = generator.value().generate(request(33U, 33U, 900U));
    const auto c = generator.value().generate(request(33U, 33U, 901U));
    check(a && b && c, "Diamond-Square seeded generation succeeds");
    if (a && b && c) {
        check(sameField(a.value(), b.value()),
              "Diamond-Square same seed is reproducible");
        check(differs(a.value(), c.value()),
              "Diamond-Square different seed changes samples");
    }

    auto flat = Generator::create({0.5, 0.0});
    check(static_cast<bool>(flat), "Diamond-Square flat generator creation");
    if (flat) {
        const auto output = flat.value().generate(request(9U, 9U));
        check(static_cast<bool>(output), "Diamond-Square flat generation");
        if (output) {
            bool allZero = true;
            for (const double sample : output.value().heights()) {
                allZero = allZero && sample == 0.0;
            }
            check(allZero, "Diamond-Square zero displacement gives zero field");
        }
    }

    auto zeroRoughness = Generator::create({0.0, 5.0});
    check(static_cast<bool>(zeroRoughness), "Diamond-Square zero roughness creation");
    if (zeroRoughness) {
        const auto output = zeroRoughness.value().generate(request(17U, 17U));
        check(output && finite(output.value()),
              "Diamond-Square zero roughness output remains finite");
    }

    auto invalidRequest = request(5U, 5U);
    invalidRequest.spacingX = 0.0;
    check(!generator.value().generate(invalidRequest),
          "Diamond-Square rejects invalid spacing through HeightField validation");
    invalidRequest = request(5U, 5U);
    invalidRequest.origin.z = std::numeric_limits<double>::quiet_NaN();
    check(!generator.value().generate(invalidRequest),
          "Diamond-Square rejects non-finite origin through HeightField validation");
}

int main() {
    testDiamondSquare();
    return finish();
}
