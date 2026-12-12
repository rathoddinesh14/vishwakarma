#include <vishwakarma/camera/core/Camera.hpp>
#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>
#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/platform/Window.hpp>

#include <array>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>

int main() {
    using namespace vishwakarma;

    // Interleaved position (xyz) and color (rgba), in world coordinates.
    constexpr std::array<float, 21> vertices{
         0.0F,  0.8F, -2.0F, 1.0F, 0.2F, 0.2F, 1.0F,
        -0.8F, -0.6F, -2.0F, 0.2F, 1.0F, 0.2F, 1.0F,
         0.8F, -0.6F, -2.0F, 0.2F, 0.4F, 1.0F, 1.0F
    };

    try {
        platform::WindowDesc description;
        description.title = "Vishwakarma - Camera Rendering";
        description.width = 1280;
        description.height = 720;

        platform::Window window(description);
        auto device = graphics::createDevice(graphics::Backend::OpenGL, window);

        camera::Camera camera;
        camera::PerspectiveProjection projection{
            60.0F * 3.14159265358979323846F / 180.0F,
            1280.0F / 720.0F,
            0.1F,
            100.0F
        };

        window.setResizeCallback([&](int width, int height) {
            device->resize(width, height);
            if (width > 0 && height > 0) {
                projection.set_aspect_ratio(static_cast<float>(width) /
                                             static_cast<float>(height));
            }
        });

        while (!window.shouldClose()) {
            window.pollEvents();

            const auto viewProjection =
                projection.projection_matrix() * camera.view_matrix();
            device->setViewProjectionMatrix(viewProjection);

            device->beginFrame(graphics::Color{0.08F, 0.08F, 0.1F, 1.0F});
            device->drawTriangles(vertices.data(), 3);
            device->endFrame();
            window.swapBuffers();
        }
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Fatal: %s\n", error.what());
        return 1;
    }

    return 0;
}
