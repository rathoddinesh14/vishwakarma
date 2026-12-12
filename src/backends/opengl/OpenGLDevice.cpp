#include "OpenGLDevice.hpp"

#include "GlLoader.hpp"
#include "OpenGLShaderProgramResource.hpp"
#include "OpenGLTexture2DResource.hpp"
#include "OpenGLUniformBufferResource.hpp"
#include "../../platform/WindowState.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <GLFW/glfw3.h>

/// OpenGL implementation of the backend-neutral graphics device contract.
namespace vishwakarma::graphics {
namespace {

GLenum toGlDepthCompareOp(DepthCompareOp op) {
    switch (op) {
    case DepthCompareOp::Never: return GL_NEVER;
    case DepthCompareOp::Less: return GL_LESS;
    case DepthCompareOp::Equal: return GL_EQUAL;
    case DepthCompareOp::LessEqual: return GL_LEQUAL;
    case DepthCompareOp::Greater: return GL_GREATER;
    case DepthCompareOp::NotEqual: return GL_NOTEQUAL;
    case DepthCompareOp::GreaterEqual: return GL_GEQUAL;
    case DepthCompareOp::Always: return GL_ALWAYS;
    }
    throw std::invalid_argument("Invalid depth comparison operation");
}

const char* kVertexShader = R"GLSL(
#version 450 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec4 aColor;
uniform mat4 uViewProjection;
out vec4 vColor;
void main() {
    vColor = aColor;
    gl_Position = uViewProjection * vec4(aPos, 1.0);
}
)GLSL";

const char* kFragmentShader = R"GLSL(
#version 450 core
in vec4 vColor;
out vec4 fragColor;
void main() {
    fragColor = vColor;
}
)GLSL";

[[nodiscard]] std::string shaderLog(const GLFunctions& gl, GLuint shader) {
    GLint length = 0;
    gl.getShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
    std::vector<GLchar> log(static_cast<std::size_t>(std::max(length, 1)), '\0');
    GLsizei written = 0;
    gl.getShaderInfoLog(shader, static_cast<GLsizei>(log.size()), &written, log.data());
    return std::string(log.data(), static_cast<std::size_t>(std::max(written, 0)));
}

[[nodiscard]] std::string programLog(const GLFunctions& gl, GLuint program) {
    GLint length = 0;
    gl.getProgramiv(program, GL_INFO_LOG_LENGTH, &length);
    std::vector<GLchar> log(static_cast<std::size_t>(std::max(length, 1)), '\0');
    GLsizei written = 0;
    gl.getProgramInfoLog(program, static_cast<GLsizei>(log.size()), &written, log.data());
    return std::string(log.data(), static_cast<std::size_t>(std::max(written, 0)));
}

[[nodiscard]] GLuint compileShader(const GLFunctions& gl, GLenum type, const char* source) {
    const GLuint shader = gl.createShader(type);
    if (shader == 0) {
        throw std::runtime_error("OpenGL failed to allocate a shader object");
    }

    gl.shaderSource(shader, 1, &source, nullptr);
    gl.compileShader(shader);
    GLint compiled = 0;
    gl.getShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled == 0) {
        const auto log = shaderLog(gl, shader);
        gl.deleteShader(shader);
        throw std::runtime_error("OpenGL shader compilation failed: " + log);
    }
    return shader;
}

} // namespace

OpenGLDevice::OpenGLDevice(std::shared_ptr<platform::detail::WindowState> windowState)
    : m_contextState(std::make_shared<detail::OpenGLContextState>(windowState)),
      m_windowState(std::move(windowState)),
      m_ownerThread(std::this_thread::get_id()),
      m_gl(m_contextState->gl) {
    if (!m_windowState || !m_windowState->window) {
        throw std::invalid_argument("OpenGLDevice requires a live Vishwakarma window");
    }
    if (m_ownerThread != m_windowState->ownerThread) {
        throw std::logic_error("OpenGL device must be created on the window's owning thread");
    }

    m_width = m_windowState->width;
    m_height = m_windowState->height;
    makeContextCurrent();
    m_gl = loadGl(glfwGetProcAddress);
    m_glLoaded = true;

    try {
        createPipeline();
        resize(m_width, m_height);
    } catch (...) {
        glfwMakeContextCurrent(m_windowState->window);
        if (glfwGetCurrentContext() == m_windowState->window) {
            destroyPipeline();
        }
        throw;
    }
}

OpenGLDevice::~OpenGLDevice() noexcept {
    if (m_glLoaded) {
        if (std::this_thread::get_id() != m_ownerThread) {
            std::terminate();
        }
        glfwMakeContextCurrent(m_windowState->window);
        if (glfwGetCurrentContext() == m_windowState->window) {
            destroyPipeline();
        }
    }
}

void OpenGLDevice::makeContextCurrent() const {
    if (std::this_thread::get_id() != m_ownerThread) {
        throw std::logic_error("OpenGL device used from a thread other than its owner");
    }
    if (!m_windowState || !m_windowState->window) {
        throw std::logic_error("OpenGL device has no live window context");
    }
    if (glfwGetCurrentContext() != m_windowState->window) {
        glfwMakeContextCurrent(m_windowState->window);
    }
    if (glfwGetCurrentContext() != m_windowState->window) {
        throw std::runtime_error("Failed to make the OpenGL device context current");
    }
}

void OpenGLDevice::createPipeline() {
    const GLuint vertexShader = compileShader(m_gl, GL_VERTEX_SHADER, kVertexShader);
    GLuint fragmentShader = 0;
    try {
        fragmentShader = compileShader(m_gl, GL_FRAGMENT_SHADER, kFragmentShader);
        m_program = m_gl.createProgram();
        if (m_program == 0) {
            throw std::runtime_error("OpenGL failed to allocate a shader program");
        }
        m_gl.attachShader(m_program, vertexShader);
        m_gl.attachShader(m_program, fragmentShader);
        m_gl.linkProgram(m_program);

        GLint linked = 0;
        m_gl.getProgramiv(m_program, GL_LINK_STATUS, &linked);
        if (linked == 0) {
            throw std::runtime_error("OpenGL shader program linking failed: " +
                                     programLog(m_gl, m_program));
        }
        m_viewProjectionLocation = m_gl.getUniformLocation(m_program, "uViewProjection");
        if (m_viewProjectionLocation < 0) {
            throw std::runtime_error("OpenGL shader is missing uViewProjection uniform");
        }
    } catch (...) {
        m_gl.deleteShader(vertexShader);
        if (fragmentShader != 0) {
            m_gl.deleteShader(fragmentShader);
        }
        if (m_program != 0) {
            m_gl.deleteProgram(m_program);
            m_program = 0;
        }
        throw;
    }
    m_gl.deleteShader(vertexShader);
    m_gl.deleteShader(fragmentShader);

    m_gl.genVertexArrays(1, &m_vao);
    m_gl.genBuffers(1, &m_vbo);
    if (m_vao == 0 || m_vbo == 0) {
        throw std::runtime_error("OpenGL failed to allocate vertex array or buffer objects");
    }

    m_gl.bindVertexArray(m_vao);
    m_gl.bindBuffer(GL_ARRAY_BUFFER, m_vbo);
    const auto stride = static_cast<GLsizei>(7 * sizeof(float));
    m_gl.enableVertexAttribArray(0);
    m_gl.vertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, stride, nullptr);
    m_gl.enableVertexAttribArray(1);
    m_gl.vertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride,
                             reinterpret_cast<const void*>(3 * sizeof(float)));
    m_gl.bindVertexArray(0);
}

void OpenGLDevice::destroyPipeline() noexcept {
    if (m_vbo != 0) {
        m_gl.deleteBuffers(1, &m_vbo);
        m_vbo = 0;
    }
    if (m_vao != 0) {
        m_gl.deleteVertexArrays(1, &m_vao);
        m_vao = 0;
    }
    if (m_program != 0) {
        m_gl.deleteProgram(m_program);
        m_program = 0;
    }
}

void OpenGLDevice::resize(int width, int height) {
    makeContextCurrent();
    m_width = width > 0 ? width : 1;
    m_height = height > 0 ? height : 1;
    m_gl.viewport(0, 0, m_width, m_height);
}

void OpenGLDevice::beginFrame(const Color& clearColor) {
    makeContextCurrent();

    // Always clear depth, even when depth writes are disabled.
    m_gl.depthMask(GL_TRUE);

    m_gl.clearColor(
        clearColor[0],
        clearColor[1],
        clearColor[2],
        clearColor[3]
    );

    m_gl.clear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // Restore the configured depth state for rendering.
    applyDepthState();
}

void OpenGLDevice::setViewProjectionMatrix(const aryabhatta::math::Mat4& matrix) {
    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            if (!std::isfinite(matrix[column][row])) {
                throw std::invalid_argument("View-projection matrix must be finite");
            }
        }
    }
    m_viewProjectionMatrix = matrix;
}

void OpenGLDevice::setDepthState(const DepthState& state) {
    switch (state.compareOp) {
    case DepthCompareOp::Never: case DepthCompareOp::Less:
    case DepthCompareOp::Equal: case DepthCompareOp::LessEqual:
    case DepthCompareOp::Greater: case DepthCompareOp::NotEqual:
    case DepthCompareOp::GreaterEqual: case DepthCompareOp::Always:
        break;
    default:
        throw std::invalid_argument("Invalid depth comparison operation");
    }
    m_depthState = state;
}

std::unique_ptr<IShaderProgram> OpenGLDevice::createShaderProgram(
    const std::vector<ShaderSource>& sources) {
    makeContextCurrent();
    return std::make_unique<detail::OpenGLShaderProgramResource>(
        m_contextState, sources);
}

std::unique_ptr<IUniformBuffer> OpenGLDevice::createUniformBuffer(
    std::size_t byteSize, UniformBufferUsage usage, const void* initialData) {
    makeContextCurrent();
    return std::make_unique<detail::OpenGLUniformBufferResource>(
        m_contextState, byteSize, usage, initialData);
}

std::unique_ptr<ITexture2D> OpenGLDevice::createTexture2D(
    int width, int height, const std::uint8_t* rgbaPixels,
    TextureFilter minFilter, TextureFilter magFilter,
    TextureWrap wrapS, TextureWrap wrapT) {
    makeContextCurrent();
    return std::make_unique<detail::OpenGLTexture2DResource>(
        m_contextState, width, height, rgbaPixels,
        minFilter, magFilter, wrapS, wrapT);
}

void OpenGLDevice::applyDepthState() {
    if (m_depthState.testEnabled) m_gl.enable(GL_DEPTH_TEST);
    else m_gl.disable(GL_DEPTH_TEST);
    m_gl.depthMask(m_depthState.writeEnabled ? GL_TRUE : GL_FALSE);
    m_gl.depthFunc(toGlDepthCompareOp(m_depthState.compareOp));
}

void OpenGLDevice::drawPoints(const float* vertices, std::size_t vertexCount) {
    if (vertexCount == 0) {
        return;
    }
    if (m_gl.pointSize) {
        makeContextCurrent();
        m_gl.pointSize(12.0f);
    }
    drawVertices(GL_POINTS, vertices, vertexCount);
}

void OpenGLDevice::drawPoints(
    const float* vertices,
    std::size_t vertexCount,
    const IShaderProgram& program) {
    if (vertexCount == 0) {
        return;
    }

    const auto* glProgram =
        dynamic_cast<const detail::OpenGLShaderProgramResource*>(&program);
    if (glProgram == nullptr) {
        throw std::invalid_argument(
            "Shader program belongs to an incompatible backend");
    }
    if (!glProgram->usesContext(m_contextState)) {
        throw std::invalid_argument(
            "Shader program belongs to a different OpenGL context");
    }

    if (m_gl.pointSize) {
        makeContextCurrent();
        m_gl.pointSize(12.0f);
    }
    drawVerticesWithProgram(
        GL_POINTS, vertices, vertexCount, glProgram->handle(), false);
}

void OpenGLDevice::drawLines(const float* vertices, std::size_t vertexCount) {
    if (vertexCount < 2 || vertexCount % 2 != 0) {
        return;
    }
    drawVertices(GL_LINES, vertices, vertexCount);
}

void OpenGLDevice::drawLines(
    const float* vertices,
    std::size_t vertexCount,
    const IShaderProgram& program) {
    if (vertexCount < 2 || vertexCount % 2 != 0) {
        return;
    }

    const auto* glProgram =
        dynamic_cast<const detail::OpenGLShaderProgramResource*>(&program);
    if (glProgram == nullptr) {
        throw std::invalid_argument(
            "Shader program belongs to an incompatible backend");
    }
    if (!glProgram->usesContext(m_contextState)) {
        throw std::invalid_argument(
            "Shader program belongs to a different OpenGL context");
    }

    drawVerticesWithProgram(
        GL_LINES, vertices, vertexCount, glProgram->handle(), false);
}

void OpenGLDevice::drawTriangles(const float* vertices, std::size_t vertexCount) {
    if (vertexCount < 3 || vertexCount % 3 != 0) {
        return;
    }
    drawVertices(GL_TRIANGLES, vertices, vertexCount);
}

void OpenGLDevice::drawTriangles(
    const float* vertices,
    std::size_t vertexCount,
    const IShaderProgram& program) {
    if (vertexCount < 3 || vertexCount % 3 != 0) {
        return;
    }

    const auto* glProgram =
        dynamic_cast<const detail::OpenGLShaderProgramResource*>(&program);
    if (glProgram == nullptr) {
        throw std::invalid_argument(
            "Shader program belongs to an incompatible backend");
    }
    if (!glProgram->usesContext(m_contextState)) {
        throw std::invalid_argument(
            "Shader program belongs to a different OpenGL context");
    }

    drawVerticesWithProgram(
        GL_TRIANGLES, vertices, vertexCount, glProgram->handle(), false);
}

void OpenGLDevice::drawVertices(unsigned mode, const float* vertices, std::size_t vertexCount) {
    drawVerticesWithProgram(mode, vertices, vertexCount, m_program, true);
}

void OpenGLDevice::drawVerticesWithProgram(
    unsigned mode,
    const float* vertices,
    std::size_t vertexCount,
    unsigned program,
    bool uploadViewProjection) {
    if (vertices == nullptr) {
        throw std::invalid_argument("Vertex data must not be null for a non-empty draw");
    }
    if (vertexCount == 0) {
        return;
    }
    if (vertexCount > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max()) ||
        vertexCount > std::numeric_limits<std::size_t>::max() / (7 * sizeof(float))) {
        throw std::length_error("Vertex count exceeds OpenGL draw limits");
    }

    makeContextCurrent();
    const auto byteSize = static_cast<GLsizeiptr>(vertexCount * 7 * sizeof(float));
    m_gl.useProgram(program);
    if (uploadViewProjection) {
        m_gl.uniformMatrix4fv(
            m_viewProjectionLocation, 1, GL_FALSE, &m_viewProjectionMatrix[0][0]);
    }
    m_gl.bindVertexArray(m_vao);
    m_gl.bindBuffer(GL_ARRAY_BUFFER, m_vbo);
    m_gl.bufferData(GL_ARRAY_BUFFER, byteSize, vertices, GL_DYNAMIC_DRAW);
    m_gl.drawArrays(mode, 0, static_cast<GLsizei>(vertexCount));
    m_gl.bindVertexArray(0);
}

void OpenGLDevice::endFrame() {}

} // namespace vishwakarma::graphics
