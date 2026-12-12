#include <vishwakarma/graphics/VertexLayout.hpp>

#include <catch2/catch_test_macros.hpp>

#include <string>

using namespace vishwakarma::graphics;

namespace {

ShaderProgramDiagnostics shaderInterface() {
    ShaderProgramDiagnostics result;
    result.attributes = {
        {"aPosition", ShaderDataType::FloatVec3, 0x8B51, 0, 1},
        {"aColor", ShaderDataType::FloatVec4, 0x8B52, 1, 1}
    };
    return result;
}

VertexLayout validLayout() {
    return {28, {
        {"aPosition", VertexAttributeFormat::Float3, 0},
        {"aColor", VertexAttributeFormat::Float4, 12}
    }};
}

} // namespace

TEST_CASE("Vertex layout accepts matching reflected float vector attributes") {
    const auto issues = validateVertexLayout(shaderInterface(), validLayout());
    REQUIRE(issues.empty());
    REQUIRE(vertexAttributeFormatSize(VertexAttributeFormat::Float3) == 12);
    REQUIRE(vertexAttributeFormatSize(VertexAttributeFormat::Float4) == 16);
}

TEST_CASE("Vertex layout accepts matching signed and unsigned integer inputs") {
    ShaderProgramDiagnostics diagnostics;
    diagnostics.attributes = {
        {"aIndex", ShaderDataType::Int, 0x1404, 0, 1},
        {"aMask", ShaderDataType::UIntVec2, 0x8DC7, 1, 1}
    };
    const VertexLayout layout{12, {
        {"aIndex", VertexAttributeFormat::Int1, 0},
        {"aMask", VertexAttributeFormat::UInt2, 4}
    }};

    REQUIRE(validateVertexLayout(diagnostics, layout).empty());
    REQUIRE(vertexAttributeFormatSize(VertexAttributeFormat::UInt2) == 8);
}

TEST_CASE("Vertex layout reports missing and mismatched shader attributes") {
    auto layout = validLayout();
    layout.attributes[0].name = "aVertex";
    layout.attributes[1].format = VertexAttributeFormat::Float3;

    const auto issues = validateVertexLayout(shaderInterface(), layout);
    REQUIRE(issues.size() == 2);
    REQUIRE(issues[0].attribute == "aPosition");
    REQUIRE(issues[1].attribute == "aColor");
}

TEST_CASE("Vertex layout validates stride, alignment, and attribute bounds") {
    auto layout = validLayout();
    layout.stride = 20;
    layout.attributes[0].offset = 2;

    const auto issues = validateVertexLayout(shaderInterface(), layout);
    REQUIRE(issues.size() >= 2);
}

TEST_CASE("Vertex layout rejects duplicate names and overlapping byte ranges") {
    const VertexLayout layout{24, {
        {"aPosition", VertexAttributeFormat::Float3, 0},
        {"aPosition", VertexAttributeFormat::Float3, 12},
        {"extra", VertexAttributeFormat::Float4, 8}
    }};
    const auto issues = validateVertexLayout(shaderInterface(), layout);

    bool duplicate = false;
    bool overlap = false;
    for (const auto& issue : issues) {
        duplicate |= issue.message == "Duplicate vertex attribute name";
        overlap |= issue.message == "Vertex attribute byte ranges overlap";
    }
    REQUIRE(duplicate);
    REQUIRE(overlap);
}

TEST_CASE("Vertex layout rejects unsupported reflected types and attribute arrays") {
    ShaderProgramDiagnostics diagnostics;
    diagnostics.attributes = {
        {"aMatrix", ShaderDataType::FloatMat4, 0x8B5C, 0, 1},
        {"aWeights", ShaderDataType::FloatVec4, 0x8B52, 4, 2}
    };
    const VertexLayout layout{32, {
        {"aMatrix", VertexAttributeFormat::Float4, 0},
        {"aWeights", VertexAttributeFormat::Float4, 16}
    }};

    const auto issues = validateVertexLayout(diagnostics, layout);
    REQUIRE(issues.size() == 2);
    REQUIRE(issues[0].message.find("not supported") != std::string::npos);
    REQUIRE(issues[1].message.find("arrays") != std::string::npos);
}

TEST_CASE("Vertex layout allows unused layout attributes") {
    auto layout = validLayout();
    layout.attributes.push_back({"aUnused", VertexAttributeFormat::Float2, 28});
    layout.stride = 36;

    REQUIRE(validateVertexLayout(shaderInterface(), layout).empty());
}

TEST_CASE("Vertex layout reports zero stride and empty attribute names") {
    const VertexLayout layout{0, {{"", VertexAttributeFormat::Float3, 0}}};
    const auto issues = validateVertexLayout(shaderInterface(), layout);
    REQUIRE(issues.size() >= 2);
}
