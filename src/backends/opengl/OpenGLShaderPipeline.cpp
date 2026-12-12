#include "OpenGLShaderPipeline.hpp"

#include <array>
#include <stdexcept>
#include <string>
#include <vector>

namespace vishwakarma::graphics::detail {

void OpenGLShaderPipeline::validateStages(const std::vector<ShaderSource>& sources) {
    if (sources.empty()) {
        throw std::invalid_argument("A shader pipeline requires shader sources");
    }

    std::array<bool, 5> present{false, false, false, false, false};
    for (const auto& source : sources) {
        const auto index = static_cast<std::size_t>(source.stage());
        if (index >= present.size()) {
            throw std::invalid_argument("Shader pipeline contains an invalid shader stage");
        }
        if (present[index]) {
            throw std::invalid_argument(
                "Shader pipeline contains duplicate " +
                std::string(toString(source.stage())) + " shader stages");
        }
        present[index] = true;
    }

    if (!present[static_cast<std::size_t>(ShaderStage::Vertex)]) {
        throw std::invalid_argument("A graphics shader pipeline requires a vertex shader");
    }
    if (!present[static_cast<std::size_t>(ShaderStage::Fragment)]) {
        throw std::invalid_argument("A graphics shader pipeline requires a fragment shader");
    }

    const bool hasTessControl =
        present[static_cast<std::size_t>(ShaderStage::TessellationControl)];
    const bool hasTessEvaluation =
        present[static_cast<std::size_t>(ShaderStage::TessellationEvaluation)];
    if (hasTessControl != hasTessEvaluation) {
        throw std::invalid_argument(
            "Tessellation control and evaluation shaders must be supplied together");
    }
}

OpenGLShaderPipeline::OpenGLShaderPipeline(
    const GLFunctions& gl, const std::vector<ShaderSource>& sources) {
    validateStages(sources);

    m_shaders.reserve(sources.size());
    std::vector<GLuint> handles;
    handles.reserve(sources.size());

    for (const auto& source : sources) {
        auto shader = std::make_unique<OpenGLShader>(gl, source);
        handles.push_back(shader->handle());
        m_shaders.push_back(std::move(shader));
    }

    m_program = std::make_unique<OpenGLShaderProgram>(gl, handles);
}

} // namespace vishwakarma::graphics::detail
