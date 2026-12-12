#pragma once

namespace vishwakarma::camera
{

class Camera;

/**
 * @brief Interface for a camera controller that writes a pose to a Camera.
 *
 * Controllers are input-device agnostic. They do not depend on OpenGL, GLFW,
 * window events, or an application input system.
 */
class CameraController
{
public:
    virtual ~CameraController() = default;

    /**
     * @brief Applies the controller's current state to the supplied camera.
     *
     * Applying a controller does not consume input or advance time. Callers
     * explicitly update controller state, then apply it when appropriate.
     */
    virtual void apply(Camera& camera) const = 0;
};

} // namespace vishwakarma::camera
