#include "OpenGLShaderProgram.hpp"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_string.hpp>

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
void fakeDeleteProgram(GLuint program) { g_deletedProgram = program; }
void fakeUseProgram(GLuint program) { g_boundProgram = program; }

GLFunctions makeFunctions() {
    GLFunctions gl{};
    gl.createProgram = fakeCreateProgram;
    gl.attachShader = fakeAttachShader;
    gl.linkProgram = fakeLinkProgram;
    gl.getProgramiv = fakeGetProgramiv;
    gl.getProgramInfoLog = fakeGetProgramInfoLog;
    gl.deleteProgram = fakeDeleteProgram;
    gl.useProgram = fakeUseProgram;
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

TEST_CASE("OpenGLShaderProgram validates required OpenGL entry points") {
    resetMocks();
    GLFunctions gl{};

    REQUIRE_THROWS_AS((OpenGLShaderProgram{gl, {1}}), std::invalid_argument);
}
