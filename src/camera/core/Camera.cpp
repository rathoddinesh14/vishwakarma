#include <vishwakarma/camera/core/Camera.hpp>

/// Implementation of the device-independent Camera facade.
namespace vishwakarma::camera
{

Camera::Camera(const Vec3& position, const Quat& orientation)
    : pose_(position, orientation)
{
}

Camera::Camera(const CameraPose& pose)
    : pose_(pose)
{
}

const CameraPose& Camera::pose() const noexcept
{
    return pose_;
}

const Camera::Vec3& Camera::position() const noexcept
{
    return pose_.position();
}

const Camera::Quat& Camera::orientation() const noexcept
{
    return pose_.orientation();
}

void Camera::set_position(const Vec3& position) noexcept
{
    pose_.set_position(position);
}

void Camera::set_orientation(const Quat& orientation)
{
    pose_.set_orientation(orientation);
}

Camera::Vec3 Camera::forward() const
{
    return pose_.forward();
}

Camera::Vec3 Camera::up() const
{
    return pose_.up();
}

Camera::Vec3 Camera::right() const
{
    return pose_.right();
}

Camera::Mat4 Camera::world_matrix() const
{
    return pose_.world_matrix();
}

Camera::Mat4 Camera::view_matrix() const
{
    return pose_.view_matrix();
}

void Camera::translate_world(const Vec3& displacement) noexcept
{
    pose_.translate_world(displacement);
}

void Camera::translate_local(const Vec3& displacement) noexcept
{
    pose_.translate_local(displacement);
}

void Camera::set_pose(const CameraPose& pose)
{
    pose_ = pose;
}

CameraSnapshot Camera::snapshot() const
{
    return CameraSnapshot{pose_};
}

} // namespace vishwakarma::camera
