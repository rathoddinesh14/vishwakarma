#pragma once

#include "GlLoader.hpp"
#include <vishwakarma/graphics/ITexture2D.hpp>

namespace vishwakarma::graphics::detail {

class OpenGLTexture2D final {
public:
    OpenGLTexture2D(const GLFunctions& gl, int width, int height,
                    const std::uint8_t* rgbaPixels,
                    TextureFilter minFilter, TextureFilter magFilter,
                    TextureWrap wrapS, TextureWrap wrapT);
    ~OpenGLTexture2D() noexcept;

    OpenGLTexture2D(const OpenGLTexture2D&) = delete;
    OpenGLTexture2D& operator=(const OpenGLTexture2D&) = delete;
    OpenGLTexture2D(OpenGLTexture2D&&) = delete;
    OpenGLTexture2D& operator=(OpenGLTexture2D&&) = delete;

    void bind(std::uint32_t textureUnit) const;
    void update(int x, int y, int width, int height,
                const std::uint8_t* rgbaPixels);
    [[nodiscard]] int width() const noexcept { return m_width; }
    [[nodiscard]] int height() const noexcept { return m_height; }
    [[nodiscard]] GLuint handle() const noexcept { return m_handle; }

private:
    const GLFunctions* m_gl = nullptr;
    GLuint m_handle = 0;
    int m_width = 0;
    int m_height = 0;
};

} // namespace vishwakarma::graphics::detail
