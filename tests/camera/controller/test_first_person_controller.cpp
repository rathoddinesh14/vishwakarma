#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/controller/FirstPersonController.hpp>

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
using vishwakarma::camera::FirstPersonController;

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

TEST_CASE("FirstPersonController implements the device-independent controller interface")
{
    STATIC_REQUIRE(std::is_base_of_v<CameraController, FirstPersonController>);
    STATIC_REQUIRE(std::has_virtual_destructor_v<CameraController>);
}

TEST_CASE("FirstPersonController starts at origin looking along negative Z")
{
    FirstPersonController controller;
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.position(), math::Vec3{0.0F});
    require_vec3_near(camera.forward(), math::Vec3{0.0F, 0.0F, -1.0F});
    require_vec3_near(camera.up(), math::Vec3{0.0F, 1.0F, 0.0F});
    require_vec3_near(camera.right(), math::Vec3{1.0F, 0.0F, 0.0F});
}

TEST_CASE("FirstPersonController accepts an initial position and angles")
{
    FirstPersonController controller{
        math::Vec3{1.0F, 2.0F, 3.0F},
        std::numbers::pi_v<float> / 2.0F,
        0.0F
    };
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.position(), math::Vec3{1.0F, 2.0F, 3.0F});
    require_vec3_near(camera.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
}

TEST_CASE("Positive yaw turns the view from negative Z toward negative X")
{
    FirstPersonController controller;
    controller.set_yaw(std::numbers::pi_v<float> / 2.0F);
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
    require_vec3_near(camera.right(), math::Vec3{0.0F, 0.0F, -1.0F});
}

TEST_CASE("Positive pitch looks upward")
{
    FirstPersonController controller;
    controller.set_pitch(std::numbers::pi_v<float> / 6.0F);
    Camera camera;

    controller.apply(camera);

    CHECK(camera.forward().y == Catch::Approx(0.5F).margin(EPSILON));
    CHECK(camera.forward().z == Catch::Approx(-0.8660254F).margin(EPSILON));
}

TEST_CASE("Look applies yaw and pitch deltas and clamps pitch")
{
    FirstPersonController controller;
    controller.set_pitch_limits(-0.4F, 0.4F);

    controller.look(0.25F, 0.3F);
    CHECK(controller.yaw() == Catch::Approx(0.25F));
    CHECK(controller.pitch() == Catch::Approx(0.3F));

    controller.look(0.25F, 1.0F);
    CHECK(controller.yaw() == Catch::Approx(0.5F));
    CHECK(controller.pitch() == Catch::Approx(0.4F));
}

TEST_CASE("Yaw wraps to a bounded equivalent angle")
{
    FirstPersonController controller;
    controller.set_yaw(5.0F * std::numbers::pi_v<float>);

    CHECK(controller.yaw() == Catch::Approx(std::numbers::pi_v<float>));
}

TEST_CASE("Forward movement follows the current view direction")
{
    FirstPersonController controller;
    controller.set_yaw(std::numbers::pi_v<float> / 2.0F);
    controller.move_forward(3.0F);

    require_vec3_near(controller.position(), math::Vec3{-3.0F, 0.0F, 0.0F});
}

TEST_CASE("Forward movement includes pitch")
{
    FirstPersonController controller;
    controller.set_pitch(std::numbers::pi_v<float> / 6.0F);
    controller.move_forward(2.0F);

    require_vec3_near(
        controller.position(),
        math::Vec3{0.0F, 1.0F, -1.7320508F});
}

TEST_CASE("Right movement follows the camera right direction")
{
    FirstPersonController controller;
    controller.set_yaw(std::numbers::pi_v<float> / 2.0F);
    controller.move_right(2.0F);

    require_vec3_near(controller.position(), math::Vec3{0.0F, 0.0F, -2.0F});
}

TEST_CASE("Local up and world up movement have distinct semantics")
{
    FirstPersonController controller;
    controller.set_pitch(std::numbers::pi_v<float> / 2.0F - 0.1F);

    controller.move_up(2.0F);
    const math::Vec3 local_up_position = controller.position();

    controller.set_position({0.0F, 0.0F, 0.0F});
    controller.move_world_up(2.0F);

    require_vec3_near(controller.position(), math::Vec3{0.0F, 2.0F, 0.0F});
    CHECK(glm::length(local_up_position - controller.position()) > 1.0F);
}

TEST_CASE("World displacement moves independently of camera orientation")
{
    FirstPersonController controller;
    controller.set_yaw(1.0F);
    controller.move_world({1.0F, 2.0F, 3.0F});

    require_vec3_near(controller.position(), math::Vec3{1.0F, 2.0F, 3.0F});
}

TEST_CASE("Position setter updates the controller position")
{
    FirstPersonController controller;
    controller.set_position({4.0F, 5.0F, 6.0F});

    require_vec3_near(controller.position(), math::Vec3{4.0F, 5.0F, 6.0F});
}

TEST_CASE("Pitch limits clamp the current pitch and reject invalid ranges")
{
    FirstPersonController controller;
    controller.set_pitch(0.8F);
    controller.set_pitch_limits(-0.25F, 0.25F);

    CHECK(controller.pitch() == Catch::Approx(0.25F));
    CHECK_THROWS_AS(
        controller.set_pitch_limits(-std::numbers::pi_v<float> / 2.0F, 1.0F),
        std::invalid_argument);
    CHECK_THROWS_AS(controller.set_pitch_limits(0.5F, -0.5F), std::invalid_argument);
}

TEST_CASE("Non-finite values are rejected")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    CHECK_THROWS_AS(
        FirstPersonController(math::Vec3{nan, 0.0F, 0.0F}),
        std::invalid_argument);

    FirstPersonController controller;
    CHECK_THROWS_AS(controller.set_position({0.0F, inf, 0.0F}), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_yaw(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_pitch(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.look(nan, 0.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_forward(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_right(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_up(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_world_up(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.move_world({0.0F, nan, 0.0F}), std::invalid_argument);
}

TEST_CASE("Movement rejects a non-finite resulting position without mutation")
{
    const float max_float = std::numeric_limits<float>::max();
    FirstPersonController controller{math::Vec3{max_float, 0.0F, 0.0F}};
    const math::Vec3 before = controller.position();

    CHECK_THROWS_AS(controller.move_world({max_float, 0.0F, 0.0F}), std::invalid_argument);
    require_vec3_near(controller.position(), before);
}

TEST_CASE("Apply updates camera pose without mutating controller state")
{
    FirstPersonController controller{
        math::Vec3{1.0F, 2.0F, 3.0F},
        0.4F,
        0.2F
    };
    Camera camera;

    controller.apply(camera);
    const math::Vec3 captured_position = camera.position();
    const math::Vec3 captured_forward = camera.forward();
    controller.apply(camera);

    require_vec3_near(camera.position(), captured_position);
    require_vec3_near(camera.forward(), captured_forward);
    require_vec3_near(controller.position(), math::Vec3{1.0F, 2.0F, 3.0F});
    CHECK(glm::length(camera.orientation()) == Catch::Approx(1.0F));
}
