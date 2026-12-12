#include "OpenGLShaderPipeline.hpp"

#include <vishwakarma/graphics/ShaderValidation.hpp>

#include <stdexcept>
#include <vector>

namespace vishwakarma::graphics::detail {

void OpenGLShaderPipeline::validateStages(const std::vector<ShaderSource>& sources) {
    const auto issues = validateShaderSources(sources);
    if (!issues.empty()) {
        throw std::invalid_argument(issues.front().message);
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
