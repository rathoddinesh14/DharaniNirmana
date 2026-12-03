#pragma once

namespace dharaninirmana::rendering {

struct RenderColor {
    float r = 0.45F;
    float g = 0.55F;
    float b = 0.35F;
    float a = 1.0F;
};

struct RenderParameters {
    RenderColor color{};
};

} // namespace dharaninirmana::rendering
