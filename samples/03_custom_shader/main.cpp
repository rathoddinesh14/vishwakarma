#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/IShaderProgram.hpp>
#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/graphics/ShaderSource.hpp>
#include <vishwakarma/platform/Window.hpp>

#include <array>
#include <cstdio>
#include <exception>
#include <vector>

namespace {

using namespace vishwakarma;

constexpr const char* kVertexShader = R"GLSL(
#version 450 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
out vec4 vColor;

void main() {
    gl_Position = vec4(aPos, 1.0);
    vColor = aColor;
}
)GLSL";

constexpr const char* kFragmentShader = R"GLSL(
#version 450 core
in vec4 vColor;
uniform vec4 uTint;
out vec4 fragColor;

void main() {
    fragColor = vColor * uTint;
}
)GLSL";

constexpr std::array<float, 21> kTriangle{
     0.0F,  0.75F, 0.0F, 1.0F, 0.25F, 0.15F, 1.0F,
    -0.75F, -0.65F, 0.0F, 0.15F, 0.85F, 0.35F, 1.0F,
     0.75F, -0.65F, 0.0F, 0.15F, 0.4F, 1.0F, 1.0F
};

} // namespace

int main() {
    using namespace vishwakarma;

    try {
        platform::WindowDesc description;
        description.title = "Vishwakarma - Custom Shader";
        description.width = 1000;
        description.height = 700;

        platform::Window window(description);
        auto device = graphics::createDevice(graphics::Backend::OpenGL, window);

        const std::vector<graphics::ShaderSource> sources{
            {graphics::ShaderStage::Vertex, kVertexShader},
            {graphics::ShaderStage::Fragment, kFragmentShader}
        };
        auto program = device->createShaderProgram(sources);

        // Uniform values are updated while this program is bound.
        program->bind();
        program->setUniform(
            "uTint", std::array<float, 4>{1.0F, 0.9F, 0.9F, 1.0F});
        program->unbind();

        window.setResizeCallback([&](int width, int height) {
            device->resize(width, height);
        });

        while (!window.shouldClose()) {
            window.pollEvents();
            device->beginFrame({0.045F, 0.055F, 0.075F, 1.0F});

            // This overload submits geometry using the supplied custom program.
            device->drawTriangles(kTriangle.data(), 3, *program);

            device->endFrame();
            window.swapBuffers();
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Custom shader sample failed: %s\n", error.what());
        return 1;
    }

    return 0;
}
