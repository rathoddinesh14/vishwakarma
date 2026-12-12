#pragma once

#include <vishwakarma/graphics/Types.hpp>
#include <vishwakarma/graphics/ITexture2D.hpp>
#include <vishwakarma/graphics/IUniformBuffer.hpp>
#include <vishwakarma/graphics/IShaderProgram.hpp>
#include <vishwakarma/graphics/ShaderSource.hpp>
#include <aryabhatta/math/math.hpp>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <vector>

namespace vishwakarma::graphics {

class IDevice {
public:
    virtual ~IDevice() = default;

    IDevice(const IDevice&) = delete;
    IDevice& operator=(const IDevice&) = delete;
    IDevice(IDevice&&) = delete;
    IDevice& operator=(IDevice&&) = delete;

    [[nodiscard]] virtual Backend backend() const noexcept = 0;
    virtual void resize(int width, int height) = 0;
    virtual void beginFrame(const Color& clearColor) = 0;

    /**
     * @brief Sets projection * view.
     *
     * Identity is the default. The matrix is uploaded by the backend before
     * subsequent draws.
     */
    virtual void setViewProjectionMatrix(const aryabhatta::math::Mat4& matrix) = 0;

    /// Sets depth test, write mask, and comparison operation for subsequent frames.
    virtual void setDepthState(const DepthState& state) = 0;

    /// Creates a linked shader program that owns its backend resources.
    [[nodiscard]] virtual std::unique_ptr<IShaderProgram>
    createShaderProgram(const std::vector<ShaderSource>& sources) = 0;

    /// Creates a GPU uniform buffer with optional initial data.
    [[nodiscard]] virtual std::unique_ptr<IUniformBuffer> createUniformBuffer(
        std::size_t byteSize,
        UniformBufferUsage usage = UniformBufferUsage::DynamicDraw,
        const void* initialData = nullptr) = 0;

    /// Creates an owning RGBA8 2D texture from tightly packed pixel data.
    [[nodiscard]] virtual std::unique_ptr<ITexture2D> createTexture2D(
        int width, int height, const std::uint8_t* rgbaPixels,
        TextureFilter minFilter = TextureFilter::Linear,
        TextureFilter magFilter = TextureFilter::Linear,
        TextureWrap wrapS = TextureWrap::Repeat,
        TextureWrap wrapT = TextureWrap::Repeat) = 0;

    /// Interleaved vertex layout: x y z r g b a.
    virtual void drawPoints(const float* vertices, std::size_t vertexCount) = 0;
    virtual void drawPoints(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) = 0;
    virtual void drawLines(const float* vertices, std::size_t vertexCount) = 0;
    virtual void drawLines(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) = 0;
    virtual void drawTriangles(const float* vertices, std::size_t vertexCount) = 0;
    virtual void drawTriangles(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) = 0;
    virtual void endFrame() = 0;
    [[nodiscard]] virtual std::string_view name() const noexcept = 0;

protected:
    IDevice() = default;
};

} // namespace vishwakarma::graphics
