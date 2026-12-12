#include <vishwakarma/graphics/ShaderValidation.hpp>

#include <catch2/catch_test_macros.hpp>

#include <vector>

using namespace vishwakarma::graphics;

TEST_CASE("Shader validation accepts a vertex and fragment pair") {
    const std::vector<ShaderSource> sources{
        {ShaderStage::Vertex, "#version 330 core\nvoid main() {}"},
        {ShaderStage::Fragment,
         "#version 330 core\nout vec4 c; void main() { c=vec4(1); }"}
    };

    REQUIRE(validateShaderSources(sources).empty());
    REQUIRE(isShaderSourceSetValid(sources));
}

TEST_CASE("Shader validation reports every missing required stage") {
    const std::vector<ShaderSource> sources{
        {ShaderStage::Geometry, "void main() {}"}
    };

    const auto issues = validateShaderSources(sources);
    REQUIRE(issues.size() == 2);
    CHECK(issues[0].code == ShaderValidationCode::MissingVertexStage);
    CHECK(issues[1].code == ShaderValidationCode::MissingFragmentStage);
    CHECK_FALSE(isShaderSourceSetValid(sources));
}

TEST_CASE("Shader validation reports duplicate stages and missing fragment") {
    const std::vector<ShaderSource> sources{
        {ShaderStage::Vertex, "void main() {}"},
        {ShaderStage::Vertex, "void main() {}"}
    };

    const auto issues = validateShaderSources(sources);
    REQUIRE(issues.size() == 2);
    CHECK(issues[0].code == ShaderValidationCode::DuplicateStage);
    CHECK(issues[1].code == ShaderValidationCode::MissingFragmentStage);
}

TEST_CASE("Shader validation requires tessellation stages as a pair") {
    const std::vector<ShaderSource> sources{
        {ShaderStage::Vertex, "void main() {}"},
        {ShaderStage::TessellationControl, "void main() {}"},
        {ShaderStage::Fragment, "void main() {}"}
    };

    const auto issues = validateShaderSources(sources);
    REQUIRE(issues.size() == 1);
    CHECK(issues.front().code ==
          ShaderValidationCode::IncompleteTessellationPair);
}

TEST_CASE("Shader validation rejects an empty pipeline") {
    const std::vector<ShaderSource> sources;
    const auto issues = validateShaderSources(sources);

    REQUIRE(issues.size() == 1);
    CHECK(issues.front().code == ShaderValidationCode::EmptyPipeline);
}

TEST_CASE("Shader validation reports invalid cast shader stages") {
    const std::vector<ShaderSource> sources{
        {static_cast<ShaderStage>(255), "void main() {}"}
    };

    const auto issues = validateShaderSources(sources);
    REQUIRE(issues.size() == 3);
    CHECK(issues[0].code == ShaderValidationCode::InvalidStage);
    CHECK(issues[1].code == ShaderValidationCode::MissingVertexStage);
    CHECK(issues[2].code == ShaderValidationCode::MissingFragmentStage);
    CHECK_FALSE(isShaderSourceSetValid(sources));
}
