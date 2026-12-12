#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>

#include <cmath>
#include <numbers>
#include <stdexcept>

/// Perspective projection matrix construction and parameter validation.
namespace vishwakarma::camera
{
namespace
{
bool is_finite(float value) noexcept
{
    return std::isfinite(value);
}
} // namespace

PerspectiveProjection::PerspectiveProjection(
    float vertical_field_of_view_radians,
    float aspect_ratio,
    float near_plane,
    float far_plane)
    : vertical_field_of_view_(vertical_field_of_view_radians),
      aspect_ratio_(aspect_ratio),
      near_plane_(near_plane),
      far_plane_(far_plane)
{
    validate(
        vertical_field_of_view_,
        aspect_ratio_,
        near_plane_,
        far_plane_);
}

float PerspectiveProjection::vertical_field_of_view() const noexcept
{
    return vertical_field_of_view_;
}

float PerspectiveProjection::aspect_ratio() const noexcept
{
    return aspect_ratio_;
}

float PerspectiveProjection::near_plane() const noexcept
{
    return near_plane_;
}

float PerspectiveProjection::far_plane() const noexcept
{
    return far_plane_;
}

void PerspectiveProjection::set_parameters(
    float vertical_field_of_view_radians,
    float aspect_ratio,
    float near_plane,
    float far_plane)
{
    validate(
        vertical_field_of_view_radians,
        aspect_ratio,
        near_plane,
        far_plane);

    vertical_field_of_view_ = vertical_field_of_view_radians;
    aspect_ratio_ = aspect_ratio;
    near_plane_ = near_plane;
    far_plane_ = far_plane;
}

void PerspectiveProjection::set_vertical_field_of_view(float radians)
{
    set_parameters(radians, aspect_ratio_, near_plane_, far_plane_);
}

void PerspectiveProjection::set_aspect_ratio(float aspect_ratio)
{
    set_parameters(
        vertical_field_of_view_,
        aspect_ratio,
        near_plane_,
        far_plane_);
}

void PerspectiveProjection::set_near_plane(float near_plane)
{
    set_parameters(
        vertical_field_of_view_,
        aspect_ratio_,
        near_plane,
        far_plane_);
}

void PerspectiveProjection::set_far_plane(float far_plane)
{
    set_parameters(
        vertical_field_of_view_,
        aspect_ratio_,
        near_plane_,
        far_plane);
}

Projection::Mat4 PerspectiveProjection::projection_matrix() const
{
    // Explicit RH + negative-one-to-one depth convention; independent of
    // GLM's configurable global clip-control macros.
    const float f = 1.0F / std::tan(vertical_field_of_view_ * 0.5F);
    Mat4 matrix(0.0F);
    matrix[0][0] = f / aspect_ratio_;
    matrix[1][1] = f;
    matrix[2][2] = -(far_plane_ + near_plane_) /
                   (far_plane_ - near_plane_);
    matrix[2][3] = -1.0F;
    matrix[3][2] = -(2.0F * far_plane_ * near_plane_) /
                   (far_plane_ - near_plane_);
    return matrix;
}

void PerspectiveProjection::validate(
    float vertical_field_of_view_radians,
    float aspect_ratio,
    float near_plane,
    float far_plane)
{
    if (!is_finite(vertical_field_of_view_radians) ||
        !is_finite(aspect_ratio) ||
        !is_finite(near_plane) ||
        !is_finite(far_plane))
    {
        throw std::invalid_argument(
            "Perspective projection parameters must be finite.");
    }

    if (vertical_field_of_view_radians <= 0.0F ||
        vertical_field_of_view_radians >= std::numbers::pi_v<float>)
    {
        throw std::invalid_argument(
            "Vertical field of view must be between 0 and pi radians.");
    }

    if (aspect_ratio <= 0.0F)
    {
        throw std::invalid_argument(
            "Perspective aspect ratio must be greater than zero.");
    }

    if (near_plane <= 0.0F || far_plane <= near_plane)
    {
        throw std::invalid_argument(
            "Perspective clipping planes require 0 < near < far.");
    }
}

} // namespace vishwakarma::camera
