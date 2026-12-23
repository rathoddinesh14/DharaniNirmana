#include <Raven.h>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <vishwakarma/camera/controller/OrbitController.hpp>
#include <vishwakarma/camera/core/Camera.hpp>
#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>
#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/graphics/Types.hpp>
#include <vishwakarma/platform/Window.hpp>

#include "dharaninirmana/generation/diamond_square_generator.hpp"
#include "dharaninirmana/generation/fault_formation_generator.hpp"
#include "dharaninirmana/generation/value_noise_generator.hpp"
#include "dharaninirmana/geometry/mesh_builder.hpp"
#include "dharaninirmana/processing/smoothing.hpp"
#include "dharaninirmana/terrain/height_field.hpp"
#include "terrain_viewer_support.hpp"

namespace {
using namespace dharaninirmana;

constexpr std::size_t kTerrainSide = 129U; // 2^7 + 1: valid for Diamond-Square.
constexpr float kPi = 3.14159265358979323846F;

const char kLayout[] = R"xml(
<Window Title="DharaniNirmana - Terrain Studio" Width="1440" Height="900">
  <DockArea Name="workspace" Slot.Fill="1">
    <VBox Name="generation.panel" Slot.Title="Generation" Slot.Dock="Left" Slot.DockSize="0.27" Spacing="8" Slot.Padding="12">
      <Label TextSize="18">Terrain generation</Label>
      <Label Opacity="0.7">Choose an algorithm. Changes regenerate the terrain live.</Label>
      <HBox Spacing="6">
        <Button Name="generator.noise">Value Noise</Button>
        <Button Name="generator.diamond">Diamond-Square</Button>
      </HBox>
      <Button Name="generator.fault">Fault Formation</Button>
      <Separator/>
      <Label>Frequency</Label>
      <Slider Name="parameter.frequency"/>
      <Label>Amplitude</Label>
      <Slider Name="parameter.amplitude"/>
      <Label>Roughness</Label>
      <Slider Name="parameter.roughness"/>
      <Label>Initial displacement</Label>
      <Slider Name="parameter.displacement"/>
      <Label>Fault iterations</Label>
      <Slider Name="parameter.iterations"/>
      <Separator/>
      <Label>Grid resolution: 129 × 129</Label>
      <Button Name="action.randomize" Style="Primary">Randomize seed</Button>
      <Button Name="action.regenerate">Regenerate</Button>
      <Label Name="generation.status" Wrap="true" Opacity="0.8">Initializing terrain...</Label>
    </VBox>
    <Viewport Name="terrain.viewport" Slot.Title="Terrain viewport" Slot.Dock="Tab" Slot.DockTo="generation.panel" Realtime="true"/>
    <VBox Name="inspector.panel" Slot.Title="Terrain information" Slot.Dock="Right" Slot.DockSize="0.22" Spacing="8" Slot.Padding="12">
      <Label TextSize="16">Terrain statistics</Label>
      <Label Name="stats.generator">Generator: Value Noise</Label>
      <Label Name="stats.samples">Samples: --</Label>
      <Label Name="stats.range">Elevation range: --</Label>
      <Label Name="stats.mesh">Mesh: --</Label>
      <Separator/>
      <Label Wrap="true" Opacity="0.7">The terrain is automatically framed in the viewport. The native child viewport stays aligned with this dock panel.</Label>
    </VBox>
  </DockArea>
</Window>
)xml";

enum class GeneratorKind { ValueNoise, DiamondSquare, FaultFormation };

struct EditorState {
    Rid window{R_INVALID_ID};
    Rid viewport{R_INVALID_ID};
    Rid status{R_INVALID_ID};
    Rid generatorLabel{R_INVALID_ID};
    Rid samplesLabel{R_INVALID_ID};
    Rid rangeLabel{R_INVALID_ID};
    Rid meshLabel{R_INVALID_ID};
    Rid frequency{R_INVALID_ID};
    Rid amplitude{R_INVALID_ID};
    Rid roughness{R_INVALID_ID};
    Rid displacement{R_INVALID_ID};
    Rid iterations{R_INVALID_ID};

    GeneratorKind generator{GeneratorKind::ValueNoise};
    std::uint64_t seed{20261213U};
    std::unique_ptr<vishwakarma::platform::Window> viewportWindow;
    std::unique_ptr<vishwakarma::graphics::IDevice> device;
    vishwakarma::camera::Camera camera;
    vishwakarma::camera::OrbitController orbit{{0.0F, 0.0F, 0.0F}, 100.0F};
    vishwakarma::camera::PerspectiveProjection projection{60.0F * kPi / 180.0F, 1.0F, 0.1F,
                                                          10000.0F};
    std::vector<float> vertexStream;
    int viewportWidth{0};
    int viewportHeight{0};
    bool ready{false};
};

EditorState g;

void setStatus(const std::string& message) {
    if (g.status != R_INVALID_ID)
        Rlabel_set_text(g.status, message.c_str());
}

void updateStatistics(const terrain::HeightField& field, const geometry::Mesh& mesh,
                      const std::string& generatorName) {
    const auto heights = field.heights();
    double minimum = heights.front();
    double maximum = minimum;
    for (const double height : heights) {
        minimum = std::min(minimum, height);
        maximum = std::max(maximum, height);
    }
    Rlabel_set_text(g.generatorLabel, ("Generator: " + generatorName).c_str());
    Rlabel_set_text(g.samplesLabel, ("Samples: " + std::to_string(field.sampleCount())).c_str());
    Rlabel_set_text(
        g.rangeLabel,
        ("Elevation range: " + std::to_string(minimum) + " to " + std::to_string(maximum)).c_str());
    Rlabel_set_text(g.meshLabel, ("Mesh: " + std::to_string(mesh.vertexCount()) + " vertices, " +
                                  std::to_string(mesh.triangleCount()) + " triangles")
                                     .c_str());
}

void fitCamera(const geometry::Mesh& mesh) {
    const auto vertices = mesh.vertices();
    if (vertices.empty())
        return;
    float minX = static_cast<float>(vertices.front().position.x);
    float maxX = minX;
    float minY = static_cast<float>(vertices.front().position.y);
    float maxY = minY;
    float minZ = static_cast<float>(vertices.front().position.z);
    float maxZ = minZ;
    for (const auto& vertex : vertices) {
        minX = std::min(minX, static_cast<float>(vertex.position.x));
        maxX = std::max(maxX, static_cast<float>(vertex.position.x));
        minY = std::min(minY, static_cast<float>(vertex.position.y));
        maxY = std::max(maxY, static_cast<float>(vertex.position.y));
        minZ = std::min(minZ, static_cast<float>(vertex.position.z));
        maxZ = std::max(maxZ, static_cast<float>(vertex.position.z));
    }
    const vishwakarma::camera::Camera::Vec3 target{(minX + maxX) * 0.5F, (minY + maxY) * 0.5F,
                                                   (minZ + maxZ) * 0.5F};
    const float extent = std::max({maxX - minX, maxY - minY, maxZ - minZ, 1.0F});
    const float distance = extent * 1.9F;
    g.orbit.set_target(target);
    g.orbit.set_distance_limits(std::max(0.1F, extent * 0.02F), extent * 40.0F);
    g.orbit.set_distance(distance);
    g.orbit.set_yaw(0.0F);
    g.orbit.set_pitch(0.62F);
    g.orbit.apply(g.camera);
    g.projection = vishwakarma::camera::PerspectiveProjection{
        60.0F * kPi / 180.0F,
        static_cast<float>(std::max(g.viewportWidth, 1)) /
            static_cast<float>(std::max(g.viewportHeight, 1)),
        std::max(0.01F, extent * 0.001F), extent * 60.0F};
}

bool generateTerrain() {
    generation::GenerationParameters request;
    request.width = kTerrainSide;
    request.depth = kTerrainSide;
    request.spacingX = 1.0;
    request.spacingZ = 1.0;
    request.origin = terrain::TerrainOrigin{-static_cast<double>(kTerrainSide - 1U) * 0.5,
                                            -static_cast<double>(kTerrainSide - 1U) * 0.5};
    request.seed = g.seed;

    const double frequency = Rslider_get_value(g.frequency);
    const double amplitude = Rslider_get_value(g.amplitude);
    const double roughness = Rslider_get_value(g.roughness);
    const double displacement = Rslider_get_value(g.displacement);
    const auto iterations =
        static_cast<std::size_t>(std::max(1.0F, Rslider_get_value(g.iterations)));

    core::Result<terrain::HeightField> generated = [&]() {
        switch (g.generator) {
        case GeneratorKind::ValueNoise: {
            auto generator = generation::ValueNoiseGenerator::create(
                generation::ValueNoiseParameters{frequency, amplitude});
            if (!generator)
                return core::Result<terrain::HeightField>::failure(generator.error());
            return generator.value().generate(request);
        }
        case GeneratorKind::DiamondSquare: {
            auto generator = generation::DiamondSquareGenerator::create(
                generation::DiamondSquareParameters{roughness, displacement});
            if (!generator)
                return core::Result<terrain::HeightField>::failure(generator.error());
            return generator.value().generate(request);
        }
        case GeneratorKind::FaultFormation: {
            auto generator = generation::FaultFormationGenerator::create(
                generation::FaultFormationParameters{iterations, displacement, 0.995});
            if (!generator)
                return core::Result<terrain::HeightField>::failure(generator.error());
            return generator.value().generate(request);
        }
        }
        return core::Result<terrain::HeightField>::failure(
            core::Error{core::ErrorCode::InvalidArgument, "Unknown generator"});
    }();

    if (!generated) {
        setStatus("Generation failed: " + generated.error().message());
        return false;
    }

    auto mesh = geometry::MeshBuilder::build(generated.value());
    if (!mesh) {
        setStatus("Mesh construction failed: " + mesh.error().message());
        return false;
    }

    try {
        g.vertexStream = terrain_viewer::makeTerrainVertexStream(mesh.value());
    } catch (const std::exception& error) {
        setStatus(std::string("Vertex conversion failed: ") + error.what());
        return false;
    }

    const char* name = g.generator == GeneratorKind::ValueNoise      ? "Value Noise"
                       : g.generator == GeneratorKind::DiamondSquare ? "Diamond-Square"
                                                                     : "Fault Formation";
    updateStatistics(generated.value(), mesh.value(), name);
    fitCamera(mesh.value());
    setStatus("Generated " + std::to_string(generated.value().sampleCount()) + " samples (seed " +
              std::to_string(g.seed) + ").");
    return true;
}

void renderViewport(double, void*) {
    if (!g.ready || !g.device || !g.viewportWindow)
        return;
    int width = 0;
    int height = 0;
    Rviewport_get_pixel_size(g.viewport, &width, &height);
    if (width <= 0 || height <= 0)
        return;
    if (width != g.viewportWidth || height != g.viewportHeight) {
        g.viewportWidth = width;
        g.viewportHeight = height;
        g.viewportWindow->setSize(width, height);
        g.device->resize(width, height);
        g.projection.set_aspect_ratio(static_cast<float>(width) / static_cast<float>(height));
    }
    g.orbit.apply(g.camera);
    const auto viewProjection = g.projection.projection_matrix() * g.camera.view_matrix();
    g.device->setViewProjectionMatrix(viewProjection);
    g.device->beginFrame(vishwakarma::graphics::Color{0.055F, 0.065F, 0.085F, 1.0F});
    if (!g.vertexStream.empty()) {
        g.device->drawTriangles(g.vertexStream.data(), g.vertexStream.size() / 7U);
    }
    g.device->endFrame();
    g.viewportWindow->swapBuffers();
    g.viewportWindow->pollEvents();
}

void chooseNoise(Rid, void*) {
    g.generator = GeneratorKind::ValueNoise;
    generateTerrain();
}
void chooseDiamond(Rid, void*) {
    g.generator = GeneratorKind::DiamondSquare;
    generateTerrain();
}
void chooseFault(Rid, void*) {
    g.generator = GeneratorKind::FaultFormation;
    generateTerrain();
}
void regenerate(Rid, void*) {
    generateTerrain();
}
void randomizeSeed(Rid, void*) {
    ++g.seed;
    generateTerrain();
}
void parameterChanged(Rid, float, void*) {
    generateTerrain();
}

bool initializeViewport() {
    Rviewport_set_native(g.viewport, R_TRUE);
    RNativeWindow native{};
    if (!Rviewport_get_native_handle(g.viewport, &native)) {
        setStatus("Raven could not create the native viewport window.");
        return false;
    }
    if (native.system != R_WINDOW_SYSTEM_X11) {
        setStatus("This native-child bridge currently supports Raven's X11 platform.");
        return false;
    }
    int width = 960;
    int height = 640;
    Rviewport_get_pixel_size(g.viewport, &width, &height);
    vishwakarma::platform::WindowDesc desc;
    desc.width = std::max(width, 640);
    desc.height = std::max(height, 480);
    desc.title = "DharaniNirmana terrain viewport";
    desc.resizable = false;
    desc.decorated = false;
    desc.depthBits = 24;
    try {
        g.viewportWindow = std::make_unique<vishwakarma::platform::Window>(desc);
        g.viewportWindow->setNativeParent(native.window);
        g.device = vishwakarma::graphics::createDevice(vishwakarma::graphics::Backend::OpenGL,
                                                       *g.viewportWindow);
        vishwakarma::graphics::DepthState depth;
        depth.testEnabled = true;
        depth.writeEnabled = true;
        depth.compareOp = vishwakarma::graphics::DepthCompareOp::Less;
        g.device->setDepthState(depth);
        g.viewportWidth = desc.width;
        g.viewportHeight = desc.height;
        g.device->resize(desc.width, desc.height);
        g.ready = true;
        return true;
    } catch (const std::exception& error) {
        setStatus(std::string("Viewport initialization failed: ") + error.what());
        g.device.reset();
        g.viewportWindow.reset();
        return false;
    }
}

void bindControls() {
    g.viewport = Rwidget_find(g.window, "terrain.viewport");
    g.status = Rwidget_find(g.window, "generation.status");
    g.generatorLabel = Rwidget_find(g.window, "stats.generator");
    g.samplesLabel = Rwidget_find(g.window, "stats.samples");
    g.rangeLabel = Rwidget_find(g.window, "stats.range");
    g.meshLabel = Rwidget_find(g.window, "stats.mesh");
    g.frequency = Rwidget_find(g.window, "parameter.frequency");
    g.amplitude = Rwidget_find(g.window, "parameter.amplitude");
    g.roughness = Rwidget_find(g.window, "parameter.roughness");
    g.displacement = Rwidget_find(g.window, "parameter.displacement");
    g.iterations = Rwidget_find(g.window, "parameter.iterations");

    const Rid noise = Rwidget_find(g.window, "generator.noise");
    const Rid diamond = Rwidget_find(g.window, "generator.diamond");
    const Rid fault = Rwidget_find(g.window, "generator.fault");
    const Rid randomize = Rwidget_find(g.window, "action.randomize");
    const Rid regenerateButton = Rwidget_find(g.window, "action.regenerate");
    Rbutton_set_clicked_callback(noise, chooseNoise, nullptr);
    Rbutton_set_clicked_callback(diamond, chooseDiamond, nullptr);
    Rbutton_set_clicked_callback(fault, chooseFault, nullptr);
    Rbutton_set_clicked_callback(randomize, randomizeSeed, nullptr);
    Rbutton_set_clicked_callback(regenerateButton, regenerate, nullptr);

    Rslider_set_range(g.frequency, 0.002F, 0.08F);
    Rslider_set_step(g.frequency, 0.001F);
    Rslider_set_value(g.frequency, 0.018F);
    Rslider_set_range(g.amplitude, 1.0F, 80.0F);
    Rslider_set_step(g.amplitude, 1.0F);
    Rslider_set_value(g.amplitude, 18.0F);
    Rslider_set_range(g.roughness, 0.1F, 0.95F);
    Rslider_set_step(g.roughness, 0.01F);
    Rslider_set_value(g.roughness, 0.55F);
    Rslider_set_range(g.displacement, 1.0F, 40.0F);
    Rslider_set_step(g.displacement, 0.5F);
    Rslider_set_value(g.displacement, 18.0F);
    Rslider_set_range(g.iterations, 32.0F, 2048.0F);
    Rslider_set_step(g.iterations, 32.0F);
    Rslider_set_value(g.iterations, 512.0F);

    Rslider_set_changed_callback(g.frequency, parameterChanged, nullptr);
    Rslider_set_changed_callback(g.amplitude, parameterChanged, nullptr);
    Rslider_set_changed_callback(g.roughness, parameterChanged, nullptr);
    Rslider_set_changed_callback(g.displacement, parameterChanged, nullptr);
    Rslider_set_changed_callback(g.iterations, parameterChanged, nullptr);
}

} // namespace

int main() {
    if (!Rinit(R_BACKEND_VULKAN)) {
        const char* detail = nullptr;
        RSeverity severity{};
        const auto error = Rerror_get_last(&detail, &severity);
        std::cerr << "Raven initialization failed: " << Rerror_to_string(error) << " - "
                  << (detail ? detail : "no detail") << '\n';
        return 1;
    }

    g.window = Rwindow_create_from_xml(kLayout, sizeof(kLayout) - 1U);
    if (g.window == R_INVALID_ID) {
        const char* detail = nullptr;
        RSeverity severity{};
        const auto error = Rerror_get_last(&detail, &severity);
        std::cerr << "Could not create Raven editor window: " << Rerror_to_string(error) << " - "
                  << (detail ? detail : "no detail") << " (" << Rseverity_to_string(severity)
                  << ")\n";
        Rshutdown();
        return 1;
    }

    bindControls();
    if (!initializeViewport()) {
        Rshutdown();
        return 1;
    }

    generateTerrain();
    Rset_frame_callback(renderViewport, nullptr);
    while (Rwait_frame(-1.0)) {}

    Rset_frame_callback(nullptr, nullptr);
    g.ready = false;
    g.device.reset();
    g.viewportWindow.reset();
    const int exitCode = Rget_exit_code();
    Rshutdown();
    return exitCode;
}
