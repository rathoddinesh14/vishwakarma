#include <vishwakarma/graphics/IDevice.hpp>

#include <aryabhatta/math/math.hpp>

#include <catch2/catch_test_macros.hpp>

#include <type_traits>

namespace
{
using Matrix = aryabhatta::math::Mat4;
using Device = vishwakarma::graphics::IDevice;

static_assert(std::is_same_v<
    decltype(&Device::setViewProjectionMatrix),
    void (Device::*)(const Matrix&)>);
}

TEST_CASE("Graphics device exposes a backend-independent view-projection matrix API")
{
    // Compile-time contract test: the public rendering API uses Aryabhatta
    // matrices and does not require OpenGL or GLFW types.
    SUCCEED();
}
