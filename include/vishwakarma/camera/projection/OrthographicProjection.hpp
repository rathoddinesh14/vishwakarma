#pragma once

#include <vishwakarma/camera/projection/Projection.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Right-handed orthographic projection using OpenGL clip-space depth.
 *
 * The bounds describe the camera-space rectangle at the near plane.
 * Near and far are positive distances from the camera along its -Z
 * viewing direction; far must be greater than near.
 */
class OrthographicProjection final : public Projection
{
public:
    using Mat4 = Projection::Mat4;

    OrthographicProjection(
        float left,
        float right,
        float bottom,
        float top,
        float near_plane,
        float far_plane);

    [[nodiscard]] float left() const noexcept;
    [[nodiscard]] float right() const noexcept;
    [[nodiscard]] float bottom() const noexcept;
    [[nodiscard]] float top() const noexcept;
    [[nodiscard]] float near_plane() const noexcept;
    [[nodiscard]] float far_plane() const noexcept;

    /**
     * @brief Atomically replaces all orthographic bounds.
     * @throws std::invalid_argument if bounds are degenerate or non-finite.
     */
    void set_bounds(
        float left,
        float right,
        float bottom,
        float top,
        float near_plane,
        float far_plane);

    [[nodiscard]] Mat4 projection_matrix() const override;

private:
    static void validate(
        float left,
        float right,
        float bottom,
        float top,
        float near_plane,
        float far_plane);

    float left_;
    float right_;
    float bottom_;
    float top_;
    float near_plane_;
    float far_plane_;
};

} // namespace vishwakarma::camera
