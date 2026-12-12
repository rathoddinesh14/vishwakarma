#include "OpenGLUniformBuffer.hpp"

#include <limits>
#include <stdexcept>

namespace vishwakarma::graphics::detail {
namespace {

GLenum toGlUsage(UniformBufferUsage usage) {
    switch (usage) {
    case UniformBufferUsage::StaticDraw: return GL_STATIC_DRAW;
    case UniformBufferUsage::DynamicDraw: return GL_DYNAMIC_DRAW;
    case UniformBufferUsage::StreamDraw: return GL_STREAM_DRAW;
    }
    throw std::invalid_argument("Invalid uniform-buffer usage");
}

void validateFunctions(const GLFunctions& gl) {
    if (gl.genBuffers == nullptr || gl.bindBuffer == nullptr ||
        gl.bufferData == nullptr || gl.deleteBuffers == nullptr ||
        gl.bindBufferBase == nullptr || gl.bufferSubData == nullptr) {
        throw std::invalid_argument(
            "Uniform buffers require glGenBuffers, glBindBuffer, glBufferData, "
            "glDeleteBuffers, glBindBufferBase and glBufferSubData");
    }
}

} // namespace

OpenGLUniformBuffer::OpenGLUniformBuffer(
    const GLFunctions& gl, std::size_t byteSize,
    UniformBufferUsage usage, const void* initialData)
    : m_gl(&gl), m_byteSize(byteSize) {
    validateFunctions(gl);
    if (byteSize == 0) {
        throw std::invalid_argument("Uniform-buffer size must be greater than zero");
    }
    if (byteSize > static_cast<std::size_t>(
                       std::numeric_limits<GLsizeiptr>::max())) {
        throw std::length_error("Uniform-buffer size exceeds OpenGL limits");
    }
    const GLenum glUsage = toGlUsage(usage);

    m_gl->genBuffers(1, &m_handle);
    if (m_handle == 0) {
        throw std::runtime_error("OpenGL failed to allocate a uniform buffer");
    }

    try {
        m_gl->bindBuffer(GL_UNIFORM_BUFFER, m_handle);
        m_gl->bufferData(GL_UNIFORM_BUFFER, static_cast<GLsizeiptr>(byteSize),
                         initialData, glUsage);
        m_gl->bindBuffer(GL_UNIFORM_BUFFER, 0);
    } catch (...) {
        m_gl->deleteBuffers(1, &m_handle);
        m_handle = 0;
        throw;
    }
}

OpenGLUniformBuffer::~OpenGLUniformBuffer() noexcept {
    if (m_handle != 0 && m_gl != nullptr && m_gl->deleteBuffers != nullptr) {
        m_gl->deleteBuffers(1, &m_handle);
    }
}

void OpenGLUniformBuffer::bindBase(std::uint32_t bindingPoint) const {
    if (m_handle == 0 || m_gl == nullptr || m_gl->bindBufferBase == nullptr) {
        throw std::logic_error("Cannot bind an invalid uniform buffer");
    }
    m_gl->bindBufferBase(
        GL_UNIFORM_BUFFER, static_cast<GLuint>(bindingPoint), m_handle);
}

void OpenGLUniformBuffer::update(
    std::size_t offset, const void* data, std::size_t byteCount) {
    if (byteCount == 0) return;
    if (data == nullptr) {
        throw std::invalid_argument("Uniform-buffer update data must not be null");
    }
    if (offset > m_byteSize || byteCount > m_byteSize - offset) {
        throw std::out_of_range("Uniform-buffer update range exceeds allocated size");
    }
    if (offset > static_cast<std::size_t>(
                     std::numeric_limits<GLintptr>::max()) ||
        byteCount > static_cast<std::size_t>(
                        std::numeric_limits<GLsizeiptr>::max())) {
        throw std::length_error("Uniform-buffer update range exceeds OpenGL limits");
    }

    m_gl->bindBuffer(GL_UNIFORM_BUFFER, m_handle);
    m_gl->bufferSubData(GL_UNIFORM_BUFFER, static_cast<GLintptr>(offset),
                        static_cast<GLsizeiptr>(byteCount), data);
    m_gl->bindBuffer(GL_UNIFORM_BUFFER, 0);
}

} // namespace vishwakarma::graphics::detail
