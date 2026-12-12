#include <vishwakarma/camera/controller/CameraController.hpp>
#include <vishwakarma/camera/controller/OrbitController.hpp>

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
using vishwakarma::camera::OrbitController;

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

TEST_CASE("OrbitController implements the device-independent controller interface")
{
    STATIC_REQUIRE(std::is_base_of_v<CameraController, OrbitController>);
    STATIC_REQUIRE(std::has_virtual_destructor_v<CameraController>);
}

TEST_CASE("OrbitController starts at positive Z looking toward its target")
{
    OrbitController controller;
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.position(), math::Vec3{0.0F, 0.0F, 5.0F});
    require_vec3_near(camera.forward(), math::Vec3{0.0F, 0.0F, -1.0F});
    require_vec3_near(camera.up(), math::Vec3{0.0F, 1.0F, 0.0F});
}

TEST_CASE("OrbitController supports a custom target and distance")
{
    OrbitController controller{math::Vec3{1.0F, 2.0F, 3.0F}, 4.0F};
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.position(), math::Vec3{1.0F, 2.0F, 7.0F});
    require_vec3_near(camera.position() + camera.forward() * 4.0F,
                      math::Vec3{1.0F, 2.0F, 3.0F});
}

TEST_CASE("Positive yaw orbits the camera from positive Z toward positive X")
{
    OrbitController controller;
    controller.set_yaw(std::numbers::pi_v<float> / 2.0F);
    Camera camera;

    controller.apply(camera);

    require_vec3_near(camera.position(), math::Vec3{5.0F, 0.0F, 0.0F});
    require_vec3_near(camera.forward(), math::Vec3{-1.0F, 0.0F, 0.0F});
}

TEST_CASE("Positive pitch raises the camera and aims it down toward the target")
{
    OrbitController controller;
    controller.set_pitch(std::numbers::pi_v<float> / 6.0F);
    Camera camera;

    controller.apply(camera);

    CHECK(camera.position().y == Catch::Approx(2.5F).margin(EPSILON));
    CHECK(camera.forward().y == Catch::Approx(-0.5F).margin(EPSILON));
}

TEST_CASE("Orbit deltas update yaw and clamp pitch")
{
    OrbitController controller;
    controller.set_pitch_limits(-0.5F, 0.5F);

    controller.orbit(0.25F, 0.4F);
    CHECK(controller.yaw() == Catch::Approx(0.25F));
    CHECK(controller.pitch() == Catch::Approx(0.4F));

    controller.orbit(0.25F, 1.0F);
    CHECK(controller.yaw() == Catch::Approx(0.5F));
    CHECK(controller.pitch() == Catch::Approx(0.5F));
}

TEST_CASE("Yaw is wrapped to a bounded equivalent angle")
{
    OrbitController controller;
    controller.set_yaw(5.0F * std::numbers::pi_v<float>);

    CHECK(controller.yaw() == Catch::Approx(std::numbers::pi_v<float>));
}

TEST_CASE("Distance limits clamp constructor and subsequent distance changes")
{
    OrbitController controller{math::Vec3{0.0F}, 50.0F};
    controller.set_distance_limits(1.0F, 10.0F);
    CHECK(controller.distance() == Catch::Approx(10.0F));

    controller.set_distance(0.25F);
    CHECK(controller.distance() == Catch::Approx(1.0F));
    controller.set_distance(8.0F);
    CHECK(controller.distance() == Catch::Approx(8.0F));
}

TEST_CASE("Zoom is exponential and respects configured distance limits")
{
    OrbitController controller;
    controller.set_distance_limits(1.0F, 20.0F);

    controller.zoom(std::log(2.0F));
    CHECK(controller.distance() == Catch::Approx(2.5F));

    controller.zoom(-1000.0F);
    CHECK(controller.distance() == Catch::Approx(20.0F));

    controller.zoom(1000.0F);
    CHECK(controller.distance() == Catch::Approx(1.0F));
}

TEST_CASE("Pan moves the target in the camera screen plane")
{
    OrbitController controller;
    controller.pan(2.0F, 3.0F);
    Camera camera;

    controller.apply(camera);

    require_vec3_near(controller.target(), math::Vec3{2.0F, 3.0F, 0.0F});
    require_vec3_near(camera.position(), math::Vec3{2.0F, 3.0F, 5.0F});
    require_vec3_near(camera.position() + camera.forward() * 5.0F,
                      controller.target());
}

TEST_CASE("Pan follows the camera orientation")
{
    OrbitController controller;
    controller.set_yaw(std::numbers::pi_v<float> / 2.0F);
    controller.pan(2.0F, 0.0F);

    require_vec3_near(controller.target(), math::Vec3{0.0F, 0.0F, -2.0F});
}

TEST_CASE("Changing the target moves the orbit without changing its angles")
{
    OrbitController controller;
    controller.set_yaw(0.5F);
    controller.set_pitch(0.25F);
    controller.set_target({10.0F, 20.0F, 30.0F});
    Camera camera;

    controller.apply(camera);

    CHECK(controller.yaw() == Catch::Approx(0.5F));
    CHECK(controller.pitch() == Catch::Approx(0.25F));
    require_vec3_near(camera.position() - controller.target(),
                      math::Vec3{
                          5.0F * std::cos(0.25F) * std::sin(0.5F),
                          5.0F * std::sin(0.25F),
                          5.0F * std::cos(0.25F) * std::cos(0.5F)
                      });
}

TEST_CASE("Invalid constructor and setter values are rejected")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    CHECK_THROWS_AS(OrbitController(math::Vec3{0.0F}, 0.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrbitController(math::Vec3{nan, 0.0F, 0.0F}, 5.0F), std::invalid_argument);

    OrbitController controller;
    CHECK_THROWS_AS(controller.set_target({0.0F, inf, 0.0F}), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_distance(-1.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_yaw(nan), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_pitch(inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.orbit(nan, 0.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.pan(0.0F, inf), std::invalid_argument);
    CHECK_THROWS_AS(controller.zoom(nan), std::invalid_argument);
}

TEST_CASE("Invalid limit changes preserve the previous controller state")
{
    OrbitController controller;
    controller.set_distance(7.0F);
    controller.set_pitch(0.25F);

    CHECK_THROWS_AS(controller.set_distance_limits(0.0F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(controller.set_distance_limits(5.0F, 5.0F), std::invalid_argument);
    CHECK_THROWS_AS(
        controller.set_pitch_limits(
            -std::numbers::pi_v<float> / 2.0F,
            1.0F),
        std::invalid_argument);
    CHECK_THROWS_AS(controller.set_pitch_limits(0.5F, -0.5F), std::invalid_argument);

    CHECK(controller.distance() == Catch::Approx(7.0F));
    CHECK(controller.pitch() == Catch::Approx(0.25F));
    CHECK(controller.minimum_distance() == Catch::Approx(0.1F));
    CHECK(controller.maximum_distance() == Catch::Approx(10000.0F));
}

TEST_CASE("Controller apply updates camera but does not mutate controller state")
{
    OrbitController controller;
    controller.orbit(0.3F, 0.2F);
    controller.zoom(0.4F);

    const float yaw = controller.yaw();
    const float pitch = controller.pitch();
    const float distance = controller.distance();
    Camera camera;

    controller.apply(camera);
    controller.apply(camera);

    CHECK(controller.yaw() == Catch::Approx(yaw));
    CHECK(controller.pitch() == Catch::Approx(pitch));
    CHECK(controller.distance() == Catch::Approx(distance));
    CHECK(glm::length(camera.orientation()) == Catch::Approx(1.0F));
}
