#include <vishwakarma/graphics/Types.hpp>
#include <catch2/catch_test_macros.hpp>

TEST_CASE("DepthState defaults to conventional depth testing") {
    const vishwakarma::graphics::DepthState state;
    REQUIRE(state.testEnabled);
    REQUIRE(state.writeEnabled);
    REQUIRE(state.compareOp == vishwakarma::graphics::DepthCompareOp::Less);
}

TEST_CASE("Depth comparison operations are exposed independently of OpenGL") {
    using vishwakarma::graphics::DepthCompareOp;
    REQUIRE(DepthCompareOp::Never != DepthCompareOp::Always);
    REQUIRE(DepthCompareOp::Less != DepthCompareOp::Greater);
}
