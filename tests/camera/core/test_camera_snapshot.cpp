
#include <vishwakarma/camera/core/CameraPose.hpp>
#include <vishwakarma/camera/core/CameraSnapshot.hpp>

#include <aryabhatta/math/math.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <glm/glm.hpp>

namespace math = aryabhatta::math;
using Catch::Approx;

namespace
{

bool approximately_equal(
    const math::Mat4& lhs,
    const math::Mat4& rhs,
    float tolerance = 0.0001F)
{
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            if (std::abs(lhs[column][row] - rhs[column][row]) >
                tolerance)
            {
                return false;
            }
        }
    }

    return true;
}

} // namespace

TEST_CASE("CameraSnapshot captures the camera position")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(2.0F, 3.0F, 4.0F));

    const vishwakarma::camera::CameraSnapshot snapshot(pose);

    REQUIRE(snapshot.position().x == Approx(2.0F));
    REQUIRE(snapshot.position().y == Approx(3.0F));
    REQUIRE(snapshot.position().z == Approx(4.0F));
}

TEST_CASE("CameraSnapshot captures the camera orientation")
{
    const auto orientation = glm::angleAxis(
        glm::radians(45.0F),
        math::UNIT_Y);

    vishwakarma::camera::CameraPose pose;
    pose.set_orientation(orientation);

    const vishwakarma::camera::CameraSnapshot snapshot(pose);

    REQUIRE(std::abs(
        glm::dot(snapshot.orientation(), orientation)) ==
        Approx(1.0F).margin(0.0001F));
}

TEST_CASE("CameraSnapshot captures the world matrix")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(2.0F, 3.0F, 4.0F));
    pose.set_orientation(glm::angleAxis(
        glm::radians(30.0F),
        math::UNIT_Y));

    const vishwakarma::camera::CameraSnapshot snapshot(pose);

    REQUIRE(approximately_equal(
        snapshot.world_matrix(),
        pose.world_matrix()));
}

TEST_CASE("CameraSnapshot captures the view matrix")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(2.0F, 3.0F, 4.0F));
    pose.set_orientation(glm::angleAxis(
        glm::radians(30.0F),
        math::UNIT_Y));

    const vishwakarma::camera::CameraSnapshot snapshot(pose);

    REQUIRE(approximately_equal(
        snapshot.view_matrix(),
        pose.view_matrix()));
}

TEST_CASE("CameraSnapshot remains unchanged when the source pose changes")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(1.0F, 2.0F, 3.0F));

    const vishwakarma::camera::CameraSnapshot snapshot(pose);
    const math::Mat4 original_world_matrix = snapshot.world_matrix();

    pose.set_position(math::Vec3(10.0F, 20.0F, 30.0F));
    pose.set_orientation(glm::angleAxis(
        glm::radians(90.0F),
        math::UNIT_Y));

    REQUIRE(snapshot.position().x == Approx(1.0F));
    REQUIRE(snapshot.position().y == Approx(2.0F));
    REQUIRE(snapshot.position().z == Approx(3.0F));

    REQUIRE(approximately_equal(
        snapshot.world_matrix(),
        original_world_matrix));
}

TEST_CASE("CameraSnapshot matrices remain mutually consistent")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(5.0F, -2.0F, 8.0F));
    pose.set_orientation(glm::angleAxis(
        glm::radians(60.0F),
        math::UNIT_Y));

    const vishwakarma::camera::CameraSnapshot snapshot(pose);

    const math::Mat4 identity =
        snapshot.view_matrix() * snapshot.world_matrix();

    REQUIRE(approximately_equal(identity, math::Mat4(1.0F)));
}

TEST_CASE("CameraSnapshot is independently copyable")
{
    vishwakarma::camera::CameraPose pose;
    pose.set_position(math::Vec3(1.0F, 2.0F, 3.0F));

    const vishwakarma::camera::CameraSnapshot original(pose);
    const auto copy = original;

    REQUIRE(copy.position().x == Approx(original.position().x));
    REQUIRE(copy.position().y == Approx(original.position().y));
    REQUIRE(copy.position().z == Approx(original.position().z));

    REQUIRE(approximately_equal(
        copy.world_matrix(),
        original.world_matrix()));
}
