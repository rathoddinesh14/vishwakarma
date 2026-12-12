#pragma once

#include "OpenGLContextState.hpp"
#include "OpenGLTexture2D.hpp"

#include <vishwakarma/graphics/ITexture2D.hpp>

#include <memory>

namespace vishwakarma::graphics::detail {

class OpenGLTexture2DResource final : public ITexture2D {
public:
    OpenGLTexture2DResource(std::shared_ptr<OpenGLContextState> context,
                            int width, int height,
                            const std::uint8_t* rgbaPixels,
                            TextureFilter minFilter, TextureFilter magFilter,
                            TextureWrap wrapS, TextureWrap wrapT);
    ~OpenGLTexture2DResource() noexcept override;

    void bind(std::uint32_t textureUnit) const override;
    void update(int x, int y, int width, int height,
                const std::uint8_t* rgbaPixels) override;
    [[nodiscard]] int width() const noexcept override;
    [[nodiscard]] int height() const noexcept override;

private:
    std::shared_ptr<OpenGLContextState> m_context;
    std::unique_ptr<OpenGLTexture2D> m_texture;
};

} // namespace vishwakarma::graphics::detail
