#pragma once

#include <array>
#include <string>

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
