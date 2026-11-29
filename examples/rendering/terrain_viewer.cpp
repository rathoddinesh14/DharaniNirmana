#include <exception>
#include <iostream>
#include <memory>
#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/Types.hpp>
#include <vishwakarma/platform/Window.hpp>

#include "dharaninirmana/geometry/mesh_builder.hpp"
#include "dharaninirmana/rendering/mesh_renderer.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

int main() {
    using namespace dharaninirmana;

    auto field = terrain::HeightField::create(3, 3, 0.8, 0.8, terrain::TerrainOrigin{-0.8, -0.8},
                                              {0.0, 0.15, 0.0, 0.15, 0.45, 0.15, 0.0, 0.15, 0.0});
    if (!field) {
        std::cerr << field.error().message() << '\n';
        return 1;
    }
    auto mesh = geometry::MeshBuilder::build(field.value());
    if (!mesh) {
        std::cerr << mesh.error().message() << '\n';
        return 1;
    }

    try {
        vishwakarma::platform::Window window({.width = 960,
                                              .height = 640,
                                              .title = "DharaniNirmana Terrain",
                                              .resizable = true,
                                              .debugContext = false});
        auto device =
            vishwakarma::graphics::createDevice(vishwakarma::graphics::Backend::OpenGL, window);
        window.setResizeCallback([&device](int width, int height) {
            if (device)
                device->resize(width, height);
        });

        rendering::MeshRenderer renderer;
        while (!window.shouldClose()) {
            window.pollEvents();
            device->beginFrame(vishwakarma::graphics::Color{0.08F, 0.10F, 0.14F, 1.0F});
            auto submitted = renderer.render(*device, mesh.value());
            if (!submitted) {
                std::cerr << submitted.error().message() << '\n';
                return 1;
            }
            device->endFrame();
            window.swapBuffers();
        }
    } catch (const std::exception& error) {
        std::cerr << "Rendering example failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
