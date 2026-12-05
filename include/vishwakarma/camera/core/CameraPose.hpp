
#pragma once

#include <aryabhatta/math/math.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Represents the position and orientation of a camera in world space.
 *
 * Coordinate convention:
 * - Right-handed coordinate system.
 * - Camera forward direction is local -Z.
 * - Camera up direction is local +Y.
 * - Camera right direction is local +X.
 *
 * Matrices use the GLM/Aryabhatta column-major convention.
 */
class CameraPose
{
public:
    using Vec3 = aryabhatta::math::Vec3;
    using Quat = aryabhatta::math::Quat;
    using Mat4 = aryabhatta::math::Mat4;

    /**
     * @brief Constructs an identity camera pose.
     */
    CameraPose() = default;

    /**
     * @brief Constructs a camera pose from position and orientation.
     */
    CameraPose(const Vec3& position, const Quat& orientation);

    [[nodiscard]] const Vec3& position() const noexcept;

    [[nodiscard]] const Quat& orientation() const noexcept;

    /**
     * @brief Sets the camera world-space position.
     */
    void set_position(const Vec3& position) noexcept;

    /**
     * @brief Sets and normalizes the camera orientation.
     *
     * @throws std::invalid_argument if the quaternion is zero or non-finite.
     */
    void set_orientation(const Quat& orientation);

    /**
     * @brief Returns the camera's world-space forward direction.
     */
    [[nodiscard]] Vec3 forward() const;

    /**
     * @brief Returns the camera's world-space up direction.
     */
    [[nodiscard]] Vec3 up() const;

    /**
     * @brief Returns the camera's world-space right direction.
     */
    [[nodiscard]] Vec3 right() const;

    /**
     * @brief Returns the camera-to-world transformation matrix.
     */
    [[nodiscard]] Mat4 world_matrix() const;

    /**
     * @brief Returns the world-to-camera view matrix.
     */
    [[nodiscard]] Mat4 view_matrix() const;

    /**
     * @brief Translates the camera in world-space coordinates.
     */
    void translate_world(const Vec3& displacement) noexcept;

    /**
     * @brief Translates the camera in camera-local coordinates.
     */
    void translate_local(const Vec3& displacement) noexcept;

private:
    [[nodiscard]] static Quat normalize_orientation(const Quat& orientation);

    Vec3 position_{0.0F};
    Quat orientation_{1.0F, 0.0F, 0.0F, 0.0F};
};

} // namespace vishwakarma::camera
