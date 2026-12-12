#include "OpenGLUniformBuffer.hpp"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

using namespace vishwakarma::graphics;
using namespace vishwakarma::graphics::detail;

namespace {
GLuint nextHandle = 73;
GLuint deletedHandle = 0;
GLuint indexedHandle = 0;
GLuint indexedPoint = 0;
GLenum lastTarget = 0;
GLenum lastUsage = 0;
GLsizeiptr allocatedBytes = 0;
GLintptr updateOffset = 0;
GLsizeiptr updateBytes = 0;
std::vector<unsigned char> uploaded;

void genBuffers(GLsizei count, GLuint* handles) {
    REQUIRE(count == 1);
    *handles = nextHandle;
}
void bindBuffer(GLenum target, GLuint) { lastTarget = target; }
void bufferData(GLenum target, GLsizeiptr bytes, const void* data, GLenum usage) {
    lastTarget = target;
    allocatedBytes = bytes;
    lastUsage = usage;
    uploaded.clear();
    if (data != nullptr && bytes > 0) {
        const auto* first = static_cast<const unsigned char*>(data);
        uploaded.assign(first, first + bytes);
    }
}
void bufferSubData(
    GLenum target, GLintptr offset, GLsizeiptr bytes, const void* data) {
    lastTarget = target;
    updateOffset = offset;
    updateBytes = bytes;
    const auto* first = static_cast<const unsigned char*>(data);
    uploaded.assign(first, first + bytes);
}
void deleteBuffers(GLsizei count, const GLuint* handles) {
    if (count == 1) deletedHandle = *handles;
}
void bindBufferBase(GLenum target, GLuint point, GLuint handle) {
    lastTarget = target;
    indexedPoint = point;
    indexedHandle = handle;
}
GLFunctions functions() {
    GLFunctions gl{};
    gl.genBuffers = genBuffers;
    gl.bindBuffer = bindBuffer;
    gl.bufferData = bufferData;
    gl.bufferSubData = bufferSubData;
    gl.deleteBuffers = deleteBuffers;
    gl.bindBufferBase = bindBufferBase;
    return gl;
}
void reset() {
    nextHandle = 73;
    deletedHandle = 0;
    indexedHandle = 0;
    indexedPoint = 0;
    lastTarget = 0;
    lastUsage = 0;
    allocatedBytes = 0;
    updateOffset = 0;
    updateBytes = 0;
    uploaded.clear();
}
} // namespace

TEST_CASE("Uniform buffer allocates storage and releases its OpenGL handle") {
    reset();
    const auto gl = functions();
    {
        OpenGLUniformBuffer buffer(gl, 64, UniformBufferUsage::DynamicDraw, nullptr);
        REQUIRE(buffer.handle() == 73);
        REQUIRE(buffer.size() == 64);
        REQUIRE(allocatedBytes == 64);
        REQUIRE(lastTarget == GL_UNIFORM_BUFFER);
        REQUIRE(lastUsage == GL_DYNAMIC_DRAW);
    }
    REQUIRE(deletedHandle == 73);
}

TEST_CASE("Uniform buffer supports initial data and all usage hints") {
    reset();
    const auto gl = functions();
    const std::array<std::uint32_t, 2> initial{11, 22};
    OpenGLUniformBuffer staticBuffer(
        gl, sizeof(initial), UniformBufferUsage::StaticDraw, initial.data());
    REQUIRE(uploaded.size() == sizeof(initial));
    REQUIRE(lastUsage == GL_STATIC_DRAW);

    OpenGLUniformBuffer streamBuffer(
        gl, 16, UniformBufferUsage::StreamDraw, nullptr);
    REQUIRE(lastUsage == GL_STREAM_DRAW);
}

TEST_CASE("Uniform buffer binds to the requested indexed binding point") {
    reset();
    const auto gl = functions();
    OpenGLUniformBuffer buffer(gl, 32, UniformBufferUsage::DynamicDraw, nullptr);
    buffer.bindBase(5);
    REQUIRE(lastTarget == GL_UNIFORM_BUFFER);
    REQUIRE(indexedPoint == 5);
    REQUIRE(indexedHandle == buffer.handle());
}

TEST_CASE("Uniform buffer updates a bounded byte range") {
    reset();
    const auto gl = functions();
    OpenGLUniformBuffer buffer(gl, 64, UniformBufferUsage::DynamicDraw, nullptr);
    const std::array<std::uint32_t, 2> values{4, 9};
    buffer.update(12, values.data(), sizeof(values));
    REQUIRE(updateOffset == 12);
    REQUIRE(updateBytes == sizeof(values));
    REQUIRE(lastTarget == GL_UNIFORM_BUFFER);
}

TEST_CASE("Uniform buffer rejects invalid allocations and update ranges") {
    reset();
    const auto gl = functions();
    REQUIRE_THROWS_AS(
        (OpenGLUniformBuffer(gl, 0, UniformBufferUsage::DynamicDraw, nullptr)),
        std::invalid_argument);
    OpenGLUniformBuffer buffer(gl, 16, UniformBufferUsage::DynamicDraw, nullptr);
    const std::uint32_t value = 1;
    REQUIRE_THROWS_AS(
        buffer.update(15, &value, sizeof(value)), std::out_of_range);
    REQUIRE_THROWS_AS(
        buffer.update(0, nullptr, sizeof(value)), std::invalid_argument);
    REQUIRE_NOTHROW(buffer.update(16, nullptr, 0));
}
