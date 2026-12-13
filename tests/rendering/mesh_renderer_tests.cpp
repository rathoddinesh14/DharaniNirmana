#include <cstdlib>
#include <iostream>
#include <new>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include <vishwakarma/graphics/IDevice.hpp>

#include "dharaninirmana/geometry/mesh.hpp"
#include "dharaninirmana/rendering/mesh_renderer.hpp"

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

class RecordingDevice final : public vishwakarma::graphics::IDevice {
public:
    RecordingDevice() = default;
    vishwakarma::graphics::Backend backend() const noexcept override {
        return vishwakarma::graphics::Backend::OpenGL;
    }
    void resize(int, int) override {}
    void beginFrame(const vishwakarma::graphics::Color&) override { ++beginFrameCalls; }
    void setViewProjectionMatrix(const aryabhatta::math::Mat4&) override {}
    void setDepthState(const vishwakarma::graphics::DepthState&) override {}
    std::unique_ptr<vishwakarma::graphics::IShaderProgram>
    createShaderProgram(const std::vector<vishwakarma::graphics::ShaderSource>&) override {
        return nullptr;
    }
    std::unique_ptr<vishwakarma::graphics::IUniformBuffer>
    createUniformBuffer(std::size_t, vishwakarma::graphics::UniformBufferUsage,
                        const void*) override {
        return nullptr;
    }
    std::unique_ptr<vishwakarma::graphics::ITexture2D>
    createTexture2D(int, int, const std::uint8_t*,
                    vishwakarma::graphics::TextureFilter,
                    vishwakarma::graphics::TextureFilter,
                    vishwakarma::graphics::TextureWrap,
                    vishwakarma::graphics::TextureWrap) override {
        return nullptr;
    }
    void drawPoints(const float*, std::size_t) override {}
    void drawPoints(const float*, std::size_t,
                    const vishwakarma::graphics::IShaderProgram&) override {}
    void drawLines(const float*, std::size_t) override {}
    void drawLines(const float*, std::size_t,
                   const vishwakarma::graphics::IShaderProgram&) override {}
    void drawTriangles(const float* data, std::size_t count) override {
        ++drawCalls;
        submitted.assign(data, data + count * 7U);
        if (failureMode == 1)
            throw std::runtime_error("simulated device failure");
        if (failureMode == 2)
            throw std::logic_error("simulated invalid device state");
        if (failureMode == 3)
            throw std::bad_alloc{};
        if (failureMode == 4)
            throw std::length_error("simulated draw size limit");
    }
    void drawTriangles(const float* data, std::size_t count,
                       const vishwakarma::graphics::IShaderProgram&) override {
        drawTriangles(data, count);
    }
    void endFrame() override { ++endFrameCalls; }
    std::string_view name() const noexcept override { return "RecordingDevice"; }
    int drawCalls = 0;
    int beginFrameCalls = 0;
    int endFrameCalls = 0;
    int failureMode = 0;
    std::vector<float> submitted;
};

dharaninirmana::geometry::Mesh makeTriangle() {
    using aryabhatta::math::DVec3;
    using dharaninirmana::geometry::Mesh;
    using dharaninirmana::geometry::Vertex;
    auto mesh = Mesh::create({Vertex{DVec3{0, 0, 0}, DVec3{0, 1, 0}},
                              Vertex{DVec3{1, 0, 0}, DVec3{0, 1, 0}},
                              Vertex{DVec3{0, 0, 1}, DVec3{0, 1, 0}}},
                             {0, 2, 1});
    if (!mesh)
        std::abort();
    return std::move(mesh).value();
}

void testRendererSubmitsWithoutOwningFrameLifecycle() {
    RecordingDevice device;
    const auto mesh = makeTriangle();
    dharaninirmana::rendering::MeshRenderer renderer;
    const auto result = renderer.render(device, mesh);
    check(static_cast<bool>(result), "submit valid mesh through Vishwakarma device");
    check(device.drawCalls == 1 && device.submitted.size() == 21,
          "issue one triangle draw with three expanded vertices");
    check(device.beginFrameCalls == 0 && device.endFrameCalls == 0,
          "leave frame lifecycle entirely to the application");
}

void testRendererRejectsInvalidColorAndPropagatesDeviceFailure() {
    RecordingDevice device;
    const auto mesh = makeTriangle();
    dharaninirmana::rendering::MeshRenderer renderer;
    dharaninirmana::rendering::RenderParameters invalid;
    invalid.color.r = -0.1F;
    auto rejected = renderer.render(device, mesh, invalid);
    check(!rejected && device.drawCalls == 0,
          "reject invalid render parameters before touching the device");
    device.failureMode = 1;
    auto failed = renderer.render(device, mesh);
    check(!failed && failed.error().code() == dharaninirmana::core::ErrorCode::InternalError,
          "translate general device exceptions into Result errors");
    device.failureMode = 2;
    auto invalidState = renderer.render(device, mesh);
    check(!invalidState &&
              invalidState.error().code() == dharaninirmana::core::ErrorCode::InvalidState,
          "translate device logic errors into InvalidState");
    device.failureMode = 3;
    auto exhausted = renderer.render(device, mesh);
    check(!exhausted &&
              exhausted.error().code() == dharaninirmana::core::ErrorCode::ResourceExhausted,
          "translate device allocation failures into ResourceExhausted");
    device.failureMode = 4;
    auto unsupported = renderer.render(device, mesh);
    check(!unsupported &&
              unsupported.error().code() == dharaninirmana::core::ErrorCode::UnsupportedOperation,
          "translate device draw-size limits into UnsupportedOperation");
}
} // namespace

int main() {
    testRendererSubmitsWithoutOwningFrameLifecycle();
    testRendererRejectsInvalidColorAndPropagatesDeviceFailure();
    if (failures != 0) {
        std::cerr << failures << " renderer test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All renderer tests passed.\n";
    return EXIT_SUCCESS;
}
