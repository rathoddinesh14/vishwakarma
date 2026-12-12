#include "OpenGLTexture2D.hpp"

#include <limits>
#include <stdexcept>

namespace vishwakarma::graphics::detail {
namespace {

GLint toGlFilter(TextureFilter filter) {
    switch (filter) {
    case TextureFilter::Nearest: return static_cast<GLint>(GL_NEAREST);
    case TextureFilter::Linear: return static_cast<GLint>(GL_LINEAR);
    }
    throw std::invalid_argument("Invalid texture filter");
}

GLint toGlWrap(TextureWrap wrap) {
    switch (wrap) {
    case TextureWrap::ClampToEdge: return static_cast<GLint>(GL_CLAMP_TO_EDGE);
    case TextureWrap::Repeat: return static_cast<GLint>(GL_REPEAT);
    case TextureWrap::MirroredRepeat: return static_cast<GLint>(GL_MIRRORED_REPEAT);
    }
    throw std::invalid_argument("Invalid texture wrap mode");
}

void validateFunctions(const GLFunctions& gl) {
    if (gl.genTextures == nullptr || gl.bindTexture == nullptr ||
        gl.texImage2D == nullptr || gl.texParameteri == nullptr ||
        gl.deleteTextures == nullptr || gl.activeTexture == nullptr ||
        gl.pixelStorei == nullptr || gl.texSubImage2D == nullptr) {
        throw std::invalid_argument(
            "OpenGL texture support requires the complete texture function set");
    }
}

void validateRegion(int textureWidth, int textureHeight,
                    int x, int y, int width, int height,
                    const std::uint8_t* pixels) {
    if (width <= 0 || height <= 0 || x < 0 || y < 0 ||
        x > textureWidth || y > textureHeight ||
        width > textureWidth - x || height > textureHeight - y) {
        throw std::out_of_range(
            "Texture update rectangle is outside the allocated image");
    }
    if (pixels == nullptr) {
        throw std::invalid_argument("Texture pixel data must not be null");
    }
}

} // namespace

OpenGLTexture2D::OpenGLTexture2D(
    const GLFunctions& gl, int width, int height,
    const std::uint8_t* rgbaPixels, TextureFilter minFilter,
    TextureFilter magFilter, TextureWrap wrapS, TextureWrap wrapT)
    : m_gl(&gl), m_width(width), m_height(height) {
    validateFunctions(gl);
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Texture dimensions must be positive");
    }

    const GLint glMinFilter = toGlFilter(minFilter);
    const GLint glMagFilter = toGlFilter(magFilter);
    const GLint glWrapS = toGlWrap(wrapS);
    const GLint glWrapT = toGlWrap(wrapT);

    m_gl->genTextures(1, &m_handle);
    if (m_handle == 0) {
        throw std::runtime_error("OpenGL failed to allocate a texture");
    }

    try {
        m_gl->bindTexture(GL_TEXTURE_2D, m_handle);
        m_gl->pixelStorei(GL_UNPACK_ALIGNMENT, 1);
        m_gl->texParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, glMinFilter);
        m_gl->texParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, glMagFilter);
        m_gl->texParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, glWrapS);
        m_gl->texParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, glWrapT);
        m_gl->texImage2D(GL_TEXTURE_2D, 0, static_cast<GLint>(GL_RGBA8),
                         width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
        m_gl->bindTexture(GL_TEXTURE_2D, 0);
    } catch (...) {
        m_gl->deleteTextures(1, &m_handle);
        m_handle = 0;
        throw;
    }
}

OpenGLTexture2D::~OpenGLTexture2D() noexcept {
    if (m_handle != 0 && m_gl != nullptr && m_gl->deleteTextures != nullptr) {
        m_gl->deleteTextures(1, &m_handle);
    }
}

void OpenGLTexture2D::bind(std::uint32_t textureUnit) const {
    if (m_handle == 0 || m_gl == nullptr || m_gl->activeTexture == nullptr ||
        m_gl->bindTexture == nullptr) {
        throw std::logic_error("Cannot bind an invalid texture");
    }
    if (textureUnit > std::numeric_limits<GLenum>::max() - GL_TEXTURE0) {
        throw std::out_of_range("Texture unit exceeds OpenGL enum limits");
    }
    m_gl->activeTexture(GL_TEXTURE0 + textureUnit);
    m_gl->bindTexture(GL_TEXTURE_2D, m_handle);
}

void OpenGLTexture2D::update(
    int x, int y, int width, int height, const std::uint8_t* rgbaPixels) {
    validateRegion(m_width, m_height, x, y, width, height, rgbaPixels);
    m_gl->bindTexture(GL_TEXTURE_2D, m_handle);
    m_gl->pixelStorei(GL_UNPACK_ALIGNMENT, 1);
    m_gl->texSubImage2D(GL_TEXTURE_2D, 0, x, y, width, height,
                        GL_RGBA, GL_UNSIGNED_BYTE, rgbaPixels);
    m_gl->bindTexture(GL_TEXTURE_2D, 0);
}

} // namespace vishwakarma::graphics::detail
