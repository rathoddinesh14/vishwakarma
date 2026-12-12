#include <vishwakarma/camera/controller/OrbitController.hpp>

#include <algorithm>
#include <cmath>
#include <string>
#include <numbers>
#include <stdexcept>

/// OrbitController implements target-relative orbit, pan, and zoom state.
namespace vishwakarma::camera
{

OrbitController::OrbitController(const Vec3& target, float distance)
    : target_(target)
{
    require_finite(target_, "target");
    set_distance(distance);
}

const OrbitController::Vec3& OrbitController::target() const noexcept
{
    return target_;
}

float OrbitController::distance() const noexcept
{
    return distance_;
}

float OrbitController::yaw() const noexcept
{
    return yaw_;
}

float OrbitController::pitch() const noexcept
{
    return pitch_;
}

float OrbitController::minimum_distance() const noexcept
{
    return minimum_distance_;
}

float OrbitController::maximum_distance() const noexcept
{
    return maximum_distance_;
}

float OrbitController::minimum_pitch() const noexcept
{
    return minimum_pitch_;
}

float OrbitController::maximum_pitch() const noexcept
{
    return maximum_pitch_;
}

void OrbitController::set_target(const Vec3& target)
{
    require_finite(target, "target");
    target_ = target;
}

void OrbitController::set_distance(float distance)
{
    require_finite(distance, "distance");
    if (distance <= 0.0F)
    {
        throw std::invalid_argument("Orbit distance must be greater than zero.");
    }

    distance_ = std::clamp(distance, minimum_distance_, maximum_distance_);
}

void OrbitController::set_yaw(float radians)
{
    require_finite(radians, "yaw");
    yaw_ = wrap_angle(radians);
}

void OrbitController::set_pitch(float radians)
{
    require_finite(radians, "pitch");
    pitch_ = std::clamp(radians, minimum_pitch_, maximum_pitch_);
}

void OrbitController::set_distance_limits(float minimum, float maximum)
{
    require_finite(minimum, "minimum distance");
    require_finite(maximum, "maximum distance");

    if (minimum <= 0.0F || maximum <= minimum)
    {
        throw std::invalid_argument(
            "Distance limits must satisfy 0 < minimum < maximum.");
    }

    minimum_distance_ = minimum;
    maximum_distance_ = maximum;
    distance_ = std::clamp(distance_, minimum_distance_, maximum_distance_);
}

void OrbitController::set_pitch_limits(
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

void OrbitController::orbit(float yaw_delta_radians, float pitch_delta_radians)
{
    require_finite(yaw_delta_radians, "yaw delta");
    require_finite(pitch_delta_radians, "pitch delta");

    const float next_yaw = yaw_ + yaw_delta_radians;
    const float next_pitch = pitch_ + pitch_delta_radians;
    // Validate the combined result before wrapping or clamping state.
    require_finite(next_yaw, "resulting yaw");
    require_finite(next_pitch, "resulting pitch");

    yaw_ = wrap_angle(next_yaw);
    pitch_ = std::clamp(next_pitch, minimum_pitch_, maximum_pitch_);
}

void OrbitController::pan(
    float horizontal_world_units,
    float vertical_world_units)
{
    require_finite(horizontal_world_units, "horizontal pan");
    require_finite(vertical_world_units, "vertical pan");

    const auto yaw_rotation =
        aryabhatta::math::angle_axis(yaw_, Vec3{0.0F, 1.0F, 0.0F});
    const auto pitch_rotation =
        aryabhatta::math::angle_axis(-pitch_, Vec3{1.0F, 0.0F, 0.0F});
    const Camera::Quat orientation = yaw_rotation * pitch_rotation;

    const Vec3 right = orientation * Vec3{1.0F, 0.0F, 0.0F};
    const Vec3 up = orientation * Vec3{0.0F, 1.0F, 0.0F};
    const Vec3 next_target =
        target_ + right * horizontal_world_units + up * vertical_world_units;
    require_finite(next_target, "resulting target");
    target_ = next_target;
}

void OrbitController::zoom(float logarithmic_delta)
{
    require_finite(logarithmic_delta, "zoom delta");

    // Clamp in log space so very large finite deltas cannot overflow exp().
    const double log_distance =
        std::log(static_cast<double>(distance_)) -
        static_cast<double>(logarithmic_delta);
    const double clamped_log_distance = std::clamp(
        log_distance,
        std::log(static_cast<double>(minimum_distance_)),
        std::log(static_cast<double>(maximum_distance_)));

    distance_ = static_cast<float>(std::exp(clamped_log_distance));
}

void OrbitController::apply(Camera& camera) const
{
    // Compose local yaw/pitch rotations, then place the camera on the orbit sphere.
    const auto yaw_rotation =
        aryabhatta::math::angle_axis(yaw_, Vec3{0.0F, 1.0F, 0.0F});
    const auto pitch_rotation =
        aryabhatta::math::angle_axis(-pitch_, Vec3{1.0F, 0.0F, 0.0F});
    const Camera::Quat orientation = yaw_rotation * pitch_rotation;

    const float cos_pitch = std::cos(pitch_);
    const Vec3 offset{
        distance_ * cos_pitch * std::sin(yaw_),
        distance_ * std::sin(pitch_),
        distance_ * cos_pitch * std::cos(yaw_)
    };

    camera.set_position(target_ + offset);
    camera.set_orientation(orientation);
}

void OrbitController::require_finite(float value, const char* parameter)
{
    if (!std::isfinite(value))
    {
        throw std::invalid_argument(
            std::string("Orbit ") + parameter + " must be finite.");
    }
}

void OrbitController::require_finite(const Vec3& value, const char* parameter)
{
    if (!std::isfinite(value.x) ||
        !std::isfinite(value.y) ||
        !std::isfinite(value.z))
    {
        throw std::invalid_argument(
            std::string("Orbit ") + parameter + " must be finite.");
    }
}

float OrbitController::wrap_angle(float radians) noexcept
{
    constexpr float TWO_PI = 2.0F * std::numbers::pi_v<float>;
    float wrapped = std::remainder(radians, TWO_PI);
    constexpr float EPSILON = 1.0e-6F;
    if (std::abs(wrapped + std::numbers::pi_v<float>) < EPSILON)
    {
        wrapped = std::numbers::pi_v<float>;
    }
    return wrapped;
}

} // namespace vishwakarma::camera
