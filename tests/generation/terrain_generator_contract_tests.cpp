#include <cstdlib>
#include <iostream>
#include <memory>
#include <type_traits>
#include "dharaninirmana/generation/diamond_square_generator.hpp"
#include "dharaninirmana/generation/fault_formation_generator.hpp"
#include "dharaninirmana/generation/heightmap_generator.hpp"
#include "dharaninirmana/generation/value_noise_generator.hpp"

#include "support/generation_test_utils.hpp"

using namespace dharaninirmana_test;

void testCommonGeneratorContract() {
    auto diamond = DiamondSquareGenerator::create();
    auto faults = FaultFormationGenerator::create();
    auto heightmap = HeightmapGenerator::create(
        {2U, 2U, {0.0, 1.0, 2.0, 3.0}});
    check(diamond && faults && heightmap,
          "all TerrainGenerator implementations can be instantiated");
    if (diamond && faults && heightmap) {
        std::vector<std::unique_ptr<TerrainGenerator>> generators;
        generators.push_back(std::make_unique<DiamondSquareGenerator>(diamond.value()));
        generators.push_back(std::make_unique<FaultFormationGenerator>(faults.value()));
        generators.push_back(std::make_unique<HeightmapGenerator>(heightmap.value()));

        check(generators[0]->name() == "Diamond-Square",
              "Diamond-Square reports stable generator name");
        check(generators[1]->name() == "Fault Formation",
              "Fault Formation reports stable generator name");
        check(generators[2]->name() == "Heightmap",
              "Heightmap reports stable generator name");

        const auto ds = generators[0]->generate(request(9U, 9U));
        const auto ff = generators[1]->generate(request(9U, 7U));
        const auto hm = generators[2]->generate(request(2U, 2U));
        check(ds && ff && hm,
              "polymorphic calls generate valid fields for all interface implementations");
    }

    // ValueNoise currently has a compatible generate API but is not derived from
    // TerrainGenerator in this branch. Keep this explicit so the test suite
    // documents the current API distinction instead of assuming inheritance.
    check(!std::is_base_of_v<TerrainGenerator, ValueNoiseGenerator>,
          "ValueNoise remains outside TerrainGenerator interface in current API");
}

int main() {
    testCommonGeneratorContract();
    return finish();
}
