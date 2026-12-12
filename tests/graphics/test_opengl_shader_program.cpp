#include "OpenGLShaderProgram.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

using namespace vishwakarma::graphics::detail;

namespace {

GLuint g_nextProgram = 41;
GLuint g_deletedProgram = 0;
GLuint g_linkedProgram = 0;
GLuint g_boundProgram = 999;
GLint g_linkStatus = 1;
std::string g_log;
std::vector<GLuint> g_attachedShaders;
GLint g_activeUniforms = 0;
GLint g_activeAttributes = 0;
GLuint g_uniformBlockIndex = 3;
GLuint g_boundUniformBlockProgram = 0;
GLuint g_boundUniformBlockIndex = 0;
GLuint g_uniformBlockBindingPoint = 0;

GLuint fakeCreateProgram() { return g_nextProgram; }
void fakeAttachShader(GLuint program, GLuint shader) {
    g_linkedProgram = program;
    g_attachedShaders.push_back(shader);
}
void fakeLinkProgram(GLuint program) { g_linkedProgram = program; }
void fakeGetProgramiv(GLuint, GLenum pname, GLint* value) {
    if (pname == GL_LINK_STATUS) {
        *value = g_linkStatus;
    } else if (pname == GL_INFO_LOG_LENGTH) {
        *value = static_cast<GLint>(g_log.size() + 1);
    } else if (pname == GL_ACTIVE_UNIFORMS) {
        *value = g_activeUniforms;
    } else if (pname == GL_ACTIVE_UNIFORM_MAX_LENGTH) {
        *value = g_activeUniforms > 0 ? 7 : 0;
    } else if (pname == GL_ACTIVE_ATTRIBUTES) {
        *value = g_activeAttributes;
    } else if (pname == GL_ACTIVE_ATTRIBUTE_MAX_LENGTH) {
        *value = g_activeAttributes > 0 ? 10 : 0;
    } else {
        *value = 0;
    }
}
void fakeGetProgramInfoLog(GLuint, GLsizei capacity, GLsizei* written, GLchar* output) {
    const auto count = static_cast<GLsizei>(g_log.size());
    const auto copied = count < capacity - 1 ? count : capacity - 1;
    for (GLsizei i = 0; i < copied; ++i) output[i] = g_log[static_cast<std::size_t>(i)];
    output[copied] = '\0';
    *written = copied;
}
void fakeGetActiveUniform(GLuint, GLuint, GLsizei, GLsizei* written, GLint* size,
                          GLenum* type, GLchar* name) {
    const std::string uniformName = "uTint";
    std::copy(uniformName.begin(), uniformName.end(), name);
    name[uniformName.size()] = '\0';
    *written = static_cast<GLsizei>(uniformName.size());
    *size = 3;
    *type = 0x8B52;
}
void fakeGetActiveAttrib(GLuint, GLuint, GLsizei, GLsizei* written, GLint* size,
                         GLenum* type, GLchar* name) {
    const std::string attributeName = "aPosition";
    std::copy(attributeName.begin(), attributeName.end(), name);
    name[attributeName.size()] = '\0';
    *written = static_cast<GLsizei>(attributeName.size());
    *size = 1;
    *type = 0x8B51;
}
GLint fakeGetUniformLocation(GLuint, const GLchar* name) {
    return std::string(name) == "uTint" ? 4 : -1;
}
GLint fakeGetAttribLocation(GLuint, const GLchar* name) {
    return std::string(name) == "aPosition" ? 2 : -1;
}
GLuint fakeGetUniformBlockIndex(GLuint, const GLchar* name) {
    return std::string(name) == "CameraData" ? g_uniformBlockIndex : GL_INVALID_INDEX;
}
void fakeUniformBlockBinding(GLuint program, GLuint index, GLuint bindingPoint) {
    g_boundUniformBlockProgram = program;
    g_boundUniformBlockIndex = index;
    g_uniformBlockBindingPoint = bindingPoint;
}
void fakeDeleteProgram(GLuint program) { g_deletedProgram = program; }
void fakeUseProgram(GLuint program) { g_boundProgram = program; }

GLFunctions makeFunctions() {
    GLFunctions gl{};
    gl.createProgram = fakeCreateProgram;
    gl.attachShader = fakeAttachShader;
    gl.linkProgram = fakeLinkProgram;
    gl.getProgramiv = fakeGetProgramiv;
    gl.getProgramInfoLog = fakeGetProgramInfoLog;
    gl.getActiveUniform = fakeGetActiveUniform;
    gl.getActiveAttrib = fakeGetActiveAttrib;
    gl.getAttribLocation = fakeGetAttribLocation;
    gl.getUniformBlockIndex = fakeGetUniformBlockIndex;
    gl.uniformBlockBinding = fakeUniformBlockBinding;
    gl.deleteProgram = fakeDeleteProgram;
    gl.useProgram = fakeUseProgram;
    gl.getUniformLocation = fakeGetUniformLocation;
    return gl;
}

void resetMocks() {
    g_nextProgram = 41;
    g_deletedProgram = 0;
    g_linkedProgram = 0;
    g_boundProgram = 999;
    g_linkStatus = 1;
    g_log.clear();
    g_attachedShaders.clear();
    g_activeUniforms = 0;
    g_activeAttributes = 0;
    g_uniformBlockIndex = 3;
    g_boundUniformBlockProgram = 0;
    g_boundUniformBlockIndex = 0;
    g_uniformBlockBindingPoint = 0;
}

} // namespace

TEST_CASE("OpenGLShaderProgram attaches shaders and links successfully") {
    resetMocks();
    const auto gl = makeFunctions();

    {
        OpenGLShaderProgram program{gl, {11, 12}};
        REQUIRE(program.handle() == 41);
        REQUIRE(g_linkedProgram == 41);
        REQUIRE(g_attachedShaders == std::vector<GLuint>{11, 12});
        REQUIRE(g_deletedProgram == 0);
    }

    REQUIRE(g_deletedProgram == 41);
}

TEST_CASE("OpenGLShaderProgram exposes link log and reflected interface metadata") {
    resetMocks();
    g_log = "driver link note";
    g_activeUniforms = 1;
    g_activeAttributes = 1;
    const auto gl = makeFunctions();

    OpenGLShaderProgram program{gl, {11, 12}};
    const auto& diagnostics = program.diagnostics();

    REQUIRE(diagnostics.linkLog == "driver link note");
    REQUIRE(diagnostics.uniforms.size() == 1);
    REQUIRE(diagnostics.uniforms[0].name == "uTint");
    REQUIRE(diagnostics.uniforms[0].type ==
            vishwakarma::graphics::ShaderDataType::FloatVec4);
    REQUIRE(diagnostics.uniforms[0].backendType == 0x8B52);
    REQUIRE(diagnostics.uniforms[0].location == 4);
    REQUIRE(diagnostics.uniforms[0].arraySize == 3);
    REQUIRE(diagnostics.attributes.size() == 1);
    REQUIRE(diagnostics.attributes[0].name == "aPosition");
    REQUIRE(diagnostics.attributes[0].type ==
            vishwakarma::graphics::ShaderDataType::FloatVec3);
    REQUIRE(diagnostics.attributes[0].backendType == 0x8B51);
    REQUIRE(diagnostics.attributes[0].location == 2);
}

TEST_CASE("OpenGLShaderProgram reports link diagnostics and releases failed program") {
    resetMocks();
    g_linkStatus = 0;
    g_log = "mock link error";
    const auto gl = makeFunctions();

    REQUIRE_THROWS_WITH(
        (OpenGLShaderProgram{gl, {11, 12}}),
        Catch::Matchers::ContainsSubstring("mock link error"));
    REQUIRE(g_deletedProgram == 41);
}

TEST_CASE("OpenGLShaderProgram rejects empty, zero, and duplicate shader handles") {
    resetMocks();
    const auto gl = makeFunctions();

    REQUIRE_THROWS_AS((OpenGLShaderProgram{gl, {}}), std::invalid_argument);
    REQUIRE_THROWS_AS((OpenGLShaderProgram{gl, {0}}), std::invalid_argument);
    REQUIRE_THROWS_AS((OpenGLShaderProgram{gl, {7, 7}}), std::invalid_argument);
    REQUIRE(g_nextProgram == 41);
}

TEST_CASE("OpenGLShaderProgram bind and unbind select the expected program") {
    resetMocks();
    const auto gl = makeFunctions();

    OpenGLShaderProgram program{gl, {5}};
    program.bind();
    REQUIRE(g_boundProgram == program.handle());

    program.unbind();
    REQUIRE(g_boundProgram == 0);
}

TEST_CASE("OpenGLShaderProgram binds active uniform blocks") {
    resetMocks();
    const auto gl = makeFunctions();
    OpenGLShaderProgram program{gl, {5}};

    program.bindUniformBlock("CameraData", 2);

    REQUIRE(g_boundUniformBlockProgram == program.handle());
    REQUIRE(g_boundUniformBlockIndex == g_uniformBlockIndex);
    REQUIRE(g_uniformBlockBindingPoint == 2);
}

TEST_CASE("OpenGLShaderProgram rejects missing uniform blocks") {
    resetMocks();
    const auto gl = makeFunctions();
    OpenGLShaderProgram program{gl, {5}};

    REQUIRE_THROWS_WITH(
        program.bindUniformBlock("MissingBlock", 2),
        "Shader program has no active uniform block named: MissingBlock");
    REQUIRE_THROWS_AS(program.bindUniformBlock("", 2), std::invalid_argument);
}

TEST_CASE("OpenGLShaderProgram validates required OpenGL entry points") {
    resetMocks();
    GLFunctions gl{};

    REQUIRE_THROWS_AS((OpenGLShaderProgram{gl, {1}}), std::invalid_argument);

    auto missingReflectionFunction = makeFunctions();
    missingReflectionFunction.getActiveUniform = nullptr;
    REQUIRE_THROWS_AS(
        (OpenGLShaderProgram{missingReflectionFunction, {1}}),
        std::invalid_argument);
    REQUIRE(g_nextProgram == 41);
}
