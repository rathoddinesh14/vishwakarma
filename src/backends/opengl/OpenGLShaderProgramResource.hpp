#pragma once

#include <vishwakarma/graphics/IShaderProgram.hpp>
#include <vishwakarma/graphics/ShaderSource.hpp>

#include "OpenGLContextState.hpp"
#include "OpenGLShaderPipeline.hpp"

#include <memory>
#include <vector>

namespace vishwakarma::graphics::detail {

/** OpenGL implementation of the public, backend-independent shader API. */
class OpenGLShaderProgramResource final : public IShaderProgram {
public:
    OpenGLShaderProgramResource(
        std::shared_ptr<OpenGLContextState> context,
        const std::vector<ShaderSource>& sources);
    ~OpenGLShaderProgramResource() noexcept override;

    void bind() const override;
    void unbind() const override;
    void reload(const std::vector<ShaderSource>& sources) override;
    void bindUniformBlock(
        const std::string& blockName, std::uint32_t bindingPoint) const override;
    [[nodiscard]] const ShaderProgramDiagnostics& diagnostics() const override;
    void setUniform(const std::string& name, int value) const override;
    void setUniform(const std::string& name, float value) const override;
    void setUniform(const std::string& name,
                    const std::array<float, 2>& value) const override;
    void setUniform(const std::string& name,
                    const std::array<float, 3>& value) const override;
    void setUniform(const std::string& name,
                    const std::array<float, 4>& value) const override;
    void setUniformMatrix4(const std::string& name,
                           const std::array<float, 16>& columnMajor,
                           bool transpose = false) const override;

    [[nodiscard]] GLuint handle() const noexcept { return m_pipeline->handle(); }

    [[nodiscard]] bool usesContext(
        const std::shared_ptr<OpenGLContextState>& context) const noexcept {
        return m_context == context;
    }

private:
    std::shared_ptr<OpenGLContextState> m_context;
    // Declared after m_context: it is destroyed first, while the GL table
    // and window state are still retained.
    std::unique_ptr<OpenGLShaderPipeline> m_pipeline;
};

} // namespace vishwakarma::graphics::detail
