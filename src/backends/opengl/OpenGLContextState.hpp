#pragma once

#include "GlLoader.hpp"
#include "../../platform/WindowState.hpp"

#include <memory>
#include <stdexcept>
#include <thread>
#include <utility>

namespace vishwakarma::graphics::detail {

/// Shared backend lifetime state retained by the device and every GPU resource.
struct OpenGLContextState final {
    explicit OpenGLContextState(
        std::shared_ptr<platform::detail::WindowState> state)
        : windowState(std::move(state)),
          ownerThread(windowState ? windowState->ownerThread : std::thread::id{}) {
        if (!windowState || !windowState->window) {
            throw std::invalid_argument("OpenGL context state requires a live window");
        }
        if (std::this_thread::get_id() != ownerThread) {
            throw std::logic_error("OpenGL context must be initialized on its owning thread");
        }
    }

    void makeCurrent() const {
        if (std::this_thread::get_id() != ownerThread) {
            throw std::logic_error("OpenGL resource used from a thread other than its owner");
        }
        if (!windowState || !windowState->window) {
            throw std::logic_error("OpenGL resource has no live window context");
        }
        if (glfwGetCurrentContext() != windowState->window) {
            glfwMakeContextCurrent(windowState->window);
        }
        if (glfwGetCurrentContext() != windowState->window) {
            throw std::runtime_error("Failed to make the OpenGL context current");
        }
    }

    std::shared_ptr<platform::detail::WindowState> windowState;
    std::thread::id ownerThread;
    GLFunctions gl{};
};

} // namespace vishwakarma::graphics::detail
