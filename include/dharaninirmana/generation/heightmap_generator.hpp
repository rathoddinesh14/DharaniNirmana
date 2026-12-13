#pragma once

#include <utility>
#include <vector>

#include "dharaninirmana/generation/terrain_generator.hpp"

namespace dharaninirmana::generation {

// Height samples are stored row-major: index = z * width + x.
// Values are transformed as: output = source * verticalScale + verticalOffset.
struct HeightmapData {
    std::size_t width{0};
    std::size_t depth{0};
    std::vector<double> samples;
};

struct HeightmapParameters {
    double verticalScale{1.0};
    double verticalOffset{0.0};
};

class HeightmapGenerator final : public TerrainGenerator {
public:
    [[nodiscard]] static core::Result<HeightmapGenerator>
    create(HeightmapData source, HeightmapParameters parameters = {});

    [[nodiscard]] core::Result<terrain::HeightField>
    generate(const GenerationParameters& request) const override;

    [[nodiscard]] std::string_view name() const noexcept override {
        return "Heightmap";
    }

private:
    HeightmapGenerator(HeightmapData source, HeightmapParameters parameters)
        : source_(std::move(source)), parameters_(parameters) {}

    HeightmapData source_;
    HeightmapParameters parameters_;
};

} // namespace dharaninirmana::generation
