#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/controller/FlyController.hpp>

#include <aryabhatta/math/math.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <type_traits>

namespace math = aryabhatta::math;
using vishwakarma::camera::Camera;
using vishwakarma::camera::CameraController;
using vishwakarma::camera::FlyController;

namespace
{
constexpr float EPSILON = 1.0e-4F;

void require_vec3_near(const math::Vec3& actual, const math::Vec3& expected)
{
    REQUIRE(actual.x == Catch::Approx(expected.x).margin(EPSILON));
    REQUIRE(actual.y == Catch::Approx(expected.y).margin(EPSILON));
    REQUIRE(actual.z == Catch::Approx(expected.z).margin(EPSILON));
}
} // namespace

TEST_CASE("FlyController implements the device-independent controller interface")
{
    STATIC_REQUIRE(std::is_base_of_v<CameraController, FlyController>);
    STATIC_REQUIRE(std::has_virtual_destructor_v<CameraController>);
}

TEST_CASE("FlyController starts at the origin with identity orientation")
{
    FlyController controller;

    require_vec3_near(controller.position(), math::Vec3{0.0F});
    require_vec3_near(controller.forward(), math::Vec3{0.0F, 0.0F, -1.0F});
    require_vec3_near(controller.right(), math::Vec3{1.0F, 0.0F, 0.0F});
    require_vec3_near(controller.up(), math::Vec3{0.0F, 1.0F, 0.0F});
}

TEST_CASE("FlyController accepts a custom initial position and orientation")
{
    const auto orientation = math::angle_axis(
        std::numbers::pi_v<float> / 2.0F, math::Vec3{0.0F, 1.0F, 0.0F});
    FlyController controller{math::Vec3{1.0F, 2.0F, 3.0F}, orientation};

    require_vec3_near(controller.position(), math::Vec3{1.0F, 2.0F, 3.0F});
    require_vec3_near(controller.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
}

TEST_CASE("FlyController supports unrestricted pitch through vertical orientation")
{
    FlyController controller;
    controller.rotate_local(0.0F, std::numbers::pi_v<float> / 2.0F, 0.0F);

    require_vec3_near(controller.forward(), math::Vec3{0.0F, 1.0F, 0.0F});
}

TEST_CASE("FlyController applies yaw, pitch, and roll in local frame")
{
    FlyController controller;
    controller.rotate_local(
        std::numbers::pi_v<float> / 2.0F, 0.0F, 0.0F);

    require_vec3_near(controller.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
    CHECK(glm::length(controller.orientation()) == Catch::Approx(1.0F));

    controller.rotate_local(0.0F, 0.0F, std::numbers::pi_v<float> / 2.0F);
    CHECK(glm::length(controller.orientation()) == Catch::Approx(1.0F));
    CHECK(glm::length(controller.up()) == Catch::Approx(1.0F));
    CHECK(glm::length(controller.right()) == Catch::Approx(1.0F));
}

TEST_CASE("FlyController local movement follows its current orientation")
{
    FlyController controller;
    controller.rotate_local(0.0F, std::numbers::pi_v<float> / 2.0F, 0.0F);
    controller.move_forward(3.0F);

    require_vec3_near(controller.position(), math::Vec3{0.0F, 3.0F, 0.0F});
}

TEST_CASE("FlyController exposes right and up movement in camera-local axes")
{
    FlyController controller;
    controller.move_right(2.0F);
    controller.move_up(3.0F);

    require_vec3_near(controller.position(), math::Vec3{2.0F, 3.0F, 0.0F});
}

TEST_CASE("FlyController supports arbitrary local and world displacements")
{
    FlyController controller;
    controller.rotate_local(0.0F, std::numbers::pi_v<float> / 2.0F, 0.0F);
    controller.move_local(math::Vec3{1.0F, 2.0F, 3.0F});

    require_vec3_near(controller.position(), math::Vec3{1.0F, -3.0F, 2.0F});

    controller.move_world(math::Vec3{10.0F, -2.0F, 1.0F});
    require_vec3_near(controller.position(), math::Vec3{11.0F, -5.0F, 3.0F});
}

TEST_CASE("FlyController normalizes orientations supplied by the caller")
{
    FlyController controller;
    controller.set_orientation(math::Quat{2.0F, 0.0F, 0.0F, 0.0F});

    CHECK(glm::length(controller.orientation()) == Catch::Approx(1.0F));
}

TEST_CASE("FlyController applies its state to Camera")
{
    FlyController controller{math::Vec3{4.0F, 5.0F, 6.0F}};
    controller.rotate_local(0.4F, -0.2F, 0.3F);

    Camera camera;
    controller.apply(camera);

    require_vec3_near(camera.position(), controller.position());
    require_vec3_near(camera.forward(), controller.forward());
    require_vec3_near(camera.up(), controller.up());
}

TEST_CASE("FlyController rejects non-finite position, movement, and rotation inputs")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    CHECK_THROWS_AS(FlyController(math::Vec3{nan, 0.0F, 0.0F}), std::invalid_argument);
    CHECK_THROWS_AS(
        FlyController(math::Vec3{0.0F}, math::Quat{0.0F, 0.0F, 0.0F, 0.0F}),
        std::invalid_argument);

    FlyController controller;
    CHECK_THROWS_AS(controller.set_position({inf, 0.0F, 0.0F}), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_orientation(math::Quat{nan, 0.0F, 0.0F, 0.0F}),
                    std::invalid_argument);
    CHECK_THROWS_AS(controller.rotate_local(nan, 0.0F, 0.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.rotate_local(0.0F, inf, 0.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.rotate_local(0.0F, 0.0F, nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_forward(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_local({nan, 0.0F, 0.0F}), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_world({0.0F, inf, 0.0F}), std::invalid_argument);
}

TEST_CASE("FlyController rejects movement that overflows position and preserves state")
{
    FlyController controller{
        math::Vec3{std::numeric_limits<float>::max(), 0.0F, 0.0F}};

    CHECK_THROWS_AS(controller.move_world({std::numeric_limits<float>::max(), 0.0F, 0.0F}),
                    std::invalid_argument);
    require_vec3_near(
        controller.position(),
        math::Vec3{std::numeric_limits<float>::max(), 0.0F, 0.0F});
}

TEST_CASE("FlyController apply does not consume or mutate controller state")
{
    FlyController controller;
    controller.rotate_local(0.2F, 0.3F, 0.4F);
    controller.move_forward(2.0F);

    const auto position = controller.position();
    const auto orientation = controller.orientation();

    Camera camera;
    controller.apply(camera);
    controller.apply(camera);

    require_vec3_near(controller.position(), position);
    CHECK(glm::dot(controller.orientation(), orientation) == Catch::Approx(1.0F));
}
