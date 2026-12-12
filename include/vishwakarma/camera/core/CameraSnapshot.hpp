
#pragma once

#include <vishwakarma/camera/core/CameraPose.hpp>

namespace vishwakarma::camera
{

class CameraSnapshot
{
public:
    using Vec3 = CameraPose::Vec3;
    using Quat = CameraPose::Quat;
    using Mat4 = CameraPose::Mat4;

    explicit CameraSnapshot(const CameraPose& pose);

    [[nodiscard]] const Vec3& position() const noexcept;
    [[nodiscard]] const Quat& orientation() const noexcept;
    [[nodiscard]] const Mat4& world_matrix() const noexcept;
    [[nodiscard]] const Mat4& view_matrix() const noexcept;

private:
    Vec3 position_;
    Quat orientation_;
    Mat4 world_matrix_;
    Mat4 view_matrix_;
};

} // namespace vishwakarma::camera
