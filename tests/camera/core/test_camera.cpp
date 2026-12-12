#include <vishwakarma/camera/core/Camera.hpp>

#include <aryabhatta/math/math.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <stdexcept>
#include <type_traits>
#include <utility>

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

TEST_CASE("Camera initializes with an identity pose", "[camera][core]")
{
    const vishwakarma::camera::Camera camera;

    require_vec3_near(camera.position(), math::Vec3{0.0F});
    require_vec3_near(camera.forward(), math::Vec3{0.0F, 0.0F, -1.0F});
    require_vec3_near(camera.up(), math::Vec3{0.0F, 1.0F, 0.0F});
    require_vec3_near(camera.right(), math::Vec3{1.0F, 0.0F, 0.0F});

    REQUIRE(glm::length(camera.orientation()) == Catch::Approx(1.0F));
}

TEST_CASE("Camera constructs from position and orientation", "[camera][core]")
{
    const math::Vec3 position{3.0F, 4.0F, 5.0F};
    const math::Quat orientation =
        math::angle_axis(glm::radians(45.0F), math::UNIT_Y);

    const vishwakarma::camera::Camera camera{position, orientation};

    require_vec3_near(camera.position(), position);
    REQUIRE(
        glm::abs(glm::dot(camera.orientation(), orientation)) ==
        Catch::Approx(1.0F).margin(EPSILON));
}

TEST_CASE("Camera constructs from an existing CameraPose", "[camera][core]")
{
    const math::Vec3 position{1.0F, 2.0F, 3.0F};
    const math::Quat orientation =
        math::angle_axis(glm::radians(30.0F), math::UNIT_X);
    const vishwakarma::camera::CameraPose pose{position, orientation};

    const vishwakarma::camera::Camera camera{pose};

    require_vec3_near(camera.position(), position);
    REQUIRE(
        glm::abs(glm::dot(camera.orientation(), orientation)) ==
        Catch::Approx(1.0F).margin(EPSILON));
}

TEST_CASE("Camera forwards position and orientation mutations", "[camera][core]")
{
    vishwakarma::camera::Camera camera;

    camera.set_position({4.0F, 5.0F, 6.0F});
    camera.set_orientation(
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y));

    require_vec3_near(camera.position(), math::Vec3{4.0F, 5.0F, 6.0F});
    require_vec3_near(camera.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
}

TEST_CASE("Camera rejects invalid orientation without changing its pose",
          "[camera][core]")
{
    vishwakarma::camera::Camera camera;
    const math::Quat original = camera.orientation();

    REQUIRE_THROWS_AS(
        camera.set_orientation(math::Quat{0.0F, 0.0F, 0.0F, 0.0F}),
        std::invalid_argument);

    REQUIRE(
        glm::abs(glm::dot(camera.orientation(), original)) ==
        Catch::Approx(1.0F).margin(EPSILON));
}

TEST_CASE("Camera supports world-space translation", "[camera][core]")
{
    vishwakarma::camera::Camera camera;

    camera.translate_world({1.0F, 2.0F, 3.0F});

    require_vec3_near(camera.position(), math::Vec3{1.0F, 2.0F, 3.0F});
}

TEST_CASE("Camera supports camera-local translation", "[camera][core]")
{
    const auto orientation =
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y);
    vishwakarma::camera::Camera camera{math::Vec3{0.0F}, orientation};

    camera.translate_local({0.0F, 0.0F, -2.0F});

    require_vec3_near(camera.position(), math::Vec3{-2.0F, 0.0F, 0.0F});
}

TEST_CASE("Camera exposes matrices computed by its pose", "[camera][core]")
{
    const auto orientation =
        math::angle_axis(glm::radians(35.0F), math::UNIT_Y);
    vishwakarma::camera::Camera camera{
        math::Vec3{2.0F, 3.0F, 4.0F},
        orientation
    };

    require_mat4_near(camera.world_matrix(), camera.pose().world_matrix());
    require_mat4_near(camera.view_matrix(), camera.pose().view_matrix());
    require_mat4_near(
        camera.view_matrix() * camera.world_matrix(),
        math::Mat4{1.0F});
}

TEST_CASE("Camera pose accessor is read-only", "[camera][core]")
{
    STATIC_REQUIRE(std::is_same_v<
        decltype(std::declval<vishwakarma::camera::Camera&>().pose()),
        const vishwakarma::camera::CameraPose&>);
}

TEST_CASE("Camera can replace its complete pose", "[camera][core]")
{
    vishwakarma::camera::Camera camera;

    const vishwakarma::camera::CameraPose replacement{
        math::Vec3{7.0F, 8.0F, 9.0F},
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y)
    };

    camera.set_pose(replacement);

    require_vec3_near(camera.position(), math::Vec3{7.0F, 8.0F, 9.0F});
    require_vec3_near(camera.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
}

TEST_CASE("Camera snapshot captures state independently", "[camera][core]")
{
    vishwakarma::camera::Camera camera;
    camera.set_position({1.0F, 2.0F, 3.0F});

    const auto snapshot = camera.snapshot();
    const math::Mat4 captured_world = snapshot.world_matrix();

    camera.set_position({10.0F, 20.0F, 30.0F});
    camera.set_orientation(
        math::angle_axis(glm::radians(90.0F), math::UNIT_Y));

    require_vec3_near(snapshot.position(), math::Vec3{1.0F, 2.0F, 3.0F});
    require_mat4_near(snapshot.world_matrix(), captured_world);
}

TEST_CASE("Camera snapshot reflects the latest camera state", "[camera][core]")
{
    vishwakarma::camera::Camera camera;

    camera.set_position({2.0F, 4.0F, 6.0F});
    const auto snapshot = camera.snapshot();

    require_vec3_near(snapshot.position(), math::Vec3{2.0F, 4.0F, 6.0F});
    require_mat4_near(snapshot.view_matrix(), camera.view_matrix());
}
