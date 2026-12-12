
#include <vishwakarma/camera/core/CameraPose.hpp>

#include <cmath>
#include <stdexcept>

/// CameraPose owns an Euler-independent world-space position and orientation.
namespace vishwakarma::camera
{

CameraPose::CameraPose(
    const Vec3& position,
    const Quat& orientation)
    : position_(position),
      orientation_(normalize_orientation(orientation))
{
}

const CameraPose::Vec3& CameraPose::position() const noexcept
{
    return position_;
}

const CameraPose::Quat& CameraPose::orientation() const noexcept
{
    return orientation_;
}

void CameraPose::set_position(const Vec3& position) noexcept
{
    position_ = position;
}

void CameraPose::set_orientation(const Quat& orientation)
{
    orientation_ = normalize_orientation(orientation);
}

CameraPose::Quat CameraPose::normalize_orientation(
    const Quat& orientation)
{
    // GLM quaternion component order is w, x, y, z.
    if (!std::isfinite(orientation.w) ||
        !std::isfinite(orientation.x) ||
        !std::isfinite(orientation.y) ||
        !std::isfinite(orientation.z))
    {
        throw std::invalid_argument(
            "Camera orientation must contain finite components.");
    }

    // Scale first to avoid overflow and underflow when normalizing.
    const float max_component = std::max(
        std::abs(orientation.w),
        std::max(
            std::abs(orientation.x),
            std::max(
                std::abs(orientation.y),
                std::abs(orientation.z))));

    if (max_component == 0.0F)
    {
        throw std::invalid_argument(
            "Camera orientation cannot be a zero quaternion.");
    }

    const Quat scaled = orientation / max_component;
    const float magnitude = std::sqrt(glm::dot(scaled, scaled));

    if (!std::isfinite(magnitude) || magnitude == 0.0F)
    {
        throw std::invalid_argument(
            "Camera orientation cannot be normalized.");
    }

    return scaled / magnitude;
}

CameraPose::Vec3 CameraPose::forward() const
{
    return orientation_ * -aryabhatta::math::UNIT_Z;
}

CameraPose::Vec3 CameraPose::up() const
{
    return orientation_ * aryabhatta::math::UNIT_Y;
}

CameraPose::Vec3 CameraPose::right() const
{
    return orientation_ * aryabhatta::math::UNIT_X;
}

CameraPose::Mat4 CameraPose::world_matrix() const
{
    aryabhatta::math::Transform transform;

    transform.translation = position_;
    transform.rotation = orientation_;

    return transform.to_mat4();
}

CameraPose::Mat4 CameraPose::view_matrix() const
{
    return glm::inverse(world_matrix());
}

void CameraPose::translate_world(const Vec3& displacement) noexcept
{
    position_ += displacement;
}

void CameraPose::translate_local(const Vec3& displacement) noexcept
{
    position_ += orientation_ * displacement;
}

} // namespace vishwakarma::camera
