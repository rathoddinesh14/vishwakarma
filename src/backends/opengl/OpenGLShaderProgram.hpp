#pragma once

#include "GlLoader.hpp"

#include <vector>

namespace vishwakarma::graphics::detail {

/// Owns a linked OpenGL program.
///
/// A valid OpenGL context must be current during construction, bind/unbind,
/// and destruction. The GL function table must outlive this object.
class OpenGLShaderProgram final {
public:
    OpenGLShaderProgram(const GLFunctions& gl, const std::vector<GLuint>& shaderHandles);
    ~OpenGLShaderProgram() noexcept;

    OpenGLShaderProgram(const OpenGLShaderProgram&) = delete;
    OpenGLShaderProgram& operator=(const OpenGLShaderProgram&) = delete;
    OpenGLShaderProgram(OpenGLShaderProgram&&) = delete;
    OpenGLShaderProgram& operator=(OpenGLShaderProgram&&) = delete;

    [[nodiscard]] GLuint handle() const noexcept { return m_handle; }

    /// Makes this program current.
    void bind() const;

    /// Restores the fixed-function/no-program state (program 0).
    void unbind() const;

private:
    const GLFunctions* m_gl = nullptr;
    GLuint m_handle = 0;
};

} // namespace vishwakarma::graphics::detail
