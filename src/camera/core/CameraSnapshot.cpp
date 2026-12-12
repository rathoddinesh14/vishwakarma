
#include <vishwakarma/camera/core/CameraSnapshot.hpp>

/// CameraSnapshot copies every rendering-facing pose value on construction.
namespace vishwakarma::camera
{

CameraSnapshot::CameraSnapshot(const CameraPose& pose)
    : position_(pose.position()),
      orientation_(pose.orientation()),
      world_matrix_(pose.world_matrix()),
      view_matrix_(pose.view_matrix())
{
    // The copy is complete: later CameraPose mutations cannot affect this view.
}

const CameraSnapshot::Vec3& CameraSnapshot::position() const noexcept
{
    return position_;
}

const CameraSnapshot::Quat& CameraSnapshot::orientation() const noexcept
{
    return orientation_;
}

const CameraSnapshot::Mat4& CameraSnapshot::world_matrix() const noexcept
{
    return world_matrix_;
}

const CameraSnapshot::Mat4& CameraSnapshot::view_matrix() const noexcept
{
    return view_matrix_;
}

} // namespace vishwakarma::camera
