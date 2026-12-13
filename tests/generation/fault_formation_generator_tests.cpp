#include <cstdlib>
#include <iostream>
#include <limits>
#include <type_traits>
#include <utility>
#include "dharaninirmana/generation/fault_formation_generator.hpp"

#include "support/generation_test_utils.hpp"

using namespace dharaninirmana_test;

void testFaultFormation() {
    using Generator = FaultFormationGenerator;
    check(std::is_base_of_v<TerrainGenerator, Generator>,
          "Fault Formation derives from TerrainGenerator");

    check(static_cast<bool>(Generator::create({0U, 0.0, 0.0})),
          "Fault Formation accepts zero iterations and displacement");
    check(static_cast<bool>(Generator::create({1U, 1.0, 0.0})),
          "Fault Formation accepts zero decay");
    check(static_cast<bool>(Generator::create({1U, 1.0, 1.0})),
          "Fault Formation accepts unit decay");
    check(!Generator::create({1U, -1.0, 0.9}),
          "Fault Formation rejects negative displacement");
    check(!Generator::create(
              {1U, std::numeric_limits<double>::infinity(), 0.9}),
          "Fault Formation rejects infinite displacement");
    check(!Generator::create(
              {1U, std::numeric_limits<double>::quiet_NaN(), 0.9}),
          "Fault Formation rejects NaN displacement");
    check(!Generator::create({1U, 1.0, -0.01}),
          "Fault Formation rejects negative decay");
    check(!Generator::create({1U, 1.0, 1.01}),
          "Fault Formation rejects decay above one");
    check(!Generator::create(
              {1U, 1.0, std::numeric_limits<double>::quiet_NaN()}),
          "Fault Formation rejects NaN decay");
    check(!Generator::create(
              {1U, 1.0, std::numeric_limits<double>::infinity()}),
          "Fault Formation rejects infinite decay");

    auto generator = Generator::create({64U, 2.0, 0.97});
    check(static_cast<bool>(generator), "Fault Formation valid generator creation");
    if (!generator) {
        return;
    }

    for (const auto& dimensions : {std::pair{2U, 2U}, std::pair{7U, 5U},
                                   std::pair{16U, 9U}, std::pair{31U, 17U}}) {
        const auto params = request(dimensions.first, dimensions.second, 71U);
        const auto output = generator.value().generate(params);
        check(static_cast<bool>(output), "Fault Formation accepts rectangular/minimum grid");
        if (output) {
            checkMetadata(output.value(), params, "Fault Formation");
            check(finite(output.value()), "Fault Formation output remains finite");
        }
    }

    check(!generator.value().generate(request(1U, 5U)),
          "Fault Formation rejects width below two");
    check(!generator.value().generate(request(5U, 1U)),
          "Fault Formation rejects depth below two");
    check(!generator.value().generate(
              request(std::numeric_limits<std::size_t>::max(), 2U)),
          "Fault Formation rejects sample-count overflow");

    const auto a = generator.value().generate(request(19U, 11U, 1200U));
    const auto b = generator.value().generate(request(19U, 11U, 1200U));
    const auto c = generator.value().generate(request(19U, 11U, 1201U));
    check(a && b && c, "Fault Formation seeded generation succeeds");
    if (a && b && c) {
        check(sameField(a.value(), b.value()),
              "Fault Formation same seed is reproducible");
        check(differs(a.value(), c.value()),
              "Fault Formation different seed changes samples");
    }

    auto noFaults = Generator::create({0U, 3.0, 0.9});
    check(static_cast<bool>(noFaults), "Fault Formation zero-iteration creation");
    if (noFaults) {
        const auto output = noFaults.value().generate(request(7U, 5U));
        check(static_cast<bool>(output), "Fault Formation zero-iteration generation");
        if (output) {
            bool allZero = true;
            for (const double sample : output.value().heights()) {
                allZero = allZero && sample == 0.0;
            }
            check(allZero, "Fault Formation zero iterations gives zero field");
        }
    }

    auto noDisplacement = Generator::create({32U, 0.0, 0.9});
    check(static_cast<bool>(noDisplacement), "Fault Formation zero-displacement creation");
    if (noDisplacement) {
        const auto output = noDisplacement.value().generate(request(5U, 5U));
        check(static_cast<bool>(output), "Fault Formation zero-displacement generation");
        if (output) {
            bool allZero = true;
            for (const double sample : output.value().heights()) {
                allZero = allZero && sample == 0.0;
            }
            check(allZero, "Fault Formation zero displacement gives zero field");
        }
    }

    auto immediateDecay = Generator::create({12U, 2.0, 0.0});
    check(static_cast<bool>(immediateDecay), "Fault Formation immediate-decay creation");
    if (immediateDecay) {
        const auto output = immediateDecay.value().generate(request(7U, 7U));
        check(output && finite(output.value()),
              "Fault Formation immediate-decay output remains finite");
    }

    auto invalidRequest = request(5U, 5U);
    invalidRequest.spacingZ = -1.0;
    check(!generator.value().generate(invalidRequest),
          "Fault Formation rejects invalid spacing through HeightField validation");
}

int main() {
    testFaultFormation();
    return finish();
}
