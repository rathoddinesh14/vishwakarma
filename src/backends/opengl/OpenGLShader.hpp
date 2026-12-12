#pragma once

#include "GlLoader.hpp"

#include <vishwakarma/graphics/ShaderSource.hpp>

namespace vishwakarma::graphics::detail {

/// Maps the backend-neutral stage to its OpenGL shader enum.
[[nodiscard]] GLenum toOpenGLShaderType(ShaderStage stage);

/// Owns one successfully compiled OpenGL shader object.
///
/// The OpenGL context must be current when this object is constructed or
/// destroyed. The referenced GL function table must outlive this object.
class OpenGLShader final {
public:
    OpenGLShader(const GLFunctions& gl, const ShaderSource& source);
    ~OpenGLShader() noexcept;

    OpenGLShader(const OpenGLShader&) = delete;
    OpenGLShader& operator=(const OpenGLShader&) = delete;
    OpenGLShader(OpenGLShader&&) = delete;
    OpenGLShader& operator=(OpenGLShader&&) = delete;

    [[nodiscard]] GLuint handle() const noexcept { return m_handle; }
    [[nodiscard]] ShaderStage stage() const noexcept { return m_stage; }

private:
    const GLFunctions* m_gl = nullptr;
    GLuint m_handle = 0;
    ShaderStage m_stage;
};

} // namespace vishwakarma::graphics::detail
