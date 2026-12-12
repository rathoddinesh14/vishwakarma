#include "OpenGLShader.hpp"

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>

using vishwakarma::graphics::ShaderStage;
using vishwakarma::graphics::detail::toOpenGLShaderType;

TEST_CASE("Every graphics shader stage maps to its OpenGL enum") {
    REQUIRE(toOpenGLShaderType(ShaderStage::Vertex) == GL_VERTEX_SHADER);
    REQUIRE(toOpenGLShaderType(ShaderStage::TessellationControl) ==
            GL_TESS_CONTROL_SHADER);
    REQUIRE(toOpenGLShaderType(ShaderStage::TessellationEvaluation) ==
            GL_TESS_EVALUATION_SHADER);
    REQUIRE(toOpenGLShaderType(ShaderStage::Geometry) == GL_GEOMETRY_SHADER);
    REQUIRE(toOpenGLShaderType(ShaderStage::Fragment) == GL_FRAGMENT_SHADER);
}

TEST_CASE("Invalid shader stage is rejected by OpenGL stage mapping") {
    const auto invalid = static_cast<ShaderStage>(255);
    REQUIRE_THROWS_AS(toOpenGLShaderType(invalid), std::invalid_argument);
}
