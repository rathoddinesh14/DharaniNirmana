#pragma once
#include <cstddef>
namespace dharaninirmana::processing {
struct SmoothingParameters {
    std::size_t radius{1};
    std::size_t iterations{1};
};
} // namespace dharaninirmana::processing
