#include <vishwakarma/camera/controller/FlyController.hpp>

#include <aryabhatta/math/math.hpp>

#include <cmath>
#include <stdexcept>
#include <string>

/// FlyController implements unrestricted quaternion-based free flight.
namespace vishwakarma::camera
{

FlyController::FlyController(const Vec3& position, const Quat& orientation)
    : position_(position),
      orientation_(normalized(orientation))
{
    require_finite(position_, "position");
}

const FlyController::Vec3& FlyController::position() const noexcept
{
    return position_;
}

const FlyController::Quat& FlyController::orientation() const noexcept
{
    return orientation_;
}

FlyController::Vec3 FlyController::forward() const
{
    return orientation_ * Vec3{0.0F, 0.0F, -1.0F};
}

FlyController::Vec3 FlyController::right() const
{
    return orientation_ * Vec3{1.0F, 0.0F, 0.0F};
}

FlyController::Vec3 FlyController::up() const
{
    return orientation_ * Vec3{0.0F, 1.0F, 0.0F};
}

void FlyController::set_position(const Vec3& position)
{
    require_finite(position, "position");
    position_ = position;
}

void FlyController::set_orientation(const Quat& orientation)
{
    orientation_ = normalized(orientation);
}

void FlyController::rotate_local(
    float yaw_delta_radians,
    float pitch_delta_radians,
    float roll_delta_radians)
{
    require_finite(yaw_delta_radians, "yaw delta");
    require_finite(pitch_delta_radians, "pitch delta");
    require_finite(roll_delta_radians, "roll delta");

    const Quat yaw_rotation = aryabhatta::math::angle_axis(
        yaw_delta_radians, Vec3{0.0F, 1.0F, 0.0F});
    const Quat pitch_rotation = aryabhatta::math::angle_axis(
        pitch_delta_radians, Vec3{1.0F, 0.0F, 0.0F});
    const Quat roll_rotation = aryabhatta::math::angle_axis(
        roll_delta_radians, Vec3{0.0F, 0.0F, -1.0F});

    // Multiply local yaw, pitch, and roll on the right to preserve the camera frame.
    orientation_ = normalized(
        orientation_ * yaw_rotation * pitch_rotation * roll_rotation);
}

void FlyController::move_forward(float world_units)
{
    require_finite(world_units, "forward movement");
    move_local(Vec3{0.0F, 0.0F, -world_units});
}

void FlyController::move_right(float world_units)
{
    require_finite(world_units, "right movement");
    move_local(Vec3{world_units, 0.0F, 0.0F});
}

void FlyController::move_up(float world_units)
{
    require_finite(world_units, "up movement");
    move_local(Vec3{0.0F, world_units, 0.0F});
}

void FlyController::move_local(const Vec3& local_displacement)
{
    require_finite(local_displacement, "local displacement");
    const Vec3 world_displacement = orientation_ * local_displacement;
    move_world(world_displacement);
}

void FlyController::move_world(const Vec3& world_displacement)
{
    require_finite(world_displacement, "world displacement");
    // Commit only after confirming the resulting position remains finite.
    const Vec3 next_position = position_ + world_displacement;
    require_finite(next_position, "resulting position");
    position_ = next_position;
}

void FlyController::apply(Camera& camera) const
{
    camera.set_position(position_);
    camera.set_orientation(orientation_);
}

void FlyController::require_finite(float value, const char* parameter)
{
    if (!std::isfinite(value))
    {
        throw std::invalid_argument(
            std::string("FlyController ") + parameter + " must be finite.");
    }
}

void FlyController::require_finite(const Vec3& value, const char* parameter)
{
    if (!std::isfinite(value.x) ||
        !std::isfinite(value.y) ||
        !std::isfinite(value.z))
    {
        throw std::invalid_argument(
            std::string("FlyController ") + parameter + " must be finite.");
    }
}

FlyController::Quat FlyController::normalized(const Quat& orientation)
{
    // Delegate zero-length and non-finite quaternion validation to Camera's
    // established pose normalization path, then retain the normalized value.
    Camera validation_camera;
    validation_camera.set_orientation(orientation);
    return validation_camera.orientation();
}

} // namespace vishwakarma::camera
