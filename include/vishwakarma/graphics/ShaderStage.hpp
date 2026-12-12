#pragma once

#include <cstdint>
#include <string_view>

namespace vishwakarma::graphics {

/// Programmable graphics-pipeline stages supported by Vishwakarma.
enum class ShaderStage : std::uint8_t {
    Vertex,
    TessellationControl,
    TessellationEvaluation,
    Geometry,
    Fragment
};

/// Returns a stable human-readable name for a shader stage.
[[nodiscard]] constexpr std::string_view toString(ShaderStage stage) noexcept {
    switch (stage) {
    case ShaderStage::Vertex: return "vertex";
    case ShaderStage::TessellationControl: return "tessellation control";
    case ShaderStage::TessellationEvaluation: return "tessellation evaluation";
    case ShaderStage::Geometry: return "geometry";
    case ShaderStage::Fragment: return "fragment";
    }
    return "unknown";
}

} // namespace vishwakarma::graphics
