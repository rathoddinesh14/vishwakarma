#pragma once

#include <vishwakarma/graphics/ShaderProgramReflection.hpp>
#include <vishwakarma/graphics/ShaderSource.hpp>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace vishwakarma::graphics {

/**
 * Backend-independent handle to a linked graphics shader program.
 *
 * The implementation owns the backend resources it needs. A program may
 * therefore outlive the IDevice and Window from which it was created.
 *
 * The graphics context must still be available, and operations must be
 * performed on the context's owning thread. Uniform setters apply to the
 * program currently bound in that context; call bind() first.
 */
class IShaderProgram {
public:
    virtual ~IShaderProgram() = default;

    IShaderProgram(const IShaderProgram&) = delete;
    IShaderProgram& operator=(const IShaderProgram&) = delete;
    IShaderProgram(IShaderProgram&&) = delete;
    IShaderProgram& operator=(IShaderProgram&&) = delete;

    virtual void bind() const = 0;
    virtual void unbind() const = 0;

    /**
     * Rebuilds this program from new shader sources.
     *
     * Implementations should provide the strong exception guarantee: build
     * the replacement first, then commit it only after successful compilation
     * and linking. If rebuilding fails, the existing program remains usable.
     * The replacement is not implicitly bound after a successful reload.
     */
    virtual void reload(const std::vector<ShaderSource>& sources) = 0;

    /// Associates an active GLSL uniform block with an indexed binding point.
    virtual void bindUniformBlock(
        const std::string& blockName, std::uint32_t bindingPoint) const = 0;

    /**
     * Returns diagnostics for the currently linked program.
     *
     * The reference remains valid until a successful reload or destruction.
     * Backends without reflection support may return an empty snapshot.
     */
    [[nodiscard]] virtual const ShaderProgramDiagnostics& diagnostics() const {
        static const ShaderProgramDiagnostics empty{};
        return empty;
    }

    virtual void setUniform(const std::string& name, int value) const = 0;
    virtual void setUniform(const std::string& name, float value) const = 0;
    virtual void setUniform(const std::string& name,
                            const std::array<float, 2>& value) const = 0;
    virtual void setUniform(const std::string& name,
                            const std::array<float, 3>& value) const = 0;
    virtual void setUniform(const std::string& name,
                            const std::array<float, 4>& value) const = 0;

    /// Uploads a column-major 4x4 matrix. transpose is false by default.
    virtual void setUniformMatrix4(const std::string& name,
                                   const std::array<float, 16>& columnMajor,
                                   bool transpose = false) const = 0;

protected:
    IShaderProgram() = default;
};

} // namespace vishwakarma::graphics
