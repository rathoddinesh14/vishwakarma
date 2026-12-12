#include <vishwakarma/camera/projection/OrthographicProjection.hpp>

#include <cmath>
#include <stdexcept>

/// Orthographic projection matrix construction and bounds validation.
namespace vishwakarma::camera
{
namespace
{
bool is_finite(float value) noexcept
{
    return std::isfinite(value);
}
} // namespace

OrthographicProjection::OrthographicProjection(
    float left,
    float right,
    float bottom,
    float top,
    float near_plane,
    float far_plane)
    : left_(left),
      right_(right),
      bottom_(bottom),
      top_(top),
      near_plane_(near_plane),
      far_plane_(far_plane)
{
    validate(left_, right_, bottom_, top_, near_plane_, far_plane_);
}

float OrthographicProjection::left() const noexcept { return left_; }
float OrthographicProjection::right() const noexcept { return right_; }
float OrthographicProjection::bottom() const noexcept { return bottom_; }
float OrthographicProjection::top() const noexcept { return top_; }
float OrthographicProjection::near_plane() const noexcept { return near_plane_; }
float OrthographicProjection::far_plane() const noexcept { return far_plane_; }

void OrthographicProjection::set_bounds(
    float left,
    float right,
    float bottom,
    float top,
    float near_plane,
    float far_plane)
{
    // Validate the complete replacement before changing any stored bound.
    validate(left, right, bottom, top, near_plane, far_plane);

    left_ = left;
    right_ = right;
    bottom_ = bottom;
    top_ = top;
    near_plane_ = near_plane;
    far_plane_ = far_plane;
}

Projection::Mat4 OrthographicProjection::projection_matrix() const
{
    // Map the configured box to OpenGL NDC with near=-1 and far=1.
    Mat4 matrix(1.0F);
    matrix[0][0] = 2.0F / (right_ - left_);
    matrix[1][1] = 2.0F / (top_ - bottom_);
    matrix[2][2] = -2.0F / (far_plane_ - near_plane_);
    matrix[3][0] = -(right_ + left_) / (right_ - left_);
    matrix[3][1] = -(top_ + bottom_) / (top_ - bottom_);
    matrix[3][2] = -(far_plane_ + near_plane_) /
                   (far_plane_ - near_plane_);
    return matrix;
}

void OrthographicProjection::validate(
    float left,
    float right,
    float bottom,
    float top,
    float near_plane,
    float far_plane)
{
    if (!is_finite(left) || !is_finite(right) ||
        !is_finite(bottom) || !is_finite(top) ||
        !is_finite(near_plane) || !is_finite(far_plane))
    {
        throw std::invalid_argument(
            "Orthographic projection parameters must be finite.");
    }

    if (right <= left)
    {
        throw std::invalid_argument(
            "Orthographic right bound must be greater than left.");
    }

    if (top <= bottom)
    {
        throw std::invalid_argument(
            "Orthographic top bound must be greater than bottom.");
    }

    if (near_plane <= 0.0F || far_plane <= near_plane)
    {
        throw std::invalid_argument(
            "Orthographic clipping planes require 0 < near < far.");
    }
}

} // namespace vishwakarma::camera
