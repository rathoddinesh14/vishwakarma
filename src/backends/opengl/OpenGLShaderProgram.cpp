#include "OpenGLShaderProgram.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

namespace vishwakarma::graphics::detail {
namespace {

void validateFunctions(const GLFunctions& gl) {
    if (gl.createProgram == nullptr || gl.attachShader == nullptr ||
        gl.linkProgram == nullptr || gl.getProgramiv == nullptr ||
        gl.getProgramInfoLog == nullptr || gl.deleteProgram == nullptr ||
        gl.useProgram == nullptr) {
        throw std::invalid_argument(
            "OpenGL program linking requires a complete program function table");
    }
}

std::string programInfoLog(const GLFunctions& gl, GLuint program) {
    GLint length = 0;
    gl.getProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    if (length <= 1) {
        return {};
    }

    std::vector<GLchar> buffer(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    gl.getProgramInfoLog(program, length, &written, buffer.data());
    if (written <= 0) {
        return {};
    }
    return std::string(buffer.data(), static_cast<std::size_t>(written));
}

} // namespace

OpenGLShaderProgram::OpenGLShaderProgram(
    const GLFunctions& gl, const std::vector<GLuint>& shaderHandles)
    : m_gl(&gl) {
    validateFunctions(gl);

    if (shaderHandles.empty()) {
        throw std::invalid_argument("An OpenGL program requires at least one shader");
    }

    for (const GLuint shader : shaderHandles) {
        if (shader == 0) {
            throw std::invalid_argument("OpenGL program cannot attach shader handle 0");
        }
        if (std::count(shaderHandles.begin(), shaderHandles.end(), shader) != 1) {
            throw std::invalid_argument("OpenGL program cannot attach the same shader twice");
        }
    }

    m_handle = gl.createProgram();
    if (m_handle == 0) {
        throw std::runtime_error("OpenGL failed to create a program object");
    }

    try {
        for (const GLuint shader : shaderHandles) {
            gl.attachShader(m_handle, shader);
        }

        gl.linkProgram(m_handle);

        GLint linked = 0;
        gl.getProgramiv(m_handle, GL_LINK_STATUS, &linked);
        if (linked == 0) {
            const std::string log = programInfoLog(gl, m_handle);
            throw std::runtime_error(
                "OpenGL shader program linking failed" +
                (log.empty() ? std::string{} : ": " + log));
        }
    } catch (...) {
        gl.deleteProgram(m_handle);
        m_handle = 0;
        throw;
    }
}

OpenGLShaderProgram::~OpenGLShaderProgram() noexcept {
    if (m_handle != 0 && m_gl != nullptr && m_gl->deleteProgram != nullptr) {
        m_gl->deleteProgram(m_handle);
    }
}

void OpenGLShaderProgram::bind() const {
    if (m_handle == 0 || m_gl == nullptr || m_gl->useProgram == nullptr) {
        throw std::logic_error("Cannot bind an invalid OpenGL program");
    }
    m_gl->useProgram(m_handle);
}

void OpenGLShaderProgram::unbind() const {
    if (m_gl == nullptr || m_gl->useProgram == nullptr) {
        throw std::logic_error("Cannot unbind without a valid OpenGL function table");
    }
    m_gl->useProgram(0);
}

} // namespace vishwakarma::graphics::detail
