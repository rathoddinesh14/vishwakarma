#pragma once

#include "OpenGLShader.hpp"
#include "OpenGLShaderProgram.hpp"

#include <array>
#include <memory>
#include <string>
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
    [[nodiscard]] const ShaderProgramDiagnostics& diagnostics() const noexcept {
        return m_program->diagnostics();
    }
    void bindUniformBlock(const std::string& blockName, GLuint bindingPoint) const {
        m_program->bindUniformBlock(blockName, bindingPoint);
    }
    void bind() const { m_program->bind(); }
    void unbind() const { m_program->unbind(); }
    void setUniform(const std::string& name, GLint value) const {
        m_program->setUniform(name, value);
    }
    void setUniform(const std::string& name, GLfloat value) const {
        m_program->setUniform(name, value);
    }
    void setUniform(const std::string& name,
                    const std::array<GLfloat, 2>& value) const {
        m_program->setUniform(name, value);
    }
    void setUniform(const std::string& name,
                    const std::array<GLfloat, 3>& value) const {
        m_program->setUniform(name, value);
    }
    void setUniform(const std::string& name,
                    const std::array<GLfloat, 4>& value) const {
        m_program->setUniform(name, value);
    }
    void setUniformMatrix4(const std::string& name,
                           const std::array<GLfloat, 16>& value,
                           bool transpose = false) const {
        m_program->setUniformMatrix4(name, value, transpose);
    }

private:
    static void validateStages(const std::vector<ShaderSource>& sources);

    // Declaration order matters: reverse destruction destroys the program
    // before shader objects, as required for straightforward ownership.
    std::vector<std::unique_ptr<OpenGLShader>> m_shaders;
    std::unique_ptr<OpenGLShaderProgram> m_program;
};

} // namespace vishwakarma::graphics::detail
