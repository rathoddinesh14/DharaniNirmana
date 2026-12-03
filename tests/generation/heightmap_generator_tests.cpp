#include <cstdlib>
#include <iostream>
#include <limits>
#include <type_traits>
#include "dharaninirmana/generation/heightmap_generator.hpp"

#include "support/generation_test_utils.hpp"

using namespace dharaninirmana_test;

void testHeightmap() {
    using Generator = HeightmapGenerator;
    check(std::is_base_of_v<TerrainGenerator, Generator>,
          "Heightmap derives from TerrainGenerator");

    check(!Generator::create({0U, 2U, {}}),
          "Heightmap rejects zero width");
    check(!Generator::create({1U, 2U, {1.0, 2.0}}),
          "Heightmap rejects width below two");
    check(!Generator::create({2U, 1U, {1.0, 2.0}}),
          "Heightmap rejects depth below two");
    check(!Generator::create(
              {std::numeric_limits<std::size_t>::max(), 2U, {}}),
          "Heightmap rejects dimension multiplication overflow");
    check(!Generator::create({2U, 2U, {1.0, 2.0, 3.0}}),
          "Heightmap rejects insufficient sample count");
    check(!Generator::create({2U, 2U, {1.0, 2.0, 3.0, 4.0, 5.0}}),
          "Heightmap rejects excess sample count");
    check(!Generator::create(
              {2U, 2U, {1.0, 2.0,
                        std::numeric_limits<double>::quiet_NaN(), 4.0}}),
          "Heightmap rejects NaN source sample");
    check(!Generator::create(
              {2U, 2U, {1.0, 2.0,
                        std::numeric_limits<double>::infinity(), 4.0}}),
          "Heightmap rejects infinite source sample");
    check(!Generator::create(
              {2U, 2U, {1.0, 2.0, 3.0, 4.0}},
              {std::numeric_limits<double>::infinity(), 0.0}),
          "Heightmap rejects infinite scale");
    check(!Generator::create(
              {2U, 2U, {1.0, 2.0, 3.0, 4.0}},
              {1.0, std::numeric_limits<double>::quiet_NaN()}),
          "Heightmap rejects NaN offset");

    const HeightmapData raw{3U, 2U, {0.0, 1.0, 2.0, 10.0, 11.0, 12.0}};
    auto identity = Generator::create(raw);
    check(static_cast<bool>(identity), "Heightmap identity generator creation");
    if (identity) {
        const auto params = request(3U, 2U);
        const auto output = identity.value().generate(params);
        check(static_cast<bool>(output), "Heightmap identity generation");
        if (output) {
            checkMetadata(output.value(), params, "Heightmap");
            check(output.value().heights()[0] == 0.0 &&
                      output.value().heights()[1] == 1.0 &&
                      output.value().heights()[2] == 2.0 &&
                      output.value().heights()[3] == 10.0 &&
                      output.value().heights()[4] == 11.0 &&
                      output.value().heights()[5] == 12.0,
                  "Heightmap preserves row-major sample order");
        }
        check(!identity.value().generate(request(2U, 2U)),
              "Heightmap rejects mismatched width/depth");
    }

    auto transformed = Generator::create(raw, {2.0, -3.0});
    check(static_cast<bool>(transformed), "Heightmap scale/offset generator creation");
    if (transformed) {
        const auto output = transformed.value().generate(request(3U, 2U));
        check(static_cast<bool>(output), "Heightmap scale/offset generation");
        if (output) {
            check(output.value().heights()[0] == -3.0 &&
                      output.value().heights()[1] == -1.0 &&
                      output.value().heights()[2] == 1.0 &&
                      output.value().heights()[3] == 17.0,
                  "Heightmap applies source*scale+offset");
        }
    }

    auto negativeScale = Generator::create(raw, {-2.0, 1.0});
    check(static_cast<bool>(negativeScale), "Heightmap accepts negative vertical scale");
    if (negativeScale) {
        const auto output = negativeScale.value().generate(request(3U, 2U));
        check(output && output.value().heights()[1] == -1.0 &&
                  output.value().heights()[5] == -23.0,
              "Heightmap negative scale reverses elevation direction");
    }

    auto zeroScale = Generator::create(raw, {0.0, 4.25});
    check(static_cast<bool>(zeroScale), "Heightmap accepts zero vertical scale");
    if (zeroScale) {
        const auto output = zeroScale.value().generate(request(3U, 2U));
        check(static_cast<bool>(output), "Heightmap zero-scale generation");
        if (output) {
            bool constant = true;
            for (const double sample : output.value().heights()) {
                constant = constant && sample == 4.25;
            }
            check(constant, "Heightmap zero scale yields constant offset");
        }
    }

    auto overflow = Generator::create(
        {2U, 2U, {1.0, 2.0, 3.0, 4.0}},
        {std::numeric_limits<double>::max(), 0.0});
    check(static_cast<bool>(overflow),
          "Heightmap accepts finite coefficients even if product may overflow");
    if (overflow) {
        check(!overflow.value().generate(request(2U, 2U)),
              "Heightmap rejects non-finite transformed output");
    }
}

int main() {
    testHeightmap();
    return finish();
}
