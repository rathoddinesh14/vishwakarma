#pragma once

#include "GlLoader.hpp"
#include <vishwakarma/graphics/ShaderProgramReflection.hpp>

#include <array>
#include <string>
#include <unordered_map>
#include <vector>

namespace vishwakarma::graphics::detail {

/// Owns a linked OpenGL program and provides typed uniform updates.
///
/// A valid OpenGL context must be current during construction, bind/unbind,
/// uniform updates, and destruction. The GL function table must outlive this
/// object. Uniform setters are intended to be called after bind().
class OpenGLShaderProgram final {
public:
    OpenGLShaderProgram(const GLFunctions& gl, const std::vector<GLuint>& shaderHandles);
    ~OpenGLShaderProgram() noexcept;

    OpenGLShaderProgram(const OpenGLShaderProgram&) = delete;
    OpenGLShaderProgram& operator=(const OpenGLShaderProgram&) = delete;
    OpenGLShaderProgram(OpenGLShaderProgram&&) = delete;
    OpenGLShaderProgram& operator=(OpenGLShaderProgram&&) = delete;

    [[nodiscard]] GLuint handle() const noexcept { return m_handle; }
    [[nodiscard]] const ShaderProgramDiagnostics& diagnostics() const noexcept {
        return m_diagnostics;
    }

    void bind() const;
    void unbind() const;
    void bindUniformBlock(const std::string& blockName, GLuint bindingPoint) const;

    /// Returns a cached uniform location; -1 means the uniform is inactive or absent.
    [[nodiscard]] GLint uniformLocation(const std::string& name) const;

    /// Updates a uniform by name. Missing/inactive uniforms are harmless no-ops.
    void setUniform(const std::string& name, GLint value) const;
    void setUniform(const std::string& name, GLfloat value) const;
    void setUniform(const std::string& name, const std::array<GLfloat, 2>& value) const;
    void setUniform(const std::string& name, const std::array<GLfloat, 3>& value) const;
    void setUniform(const std::string& name, const std::array<GLfloat, 4>& value) const;
    void setUniformMatrix4(const std::string& name,
                           const std::array<GLfloat, 16>& columnMajor,
                           bool transpose = false) const;

private:
    void requireUniformFunction(bool available, const char* functionName) const;
    void collectDiagnostics();

    const GLFunctions* m_gl = nullptr;
    GLuint m_handle = 0;
    mutable std::unordered_map<std::string, GLint> m_uniformLocations;
    ShaderProgramDiagnostics m_diagnostics;
};

} // namespace vishwakarma::graphics::detail
