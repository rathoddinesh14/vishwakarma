#include "OpenGLTexture2DResource.hpp"

#include <exception>
#include <stdexcept>
#include <utility>

namespace vishwakarma::graphics::detail {

OpenGLTexture2DResource::OpenGLTexture2DResource(
    std::shared_ptr<OpenGLContextState> context, int width, int height,
    const std::uint8_t* rgbaPixels, TextureFilter minFilter,
    TextureFilter magFilter, TextureWrap wrapS, TextureWrap wrapT)
    : m_context(std::move(context)) {
    if (!m_context) {
        throw std::invalid_argument("Texture requires a live OpenGL context");
    }
    m_context->makeCurrent();
    m_texture = std::make_unique<OpenGLTexture2D>(
        m_context->gl, width, height, rgbaPixels,
        minFilter, magFilter, wrapS, wrapT);
}

OpenGLTexture2DResource::~OpenGLTexture2DResource() noexcept {
    if (!m_texture) return;
    try {
        m_context->makeCurrent();
        m_texture.reset();
    } catch (...) {
        std::terminate();
    }
}

void OpenGLTexture2DResource::bind(std::uint32_t textureUnit) const {
    m_context->makeCurrent();
    m_texture->bind(textureUnit);
}

void OpenGLTexture2DResource::update(
    int x, int y, int width, int height, const std::uint8_t* rgbaPixels) {
    m_context->makeCurrent();
    m_texture->update(x, y, width, height, rgbaPixels);
}

int OpenGLTexture2DResource::width() const noexcept {
    return m_texture ? m_texture->width() : 0;
}

int OpenGLTexture2DResource::height() const noexcept {
    return m_texture ? m_texture->height() : 0;
}

} // namespace vishwakarma::graphics::detail
