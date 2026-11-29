#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "dharaninirmana/geometry/mesh_builder.hpp"

namespace {
int failures = 0;
void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++failures;
    } else {
        std::cout << "[PASS] " << message << '\n';
    }
}
using dharaninirmana::terrain::HeightField;
using dharaninirmana::terrain::TerrainOrigin;
void testFlatMesh() {
    auto field =
        HeightField::create(2, 2, 2.0, 3.0, TerrainOrigin{10.0, -4.0}, {0.0, 0.0, 0.0, 0.0});
    check(static_cast<bool>(field), "create heightfield fixture");
    if (!field)
        return;
    auto mesh = dharaninirmana::geometry::MeshBuilder::build(field.value());
    check(static_cast<bool>(mesh), "build mesh from flat heightfield");
    if (mesh) {
        check(mesh.value().vertexCount() == 4, "mesh has one vertex per height sample");
        check(mesh.value().triangleCount() == 2 && mesh.value().indexCount() == 6,
              "mesh has two triangles per grid cell");
        const auto ids = mesh.value().indices();
        check(ids[0] == 0 && ids[1] == 2 && ids[2] == 1 && ids[3] == 1 && ids[4] == 2 &&
                  ids[5] == 3,
              "mesh uses documented upward-facing triangle winding");
        bool upward = true;
        for (const auto& v : mesh.value().vertices())
            upward &= std::abs(v.normal.x) < 1e-12 && v.normal.y > 0.999999 &&
                      std::abs(v.normal.z) < 1e-12;
        check(upward, "flat terrain produces upward unit normals");
        check(mesh.value().vertices()[3].position.x == 12.0 &&
                  mesh.value().vertices()[3].position.z == -1.0,
              "mesh positions preserve origin and non-uniform spacing");
        check(static_cast<bool>(dharaninirmana::geometry::validate(mesh.value())),
              "constructed mesh passes independent validation");
    }
}
void testScaleIndependence() {
    for (double spacing : {1e-300, 1e300}) {
        auto tinyOrHuge = HeightField::create(2, 2, spacing, spacing, {}, {0.0, 0.0, 0.0, 0.0});
        auto mesh = dharaninirmana::geometry::MeshBuilder::build(tinyOrHuge.value());
        check(static_cast<bool>(mesh),
              "scale-independent mesh construction handles tiny and huge uniform scales");
    }
}
void testSlopedAndInvalidMeshes() {
    auto slope = HeightField::create(2, 2, 1.0, 1.0, {}, {0.0, 1.0, 1.0, 2.0});
    auto mesh = dharaninirmana::geometry::MeshBuilder::build(slope.value());
    check(static_cast<bool>(mesh), "build mesh from sloped heightfield");
    if (mesh) {
        bool normalized = true;
        for (const auto& vertex : mesh.value().vertices()) {
            const double length = std::hypot(vertex.normal.x, vertex.normal.y, vertex.normal.z);
            normalized &= std::isfinite(length) && std::abs(length - 1.0) < 1e-12;
        }
        check(normalized, "sloped terrain produces finite normalized normals");
    }
    using aryabhatta::math::DVec3;
    using dharaninirmana::geometry::Mesh;
    using dharaninirmana::geometry::Vertex;
    std::vector<Vertex> vertices{
        {{0, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, {0, 1, 0}}, {{0, 0, 1}, {0, 1, 0}}};
    auto valid = Mesh::create(vertices, {0, 2, 1});
    check(static_cast<bool>(valid), "accept valid independently constructed triangle mesh");
    auto badIndex = Mesh::create(vertices, {0, 1, 99});
    check(!badIndex, "reject out-of-range mesh index");
    auto badNormal = vertices;
    badNormal[0].normal = DVec3{0, 0, 0};
    check(!Mesh::create(std::move(badNormal), {0, 2, 1}), "reject zero vertex normal");
    auto degenerate =
        std::vector<Vertex>{{{0, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, {0, 1, 0}}, {{2, 0, 0}, {0, 1, 0}}};
    check(!Mesh::create(std::move(degenerate), {0, 1, 2}), "reject collinear triangle");
    auto nearlyCollinear = std::vector<Vertex>{
        {{0, 0, 0}, {0, 1, 0}}, {{1, 0, 0}, {0, 1, 0}}, {{1, 1e-16, 0}, {0, 1, 0}}};
    check(!Mesh::create(std::move(nearlyCollinear), {0, 1, 2}),
          "reject triangles below the documented angular degeneracy threshold");
}
} // namespace
int main() {
    testFlatMesh();
    testScaleIndependence();
    testSlopedAndInvalidMeshes();
    if (failures) {
        std::cerr << failures << " geometry test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Geometry tests passed.\n";
    return EXIT_SUCCESS;
}
