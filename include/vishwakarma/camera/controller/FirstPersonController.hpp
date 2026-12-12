#pragma once

#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/core/Camera.hpp>

namespace vishwakarma::camera
{

/**
 * @brief First-person camera controller with yaw/pitch look and local movement.
 *
 * Uses a right-handed coordinate system, world up +Y, and camera forward -Z.
 * Angles are radians. Yaw zero looks along -Z; positive yaw turns the view
 * toward -X. Positive pitch looks upward.
 *
 * The controller accepts explicit movement distances and angular deltas. It
 * does not read mouse/keyboard state and has no GLFW or OpenGL dependency.
 */
class FirstPersonController final : public CameraController
{
public:
    using Vec3 = Camera::Vec3;

    explicit FirstPersonController(
        const Vec3& position = Vec3{0.0F},
        float yaw_radians = 0.0F,
        float pitch_radians = 0.0F);

    [[nodiscard]] const Vec3& position() const noexcept;
    [[nodiscard]] float yaw() const noexcept;
    [[nodiscard]] float pitch() const noexcept;
    [[nodiscard]] float minimum_pitch() const noexcept;
    [[nodiscard]] float maximum_pitch() const noexcept;

    void set_position(const Vec3& position);
    void set_yaw(float radians);
    void set_pitch(float radians);

    /** @brief Sets pitch bounds strictly inside (-pi/2, +pi/2). */
    void set_pitch_limits(float minimum_radians, float maximum_radians);

    /** @brief Adds angular deltas; pitch is clamped and yaw is wrapped. */
    void look(float yaw_delta_radians, float pitch_delta_radians);

    /** @brief Moves along the current camera forward direction. */
    void move_forward(float world_units);

    /** @brief Moves along the current camera right direction. */
    void move_right(float world_units);

    /** @brief Moves along the current camera up direction. */
    void move_up(float world_units);

    /** @brief Moves along the fixed world +Y axis, independent of camera pitch. */
    void move_world_up(float world_units);

    /** @brief Moves by a world-space displacement. */
    void move_world(const Vec3& displacement);

    /** @brief Applies position and orientation to the supplied camera. */
    void apply(Camera& camera) const override;

private:
    static void require_finite(float value, const char* parameter);
    static void require_finite(const Vec3& value, const char* parameter);
    static float wrap_angle(float radians) noexcept;

    [[nodiscard]] Camera::Quat orientation() const;

    Vec3 position_{0.0F};
    float yaw_{0.0F};
    float pitch_{0.0F};

    float minimum_pitch_{-1.55334306F}; // -89 degrees
    float maximum_pitch_{1.55334306F};  // +89 degrees
};

} // namespace vishwakarma::camera
