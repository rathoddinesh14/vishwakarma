#pragma once

#include <vishwakarma/graphics/ShaderStage.hpp>

#include <stdexcept>
#include <string>
#include <utility>

namespace vishwakarma::graphics {

/// Owns source text and its programmable graphics-pipeline stage.
///
/// This is a backend-independent value type. It deliberately does not compile
/// or retain a GPU object; compilation is handled by the shader backend layer.
class ShaderSource {
public:
    ShaderSource(ShaderStage stage, std::string source)
        : m_stage(stage), m_source(std::move(source)) {
        if (m_source.find_first_not_of(" \t\n\r") == std::string::npos) {
            throw std::invalid_argument("Shader source must not be empty or whitespace-only");
        }
    }

    [[nodiscard]] ShaderStage stage() const noexcept { return m_stage; }
    [[nodiscard]] const std::string& source() const noexcept { return m_source; }

private:
    ShaderStage m_stage;
    std::string m_source;
};

} // namespace vishwakarma::graphics
