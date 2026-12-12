#include "OpenGLShaderProgramResource.hpp"

#include <stdexcept>
#include <utility>

namespace vishwakarma::graphics::detail {

OpenGLShaderProgramResource::OpenGLShaderProgramResource(
    std::shared_ptr<OpenGLContextState> context,
    const std::vector<ShaderSource>& sources)
    : m_context(std::move(context)) {
    if (!m_context) {
        throw std::invalid_argument("Shader program requires a live OpenGL context state");
    }
    m_context->makeCurrent();
    m_pipeline = std::make_unique<OpenGLShaderPipeline>(m_context->gl, sources);
}

OpenGLShaderProgramResource::~OpenGLShaderProgramResource() noexcept {
    if (!m_pipeline) return;
    try {
        m_context->makeCurrent();
        m_pipeline.reset();
    } catch (...) {
        // Destroying a GL resource without its owning context is unsafe.
        // Match OpenGLDevice's existing strict owner-thread destruction policy.
        std::terminate();
    }
}

void OpenGLShaderProgramResource::bind() const {
    m_context->makeCurrent();
    m_pipeline->bind();
}

void OpenGLShaderProgramResource::unbind() const {
    m_context->makeCurrent();
    m_pipeline->unbind();
}

void OpenGLShaderProgramResource::bindUniformBlock(
    const std::string& blockName, std::uint32_t bindingPoint) const {
    m_context->makeCurrent();
    m_pipeline->bindUniformBlock(blockName, static_cast<GLuint>(bindingPoint));
}

void OpenGLShaderProgramResource::reload(
    const std::vector<ShaderSource>& sources) {
    m_context->makeCurrent();

    // Build the complete replacement while the current pipeline remains live.
    // If compilation or linking throws, replacement construction unwinds and
    // m_pipeline is untouched. swap() is the commit point.
    auto replacement =
        std::make_unique<OpenGLShaderPipeline>(m_context->gl, sources);
    m_pipeline.swap(replacement);

    // 'replacement' now owns the previous pipeline and destroys it here,
    // while the owning OpenGL context is still current.
}

const ShaderProgramDiagnostics& OpenGLShaderProgramResource::diagnostics() const {
    m_context->makeCurrent();
    return m_pipeline->diagnostics();
}

void OpenGLShaderProgramResource::setUniform(const std::string& name, int value) const {
    m_context->makeCurrent();
    m_pipeline->setUniform(name, static_cast<GLint>(value));
}

void OpenGLShaderProgramResource::setUniform(const std::string& name, float value) const {
    m_context->makeCurrent();
    m_pipeline->setUniform(name, static_cast<GLfloat>(value));
}

void OpenGLShaderProgramResource::setUniform(
    const std::string& name, const std::array<float, 2>& value) const {
    m_context->makeCurrent();
    m_pipeline->setUniform(name, value);
}

void OpenGLShaderProgramResource::setUniform(
    const std::string& name, const std::array<float, 3>& value) const {
    m_context->makeCurrent();
    m_pipeline->setUniform(name, value);
}

void OpenGLShaderProgramResource::setUniform(
    const std::string& name, const std::array<float, 4>& value) const {
    m_context->makeCurrent();
    m_pipeline->setUniform(name, value);
}

void OpenGLShaderProgramResource::setUniformMatrix4(
    const std::string& name, const std::array<float, 16>& columnMajor,
    bool transpose) const {
    m_context->makeCurrent();
    m_pipeline->setUniformMatrix4(name, columnMajor, transpose);
}

} // namespace vishwakarma::graphics::detail
