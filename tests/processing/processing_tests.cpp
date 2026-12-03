#include <cmath>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <vector>

#include "dharaninirmana/processing/normalize.hpp"
#include "dharaninirmana/processing/smoothing.hpp"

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
HeightField field(std::vector<double> values, std::size_t w = 3, std::size_t d = 3) {
    auto r = HeightField::create(w, d, 2.0, 3.0, TerrainOrigin{4.0, -7.0}, std::move(values));
    if (!r)
        std::exit(EXIT_FAILURE);
    return std::move(r).value();
}
void testSmoothing() {
    auto input = field({0, 0, 0, 0, 9, 0, 0, 0, 0});
    auto result = dharaninirmana::processing::smooth(input, {1, 1});
    check(static_cast<bool>(result), "smooth a valid field");
    if (result) {
        check(std::abs(result.value().heights()[4] - 1.0) < 1e-12,
              "box smoothing averages the truncated 3x3 neighborhood");
        check(result.value().origin().x == 4.0 && result.value().spacingZ() == 3.0,
              "smoothing preserves terrain metadata");
        check(input.heights()[4] == 9.0, "smoothing does not mutate input");
    }
    auto identity = dharaninirmana::processing::smooth(input, {0, 1});
    check(identity && identity.value().heights()[4] == 9.0, "zero-radius smoothing is identity");
    check(!dharaninirmana::processing::smooth(input, {1, 0}), "reject zero smoothing iterations");
    auto constant = field(std::vector<double>(9, -12.5));
    auto smoothed = dharaninirmana::processing::smooth(constant, {2, 3});
    bool preserved = static_cast<bool>(smoothed);
    if (smoothed)
        for (double v : smoothed.value().heights())
            preserved &= v == -12.5;
    check(preserved, "smoothing preserves constant fields across iterations");
    auto extremes = field({-1e308, 1e308, -1e308, 1e308, -1e308, 1e308, -1e308, 1e308, -1e308});
    auto stable = dharaninirmana::processing::smooth(extremes, {1, 1});
    check(static_cast<bool>(stable), "stable smoothing handles extreme finite elevations");
    if (stable)
        for (double v : stable.value().heights())
            check(std::isfinite(v), "extreme smoothing output remains finite");
}
void testNormalization() {
    auto input = field({-10, -5, 0, 5, 10, 2, 3, 4, 8});
    auto result = dharaninirmana::processing::normalize(input, {-1.0, 1.0});
    check(static_cast<bool>(result), "normalize valid terrain");
    if (result) {
        check(result.value().heights()[0] == -1.0, "normalization maps minimum to target minimum");
        check(result.value().heights()[4] == 1.0, "normalization maps maximum to target maximum");
        check(result.value().origin().z == -7.0, "normalization preserves terrain origin");
    }
    auto constant = field(std::vector<double>(9, 5.0));
    auto flat = dharaninirmana::processing::normalize(constant, {2.0, 8.0});
    bool mapped = static_cast<bool>(flat);
    if (flat)
        for (double v : flat.value().heights())
            mapped &= v == 2.0;
    check(mapped, "constant field maps to target minimum");
    auto extremes = field({-std::numeric_limits<double>::max(), std::numeric_limits<double>::max(),
                           0, 1, -1, 2, 3, 4, 5});
    auto stable = dharaninirmana::processing::normalize(extremes, {-2.0, 3.0});
    check(static_cast<bool>(stable), "normalize opposite-sign extreme finite elevations safely");
    if (stable)
        for (double v : stable.value().heights())
            check(std::isfinite(v) && v >= -2.0 && v <= 3.0,
                  "normalized output stays within target range");
    check(!dharaninirmana::processing::normalize(input, {2.0, 1.0}),
          "reject reversed target range");
    check(!dharaninirmana::processing::normalize(input,
                                                 {0.0, std::numeric_limits<double>::infinity()}),
          "reject non-finite target bound");
}
} // namespace
int main() {
    testSmoothing();
    testNormalization();
    if (failures) {
        std::cerr << failures << " processing test(s) failed\n";
        return EXIT_FAILURE;
    }
    std::cout << "All Processing tests passed.\n";
    return EXIT_SUCCESS;
}
