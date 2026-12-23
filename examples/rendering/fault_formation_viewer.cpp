#include <iostream>

#include "dharaninirmana/generation/fault_formation_generator.hpp"
#include "terrain_viewer_support.hpp"

int main() {
    using namespace dharaninirmana;

    auto generator = generation::FaultFormationGenerator::create(
        {.iterations = 700U, .initialDisplacement = 1.6, .displacementDecay = 0.997});
    if (!generator) {
        std::cerr << "Fault Formation generator creation failed: " << generator.error().message()
                  << '\n';
        return 1;
    }

    generation::GenerationParameters parameters{.width = 320,
                                                .depth = 192,
                                                .spacingX = 1.0,
                                                .spacingZ = 1.0,
                                                .origin = {-160.0, -96.0},
                                                .seed = 42017U};

    auto field = generator.value().generate(parameters);
    if (!field) {
        std::cerr << "Fault Formation terrain generation failed: " << field.error().message()
                  << '\n';
        return 1;
    }
    return terrain_viewer::run(field.value(), "DharaniNirmana - Fault Formation");
}
