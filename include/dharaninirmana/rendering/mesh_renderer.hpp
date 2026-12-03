#pragma once

#include "dharaninirmana/core/result.hpp"
#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/rendering/render_parameters.hpp"

namespace vishwakarma::graphics {
class IDevice;
}

namespace dharaninirmana::rendering {

/// Submits CPU meshes to a caller-owned Vishwakarma device.
/// The caller owns the device and frame lifecycle.
class MeshRenderer {
public:
    [[nodiscard]] core::Result<void> render(vishwakarma::graphics::IDevice& device,
                                            const geometry::Mesh& mesh,
                                            const RenderParameters& parameters = {}) const;
};

} // namespace dharaninirmana::rendering
