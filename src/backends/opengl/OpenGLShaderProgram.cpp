#include "OpenGLShaderProgram.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace vishwakarma::graphics::detail {
namespace {

void validateFunctions(const GLFunctions& gl) {
    if (gl.createProgram == nullptr || gl.attachShader == nullptr ||
        gl.linkProgram == nullptr || gl.getProgramiv == nullptr ||
        gl.getProgramInfoLog == nullptr || gl.deleteProgram == nullptr ||
        gl.useProgram == nullptr || gl.getUniformLocation == nullptr ||
        gl.getActiveUniform == nullptr || gl.getActiveAttrib == nullptr ||
        gl.getAttribLocation == nullptr) {
        throw std::invalid_argument(
            "OpenGL program linking and reflection require a complete function table");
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

ShaderDataType classify(GLenum type) {
    switch (type) {
    case GL_FLOAT: return ShaderDataType::Float;
    case GL_FLOAT_VEC2: return ShaderDataType::FloatVec2;
    case GL_FLOAT_VEC3: return ShaderDataType::FloatVec3;
    case GL_FLOAT_VEC4: return ShaderDataType::FloatVec4;
    case GL_INT: return ShaderDataType::Int;
    case GL_INT_VEC2: return ShaderDataType::IntVec2;
    case GL_INT_VEC3: return ShaderDataType::IntVec3;
    case GL_INT_VEC4: return ShaderDataType::IntVec4;
    case GL_UNSIGNED_INT: return ShaderDataType::UInt;
    case GL_UNSIGNED_INT_VEC2: return ShaderDataType::UIntVec2;
    case GL_UNSIGNED_INT_VEC3: return ShaderDataType::UIntVec3;
    case GL_UNSIGNED_INT_VEC4: return ShaderDataType::UIntVec4;
    case GL_BOOL: return ShaderDataType::Bool;
    case GL_BOOL_VEC2: return ShaderDataType::BoolVec2;
    case GL_BOOL_VEC3: return ShaderDataType::BoolVec3;
    case GL_BOOL_VEC4: return ShaderDataType::BoolVec4;
    case GL_FLOAT_MAT2: return ShaderDataType::FloatMat2;
    case GL_FLOAT_MAT3: return ShaderDataType::FloatMat3;
    case GL_FLOAT_MAT4: return ShaderDataType::FloatMat4;
    case GL_FLOAT_MAT2x3: return ShaderDataType::FloatMat2x3;
    case GL_FLOAT_MAT2x4: return ShaderDataType::FloatMat2x4;
    case GL_FLOAT_MAT3x2: return ShaderDataType::FloatMat3x2;
    case GL_FLOAT_MAT3x4: return ShaderDataType::FloatMat3x4;
    case GL_FLOAT_MAT4x2: return ShaderDataType::FloatMat4x2;
    case GL_FLOAT_MAT4x3: return ShaderDataType::FloatMat4x3;
    default: return ShaderDataType::Unknown;
    }
}

bool isSamplerType(GLenum type) {
    return (type >= GL_SAMPLER_1D && type <= GL_SAMPLER_2D_RECT_SHADOW) ||
           (type >= GL_SAMPLER_1D_ARRAY && type <= GL_SAMPLER_CUBE_SHADOW) ||
           (type >= GL_INT_SAMPLER_1D && type <= GL_INT_SAMPLER_BUFFER) ||
           (type >= GL_UNSIGNED_INT_SAMPLER_1D &&
            type <= GL_UNSIGNED_INT_SAMPLER_BUFFER) ||
           (type >= GL_SAMPLER_CUBE_MAP_ARRAY &&
            type <= GL_UNSIGNED_INT_SAMPLER_CUBE_MAP_ARRAY) ||
           (type >= GL_SAMPLER_2D_MULTISAMPLE &&
            type <= GL_UNSIGNED_INT_SAMPLER_2D_MULTISAMPLE_ARRAY);
}

ShaderDataType classifyShaderType(GLenum type) {
    const ShaderDataType classified = classify(type);
    return classified == ShaderDataType::Unknown && isSamplerType(type)
               ? ShaderDataType::Sampler
               : classified;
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
        collectDiagnostics();
    } catch (...) {
        gl.deleteProgram(m_handle);
        m_handle = 0;
        throw;
    }
}

void OpenGLShaderProgram::collectDiagnostics() {
    m_diagnostics = {};
    m_diagnostics.linkLog = programInfoLog(*m_gl, m_handle);

    GLint count = 0;
    GLint maxLength = 0;
    m_gl->getProgramiv(m_handle, GL_ACTIVE_UNIFORMS, &count);
    m_gl->getProgramiv(m_handle, GL_ACTIVE_UNIFORM_MAX_LENGTH, &maxLength);
    if (count > 0 && maxLength > 0) {
        std::vector<GLchar> name(static_cast<std::size_t>(maxLength), '\0');
        for (GLint i = 0; i < count; ++i) {
            GLsizei written = 0;
            GLint size = 1;
            GLenum type = 0;
            m_gl->getActiveUniform(m_handle, static_cast<GLuint>(i), maxLength,
                                   &written, &size, &type, name.data());
            if (written <= 0 || written > maxLength) continue;

            std::string uniformName(name.data(), static_cast<std::size_t>(written));
            const GLint location =
                m_gl->getUniformLocation(m_handle, uniformName.c_str());
            m_uniformLocations.emplace(uniformName, location);
            m_diagnostics.uniforms.push_back(
                {std::move(uniformName), classifyShaderType(type), type, location, size});
        }
    }

    count = 0;
    maxLength = 0;
    m_gl->getProgramiv(m_handle, GL_ACTIVE_ATTRIBUTES, &count);
    m_gl->getProgramiv(m_handle, GL_ACTIVE_ATTRIBUTE_MAX_LENGTH, &maxLength);
    if (count > 0 && maxLength > 0) {
        std::vector<GLchar> name(static_cast<std::size_t>(maxLength), '\0');
        for (GLint i = 0; i < count; ++i) {
            GLsizei written = 0;
            GLint size = 1;
            GLenum type = 0;
            m_gl->getActiveAttrib(m_handle, static_cast<GLuint>(i), maxLength,
                                  &written, &size, &type, name.data());
            if (written <= 0 || written > maxLength) continue;

            std::string attributeName(name.data(), static_cast<std::size_t>(written));
            const GLint location =
                m_gl->getAttribLocation(m_handle, attributeName.c_str());
            m_diagnostics.attributes.push_back(
                {std::move(attributeName), classifyShaderType(type), type, location, size});
        }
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

void OpenGLShaderProgram::bindUniformBlock(
    const std::string& blockName, GLuint bindingPoint) const {
    if (blockName.empty()) {
        throw std::invalid_argument("Uniform block name must not be empty");
    }
    if (m_handle == 0 || m_gl == nullptr ||
        m_gl->getUniformBlockIndex == nullptr ||
        m_gl->uniformBlockBinding == nullptr) {
        throw std::logic_error(
            "Uniform block binding requires a valid program and OpenGL functions");
    }

    const GLuint index = m_gl->getUniformBlockIndex(m_handle, blockName.c_str());
    if (index == GL_INVALID_INDEX) {
        throw std::invalid_argument(
            "Shader program has no active uniform block named: " + blockName);
    }
    m_gl->uniformBlockBinding(m_handle, index, bindingPoint);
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
