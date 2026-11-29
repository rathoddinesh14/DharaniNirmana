#pragma once
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>
#include <vector>

#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/geometry/vertex.hpp"

namespace dharaninirmana::geometry {
class Mesh;
[[nodiscard]] core::Result<void> validate(const Mesh& mesh);

class Mesh {
public:
    [[nodiscard]] static core::Result<Mesh> create(std::vector<Vertex> vertices,
                                                   std::vector<std::uint32_t> indices);

    [[nodiscard]] std::span<const Vertex> vertices() const noexcept { return vertices_; }
    [[nodiscard]] std::span<const std::uint32_t> indices() const noexcept { return indices_; }
    [[nodiscard]] std::size_t vertexCount() const noexcept { return vertices_.size(); }
    [[nodiscard]] std::size_t indexCount() const noexcept { return indices_.size(); }
    [[nodiscard]] std::size_t triangleCount() const noexcept { return indices_.size() / 3; }

private:
    Mesh(std::vector<Vertex> vertices, std::vector<std::uint32_t> indices)
        : vertices_(std::move(vertices)), indices_(std::move(indices)) {}
    std::vector<Vertex> vertices_;
    std::vector<std::uint32_t> indices_;
};
} // namespace dharaninirmana::geometry
