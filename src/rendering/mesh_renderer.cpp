#include "dharaninirmana/rendering/mesh_renderer.hpp"

#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <vishwakarma/graphics/IDevice.hpp>

#include "dharaninirmana/core/error.hpp"
#include "dharaninirmana/core/error_code.hpp"
#include "mesh_conversion.hpp"

namespace dharaninirmana::rendering {
namespace {
core::Result<void> failure(core::ErrorCode code, std::string message) {
    return core::Result<void>::failure(core::Error{code, std::move(message)});
}
} // namespace

core::Result<void> MeshRenderer::render(vishwakarma::graphics::IDevice& device,
                                        const geometry::Mesh& mesh,
                                        const RenderParameters& parameters) const {
    auto converted = detail::convertMesh(mesh, parameters.color);
    if (!converted)
        return core::Result<void>::failure(converted.error());

    const auto& stream = converted.value();
    try {
        device.drawTriangles(stream.data(), stream.size() / 7U);
    } catch (const std::bad_alloc&) {
        return failure(
            core::ErrorCode::ResourceExhausted,
            "Vishwakarma failed to allocate resources while submitting terrain geometry.");
    } catch (const std::length_error& error) {
        return failure(core::ErrorCode::UnsupportedOperation,
                       std::string("Vishwakarma cannot submit this mesh size: ") + error.what());
    } catch (const std::logic_error& error) {
        return failure(core::ErrorCode::InvalidState,
                       std::string("Vishwakarma rejected the rendering state: ") + error.what());
    } catch (const std::exception& error) {
        return failure(core::ErrorCode::InternalError,
                       std::string("Vishwakarma triangle submission failed: ") + error.what());
    } catch (...) {
        return failure(core::ErrorCode::InternalError,
                       "Vishwakarma triangle submission failed with an unknown exception.");
    }
    return core::Result<void>::success();
}
} // namespace dharaninirmana::rendering
