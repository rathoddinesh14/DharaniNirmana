#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

#include "dharaninirmana/generation/diamond_square_generator.hpp"
#include "dharaninirmana/generation/fault_formation_generator.hpp"
#include "dharaninirmana/generation/heightmap_generator.hpp"

namespace {
int failures = 0;

void check(bool condition, const char* description) {
    if (!condition) {
        std::cerr << "[FAIL] " << description << '\n';
        ++failures;
    } else {
        std::cout << "[PASS] " << description << '\n';
    }
}

using namespace dharaninirmana::generation;

GenerationParameters request(std::size_t width = 5, std::size_t depth = 5,
                             std::uint64_t seed = 1234) {
    return GenerationParameters{width, depth, 2.0, 3.0, {10.0, -5.0}, seed};
}

void testHeightmap() {
    HeightmapData data{2, 2, {0.0, 0.5, 1.0, 2.0}};
    auto created = HeightmapGenerator::create(std::move(data), {10.0, -2.0});
    check(static_cast<bool>(created), "heightmap accepts valid source and transform");
    if (created) {
        auto result = created.value().generate(request(2, 2));
        check(static_cast<bool>(result), "heightmap generates HeightField");
        if (result) {
            const auto& field = result.value();
            check(field.width() == 2 && field.depth() == 2, "heightmap preserves dimensions");
            check(field.heights()[0] == -2.0 && field.heights()[1] == 3.0 &&
                      field.heights()[2] == 8.0 && field.heights()[3] == 18.0,
                  "heightmap applies scale and offset in row-major order");
            check(field.origin().x == 10.0 && field.spacingZ() == 3.0,
                  "heightmap preserves spatial metadata");
        }
        check(!created.value().generate(request(3, 2)),
              "heightmap rejects request dimensions that differ from source");
    }

    check(!HeightmapGenerator::create({1, 2, {1.0, 2.0}}),
          "heightmap rejects dimensions below two");
    check(!HeightmapGenerator::create({2, 2, {1.0, 2.0, 3.0}}),
          "heightmap rejects incorrect sample count");
    check(!HeightmapGenerator::create(
              {2, 2, {1.0, 2.0, std::numeric_limits<double>::quiet_NaN(), 4.0}}),
          "heightmap rejects non-finite source sample");
    check(!HeightmapGenerator::create({2, 2, {1.0, 2.0, 3.0, 4.0}},
                                      {std::numeric_limits<double>::infinity(), 0.0}),
          "heightmap rejects non-finite scale");
    auto huge = HeightmapGenerator::create({2, 2, {1.0, 2.0, 3.0, 4.0}},
                                           {std::numeric_limits<double>::max(), 0.0});
    check(static_cast<bool>(huge), "heightmap permits finite transform parameters");
    if (huge) {
        auto overflow = huge.value().generate(request(2, 2));
        check(!overflow, "heightmap detects overflow during elevation transform");
    }
}

void testDiamondSquare() {
    auto created = DiamondSquareGenerator::create({0.55, 8.0});
    check(static_cast<bool>(created), "Diamond-Square accepts valid configuration");
    if (!created)
        return;

    auto first = created.value().generate(request(5, 5, 77));
    auto second = created.value().generate(request(5, 5, 77));
    check(first && second, "Diamond-Square generates valid 5x5 terrain");
    if (first && second) {
        bool identical = true;
        bool hasVariation = false;
        const auto a = first.value().heights();
        const auto b = second.value().heights();
        for (std::size_t i = 0; i < a.size(); ++i) {
            identical &= a[i] == b[i];
            hasVariation |= a[i] != a[0];
            check(std::isfinite(a[i]), "Diamond-Square output sample is finite");
        }
        check(identical, "Diamond-Square is deterministic for the same seed");
        check(hasVariation, "Diamond-Square produces varied terrain");
    }
    auto alternate = created.value().generate(request(5, 5, 78));
    if (first && alternate) {
        bool differs = false;
        for (std::size_t i = 0; i < first.value().sampleCount(); ++i)
            differs |= first.value().heights()[i] != alternate.value().heights()[i];
        check(differs, "Diamond-Square seed changes generated terrain");
    } else
        check(false, "Diamond-Square generates with alternate seed");

    check(!created.value().generate(request(4, 4)),
          "Diamond-Square rejects side lengths not equal to 2^n + 1");
    check(!created.value().generate(request(5, 4)), "Diamond-Square rejects rectangular grids");
    check(!created.value().generate(request(2, 2)),
          "Diamond-Square rejects dimensions below three");

    check(!DiamondSquareGenerator::create({-0.1, 1.0}),
          "Diamond-Square rejects negative roughness");
    check(!DiamondSquareGenerator::create({1.1, 1.0}),
          "Diamond-Square rejects roughness above one");
    check(!DiamondSquareGenerator::create({0.5, std::numeric_limits<double>::infinity()}),
          "Diamond-Square rejects non-finite displacement");
    auto flat = DiamondSquareGenerator::create({0.5, 0.0});
    if (flat) {
        auto result = flat.value().generate(request(5, 5));
        bool allZero = static_cast<bool>(result);
        if (result)
            for (double value : result.value().heights())
                allZero &= value == 0.0;
        check(allZero, "zero initial displacement produces a flat zero field");
    } else
        check(false, "create zero-displacement Diamond-Square generator");
}

void testFaultFormation() {
    auto created = FaultFormationGenerator::create({20, 2.0, 0.9});
    check(static_cast<bool>(created), "fault generator accepts valid configuration");
    if (!created)
        return;
    auto first = created.value().generate(request(7, 5, 11));
    auto second = created.value().generate(request(7, 5, 11));
    check(first && second, "fault generator supports rectangular terrain");
    if (first && second) {
        bool identical = true;
        bool varied = false;
        for (std::size_t i = 0; i < first.value().sampleCount(); ++i) {
            const double value = first.value().heights()[i];
            identical &= value == second.value().heights()[i];
            varied |= value != first.value().heights()[0];
            check(std::isfinite(value), "fault output sample is finite");
        }
        check(identical, "fault formation is deterministic for the same seed");
        check(varied, "fault formation creates elevation variation");
    }
    auto flat = FaultFormationGenerator::create({0, 2.0, 0.9});
    if (flat) {
        auto result = flat.value().generate(request(3, 3));
        bool allZero = static_cast<bool>(result);
        if (result)
            for (double value : result.value().heights())
                allZero &= value == 0.0;
        check(allZero, "zero fault iterations produce a flat field");
    } else
        check(false, "create zero-iteration fault generator");

    check(!FaultFormationGenerator::create({1, -1.0, 0.9}),
          "fault formation rejects negative displacement");
    check(!FaultFormationGenerator::create({1, 1.0, 1.1}),
          "fault formation rejects decay above one");
    check(!FaultFormationGenerator::create({1, 1.0, std::numeric_limits<double>::quiet_NaN()}),
          "fault formation rejects non-finite decay");
    check(!created.value().generate(request(1, 5)), "fault formation rejects dimensions below two");
}

void testSharedRequestValidation() {
    auto generator = FaultFormationGenerator::create();
    if (!generator) {
        check(false, "create generator for shared validation");
        return;
    }

    auto invalidSpacing = request();
    invalidSpacing.spacingX = 0.0;
    check(!generator.value().generate(invalidSpacing),
          "all generators rely on HeightField to reject invalid spacing");

    auto invalidOrigin = request();
    invalidOrigin.origin.z = std::numeric_limits<double>::quiet_NaN();
    check(!generator.value().generate(invalidOrigin),
          "all generators reject non-finite origin through HeightField validation");
}

} // namespace

int main() {
    testHeightmap();
    testDiamondSquare();
    testFaultFormation();
    testSharedRequestValidation();

    if (failures != 0) {
        std::cerr << failures << " terrain generator test(s) failed.\n";
        return EXIT_FAILURE;
    }
    std::cout << "All terrain generator tests passed.\n";
    return EXIT_SUCCESS;
}
