#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <exception>
#include <iostream>
#include <new>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/Types.hpp>
#include <vishwakarma/platform/Window.hpp>

#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/geometry/mesh_builder.hpp"
#include "dharaninirmana/rendering/mesh_renderer.hpp"
#include "dharaninirmana/terrain/height_field.hpp"

namespace terrain_viewer {

// Vishwakarma's current OpenGL backend consumes clip-space vertices directly:
// gl_Position = vec4(position, 1). It does not yet expose a camera or matrices.
// Project the terrain to a compact isometric-like 2D footprint before submitting it.
inline dharaninirmana::core::Result<dharaninirmana::geometry::Mesh>
makeClipSpaceMesh(const dharaninirmana::geometry::Mesh& source) {
    using namespace dharaninirmana;

    try {
        std::vector<geometry::Vertex> vertices(source.vertices().begin(),
                                               source.vertices().end());
        std::vector<std::uint32_t> indices(source.indices().begin(),
                                           source.indices().end());
        if (vertices.empty()) {
            return core::Result<geometry::Mesh>::failure(
                core::Error{core::ErrorCode::InvalidData,
                            "Cannot render an empty terrain mesh."});
        }

        double minX = vertices.front().position.x;
        double maxX = minX;
        double minY = vertices.front().position.y;
        double minZ = vertices.front().position.z;
        double maxZ = minZ;

        for (const auto& vertex : vertices) {
            const auto& p = vertex.position;
            if (!std::isfinite(p.x) || !std::isfinite(p.y) || !std::isfinite(p.z)) {
                return core::Result<geometry::Mesh>::failure(
                    core::Error{core::ErrorCode::InvalidData,
                                "Terrain mesh contains a non-finite position."});
            }
            minX = std::min(minX, p.x);
            maxX = std::max(maxX, p.x);
            minY = std::min(minY, p.y);
            minZ = std::min(minZ, p.z);
            maxZ = std::max(maxZ, p.z);
        }

        constexpr double diagonal = 0.70710678118654752440;
        constexpr double heightExaggeration = 2.5;
        const double centerWorldX = std::midpoint(minX, maxX);
        const double centerWorldZ = std::midpoint(minZ, maxZ);
        const auto project = [&](const geometry::Vertex& vertex,
                                 double& projectedX,
                                 double& projectedY) {
            const double x = vertex.position.x - centerWorldX;
            const double z = vertex.position.z - centerWorldZ;
            projectedX = (x - z) * diagonal;
            projectedY = (x + z) * (0.5 * diagonal) -
                         (vertex.position.y - minY) * heightExaggeration;
            return std::isfinite(projectedX) && std::isfinite(projectedY);
        };

        double projectedMinX = 0.0;
        double projectedMaxX = 0.0;
        double projectedMinY = 0.0;
        double projectedMaxY = 0.0;
        bool first = true;

        for (const auto& vertex : vertices) {
            double projectedX = 0.0;
            double projectedY = 0.0;
            if (!project(vertex, projectedX, projectedY)) {
                return core::Result<geometry::Mesh>::failure(
                    core::Error{core::ErrorCode::InvalidData,
                                "Terrain mesh projection produced a non-finite position."});
            }
            if (first) {
                projectedMinX = projectedMaxX = projectedX;
                projectedMinY = projectedMaxY = projectedY;
                first = false;
            } else {
                projectedMinX = std::min(projectedMinX, projectedX);
                projectedMaxX = std::max(projectedMaxX, projectedX);
                projectedMinY = std::min(projectedMinY, projectedY);
                projectedMaxY = std::max(projectedMaxY, projectedY);
            }
        }

        const double spanX = projectedMaxX - projectedMinX;
        const double spanY = projectedMaxY - projectedMinY;
        const double span = std::max(spanX, spanY);
        if (!std::isfinite(span) || span <= 0.0) {
            return core::Result<geometry::Mesh>::failure(
                core::Error{core::ErrorCode::InvalidData,
                            "Terrain mesh has no usable projected extent."});
        }

        constexpr double clipExtent = 0.88;
        const double scale = (2.0 * clipExtent) / span;
        const double centerX = std::midpoint(projectedMinX, projectedMaxX);
        const double centerY = std::midpoint(projectedMinY, projectedMaxY);
        if (!std::isfinite(scale) || scale <= 0.0) {
            return core::Result<geometry::Mesh>::failure(
                core::Error{core::ErrorCode::InvalidData,
                            "Terrain mesh cannot be scaled into clip space."});
        }

        for (auto& vertex : vertices) {
            double projectedX = 0.0;
            double projectedY = 0.0;
            if (!project(vertex, projectedX, projectedY)) {
                return core::Result<geometry::Mesh>::failure(
                    core::Error{core::ErrorCode::InvalidData,
                                "Terrain mesh projection produced a non-finite position."});
            }
            vertex.position.x = (projectedX - centerX) * scale;
            vertex.position.y = (projectedY - centerY) * scale;
            vertex.position.z = 0.0;
            if (!std::isfinite(vertex.position.x) ||
                !std::isfinite(vertex.position.y)) {
                return core::Result<geometry::Mesh>::failure(
                    core::Error{core::ErrorCode::InvalidData,
                                "Terrain mesh cannot be represented in clip space."});
            }
        }

        return geometry::Mesh::create(std::move(vertices), std::move(indices));
    } catch (const std::bad_alloc&) {
        return core::Result<geometry::Mesh>::failure(
            core::Error{core::ErrorCode::ResourceExhausted,
                        "Unable to allocate clip-space terrain mesh."});
    }
}

inline int run(const dharaninirmana::terrain::HeightField& field,
               const std::string& title) {
    using namespace dharaninirmana;

    auto mesh = geometry::MeshBuilder::build(field);
    if (!mesh) {
        std::cerr << "Mesh construction failed: " << mesh.error().message() << '\n';
        return 1;
    }

    auto clipMesh = makeClipSpaceMesh(mesh.value());
    if (!clipMesh) {
        std::cerr << "Terrain projection failed: " << clipMesh.error().message() << '\n';
        return 1;
    }

    try {
        vishwakarma::platform::Window window({
            .width = 1280,
            .height = 800,
            .title = title,
            .resizable = true,
            .debugContext = false
        });
        auto device = vishwakarma::graphics::createDevice(
            vishwakarma::graphics::Backend::OpenGL, window);

        window.setResizeCallback([&device](int width, int height) {
            if (device) {
                device->resize(width, height);
            }
        });

        rendering::MeshRenderer renderer;
        while (!window.shouldClose()) {
            window.pollEvents();
            device->beginFrame(
                vishwakarma::graphics::Color{0.08F, 0.10F, 0.14F, 1.0F});

            const auto submitted = renderer.render(*device, clipMesh.value());
            if (!submitted) {
                std::cerr << "Mesh submission failed: "
                          << submitted.error().message() << '\n';
                return 1;
            }

            device->endFrame();
            window.swapBuffers();
        }
    } catch (const std::exception& error) {
        std::cerr << "Terrain viewer failed: " << error.what() << '\n';
        return 1;
    }
    return 0;
}

}  // namespace terrain_viewer
