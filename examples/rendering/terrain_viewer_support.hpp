#pragma once

#include <GLFW/glfw3.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <vector>
#include <vishwakarma/camera/controller/OrbitController.hpp>
#include <vishwakarma/camera/core/Camera.hpp>
#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>
#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/graphics/Types.hpp>
#include <vishwakarma/platform/Window.hpp>

#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/geometry/mesh_builder.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace terrain_viewer {

inline std::array<float, 4> elevationColor(double height, double minimum, double maximum) {
    const double range = maximum - minimum;
    const float t = range > std::numeric_limits<double>::epsilon()
                        ? static_cast<float>(std::clamp((height - minimum) / range, 0.0, 1.0))
                        : 0.5F;

    // Lowlands -> grass -> rock -> snow. Piecewise interpolation keeps the
    // elevation bands continuous while making relief easy to read.
    constexpr std::array<std::array<float, 4>, 4> stops{{{{0.08F, 0.24F, 0.12F, 1.0F}},
                                                         {{0.24F, 0.48F, 0.18F, 1.0F}},
                                                         {{0.48F, 0.39F, 0.27F, 1.0F}},
                                                         {{0.92F, 0.94F, 0.96F, 1.0F}}}};

    const float scaled = t * 3.0F;
    const auto segment = std::min(static_cast<std::size_t>(scaled), stops.size() - 2U);
    const float local = std::clamp(scaled - static_cast<float>(segment), 0.0F, 1.0F);
    std::array<float, 4> result{};
    for (std::size_t channel = 0; channel < result.size(); ++channel) {
        result[channel] =
            stops[segment][channel] * (1.0F - local) + stops[segment + 1U][channel] * local;
    }
    return result;
}

// Vishwakarma's current draw interface accepts interleaved xyz+rgba vertices
// and non-indexed triangles. Expand the terrain indices here and assign a
// colour to each vertex from its world-space elevation.
inline std::vector<float> makeTerrainVertexStream(const dharaninirmana::geometry::Mesh& mesh) {
    constexpr std::size_t floatsPerVertex = 7U;
    const auto vertices = mesh.vertices();
    const auto indices = mesh.indices();

    if (vertices.empty() || indices.empty() || indices.size() % 3U != 0U) {
        throw std::invalid_argument("Terrain mesh must contain indexed triangles.");
    }

    double minimum = vertices.front().position.y;
    double maximum = minimum;
    for (const auto& vertex : vertices) {
        const auto& p = vertex.position;
        if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
            throw std::invalid_argument("Terrain mesh contains a non-finite position.");
        }
        minimum = std::min(minimum, p.y);
        maximum = std::max(maximum, p.y);
    }

    std::vector<float> stream;
    stream.reserve(indices.size() * floatsPerVertex);
    for (const auto index : indices) {
        if (index >= vertices.size()) {
            throw std::invalid_argument("Terrain mesh contains an out-of-range index.");
        }
        const auto& p = vertices[index].position;
        const auto color = elevationColor(p.y, minimum, maximum);
        const std::array<double, 3> position{p.x, p.y, p.z};
        for (const double component : position) {
            const float converted = static_cast<float>(component);
            if (!std::isfinite(converted)) {
                throw std::invalid_argument("Terrain position cannot be represented as float.");
            }
            stream.push_back(converted);
        }
        stream.insert(stream.end(), color.begin(), color.end());
    }
    return stream;
}

inline int run(const dharaninirmana::terrain::HeightField& field, const std::string& title) {
    using namespace dharaninirmana;
    using Vec3 = vishwakarma::camera::Camera::Vec3;

    auto mesh = geometry::MeshBuilder::build(field);
    if (!mesh) {
        std::cerr << "Mesh construction failed: " << mesh.error().message() << '\n';
        return 1;
    }

    std::vector<float> terrainVertices;
    try {
        terrainVertices = makeTerrainVertexStream(mesh.value());
    } catch (const std::exception& error) {
        std::cerr << "Terrain vertex conversion failed: " << error.what() << '\n';
        return 1;
    }

    const auto vertices = mesh.value().vertices();
    Vec3 minimum{static_cast<float>(vertices.front().position.x),
                 static_cast<float>(vertices.front().position.y),
                 static_cast<float>(vertices.front().position.z)};
    Vec3 maximum = minimum;
    for (const auto& vertex : vertices) {
        minimum.x = std::min(minimum.x, static_cast<float>(vertex.position.x));
        minimum.y = std::min(minimum.y, static_cast<float>(vertex.position.y));
        minimum.z = std::min(minimum.z, static_cast<float>(vertex.position.z));
        maximum.x = std::max(maximum.x, static_cast<float>(vertex.position.x));
        maximum.y = std::max(maximum.y, static_cast<float>(vertex.position.y));
        maximum.z = std::max(maximum.z, static_cast<float>(vertex.position.z));
    }

    const Vec3 target{(minimum.x + maximum.x) * 0.5F, (minimum.y + maximum.y) * 0.5F,
                      (minimum.z + maximum.z) * 0.5F};
    const float extent =
        std::max({maximum.x - minimum.x, maximum.y - minimum.y, maximum.z - minimum.z, 1.0F});
    const float initialDistance = extent * 1.75F;
    constexpr float pi = 3.14159265358979323846F;

    try {
        vishwakarma::platform::Window window({.width = 1280,
                                              .height = 800,
                                              .title = title,
                                              .resizable = true,
                                              .debugContext = false,
                                              .depthBits = 24});
        auto device =
            vishwakarma::graphics::createDevice(vishwakarma::graphics::Backend::OpenGL, window);

        vishwakarma::camera::Camera camera;
        vishwakarma::camera::OrbitController orbit{target, initialDistance};
        orbit.set_distance_limits(std::max(0.1F, extent * 0.02F), extent * 30.0F);
        orbit.set_pitch(0.62F);
        orbit.apply(camera);

        vishwakarma::camera::PerspectiveProjection projection{
            60.0F * pi / 180.0F,
            static_cast<float>(window.width()) / static_cast<float>(std::max(window.height(), 1)),
            std::max(0.01F, extent * 0.001F), extent * 50.0F};

        vishwakarma::graphics::DepthState depthState;
        depthState.testEnabled = true;
        depthState.writeEnabled = true;
        depthState.compareOp = vishwakarma::graphics::DepthCompareOp::Less;
        device->setDepthState(depthState);

        window.setResizeCallback([&](int width, int height) {
            device->resize(width, height);
            if (width > 0 && height > 0) {
                projection.set_aspect_ratio(static_cast<float>(width) / static_cast<float>(height));
            }
        });

        GLFWwindow* nativeWindow = glfwGetCurrentContext();
        double pendingScroll = 0.0;
        glfwSetWindowUserPointer(nativeWindow, &pendingScroll);
        glfwSetScrollCallback(nativeWindow, [](GLFWwindow* handle, double, double yOffset) {
            auto* scroll = static_cast<double*>(glfwGetWindowUserPointer(handle));
            if (scroll != nullptr) {
                *scroll += yOffset;
            }
        });

        double previousX = 0.0;
        double previousY = 0.0;
        bool haveCursor = false;

        std::cout << "Controls: left-drag = orbit | right-drag = pan | wheel = zoom | R = reset | "
                     "Esc = quit\n";
        while (!window.shouldClose()) {
            window.pollEvents();
            if (glfwGetKey(nativeWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
                glfwSetWindowShouldClose(nativeWindow, GLFW_TRUE);
            }
            if (glfwGetKey(nativeWindow, GLFW_KEY_R) == GLFW_PRESS) {
                orbit.set_target(target);
                orbit.set_distance(initialDistance);
                orbit.set_yaw(0.0F);
                orbit.set_pitch(0.62F);
            }

            double cursorX = 0.0;
            double cursorY = 0.0;
            glfwGetCursorPos(nativeWindow, &cursorX, &cursorY);
            const double deltaX = haveCursor ? cursorX - previousX : 0.0;
            const double deltaY = haveCursor ? cursorY - previousY : 0.0;
            previousX = cursorX;
            previousY = cursorY;
            haveCursor = true;

            const bool leftDown =
                glfwGetMouseButton(nativeWindow, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
            const bool rightDown =
                glfwGetMouseButton(nativeWindow, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;
            if (leftDown) {
                orbit.orbit(static_cast<float>(-deltaX * 0.006),
                            static_cast<float>(-deltaY * 0.006));
            }
            if (rightDown) {
                const float panScale = orbit.distance() * 0.0015F;
                orbit.pan(static_cast<float>(-deltaX) * panScale,
                          static_cast<float>(deltaY) * panScale);
            }
            if (pendingScroll != 0.0) {
                orbit.zoom(static_cast<float>(pendingScroll) * 0.12F);
                pendingScroll = 0.0;
            }
            orbit.apply(camera);
            const auto viewProjection = projection.projection_matrix() * camera.view_matrix();
            device->setViewProjectionMatrix(viewProjection);
            device->beginFrame(vishwakarma::graphics::Color{0.055F, 0.065F, 0.085F, 1.0F});
            device->drawTriangles(terrainVertices.data(), terrainVertices.size() / 7U);
            device->endFrame();
            window.swapBuffers();
        }
    } catch (const std::exception& error) {
        std::cerr << "Terrain viewer failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}

} // namespace terrain_viewer
