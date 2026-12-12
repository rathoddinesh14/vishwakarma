#pragma once

#include <vishwakarma/graphics/IUniformBuffer.hpp>

#include "OpenGLContextState.hpp"
#include "OpenGLUniformBuffer.hpp"

#include <memory>

namespace vishwakarma::graphics::detail {

/** Public UBO adapter that retains and validates its originating context. */
class OpenGLUniformBufferResource final : public IUniformBuffer {
public:
    OpenGLUniformBufferResource(std::shared_ptr<OpenGLContextState> context,
                                std::size_t byteSize,
                                UniformBufferUsage usage,
                                const void* initialData);
    ~OpenGLUniformBufferResource() noexcept override;

    void bindBase(std::uint32_t bindingPoint) const override;
    void update(std::size_t offset, const void* data,
                std::size_t byteCount) override;
    [[nodiscard]] std::size_t size() const noexcept override;

private:
    std::shared_ptr<OpenGLContextState> m_context;
    std::unique_ptr<OpenGLUniformBuffer> m_buffer;
};

} // namespace vishwakarma::graphics::detail
