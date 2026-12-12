#pragma once

#include <vishwakarma/graphics/Types.hpp>
#include <aryabhatta/math/math.hpp>

#include <cstddef>
#include <string_view>

namespace vishwakarma::graphics {

/**
 * Minimal device contract for primitive rendering.
 *
 * Samples pass CPU vertex data (pos + color). Backends upload and draw with the
 * requested topology. The public contract does not expose GLFW or OpenGL types.
 */
class IDevice {
public:
    virtual ~IDevice() = default;

    IDevice(const IDevice&) = delete;
    IDevice& operator=(const IDevice&) = delete;
    IDevice(IDevice&&) = delete;
    IDevice& operator=(IDevice&&) = delete;

    [[nodiscard]] virtual Backend backend() const noexcept = 0;

    virtual void resize(int width, int height) = 0;

    /// Begin a frame; @p clearColor is linear RGBA with components in [0,1].
    virtual void beginFrame(const Color& clearColor) = 0;

    /**
     * @brief Sets the view-projection transform used by subsequent draws.
     *
     * The matrix is column-major and multiplies column vectors. Supply
     * projection * view (and include a model transform in the vertex data or
     * in a future per-draw model API). The default is identity, preserving
     * normalized-device-coordinate rendering for existing clients.
     */
    virtual void setViewProjectionMatrix(const aryabhatta::math::Mat4& matrix) = 0;

    /// Vertices use the interleaved layout: x y z r g b a.
    virtual void drawPoints(const float* vertices, std::size_t vertexCount) = 0;

    /// Vertices are interpreted as independent pairs.
    virtual void drawLines(const float* vertices, std::size_t vertexCount) = 0;

    /// Vertices are interpreted as independent triangles.
    virtual void drawTriangles(const float* vertices, std::size_t vertexCount) = 0;

    virtual void endFrame() = 0;

    [[nodiscard]] virtual std::string_view name() const noexcept = 0;

protected:
    IDevice() = default;
};

} // namespace vishwakarma::graphics
