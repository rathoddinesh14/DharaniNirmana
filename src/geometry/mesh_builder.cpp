#include "dharaninirmana/geometry/mesh_builder.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <new>
#include <stdexcept>
#include <vector>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"

namespace dharaninirmana::geometry {
namespace {
using Wide = long double;
using core::Error;
using core::ErrorCode;

core::Result<Mesh> failure(ErrorCode code, const char* message) {
    return core::Result<Mesh>::failure(Error{code, message});
}

struct FaceContribution {
    Wide x{}, y{}, z{};
    Wide mantissa{};
    int exponent{};
};
struct NormalAccumulator {
    Wide x{}, y{}, z{};
    int exponent{};
    bool initialized{false};
};

bool faceContribution(const Vertex& a, const Vertex& b, const Vertex& c, FaceContribution& result) {
    const Wide e1x = static_cast<Wide>(b.position.x) - static_cast<Wide>(a.position.x);
    const Wide e1y = static_cast<Wide>(b.position.y) - static_cast<Wide>(a.position.y);
    const Wide e1z = static_cast<Wide>(b.position.z) - static_cast<Wide>(a.position.z);
    const Wide e2x = static_cast<Wide>(c.position.x) - static_cast<Wide>(a.position.x);
    const Wide e2y = static_cast<Wide>(c.position.y) - static_cast<Wide>(a.position.y);
    const Wide e2z = static_cast<Wide>(c.position.z) - static_cast<Wide>(a.position.z);
    const Wide scale1 = std::max({std::abs(e1x), std::abs(e1y), std::abs(e1z)});
    const Wide scale2 = std::max({std::abs(e2x), std::abs(e2y), std::abs(e2z)});
    if (!std::isfinite(scale1) || !std::isfinite(scale2) || scale1 == 0.0L || scale2 == 0.0L)
        return false;

    const Wide ax = e1x / scale1, ay = e1y / scale1, az = e1z / scale1;
    const Wide bx = e2x / scale2, by = e2y / scale2, bz = e2z / scale2;
    const Wide cx = ay * bz - az * by;
    const Wide cy = az * bx - ax * bz;
    const Wide cz = ax * by - ay * bx;
    const Wide crossLength = std::hypot(cx, cy, cz);
    const Wide lengthA = std::hypot(ax, ay, az);
    const Wide lengthB = std::hypot(bx, by, bz);
    if (!std::isfinite(crossLength) || !std::isfinite(lengthA) || !std::isfinite(lengthB) ||
        lengthA == 0.0L || lengthB == 0.0L)
        return false;

    constexpr Wide tolerance = static_cast<Wide>(64.0 * std::numeric_limits<double>::epsilon());
    const Wide sine = crossLength / (lengthA * lengthB);
    if (!std::isfinite(sine) || sine <= tolerance)
        return false;

    int exponent1{}, exponent2{}, exponentCross{};
    const Wide mantissa1 = std::frexp(scale1, &exponent1);
    const Wide mantissa2 = std::frexp(scale2, &exponent2);
    const Wide mantissaCross = std::frexp(crossLength, &exponentCross);
    result = {cx / crossLength, cy / crossLength, cz / crossLength,
              mantissa1 * mantissa2 * mantissaCross, exponent1 + exponent2 + exponentCross};
    return std::isfinite(result.mantissa) && result.mantissa > 0.0L;
}

void accumulate(NormalAccumulator& sum, const FaceContribution& face) {
    if (!sum.initialized) {
        sum.x = face.x * face.mantissa;
        sum.y = face.y * face.mantissa;
        sum.z = face.z * face.mantissa;
        sum.exponent = face.exponent;
        sum.initialized = true;
        return;
    }
    if (face.exponent > sum.exponent) {
        const Wide factor = std::ldexp(1.0L, sum.exponent - face.exponent);
        sum.x *= factor;
        sum.y *= factor;
        sum.z *= factor;
        sum.exponent = face.exponent;
        sum.x += face.x * face.mantissa;
        sum.y += face.y * face.mantissa;
        sum.z += face.z * face.mantissa;
    } else {
        const Wide factor = std::ldexp(face.mantissa, face.exponent - sum.exponent);
        sum.x += face.x * factor;
        sum.y += face.y * factor;
        sum.z += face.z * factor;
    }
}
bool checkedMultiply(std::size_t a, std::size_t b, std::size_t& out) {
    if (a != 0 && b > std::numeric_limits<std::size_t>::max() / a)
        return false;
    out = a * b;
    return true;
}
} // namespace

core::Result<Mesh> MeshBuilder::build(const terrain::HeightField& field) {
    const std::size_t width = field.width();
    const std::size_t depth = field.depth();
    std::size_t vertexCount{}, cellCount{}, indexCount{};
    if (!checkedMultiply(width, depth, vertexCount) ||
        !checkedMultiply(width - 1, depth - 1, cellCount) ||
        !checkedMultiply(cellCount, 6, indexCount)) {
        return failure(ErrorCode::InvalidArgument,
                       "HeightField mesh size calculation overflows size_t.");
    }
    if ((vertexCount != 0 &&
         vertexCount - 1 > static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max())) ||
        vertexCount > std::vector<Vertex>{}.max_size() ||
        indexCount > std::vector<std::uint32_t>{}.max_size()) {
        return failure(ErrorCode::ResourceExhausted,
                       "HeightField mesh exceeds supported storage or index limits.");
    }

    try {
        std::vector<Vertex> vertices;
        std::vector<std::uint32_t> indices;
        vertices.reserve(vertexCount);
        indices.reserve(indexCount);

        for (std::size_t z = 0; z < depth; ++z) {
            for (std::size_t x = 0; x < width; ++x) {
                auto position = field.samplePosition(x, z);
                if (!position)
                    return failure(position.error().code(),
                                   "HeightField contains an invalid sample position.");
                vertices.push_back(Vertex{position.value(), {0.0, 0.0, 0.0}});
            }
        }

        for (std::size_t z = 0; z + 1 < depth; ++z) {
            for (std::size_t x = 0; x + 1 < width; ++x) {
                const auto v00 = static_cast<std::uint32_t>(z * width + x);
                const auto v10 = static_cast<std::uint32_t>(z * width + x + 1);
                const auto v01 = static_cast<std::uint32_t>((z + 1) * width + x);
                const auto v11 = static_cast<std::uint32_t>((z + 1) * width + x + 1);
                // Upward-facing winding for X/Z horizontal and Y-up coordinates.
                indices.insert(indices.end(), {v00, v01, v10, v10, v01, v11});
            }
        }

        std::vector<NormalAccumulator> accumulated(vertexCount);
        for (std::size_t i = 0; i < indices.size(); i += 3) {
            const auto ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
            FaceContribution face;
            if (!faceContribution(vertices[ia], vertices[ib], vertices[ic], face)) {
                return failure(
                    ErrorCode::InvalidData,
                    "HeightField produced a degenerate or numerically unstable triangle.");
            }
            for (const auto index : {ia, ib, ic}) {
                auto& normal = accumulated[index];
                accumulate(normal, face);
                if (!std::isfinite(normal.x) || !std::isfinite(normal.y) ||
                    !std::isfinite(normal.z)) {
                    return failure(ErrorCode::InvalidData,
                                   "Area-weighted normal accumulation overflowed.");
                }
            }
        }

        for (std::size_t i = 0; i < vertices.size(); ++i) {
            const auto& sum = accumulated[i];
            const Wide magnitude = std::hypot(sum.x, sum.y, sum.z);
            if (!std::isfinite(magnitude) || magnitude == 0.0L) {
                return failure(
                    ErrorCode::InvalidData,
                    "Mesh contains a vertex without a normalizable contributing surface.");
            }
            const double nx = static_cast<double>(sum.x / magnitude);
            const double ny = static_cast<double>(sum.y / magnitude);
            const double nz = static_cast<double>(sum.z / magnitude);
            if (!std::isfinite(nx) || !std::isfinite(ny) || !std::isfinite(nz)) {
                return failure(ErrorCode::InvalidData,
                               "Normal conversion produced a non-finite component.");
            }
            vertices[i].normal = {nx, ny, nz};
        }

        return Mesh::create(std::move(vertices), std::move(indices));
    } catch (const std::bad_alloc&) {
        return failure(ErrorCode::ResourceExhausted,
                       "Mesh construction could not allocate required storage.");
    } catch (const std::length_error&) {
        return failure(ErrorCode::ResourceExhausted,
                       "Mesh construction exceeded container limits.");
    }
}
} // namespace dharaninirmana::geometry
