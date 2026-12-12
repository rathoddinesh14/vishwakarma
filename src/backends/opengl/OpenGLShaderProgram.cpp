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
    if (length <= 1) return {};

    std::vector<GLchar> buffer(static_cast<std::size_t>(length), '\0');
    GLsizei written = 0;
    gl.getProgramInfoLog(program, length, &written, buffer.data());
    if (written <= 0) return {};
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
        for (const GLuint shader : shaderHandles) gl.attachShader(m_handle, shader);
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

GLint OpenGLShaderProgram::uniformLocation(const std::string& name) const {
    if (name.empty()) {
        throw std::invalid_argument("Uniform name must not be empty");
    }
    if (m_handle == 0 || m_gl == nullptr || m_gl->getUniformLocation == nullptr) {
        throw std::logic_error("Uniform lookup requires a valid program and GL function");
    }

    const auto found = m_uniformLocations.find(name);
    if (found != m_uniformLocations.end()) return found->second;

    const GLint location = m_gl->getUniformLocation(m_handle, name.c_str());
    m_uniformLocations.emplace(name, location);
    return location;
}

void OpenGLShaderProgram::requireUniformFunction(
    bool available, const char* functionName) const {
    if (!available) {
        throw std::logic_error(std::string("OpenGL uniform update requires ") +
                               functionName);
    }
}

void OpenGLShaderProgram::setUniform(const std::string& name, GLint value) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniform1i != nullptr), "glUniform1i");
    m_gl->uniform1i(location, value);
}

void OpenGLShaderProgram::setUniform(const std::string& name, GLfloat value) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniform1f != nullptr), "glUniform1f");
    m_gl->uniform1f(location, value);
}

void OpenGLShaderProgram::setUniform(
    const std::string& name, const std::array<GLfloat, 2>& value) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniform2fv != nullptr), "glUniform2fv");
    m_gl->uniform2fv(location, 1, value.data());
}

void OpenGLShaderProgram::setUniform(
    const std::string& name, const std::array<GLfloat, 3>& value) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniform3fv != nullptr), "glUniform3fv");
    m_gl->uniform3fv(location, 1, value.data());
}

void OpenGLShaderProgram::setUniform(
    const std::string& name, const std::array<GLfloat, 4>& value) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniform4fv != nullptr), "glUniform4fv");
    m_gl->uniform4fv(location, 1, value.data());
}

void OpenGLShaderProgram::setUniformMatrix4(
    const std::string& name, const std::array<GLfloat, 16>& columnMajor,
    bool transpose) const {
    const GLint location = uniformLocation(name);
    if (location < 0) return;
    requireUniformFunction((m_gl->uniformMatrix4fv != nullptr),
                           "glUniformMatrix4fv");
    m_gl->uniformMatrix4fv(location, 1, transpose ? GL_TRUE : GL_FALSE,
                           columnMajor.data());
}

} // namespace vishwakarma::graphics::detail
