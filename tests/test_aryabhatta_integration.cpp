
#include <aryabhatta/math/math.hpp>

#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_approx.hpp>

#include <type_traits>

namespace math = aryabhatta::math;

TEST_CASE("Aryabhatta exposes expected vector types", "[aryabhatta]")
{
    STATIC_REQUIRE(std::is_same_v<math::Vec3, glm::vec3>);
    STATIC_REQUIRE(std::is_same_v<math::DVec3, glm::dvec3>);

    const math::Vec3 a{1.0F, 2.0F, 3.0F};
    const math::Vec3 b{4.0F, 5.0F, 6.0F};

    const math::Vec3 result = a + b;

    REQUIRE(result.x == 5.0F);
    REQUIRE(result.y == 7.0F);
    REQUIRE(result.z == 9.0F);
}

TEST_CASE("Aryabhatta exposes matrix types", "[aryabhatta]")
{
    STATIC_REQUIRE(std::is_same_v<math::Mat4, glm::mat4>);
    STATIC_REQUIRE(std::is_same_v<math::DMat4, glm::dmat4>);

    const math::Mat4 identity{1.0F};

    REQUIRE(identity[0][0] == 1.0F);
    REQUIRE(identity[1][1] == 1.0F);
    REQUIRE(identity[2][2] == 1.0F);
    REQUIRE(identity[3][3] == 1.0F);
}

TEST_CASE("Aryabhatta exposes quaternion types", "[aryabhatta]")
{
    STATIC_REQUIRE(std::is_same_v<math::Quat, glm::quat>);
    STATIC_REQUIRE(std::is_same_v<math::DQuat, glm::dquat>);

    const math::Quat rotation =
        math::angle_axis(
            glm::radians(90.0F),
            math::UNIT_Y
        );

    const math::Vec3 forward{0.0F, 0.0F, -1.0F};
    const math::Vec3 rotated = rotation * forward;

    REQUIRE(rotated.x == Catch::Approx(-1.0F).margin(0.0001F));
    REQUIRE(rotated.z == Catch::Approx(0.0F).margin(0.0001F));
}

TEST_CASE("Aryabhatta transform produces a transformation matrix", "[aryabhatta]")
{
    math::Transform transform;

    transform.translation = {2.0F, 3.0F, 4.0F};
    transform.scale = {2.0F, 2.0F, 2.0F};

    const math::Mat4 matrix = transform.to_mat4();

    REQUIRE(matrix[3][0] == 2.0F);
    REQUIRE(matrix[3][1] == 3.0F);
    REQUIRE(matrix[3][2] == 4.0F);

    REQUIRE(matrix[0][0] == 2.0F);
    REQUIRE(matrix[1][1] == 2.0F);
    REQUIRE(matrix[2][2] == 2.0F);
}

TEST_CASE("Aryabhatta supports double precision transforms", "[aryabhatta]")
{
    math::DTransform transform;

    transform.translation = {1.0, 2.0, 3.0};

    const math::DMat4 matrix = transform.to_mat4();

    STATIC_REQUIRE(std::is_same_v<decltype(matrix), const math::DMat4>);

    REQUIRE(matrix[3][0] == 1.0);
    REQUIRE(matrix[3][1] == 2.0);
    REQUIRE(matrix[3][2] == 3.0);
}

TEST_CASE("Aryabhatta interpolation works with vectors", "[aryabhatta]")
{
    const math::Vec3 a{0.0F, 0.0F, 0.0F};
    const math::Vec3 b{10.0F, 20.0F, 30.0F};

    const math::Vec3 midpoint = math::lerp(a, b, 0.5F);

    REQUIRE(midpoint.x == 5.0F);
    REQUIRE(midpoint.y == 10.0F);
    REQUIRE(midpoint.z == 15.0F);
}
