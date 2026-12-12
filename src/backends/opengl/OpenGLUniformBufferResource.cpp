#include "OpenGLUniformBufferResource.hpp"

#include <stdexcept>
#include <utility>

namespace vishwakarma::graphics::detail {

OpenGLUniformBufferResource::OpenGLUniformBufferResource(
    std::shared_ptr<OpenGLContextState> context, std::size_t byteSize,
    UniformBufferUsage usage, const void* initialData)
    : m_context(std::move(context)) {
    if (!m_context) {
        throw std::invalid_argument(
            "Uniform buffer requires a live OpenGL context");
    }
    m_context->makeCurrent();
    m_buffer = std::make_unique<OpenGLUniformBuffer>(
        m_context->gl, byteSize, usage, initialData);
}

OpenGLUniformBufferResource::~OpenGLUniformBufferResource() noexcept {
    if (!m_buffer) return;
    try {
        m_context->makeCurrent();
        m_buffer.reset();
    } catch (...) {
        std::terminate();
    }
}

void OpenGLUniformBufferResource::bindBase(
    std::uint32_t bindingPoint) const {
    m_context->makeCurrent();
    m_buffer->bindBase(bindingPoint);
}

void OpenGLUniformBufferResource::update(
    std::size_t offset, const void* data, std::size_t byteCount) {
    m_context->makeCurrent();
    m_buffer->update(offset, data, byteCount);
}

std::size_t OpenGLUniformBufferResource::size() const noexcept {
    return m_buffer ? m_buffer->size() : 0;
}

} // namespace vishwakarma::graphics::detail
