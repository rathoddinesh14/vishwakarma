#pragma once

#include "OpenGLShader.hpp"
#include "OpenGLShaderProgram.hpp"

#include <memory>
#include <vector>

namespace vishwakarma::graphics::detail {

/// Compiles a graphics-stage set and links it into one OpenGL program.
///
/// Required stages: vertex and fragment.
/// Optional stages: geometry and the tessellation-control/evaluation pair.
/// Tessellation stages must either both be present or both be absent.
///
/// The OpenGL context must remain current for construction, bind/unbind and
/// destruction. The GL function table must outlive this pipeline.
class OpenGLShaderPipeline final {
public:
    OpenGLShaderPipeline(const GLFunctions& gl,
                         const std::vector<ShaderSource>& sources);
    ~OpenGLShaderPipeline() = default;

    OpenGLShaderPipeline(const OpenGLShaderPipeline&) = delete;
    OpenGLShaderPipeline& operator=(const OpenGLShaderPipeline&) = delete;
    OpenGLShaderPipeline(OpenGLShaderPipeline&&) = delete;
    OpenGLShaderPipeline& operator=(OpenGLShaderPipeline&&) = delete;

    [[nodiscard]] GLuint handle() const noexcept { return m_program->handle(); }
    void bind() const { m_program->bind(); }
    void unbind() const { m_program->unbind(); }

private:
    static void validateStages(const std::vector<ShaderSource>& sources);

    // Declaration order matters: reverse destruction destroys the program
    // before shader objects, as required for straightforward ownership.
    std::vector<std::unique_ptr<OpenGLShader>> m_shaders;
    std::unique_ptr<OpenGLShaderProgram> m_program;
};

} // namespace vishwakarma::graphics::detail
