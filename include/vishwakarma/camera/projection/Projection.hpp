#pragma once

#include <aryabhatta/math/math.hpp>

namespace vishwakarma::camera
{

/**
 * @brief Interface for a camera projection transform.
 *
 * Projection is independent of CameraPose and graphics API state.
 * Matrices follow Aryabhatta/GLM's column-major convention and use
 * OpenGL-compatible right-handed clip space (NDC depth in [-1, 1]).
 */
class Projection
{
public:
    using Mat4 = aryabhatta::math::Mat4;

    virtual ~Projection() = default;

    /** @brief Returns the projection matrix by value. */
    [[nodiscard]] virtual Mat4 projection_matrix() const = 0;
};

} // namespace vishwakarma::camera
