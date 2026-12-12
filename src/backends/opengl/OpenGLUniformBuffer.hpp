#pragma once

#include "GlLoader.hpp"
#include <vishwakarma/graphics/IUniformBuffer.hpp>

namespace vishwakarma::graphics::detail {

/** Low-level OpenGL UBO owner. Requires a current context for all operations. */
class OpenGLUniformBuffer final {
public:
    OpenGLUniformBuffer(const GLFunctions& gl, std::size_t byteSize,
                        UniformBufferUsage usage, const void* initialData);
    ~OpenGLUniformBuffer() noexcept;

    OpenGLUniformBuffer(const OpenGLUniformBuffer&) = delete;
    OpenGLUniformBuffer& operator=(const OpenGLUniformBuffer&) = delete;
    OpenGLUniformBuffer(OpenGLUniformBuffer&&) = delete;
    OpenGLUniformBuffer& operator=(OpenGLUniformBuffer&&) = delete;

    void bindBase(std::uint32_t bindingPoint) const;
    void update(std::size_t offset, const void* data, std::size_t byteCount);
    [[nodiscard]] std::size_t size() const noexcept { return m_byteSize; }
    [[nodiscard]] GLuint handle() const noexcept { return m_handle; }

private:
    const GLFunctions* m_gl = nullptr;
    GLuint m_handle = 0;
    std::size_t m_byteSize = 0;
};

} // namespace vishwakarma::graphics::detail
