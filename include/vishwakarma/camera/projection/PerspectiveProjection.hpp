#pragma once

#include <vishwakarma/camera/projection/Projection.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Right-handed perspective projection using OpenGL clip-space depth.
 *
 * The camera looks along -Z. The field of view is vertical and expressed
 * in radians. Near and far are positive distances from the camera along
 * its -Z viewing direction.
 */
class PerspectiveProjection final : public Projection
{
public:
    using Mat4 = Projection::Mat4;

    PerspectiveProjection(
        float vertical_field_of_view_radians,
        float aspect_ratio,
        float near_plane,
        float far_plane);

    [[nodiscard]] float vertical_field_of_view() const noexcept;
    [[nodiscard]] float aspect_ratio() const noexcept;
    [[nodiscard]] float near_plane() const noexcept;
    [[nodiscard]] float far_plane() const noexcept;

    /**
     * @brief Atomically replaces all projection parameters.
     * @throws std::invalid_argument if any parameter is invalid.
     */
    void set_parameters(
        float vertical_field_of_view_radians,
        float aspect_ratio,
        float near_plane,
        float far_plane);

    void set_vertical_field_of_view(float radians);
    void set_aspect_ratio(float aspect_ratio);
    void set_near_plane(float near_plane);
    void set_far_plane(float far_plane);

    [[nodiscard]] Mat4 projection_matrix() const override;

private:
    static void validate(
        float vertical_field_of_view_radians,
        float aspect_ratio,
        float near_plane,
        float far_plane);

    float vertical_field_of_view_;
    float aspect_ratio_;
    float near_plane_;
    float far_plane_;
};

} // namespace vishwakarma::camera
