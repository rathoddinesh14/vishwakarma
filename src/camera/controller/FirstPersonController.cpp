#include <vishwakarma/camera/controller/FirstPersonController.hpp>

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <string>

/// FirstPersonController implements yaw/pitch walking-style camera movement.
namespace vishwakarma::camera
{

FirstPersonController::FirstPersonController(
    const Vec3& position,
    float yaw_radians,
    float pitch_radians)
    : position_(position)
{
    require_finite(position_, "position");
    set_yaw(yaw_radians);
    set_pitch(pitch_radians);
}

const FirstPersonController::Vec3& FirstPersonController::position() const noexcept
{
    return position_;
}

float FirstPersonController::yaw() const noexcept
{
    return yaw_;
}

float FirstPersonController::pitch() const noexcept
{
    return pitch_;
}

float FirstPersonController::minimum_pitch() const noexcept
{
    return minimum_pitch_;
}

float FirstPersonController::maximum_pitch() const noexcept
{
    return maximum_pitch_;
}

void FirstPersonController::set_position(const Vec3& position)
{
    require_finite(position, "position");
    position_ = position;
}

void FirstPersonController::set_yaw(float radians)
{
    require_finite(radians, "yaw");
    yaw_ = wrap_angle(radians);
}

void FirstPersonController::set_pitch(float radians)
{
    require_finite(radians, "pitch");
    pitch_ = std::clamp(radians, minimum_pitch_, maximum_pitch_);
}

void FirstPersonController::set_pitch_limits(
    float minimum_radians,
    float maximum_radians)
{
    require_finite(minimum_radians, "minimum pitch");
    require_finite(maximum_radians, "maximum pitch");

    constexpr float HALF_PI = std::numbers::pi_v<float> / 2.0F;
    if (minimum_radians >= maximum_radians ||
        minimum_radians <= -HALF_PI ||
        maximum_radians >= HALF_PI)
    {
        throw std::invalid_argument(
            "Pitch limits must satisfy -pi/2 < minimum < maximum < pi/2.");
    }

    minimum_pitch_ = minimum_radians;
    maximum_pitch_ = maximum_radians;
    pitch_ = std::clamp(pitch_, minimum_pitch_, maximum_pitch_);
}

void FirstPersonController::look(
    float yaw_delta_radians,
    float pitch_delta_radians)
{
    require_finite(yaw_delta_radians, "yaw delta");
    require_finite(pitch_delta_radians, "pitch delta");

    const float next_yaw = yaw_ + yaw_delta_radians;
    const float next_pitch = pitch_ + pitch_delta_radians;
    // Reject overflow in the final state, then wrap yaw and clamp pitch.
    require_finite(next_yaw, "resulting yaw");
    require_finite(next_pitch, "resulting pitch");

    yaw_ = wrap_angle(next_yaw);
    pitch_ = std::clamp(next_pitch, minimum_pitch_, maximum_pitch_);
}

void FirstPersonController::move_forward(float world_units)
{
    require_finite(world_units, "forward movement");
    const Vec3 displacement = orientation() * Vec3{0.0F, 0.0F, -world_units};
    move_world(displacement);
}

void FirstPersonController::move_right(float world_units)
{
    require_finite(world_units, "right movement");
    const Vec3 displacement = orientation() * Vec3{world_units, 0.0F, 0.0F};
    move_world(displacement);
}

void FirstPersonController::move_up(float world_units)
{
    require_finite(world_units, "up movement");
    const Vec3 displacement = orientation() * Vec3{0.0F, world_units, 0.0F};
    move_world(displacement);
}

void FirstPersonController::move_world_up(float world_units)
{
    require_finite(world_units, "world-up movement");
    move_world(Vec3{0.0F, world_units, 0.0F});
}

void FirstPersonController::move_world(const Vec3& displacement)
{
    require_finite(displacement, "world displacement");
    // Preserve the previous position if the world-space addition would overflow.
    const Vec3 next_position = position_ + displacement;
    require_finite(next_position, "resulting position");
    position_ = next_position;
}

void FirstPersonController::apply(Camera& camera) const
{
    camera.set_position(position_);
    camera.set_orientation(orientation());
}

void FirstPersonController::require_finite(float value, const char* parameter)
{
    if (!std::isfinite(value))
    {
        throw std::invalid_argument(
            std::string("FirstPersonController ") + parameter + " must be finite.");
    }
}

void FirstPersonController::require_finite(const Vec3& value, const char* parameter)
{
    if (!std::isfinite(value.x) ||
        !std::isfinite(value.y) ||
        !std::isfinite(value.z))
    {
        throw std::invalid_argument(
            std::string("FirstPersonController ") + parameter + " must be finite.");
    }
}

float FirstPersonController::wrap_angle(float radians) noexcept
{
    float wrapped = std::remainder(radians, 2.0F * std::numbers::pi_v<float>);
    constexpr float EPSILON = 1.0e-6F;
    if (std::abs(wrapped + std::numbers::pi_v<float>) < EPSILON)
    {
        wrapped = std::numbers::pi_v<float>;
    }
    return wrapped;
}

Camera::Quat FirstPersonController::orientation() const
{
    const auto yaw_rotation = aryabhatta::math::angle_axis(
        yaw_, Vec3{0.0F, 1.0F, 0.0F});
    const auto pitch_rotation = aryabhatta::math::angle_axis(
        pitch_, Vec3{1.0F, 0.0F, 0.0F});

    return yaw_rotation * pitch_rotation;
}

} // namespace vishwakarma::camera
