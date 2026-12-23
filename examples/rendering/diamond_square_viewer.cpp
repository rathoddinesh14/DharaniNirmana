#include <iostream>

#include "dharaninirmana/generation/diamond_square_generator.hpp"
#include "terrain_viewer_support.hpp"

int main() {
    using namespace dharaninirmana;

    auto generator = generation::DiamondSquareGenerator::create(
        {.roughness = 0.58, .initialDisplacement = 18.0});
    if (!generator) {
        std::cerr << "Diamond-Square generator creation failed: " << generator.error().message()
                  << '\n';
        return 1;
    }

    generation::GenerationParameters parameters{.width = 257,
                                                .depth = 257,
                                                .spacingX = 1.0,
                                                .spacingZ = 1.0,
                                                .origin = {-128.0, -128.0},
                                                .seed = 20261204U};

    auto field = generator.value().generate(parameters);
    if (!field) {
        std::cerr << "Diamond-Square terrain generation failed: " << field.error().message()
                  << '\n';
        return 1;
    }
    return terrain_viewer::run(field.value(), "DharaniNirmana - Diamond-Square");
}
