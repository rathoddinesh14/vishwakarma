#include <vishwakarma/camera/projection/OrthographicProjection.hpp>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <limits>
#include <stdexcept>
#include <type_traits>

using vishwakarma::camera::OrthographicProjection;
using vishwakarma::camera::Projection;

TEST_CASE("Orthographic projection implements Projection")
{
    STATIC_REQUIRE(std::is_base_of_v<Projection, OrthographicProjection>);
}

TEST_CASE("Orthographic projection exposes its bounds")
{
    const OrthographicProjection projection(-4.0F, 4.0F, -3.0F, 3.0F, 1.0F, 11.0F);

    CHECK(projection.left() == Catch::Approx(-4.0F));
    CHECK(projection.right() == Catch::Approx(4.0F));
    CHECK(projection.bottom() == Catch::Approx(-3.0F));
    CHECK(projection.top() == Catch::Approx(3.0F));
    CHECK(projection.near_plane() == Catch::Approx(1.0F));
    CHECK(projection.far_plane() == Catch::Approx(11.0F));
}

TEST_CASE("Orthographic matrix follows right-handed OpenGL depth convention")
{
    const OrthographicProjection projection(-2.0F, 2.0F, -1.0F, 3.0F, 1.0F, 11.0F);
    const auto matrix = projection.projection_matrix();

    CHECK(matrix[0][0] == Catch::Approx(0.5F));
    CHECK(matrix[1][1] == Catch::Approx(0.5F));
    CHECK(matrix[2][2] == Catch::Approx(-0.2F));
    CHECK(matrix[3][0] == Catch::Approx(0.0F));
    CHECK(matrix[3][1] == Catch::Approx(-0.5F));
    CHECK(matrix[3][2] == Catch::Approx(-1.2F));
    CHECK(matrix[3][3] == Catch::Approx(1.0F));

    // Camera-space z=-near maps to NDC z=-1; z=-far maps to +1.
    const float near_ndc_z = matrix[2][2] * -1.0F + matrix[3][2];
    const float far_ndc_z = matrix[2][2] * -11.0F + matrix[3][2];
    CHECK(near_ndc_z == Catch::Approx(-1.0F));
    CHECK(far_ndc_z == Catch::Approx(1.0F));
}

TEST_CASE("Orthographic bounds update atomically")
{
    OrthographicProjection projection(-1.0F, 1.0F, -1.0F, 1.0F, 0.1F, 100.0F);
    projection.set_bounds(-5.0F, 5.0F, -4.0F, 4.0F, 0.5F, 250.0F);

    CHECK(projection.left() == Catch::Approx(-5.0F));
    CHECK(projection.right() == Catch::Approx(5.0F));
    CHECK(projection.bottom() == Catch::Approx(-4.0F));
    CHECK(projection.top() == Catch::Approx(4.0F));
    CHECK(projection.near_plane() == Catch::Approx(0.5F));
    CHECK(projection.far_plane() == Catch::Approx(250.0F));
}

TEST_CASE("Orthographic projection rejects degenerate and non-finite bounds")
{
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const float inf = std::numeric_limits<float>::infinity();

    CHECK_THROWS_AS(OrthographicProjection(1.0F, 1.0F, -1.0F, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(2.0F, -2.0F, -1.0F, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(-1.0F, 1.0F, 2.0F, 2.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(-1.0F, 1.0F, -1.0F, 1.0F, 0.0F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(-1.0F, 1.0F, -1.0F, 1.0F, 10.0F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(nan, 1.0F, -1.0F, 1.0F, 0.1F, 10.0F), std::invalid_argument);
    CHECK_THROWS_AS(OrthographicProjection(-1.0F, inf, -1.0F, 1.0F, 0.1F, 10.0F), std::invalid_argument);
}

TEST_CASE("Invalid orthographic updates preserve the previous valid state")
{
    OrthographicProjection projection(-2.0F, 2.0F, -3.0F, 3.0F, 0.5F, 50.0F);
    const auto before = projection.projection_matrix();

    CHECK_THROWS_AS(projection.set_bounds(2.0F, -2.0F, -3.0F, 3.0F, 0.5F, 50.0F),
                    std::invalid_argument);
    CHECK(projection.left() == Catch::Approx(-2.0F));
    CHECK(projection.right() == Catch::Approx(2.0F));
    CHECK(projection.bottom() == Catch::Approx(-3.0F));
    CHECK(projection.top() == Catch::Approx(3.0F));
    CHECK(projection.near_plane() == Catch::Approx(0.5F));
    CHECK(projection.far_plane() == Catch::Approx(50.0F));

    const auto after = projection.projection_matrix();
    for (int column = 0; column < 4; ++column)
    {
        for (int row = 0; row < 4; ++row)
        {
            CHECK(after[column][row] == Catch::Approx(before[column][row]));
        }
    }
}
