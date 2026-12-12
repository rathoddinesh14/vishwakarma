#pragma once

#include <vishwakarma/camera/core/CameraPose.hpp>
#include <vishwakarma/camera/core/CameraSnapshot.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Public camera facade backed by an owned CameraPose.
 *
 * Uses CameraPose's right-handed coordinate convention (forward -Z, up +Y,
 * right +X) and GLM/Aryabhatta column-major matrices. Projection settings and
 * graphics API state are deliberately outside this class.
 */
class Camera
{
public:
    using Vec3 = CameraPose::Vec3;
    using Quat = CameraPose::Quat;
    using Mat4 = CameraPose::Mat4;

    Camera() = default;

    /**
     * @brief Constructs a camera from world-space position and orientation.
     * @throws std::invalid_argument if orientation cannot be normalized.
     */
    Camera(const Vec3& position, const Quat& orientation);

    explicit Camera(const CameraPose& pose);

    /** @brief Returns the authoritative pose as a read-only reference. */
    [[nodiscard]] const CameraPose& pose() const noexcept;

    [[nodiscard]] const Vec3& position() const noexcept;
    [[nodiscard]] const Quat& orientation() const noexcept;

    void set_position(const Vec3& position) noexcept;
    void set_orientation(const Quat& orientation);

    [[nodiscard]] Vec3 forward() const;
    [[nodiscard]] Vec3 up() const;
    [[nodiscard]] Vec3 right() const;

    [[nodiscard]] Mat4 world_matrix() const;
    [[nodiscard]] Mat4 view_matrix() const;

    void translate_world(const Vec3& displacement) noexcept;
    void translate_local(const Vec3& displacement) noexcept;

    /** @brief Replaces the complete camera pose. */
    void set_pose(const CameraPose& pose);

    /**
     * @brief Captures an immutable rendering-facing copy of the current state.
     *
     * The returned snapshot is unaffected by subsequent Camera mutations.
     */
    [[nodiscard]] CameraSnapshot snapshot() const;

private:
    CameraPose pose_;
};

} // namespace vishwakarma::camera
