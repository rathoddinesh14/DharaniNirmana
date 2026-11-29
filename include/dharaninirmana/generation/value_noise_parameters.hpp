#pragma once
namespace dharaninirmana::generation {
// Frequency is measured in noise-space units per world-space unit.
// Amplitude scales the resulting [-1, 1] value-noise signal.
struct ValueNoiseParameters {
    double frequency{0.01};
    double amplitude{1.0};
};
} // namespace dharaninirmana::generation
