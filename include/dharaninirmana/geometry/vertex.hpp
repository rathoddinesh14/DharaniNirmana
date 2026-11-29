#pragma once
#include <aryabhatta/math/math.hpp>

namespace dharaninirmana::geometry {
struct Vertex {
    aryabhatta::math::DVec3 position{};
    aryabhatta::math::DVec3 normal{};
};
} // namespace dharaninirmana::geometry
