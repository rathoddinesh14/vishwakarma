#pragma once

#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/platform/Window.hpp>
#include "OpenGLContextState.hpp"
#include "GlLoader.hpp"

#include <memory>
#include <thread>
#include <vector>

namespace vishwakarma::platform::detail { struct WindowState; }

namespace vishwakarma::graphics {

class OpenGLDevice final : public IDevice {
public:
    explicit OpenGLDevice(std::shared_ptr<platform::detail::WindowState> windowState);
    ~OpenGLDevice() noexcept override;

    [[nodiscard]] Backend backend() const noexcept override { return Backend::OpenGL; }
    void resize(int width, int height) override;
    void beginFrame(const Color& clearColor) override;
    void setViewProjectionMatrix(const aryabhatta::math::Mat4& matrix) override;
    void setDepthState(const DepthState& state) override;
    [[nodiscard]] std::unique_ptr<IShaderProgram>
    createShaderProgram(const std::vector<ShaderSource>& sources) override;
    [[nodiscard]] std::unique_ptr<IUniformBuffer> createUniformBuffer(
        std::size_t byteSize,
        UniformBufferUsage usage = UniformBufferUsage::DynamicDraw,
        const void* initialData = nullptr) override;
    [[nodiscard]] std::unique_ptr<ITexture2D> createTexture2D(
        int width, int height, const std::uint8_t* rgbaPixels,
        TextureFilter minFilter = TextureFilter::Linear,
        TextureFilter magFilter = TextureFilter::Linear,
        TextureWrap wrapS = TextureWrap::Repeat,
        TextureWrap wrapT = TextureWrap::Repeat) override;
    void drawPoints(const float* vertices, std::size_t vertexCount) override;
    void drawPoints(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) override;
    void drawLines(const float* vertices, std::size_t vertexCount) override;
    void drawLines(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) override;
    void drawTriangles(const float* vertices, std::size_t vertexCount) override;
    void drawTriangles(
        const float* vertices,
        std::size_t vertexCount,
        const IShaderProgram& program) override;
    void endFrame() override;
    [[nodiscard]] std::string_view name() const noexcept override { return "OpenGL"; }

private:
    void makeContextCurrent() const;
    void drawVertices(unsigned mode, const float* vertices, std::size_t vertexCount);
    void drawVerticesWithProgram(
        unsigned mode,
        const float* vertices,
        std::size_t vertexCount,
        unsigned program,
        bool uploadViewProjection);
    void createPipeline();
    void destroyPipeline() noexcept;
    void applyDepthState();

    std::shared_ptr<detail::OpenGLContextState> m_contextState;
    std::shared_ptr<platform::detail::WindowState> m_windowState;
    std::thread::id m_ownerThread;
    GLFunctions& m_gl;
    int m_width = 0;
    int m_height = 0;
    bool m_glLoaded = false;
    unsigned m_program = 0;
    unsigned m_vao = 0;
    unsigned m_vbo = 0;
    GLint m_viewProjectionLocation = -1;
    aryabhatta::math::Mat4 m_viewProjectionMatrix{1.0F};
    DepthState m_depthState{};
};

} // namespace vishwakarma::graphics
