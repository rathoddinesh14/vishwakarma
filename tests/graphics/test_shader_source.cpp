#include <vishwakarma/graphics/ShaderSource.hpp>

#include <catch2/catch_test_macros.hpp>

#include <stdexcept>
#include <string>

using namespace vishwakarma::graphics;

TEST_CASE("ShaderSource owns source and exposes its stage") {
    std::string source = "#version 450 core\nvoid main() {}\n";
    ShaderSource shader{ShaderStage::Vertex, source};

    source.clear();

    REQUIRE(shader.stage() == ShaderStage::Vertex);
    REQUIRE(shader.source() == "#version 450 core\nvoid main() {}\n");
}

TEST_CASE("ShaderSource rejects empty and whitespace-only source") {
    REQUIRE_THROWS_AS((ShaderSource{ShaderStage::Vertex, ""}), std::invalid_argument);
    REQUIRE_THROWS_AS((ShaderSource{ShaderStage::Fragment, " \t\r\n "}),
                      std::invalid_argument);
}

TEST_CASE("All five graphics shader stages have stable names") {
    REQUIRE(toString(ShaderStage::Vertex) == "vertex");
    REQUIRE(toString(ShaderStage::TessellationControl) == "tessellation control");
    REQUIRE(toString(ShaderStage::TessellationEvaluation) == "tessellation evaluation");
    REQUIRE(toString(ShaderStage::Geometry) == "geometry");
    REQUIRE(toString(ShaderStage::Fragment) == "fragment");
}

TEST_CASE("Geometry shader source is represented as a first-class stage") {
    constexpr auto geometrySource = R"GLSL(
#version 450 core
layout(triangles) in;
layout(triangle_strip, max_vertices = 3) out;
void main() {
    for (int i = 0; i < 3; ++i) {
        gl_Position = gl_in[i].gl_Position;
        EmitVertex();
    }
    EndPrimitive();
}
)GLSL";

    ShaderSource shader{ShaderStage::Geometry, geometrySource};

    REQUIRE(shader.stage() == ShaderStage::Geometry);
    REQUIRE(shader.source().find("layout(triangles) in") != std::string::npos);
}
