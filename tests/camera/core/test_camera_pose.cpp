
#include <vishwakarma/camera/core/CameraPose.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <aryabhatta/math/math.hpp>

#include <cmath>
#include <stdexcept>

namespace math = aryabhatta::math;

namespace
{

constexpr float EPSILON = 1e-5F;

void require_vec3_near(
    const math::Vec3& actual,
    const math::Vec3& expected)
{
    REQUIRE(actual.x == Catch::Approx(expected.x).margin(EPSILON));
    REQUIRE(actual.y == Catch::Approx(expected.y).margin(EPSILON));
    REQUIRE(actual.z == Catch::Approx(expected.z).margin(EPSILON));
}

void require_mat4_near(
    const math::Mat4& actual,
    const math::Mat4& expected)
{
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            REQUIRE(
                actual[column][row] ==
                Catch::Approx(expected[column][row]).margin(EPSILON));
        }
    }
}

} // namespace

TEST_CASE("CameraPose initializes to identity state", "[camera][core]")
{
    vishwakarma::camera::CameraPose pose;

    require_vec3_near(pose.position(), math::Vec3{0.0F});
    require_vec3_near(pose.forward(), math::Vec3{0.0F, 0.0F, -1.0F});
    require_vec3_near(pose.up(), math::Vec3{0.0F, 1.0F, 0.0F});
    require_vec3_near(pose.right(), math::Vec3{1.0F, 0.0F, 0.0F});

    REQUIRE(glm::length(pose.orientation()) == Catch::Approx(1.0F));
}

TEST_CASE("CameraPose stores position and orientation", "[camera][core]")
{
    const math::Vec3 position{3.0F, 4.0F, 5.0F};

    const math::Quat orientation =
        math::angle_axis(glm::radians(45.0F), math::UNIT_Y);

    vishwakarma::camera::CameraPose pose{position, orientation};

    require_vec3_near(pose.position(), position);

    REQUIRE(
        glm::abs(glm::dot(pose.orientation(), orientation)) ==
        Catch::Approx(1.0F).margin(EPSILON));
}

TEST_CASE("CameraPose normalizes assigned orientation", "[camera][core]")
{
    vishwakarma::camera::CameraPose pose;

    const math::Quat non_normalized{
        2.0F, 0.0F, 0.0F, 0.0F
    };

    pose.set_orientation(non_normalized);

    REQUIRE(
        glm::length(pose.orientation()) ==
        Catch::Approx(1.0F).margin(EPSILON));
}

TEST_CASE("CameraPose rejects zero orientation quaternion", "[camera][core]")
{
    vishwakarma::camera::CameraPose pose;

    REQUIRE_THROWS_AS(
        pose.set_orientation(math::Quat{0.0F, 0.0F, 0.0F, 0.0F}),
        std::invalid_argument);
}

TEST_CASE("CameraPose computes world transform", "[camera][core]")
{
    const math::Vec3 position{2.0F, 3.0F, 4.0F};

    const math::Quat orientation =
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y);

    vishwakarma::camera::CameraPose pose{position, orientation};

    const math::Mat4 world = pose.world_matrix();

    const math::Vec4 transformed_origin =
        world * math::Vec4{0.0F, 0.0F, 0.0F, 1.0F};

    require_vec3_near(
        math::Vec3{transformed_origin},
        position);
}

TEST_CASE("CameraPose computes inverse view transform", "[camera][core]")
{
    const math::Vec3 position{5.0F, 3.0F, 8.0F};

    const math::Quat orientation =
        math::angle_axis(glm::radians(30.0F), math::UNIT_Y);

    vishwakarma::camera::CameraPose pose{position, orientation};

    const math::Mat4 world = pose.world_matrix();
    const math::Mat4 view = pose.view_matrix();

    const math::Mat4 identity = view * world;

    require_mat4_near(identity, math::Mat4{1.0F});
}

TEST_CASE("CameraPose transforms camera direction vectors", "[camera][core]")
{
    const math::Quat orientation =
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y);

    vishwakarma::camera::CameraPose pose{
        math::Vec3{0.0F},
        orientation
    };

    require_vec3_near(
        pose.forward(),
        math::Vec3{-1.0F, 0.0F, 0.0F});

    require_vec3_near(
        pose.up(),
        math::Vec3{0.0F, 1.0F, 0.0F});

    require_vec3_near(
        pose.right(),
        math::Vec3{0.0F, 0.0F, -1.0F});
}

TEST_CASE("CameraPose supports world-space translation", "[camera][core]")
{
    vishwakarma::camera::CameraPose pose;

    pose.translate_world({1.0F, 2.0F, 3.0F});

    require_vec3_near(
        pose.position(),
        math::Vec3{1.0F, 2.0F, 3.0F});
}

TEST_CASE("CameraPose supports local-space translation", "[camera][core]")
{
    const math::Quat orientation =
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y);

    vishwakarma::camera::CameraPose pose{
        math::Vec3{0.0F},
        orientation
    };

    pose.translate_local({0.0F, 0.0F, -2.0F});

    require_vec3_near(
        pose.position(),
        math::Vec3{-2.0F, 0.0F, 0.0F});
}

TEST_CASE("CameraPose updates transforms after position changes", "[camera][core]")
{
    vishwakarma::camera::CameraPose pose;

    const math::Mat4 initial_world = pose.world_matrix();

    pose.set_position({10.0F, 20.0F, 30.0F});

    const math::Mat4 updated_world = pose.world_matrix();

    REQUIRE(initial_world[3][0] != updated_world[3][0]);
    REQUIRE(initial_world[3][1] != updated_world[3][1]);
    REQUIRE(initial_world[3][2] != updated_world[3][2]);

    require_vec3_near(
        pose.position(),
        math::Vec3{10.0F, 20.0F, 30.0F});
}
