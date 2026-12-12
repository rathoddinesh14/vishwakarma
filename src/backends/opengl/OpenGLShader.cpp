#include "OpenGLShader.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace vishwakarma::graphics::detail {
namespace {

[[nodiscard]] std::string shaderInfoLog(const GLFunctions& gl, GLuint shader) {
    GLint length = 0;
    gl.getShaderiv(shader, GL_INFO_LOG_LENGTH, &length);

    if (length <= 1) {
        return {};
    }

    std::vector<GLchar> buffer(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    gl.getShaderInfoLog(shader, length, &written, buffer.data());

    if (written <= 0) {
        return {};
    }
    return std::string(buffer.data(), static_cast<std::size_t>(written));
}

void validateFunctions(const GLFunctions& gl) {
    if (gl.createShader == nullptr || gl.shaderSource == nullptr ||
        gl.compileShader == nullptr || gl.getShaderiv == nullptr ||
        gl.getShaderInfoLog == nullptr || gl.deleteShader == nullptr) {
        throw std::invalid_argument(
            "OpenGL shader compilation requires a complete shader function table");
    }
}

} // namespace

GLenum toOpenGLShaderType(ShaderStage stage) {
    switch (stage) {
    case ShaderStage::Vertex: return GL_VERTEX_SHADER;
    case ShaderStage::TessellationControl: return GL_TESS_CONTROL_SHADER;
    case ShaderStage::TessellationEvaluation: return GL_TESS_EVALUATION_SHADER;
    case ShaderStage::Geometry: return GL_GEOMETRY_SHADER;
    case ShaderStage::Fragment: return GL_FRAGMENT_SHADER;
    }
    throw std::invalid_argument("Unsupported shader stage");
}

OpenGLShader::OpenGLShader(const GLFunctions& gl, const ShaderSource& source)
    : m_gl(&gl), m_stage(source.stage()) {
    validateFunctions(gl);

    const GLenum type = toOpenGLShaderType(source.stage());
    const GLuint shader = gl.createShader(type);
    if (shader == 0) {
        throw std::runtime_error("OpenGL failed to create a shader object");
    }

    const GLchar* text = source.source().c_str();
    gl.shaderSource(shader, 1, &text, nullptr);
    gl.compileShader(shader);

    GLint compiled = 0;
    gl.getShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == 0) {
        const std::string log = shaderInfoLog(gl, shader);
        gl.deleteShader(shader);
        throw std::runtime_error(
            "OpenGL " + std::string(toString(source.stage())) +
            " shader compilation failed" +
            (log.empty() ? std::string{} : ": " + log));
    }

    m_handle = shader;
}

OpenGLShader::~OpenGLShader() noexcept {
    if (m_handle != 0 && m_gl != nullptr && m_gl->deleteShader != nullptr) {
        m_gl->deleteShader(m_handle);
    }
}

} // namespace vishwakarma::graphics::detail
