#include "OpenGLShaderProgram.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <string>
#include <stdexcept>
#include <vector>

using namespace vishwakarma::graphics::detail;

namespace {

GLuint nextProgram = 41;
GLint uniformQueries = 0;
GLint lastLocation = -1;
GLint lastInt = 0;
GLfloat lastFloat = 0.0F;
std::array<GLfloat, 4> lastVector{};
std::array<GLfloat, 16> lastMatrix{};
GLboolean lastTranspose = GL_FALSE;

GLuint createProgram() { return nextProgram; }
void attachShader(GLuint, GLuint) {}
void linkProgram(GLuint) {}
void getProgramiv(GLuint, GLenum pname, GLint* value) {
    *value = pname == GL_LINK_STATUS ? 1 : 0;
}
void getProgramInfoLog(GLuint, GLsizei, GLsizei* written, GLchar*) {
    if (written) *written = 0;
}
void getActiveUniform(GLuint, GLuint, GLsizei, GLsizei* written, GLint*, GLenum*,
                      GLchar*) {
    if (written) *written = 0;
}
void getActiveAttrib(GLuint, GLuint, GLsizei, GLsizei* written, GLint*, GLenum*,
                     GLchar*) {
    if (written) *written = 0;
}
GLint getAttribLocation(GLuint, const GLchar*) { return -1; }
void deleteProgram(GLuint) {}
void useProgram(GLuint) {}
GLint getUniformLocation(GLuint, const GLchar* name) {
    ++uniformQueries;
    return std::string(name) == "inactive" ? -1 : 7;
}
void uniform1i(GLint location, GLint value) { lastLocation = location; lastInt = value; }
void uniform1f(GLint location, GLfloat value) { lastLocation = location; lastFloat = value; }
void uniform2fv(GLint location, GLsizei, const GLfloat* value) {
    lastLocation = location; lastVector[0] = value[0]; lastVector[1] = value[1];
}
void uniform3fv(GLint location, GLsizei, const GLfloat* value) {
    lastLocation = location;
    for (int i = 0; i < 3; ++i) lastVector[static_cast<std::size_t>(i)] = value[i];
}
void uniform4fv(GLint location, GLsizei, const GLfloat* value) {
    lastLocation = location;
    for (int i = 0; i < 4; ++i) lastVector[static_cast<std::size_t>(i)] = value[i];
}
void uniformMatrix4fv(GLint location, GLsizei, GLboolean transpose, const GLfloat* value) {
    lastLocation = location;
    lastTranspose = transpose;
    for (int i = 0; i < 16; ++i) lastMatrix[static_cast<std::size_t>(i)] = value[i];
}

GLFunctions makeFunctions() {
    GLFunctions gl{};
    gl.createProgram = createProgram;
    gl.attachShader = attachShader;
    gl.linkProgram = linkProgram;
    gl.getProgramiv = getProgramiv;
    gl.getProgramInfoLog = getProgramInfoLog;
    gl.getActiveUniform = getActiveUniform;
    gl.getActiveAttrib = getActiveAttrib;
    gl.getAttribLocation = getAttribLocation;
    gl.deleteProgram = deleteProgram;
    gl.useProgram = useProgram;
    gl.getUniformLocation = getUniformLocation;
    gl.uniform1i = uniform1i;
    gl.uniform1f = uniform1f;
    gl.uniform2fv = uniform2fv;
    gl.uniform3fv = uniform3fv;
    gl.uniform4fv = uniform4fv;
    gl.uniformMatrix4fv = uniformMatrix4fv;
    return gl;
}

} // namespace

TEST_CASE("Uniform locations are cached by name") {
    auto gl = makeFunctions();
    uniformQueries = 0;
    OpenGLShaderProgram program(gl, {1, 2});

    REQUIRE(program.uniformLocation("uColor") == 7);
    REQUIRE(program.uniformLocation("uColor") == 7);
    REQUIRE(uniformQueries == 1);
}

TEST_CASE("Integer and floating point uniforms are uploaded") {
    auto gl = makeFunctions();
    OpenGLShaderProgram program(gl, {1});

    program.setUniform("uMode", 3);
    REQUIRE(lastLocation == 7);
    REQUIRE(lastInt == 3);

    program.setUniform("uOpacity", 0.75F);
    REQUIRE(lastLocation == 7);
    REQUIRE(lastFloat == 0.75F);
}

TEST_CASE("Vector uniforms upload two three and four components") {
    auto gl = makeFunctions();
    OpenGLShaderProgram program(gl, {1});

    program.setUniform("uOffset", std::array<GLfloat, 2>{1.0F, 2.0F});
    REQUIRE(lastVector[0] == 1.0F);
    REQUIRE(lastVector[1] == 2.0F);

    program.setUniform("uDirection", std::array<GLfloat, 3>{3.0F, 4.0F, 5.0F});
    REQUIRE(lastVector[2] == 5.0F);

    program.setUniform("uColor", std::array<GLfloat, 4>{0.1F, 0.2F, 0.3F, 0.4F});
    REQUIRE(lastVector[3] == 0.4F);
}

TEST_CASE("Matrix uniform uploads all sixteen column-major values") {
    auto gl = makeFunctions();
    OpenGLShaderProgram program(gl, {1});
    std::array<GLfloat, 16> matrix{};
    for (std::size_t i = 0; i < matrix.size(); ++i) {
        matrix[i] = static_cast<GLfloat>(i);
    }

    program.setUniformMatrix4("uTransform", matrix);
    REQUIRE(lastLocation == 7);
    REQUIRE(lastTranspose == GL_FALSE);
    REQUIRE(lastMatrix == matrix);
}

TEST_CASE("Inactive uniforms are ignored") {
    auto gl = makeFunctions();
    OpenGLShaderProgram program(gl, {1});
    uniformQueries = 0;

    REQUIRE_NOTHROW(program.setUniform("inactive", 99));
    REQUIRE(uniformQueries == 1);
}

TEST_CASE("Empty uniform names are rejected") {
    auto gl = makeFunctions();
    OpenGLShaderProgram program(gl, {1});
    REQUIRE_THROWS_AS(program.uniformLocation(""), std::invalid_argument);
}
