#pragma once

#include <cstdint>

namespace vishwakarma::graphics {

enum class TextureFilter : std::uint8_t {
    Nearest,
    Linear
};

enum class TextureWrap : std::uint8_t {
    ClampToEdge,
    Repeat,
    MirroredRepeat
};

/** Backend-independent, single-layer RGBA8 2D texture. */
class ITexture2D {
public:
    virtual ~ITexture2D() = default;

    ITexture2D(const ITexture2D&) = delete;
    ITexture2D& operator=(const ITexture2D&) = delete;
    ITexture2D(ITexture2D&&) = delete;
    ITexture2D& operator=(ITexture2D&&) = delete;

    /// Binds this texture to a zero-based texture image unit.
    virtual void bind(std::uint32_t textureUnit) const = 0;

    /// Replaces an in-bounds rectangle of RGBA8 pixels.
    virtual void update(int x, int y, int width, int height,
                        const std::uint8_t* rgbaPixels) = 0;

    [[nodiscard]] virtual int width() const noexcept = 0;
    [[nodiscard]] virtual int height() const noexcept = 0;

protected:
    ITexture2D() = default;
};

} // namespace vishwakarma::graphics
