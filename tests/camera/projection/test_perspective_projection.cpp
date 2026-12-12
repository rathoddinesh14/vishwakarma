#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <type_traits>

using vishwakarma::camera::PerspectiveProjection;
using vishwakarma::camera::Projection;

TEST_CASE("Perspective projection implements Projection")
{
    STATIC_REQUIRE(std::is_base_of_v<Projection, PerspectiveProjection>);
    STATIC_REQUIRE(std::has_virtual_destructor_v<Projection>);
}

TEST_CASE("Perspective projection validates and exposes its parameters")
{
    const PerspectiveProjection projection(
        std::numbers::pi_v<float> / 2.0F, 2.0F, 0.1F, 100.0F);

    CHECK(projection.vertical_field_of_view() ==
          Catch::Approx(std::numbers::pi_v<float> / 2.0F));
    CHECK(projection.aspect_ratio() == Catch::Approx(2.0F));
    CHECK(projection.near_plane() == Catch::Approx(0.1F));
    CHECK(projection.far_plane() == Catch::Approx(100.0F));
}

TEST_CASE("Perspective matrix follows right-handed OpenGL depth convention")
{
    const PerspectiveProjection projection(
        std::numbers::pi_v<float> / 2.0F, 1.0F, 1.0F, 10.0F);
    const auto matrix = projection.projection_matrix();

    CHECK(matrix[0][0] == Catch::Approx(1.0F));
    CHECK(matrix[1][1] == Catch::Approx(1.0F));
    CHECK(matrix[2][2] == Catch::Approx(-11.0F / 9.0F));
    CHECK(matrix[2][3] == Catch::Approx(-1.0F));
    CHECK(matrix[3][2] == Catch::Approx(-20.0F / 9.0F));
    CHECK(matrix[0][1] == Catch::Approx(0.0F));
    CHECK(matrix[3][3] == Catch::Approx(0.0F));

    // Camera-space z=-near maps to NDC z=-1; z=-far maps to +1.
    const float near_clip_z = matrix[2][2] * -1.0F + matrix[3][2];
    const float near_clip_w = 1.0F;
    const float far_clip_z = matrix[2][2] * -10.0F + matrix[3][2];
    const float far_clip_w = 10.0F;
    CHECK(near_clip_z / near_clip_w == Catch::Approx(-1.0F));
    CHECK(far_clip_z / far_clip_w == Catch::Approx(1.0F));
}

TEST_CASE("Perspective projection updates all parameters atomically")
{
    PerspectiveProjection projection(1.0F, 1.0F, 0.1F, 50.0F);
    projection.set_parameters(0.8F, 1.5F, 0.5F, 250.0F);

    CHECK(projection.vertical_field_of_view() == Catch::Approx(0.8F));
    CHECK(projection.aspect_ratio() == Catch::Approx(1.5F));
    CHECK(projection.near_plane() == Catch::Approx(0.5F));
    CHECK(projection.far_plane() == Catch::Approx(250.0F));

    projection.set_vertical_field_of_view(0.9F);
    projection.set_aspect_ratio(2.0F);
    projection.set_near_plane(1.0F);
    projection.set_far_plane(500.0F);
    CHECK(projection.vertical_field_of_view() == Catch::Approx(0.9F));
    CHECK(projection.aspect_ratio() == Catch::Approx(2.0F));
    CHECK(projection.near_plane() == Catch::Approx(1.0F));
    CHECK(projection.far_plane() == Catch::Approx(500.0F));
}

TEST_CASE("Perspective projection rejects invalid constructor parameters")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    CHECK_THROWS_AS(PerspectiveProjection(0.0F, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(std::numbers::pi_v<float>, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(1.0F, 0.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(1.0F, 1.0F, 0.0F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(1.0F, 1.0F, 10.0F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(nan, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(PerspectiveProjection(1.0F, inf, 0.1F, 10.0F), std::invalid_argument);
}

TEST_CASE("Invalid perspective updates preserve the previous valid state")
{
    PerspectiveProjection projection(1.0F, 1.5F, 0.2F, 80.0F);
    const auto before = projection.projection_matrix();

    CHECK_THROWS_AS(projection.set_parameters(0.0F, 2.0F, 0.1F, 10.0F),
                    std::invalid_argument);
    CHECK_THROWS_AS(projection.set_near_plane(80.0F), std::invalid_argument);
    CHECK_THROWS_AS(projection.set_far_plane(0.1F), std::invalid_argument);

    CHECK(projection.vertical_field_of_view() == Catch::Approx(1.0F));
    CHECK(projection.aspect_ratio() == Catch::Approx(1.5F));
    CHECK(projection.near_plane() == Catch::Approx(0.2F));
    CHECK(projection.far_plane() == Catch::Approx(80.0F));

    const auto after = projection.projection_matrix();
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            CHECK(after[column][row] == Catch::Approx(before[column][row]));
        }
    }
}
