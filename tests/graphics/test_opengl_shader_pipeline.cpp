#include "OpenGLShaderPipeline.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <stdexcept>
#include <vector>

using namespace vishwakarma::graphics;
using namespace vishwakarma::graphics::detail;

namespace {

std::vector<ShaderSource> validVertexFragment() {
    return {
        {ShaderStage::Vertex, "#version 450 core\nvoid main() {}"},
        {ShaderStage::Fragment, "#version 450 core\nvoid main() {}"}
    };
}

} // namespace

TEST_CASE("Shader pipeline rejects an empty stage set before touching OpenGL") {
    GLFunctions gl{};
    REQUIRE_THROWS_AS((OpenGLShaderPipeline{gl, {}}), std::invalid_argument);
}

TEST_CASE("Shader pipeline requires vertex and fragment stages") {
    GLFunctions gl{};

    const std::vector<ShaderSource> fragmentOnly{
        {ShaderStage::Fragment, "void main() {}"}
    };
    REQUIRE_THROWS_WITH(
        (OpenGLShaderPipeline{gl, fragmentOnly}),
        "A graphics shader pipeline requires a vertex shader");

    const std::vector<ShaderSource> vertexOnly{
        {ShaderStage::Vertex, "void main() {}"}
    };
    REQUIRE_THROWS_WITH(
        (OpenGLShaderPipeline{gl, vertexOnly}),
        "A graphics shader pipeline requires a fragment shader");
}

TEST_CASE("Shader pipeline requires tessellation stages as a pair") {
    GLFunctions gl{};
    auto sources = validVertexFragment();
    sources.emplace_back(ShaderStage::TessellationControl, "void main() {}");

    REQUIRE_THROWS_WITH(
        (OpenGLShaderPipeline{gl, sources}),
        "Tessellation control and evaluation shaders must be supplied together");
}

TEST_CASE("Shader pipeline rejects duplicate stages") {
    GLFunctions gl{};
    auto sources = validVertexFragment();
    sources.emplace_back(ShaderStage::Vertex, "void main() {}");

    REQUIRE_THROWS_WITH(
        (OpenGLShaderPipeline{gl, sources}),
        "Shader pipeline contains duplicate vertex shader stages");
}

TEST_CASE("Shader pipeline validates stages before requiring a GL context") {
    GLFunctions gl{};
    const auto sources = validVertexFragment();

    // The stage combination is valid, so missing GL functions are diagnosed
    // by the first shader compilation attempt rather than by stage validation.
    REQUIRE_THROWS_AS((OpenGLShaderPipeline{gl, sources}), std::invalid_argument);
}
