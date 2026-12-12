#pragma once

#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/core/Camera.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Orbit camera around a world-space target.
 *
 * Coordinate convention is right-handed, world up is +Y, and camera forward
 * is local -Z. Angles are radians. Yaw zero places the camera on the target's
 * +Z axis; positive yaw rotates the camera position toward +X. Positive pitch
 * places the camera above the target.
 *
 * Input is expressed as explicit angular, pan, and zoom deltas. This class
 * deliberately has no dependency on mouse, keyboard, GLFW, or OpenGL.
 */
class OrbitController final : public CameraController
{
public:
    using Vec3 = Camera::Vec3;

    explicit OrbitController(
        const Vec3& target = Vec3{0.0F},
        float distance = 5.0F);

    [[nodiscard]] const Vec3& target() const noexcept;
    [[nodiscard]] float distance() const noexcept;
    [[nodiscard]] float yaw() const noexcept;
    [[nodiscard]] float pitch() const noexcept;
    [[nodiscard]] float minimum_distance() const noexcept;
    [[nodiscard]] float maximum_distance() const noexcept;
    [[nodiscard]] float minimum_pitch() const noexcept;
    [[nodiscard]] float maximum_pitch() const noexcept;

    void set_target(const Vec3& target);
    void set_distance(float distance);
    void set_yaw(float radians);
    void set_pitch(float radians);

    /** @brief Sets positive, finite distance bounds and clamps current distance. */
    void set_distance_limits(float minimum, float maximum);

    /** @brief Sets finite pitch bounds strictly inside (-pi/2, +pi/2). */
    void set_pitch_limits(float minimum_radians, float maximum_radians);

    /** @brief Adds yaw and pitch deltas; pitch is clamped to configured limits. */
    void orbit(float yaw_delta_radians, float pitch_delta_radians);

    /**
     * @brief Moves the orbit target in the camera's screen plane.
     *
     * Horizontal and vertical values are world-space distances. Positive
     * horizontal moves along camera-right; positive vertical moves along
     * camera-up. The camera follows because its position is target-relative.
     */
    void pan(float horizontal_world_units, float vertical_world_units);

    /**
     * @brief Applies exponential zoom.
     *
     * Positive delta zooms in; negative delta zooms out. A delta of ln(2)
     * halves the orbit distance before distance limits are applied.
     */
    void zoom(float logarithmic_delta);

    /** @brief Computes and writes the camera pose from the orbit state. */
    void apply(Camera& camera) const override;

private:
    static void require_finite(float value, const char* parameter);
    static void require_finite(const Vec3& value, const char* parameter);
    static float wrap_angle(float radians) noexcept;

    Vec3 target_{0.0F};
    float distance_{5.0F};
    float yaw_{0.0F};
    float pitch_{0.0F};

    float minimum_distance_{0.1F};
    float maximum_distance_{10000.0F};
    float minimum_pitch_{-1.55334306F}; // -89 degrees
    float maximum_pitch_{1.55334306F};  // +89 degrees
};

} // namespace vishwakarma::camera
