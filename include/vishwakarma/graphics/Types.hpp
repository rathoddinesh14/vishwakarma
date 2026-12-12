#pragma once

#include <array>
#include <cstdint>

namespace vishwakarma::graphics {

enum class Backend : std::uint8_t { OpenGL = 0 };

/// Linear RGBA clear color with components in [0, 1].
using Color = std::array<float, 4>;

/// OpenGL-independent depth comparison operation.
enum class DepthCompareOp : std::uint8_t {
    Never,
    Less,
    Equal,
    LessEqual,
    Greater,
    NotEqual,
    GreaterEqual,
    Always
};

/// Depth testing and depth-buffer write configuration.
struct DepthState {
    bool testEnabled = true;
    bool writeEnabled = true;
    DepthCompareOp compareOp = DepthCompareOp::Less;
};

} // namespace vishwakarma::graphics
