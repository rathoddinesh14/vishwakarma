#pragma once

#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/core/Camera.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Free-flight camera controller with unrestricted 3D orientation.
 *
 * Uses a right-handed coordinate system: local forward is -Z, up is +Y,
 * and right is +X. The orientation is stored as a quaternion, so the camera
 * can perform yaw, pitch, and roll without Euler-angle pitch clamping.
 *
 * Rotation deltas are radians and are applied in the camera's local frame:
 * yaw about local +Y, pitch about local +X, then roll about local -Z.
 * Movement distances are world units. No input-device, GLFW, or OpenGL
 * dependency is introduced.
 */
class FlyController final : public CameraController
{
public:
    using Vec3 = Camera::Vec3;
    using Quat = Camera::Quat;

    explicit FlyController(
        const Vec3& position = Vec3{0.0F},
        const Quat& orientation = Quat{1.0F, 0.0F, 0.0F, 0.0F});

    [[nodiscard]] const Vec3& position() const noexcept;
    [[nodiscard]] const Quat& orientation() const noexcept;

    [[nodiscard]] Vec3 forward() const;
    [[nodiscard]] Vec3 right() const;
    [[nodiscard]] Vec3 up() const;

    void set_position(const Vec3& position);
    void set_orientation(const Quat& orientation);

    /**
     * @brief Applies yaw, pitch, and roll increments in the local frame.
     *
     * The rotations are composed in yaw, pitch, roll order. Roll is around
     * the camera's local -Z forward axis. There is no pitch clamp.
     */
    void rotate_local(
        float yaw_delta_radians,
        float pitch_delta_radians,
        float roll_delta_radians);

    /** @brief Moves along the current camera forward direction. */
    void move_forward(float world_units);

    /** @brief Moves along the current camera right direction. */
    void move_right(float world_units);

    /** @brief Moves along the current camera up direction. */
    void move_up(float world_units);

    /** @brief Moves by a camera-local displacement (x=right, y=up, z=back). */
    void move_local(const Vec3& local_displacement);

    /** @brief Moves by a world-space displacement. */
    void move_world(const Vec3& world_displacement);

    /** @brief Applies position and orientation to the supplied camera. */
    void apply(Camera& camera) const override;

private:
    static void require_finite(float value, const char* parameter);
    static void require_finite(const Vec3& value, const char* parameter);
    [[nodiscard]] static Quat normalized(const Quat& orientation);

    Vec3 position_{0.0F};
    Quat orientation_{1.0F, 0.0F, 0.0F, 0.0F};
};

} // namespace vishwakarma::camera
