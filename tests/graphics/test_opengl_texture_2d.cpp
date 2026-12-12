#include "OpenGLTexture2D.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <utility>
#include <vector>

using namespace vishwakarma::graphics;
using namespace vishwakarma::graphics::detail;

namespace {
GLuint deleted = 0;
GLuint bound = 0;
GLenum activeUnit = 0;
std::vector<std::pair<GLenum, GLint>> textureParameters;
GLint imageWidth = 0;
GLint imageHeight = 0;
GLint unpackAlignment = 0;
GLint updateX = 0;
GLint updateY = 0;
GLint updateWidth = 0;
GLint updateHeight = 0;
GLenum imageFormat = 0;
GLenum imageType = 0;
const void* imageData = nullptr;
GLuint nextTexture = 41;

void genTextures(GLsizei count, GLuint* handle) {
    REQUIRE(count == 1);
    *handle = nextTexture;
}
void deleteTextures(GLsizei count, const GLuint* handle) {
    if (count == 1) deleted = *handle;
}
void bindTexture(GLenum target, GLuint handle) {
    REQUIRE(target == GL_TEXTURE_2D);
    bound = handle;
}
void activeTexture(GLenum unit) { activeUnit = unit; }
void pixelStorei(GLenum pname, GLint value) {
    if (pname == GL_UNPACK_ALIGNMENT) unpackAlignment = value;
}
void texParameteri(GLenum, GLenum pname, GLint value) {
    textureParameters.emplace_back(pname, value);
}
void texImage2D(GLenum, GLint, GLint, GLsizei width, GLsizei height, GLint,
                GLenum format, GLenum type, const void* data) {
    imageWidth = width;
    imageHeight = height;
    imageFormat = format;
    imageType = type;
    imageData = data;
}
void texSubImage2D(GLenum, GLint, GLint x, GLint y, GLsizei width, GLsizei height,
                   GLenum, GLenum, const void*) {
    updateX = x;
    updateY = y;
    updateWidth = width;
    updateHeight = height;
}
GLFunctions makeFunctions() {
    GLFunctions gl{};
    gl.genTextures = genTextures;
    gl.deleteTextures = deleteTextures;
    gl.bindTexture = bindTexture;
    gl.activeTexture = activeTexture;
    gl.pixelStorei = pixelStorei;
    gl.texParameteri = texParameteri;
    gl.texImage2D = texImage2D;
    gl.texSubImage2D = texSubImage2D;
    return gl;
}
void reset() {
    deleted = 0;
    bound = 0;
    activeUnit = 0;
    textureParameters.clear();
    imageWidth = 0;
    imageHeight = 0;
    unpackAlignment = 0;
    updateX = 0;
    updateY = 0;
    updateWidth = 0;
    updateHeight = 0;
    imageFormat = 0;
    imageType = 0;
    imageData = nullptr;
    nextTexture = 41;
}
} // namespace

TEST_CASE("OpenGL 2D texture allocates RGBA8 storage and releases its handle") {
    reset();
    const auto gl = makeFunctions();
    const std::array<std::uint8_t, 16> pixels{};
    {
        OpenGLTexture2D texture(
            gl, 2, 2, pixels.data(), TextureFilter::Linear,
            TextureFilter::Linear, TextureWrap::Repeat, TextureWrap::ClampToEdge);
        REQUIRE(texture.handle() == 41);
        REQUIRE(texture.width() == 2);
        REQUIRE(texture.height() == 2);
        REQUIRE(imageWidth == 2);
        REQUIRE(imageHeight == 2);
        REQUIRE(imageFormat == GL_RGBA);
        REQUIRE(imageType == GL_UNSIGNED_BYTE);
        REQUIRE(imageData == pixels.data());
        REQUIRE(unpackAlignment == 1);
        const std::vector<std::pair<GLenum, GLint>> expectedParameters{
            {GL_TEXTURE_MIN_FILTER, static_cast<GLint>(GL_LINEAR)},
            {GL_TEXTURE_MAG_FILTER, static_cast<GLint>(GL_LINEAR)},
            {GL_TEXTURE_WRAP_S, static_cast<GLint>(GL_REPEAT)},
            {GL_TEXTURE_WRAP_T, static_cast<GLint>(GL_CLAMP_TO_EDGE)}};
        REQUIRE(textureParameters == expectedParameters);
    }
    REQUIRE(deleted == 41);
}

TEST_CASE("OpenGL 2D texture binds to a selected texture unit") {
    reset();
    const auto gl = makeFunctions();
    OpenGLTexture2D texture(
        gl, 1, 1, nullptr, TextureFilter::Nearest,
        TextureFilter::Nearest, TextureWrap::Repeat, TextureWrap::Repeat);
    texture.bind(3);
    REQUIRE(activeUnit == GL_TEXTURE0 + 3);
    REQUIRE(bound == texture.handle());
    REQUIRE_THROWS_AS(
        texture.bind(std::numeric_limits<std::uint32_t>::max()),
        std::out_of_range);
}

TEST_CASE("OpenGL 2D texture updates a valid subrectangle") {
    reset();
    const auto gl = makeFunctions();
    OpenGLTexture2D texture(
        gl, 8, 8, nullptr, TextureFilter::Nearest,
        TextureFilter::Nearest, TextureWrap::ClampToEdge, TextureWrap::ClampToEdge);
    const std::array<std::uint8_t, 16> patch{};
    texture.update(2, 3, 2, 2, patch.data());
    REQUIRE(updateX == 2);
    REQUIRE(updateY == 3);
    REQUIRE(updateWidth == 2);
    REQUIRE(updateHeight == 2);
    REQUIRE(unpackAlignment == 1);
}

TEST_CASE("OpenGL 2D texture rejects invalid dimensions and update rectangles") {
    reset();
    const auto gl = makeFunctions();
    REQUIRE_THROWS_AS(
        (OpenGLTexture2D(gl, 0, 2, nullptr, TextureFilter::Nearest,
                         TextureFilter::Nearest, TextureWrap::Repeat,
                         TextureWrap::Repeat)),
        std::invalid_argument);
    OpenGLTexture2D texture(
        gl, 4, 4, nullptr, TextureFilter::Nearest,
        TextureFilter::Nearest, TextureWrap::Repeat, TextureWrap::Repeat);
    const std::uint8_t pixel = 0;
    REQUIRE_THROWS_AS(
        texture.update(3, 3, 2, 2, &pixel), std::out_of_range);
    REQUIRE_THROWS_AS(
        texture.update(0, 0, 1, 1, nullptr), std::invalid_argument);
    REQUIRE_THROWS_AS(
        (OpenGLTexture2D(gl, 2, 2, nullptr, static_cast<TextureFilter>(99),
                         TextureFilter::Linear, TextureWrap::Repeat,
                         TextureWrap::Repeat)),
        std::invalid_argument);
}
