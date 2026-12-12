#pragma once

#include <cstddef>
#include <cstdint>

namespace vishwakarma::graphics {

enum class UniformBufferUsage : std::uint8_t {
    StaticDraw,
    DynamicDraw,
    StreamDraw
};

/** Backend-independent GPU uniform-buffer handle. */
class IUniformBuffer {
public:
    virtual ~IUniformBuffer() = default;

    IUniformBuffer(const IUniformBuffer&) = delete;
    IUniformBuffer& operator=(const IUniformBuffer&) = delete;
    IUniformBuffer(IUniformBuffer&&) = delete;
    IUniformBuffer& operator=(IUniformBuffer&&) = delete;

    /// Associates this buffer with an indexed uniform-buffer binding point.
    virtual void bindBase(std::uint32_t bindingPoint) const = 0;

    /// Replaces a byte range. The range must remain within size().
    virtual void update(std::size_t offset, const void* data,
                        std::size_t byteCount) = 0;

    [[nodiscard]] virtual std::size_t size() const noexcept = 0;

protected:
    IUniformBuffer() = default;
};

} // namespace vishwakarma::graphics
