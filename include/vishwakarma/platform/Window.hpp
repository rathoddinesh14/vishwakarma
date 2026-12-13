#pragma once
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace vishwakarma::platform::detail { struct WindowState; }
namespace vishwakarma::graphics::detail { struct WindowAccess; }

namespace vishwakarma::platform {
struct WindowDesc {
    int width = 1280;
    int height = 720;
    std::string title = "Vishwakarma";
    bool resizable = true;
    bool debugContext = false;
    /// Requested depth-buffer size; 24 bits by default.
    int depthBits = 24;
    /// Disable the window-manager frame when embedding as a child.
    bool decorated = true;
    /// Hide until attached to a native parent to avoid a top-level window flash.
    bool visible = true;
};

/// Owns a GLFW window and its OpenGL context. All operations are thread-confined
/// to the thread that created the first GLFW window.
class Window {
public:
    explicit Window(const WindowDesc& desc);
    ~Window() noexcept;
    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] bool shouldClose() const;
    void pollEvents();
    void swapBuffers();
    [[nodiscard]] int width() const;
    [[nodiscard]] int height() const;
    using ResizeCallback = std::function<void(int, int)>;
    void setResizeCallback(ResizeCallback cb);
    void setSize(int width, int height);

    /// Reparents this GLFW window into a native child window.
    /// Linux implementation expects an X11 Window ID on the same X display.
    void setNativeParent(std::uintptr_t parent);

private:
    friend struct ::vishwakarma::graphics::detail::WindowAccess;
    std::shared_ptr<detail::WindowState> m_state;
};
} // namespace vishwakarma::platform
