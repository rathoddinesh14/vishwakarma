#include "GlLoader.hpp"

#include <stdexcept>
#include <string>
#include <vector>

/// Loads and validates the minimal GL 4.5 function table used by the backend.
namespace {
template <typename T>
void loadProc(T& function, GLProcAddress resolver, const char* name,
              std::vector<std::string>& missing) {
    function = reinterpret_cast<T>(resolver(name));
    if (!function) missing.emplace_back(name);
}
}

GLFunctions loadGl(GLProcAddress resolver) {
    if (!resolver) throw std::invalid_argument("OpenGL function loader received a null resolver");
    GLFunctions f;
    std::vector<std::string> missing;
#define VK_LOAD(member, symbol) loadProc(f.member, resolver, symbol, missing)
    VK_LOAD(clearColor, "glClearColor");
    VK_LOAD(clear, "glClear");
    VK_LOAD(viewport, "glViewport");
    VK_LOAD(drawArrays, "glDrawArrays");
    VK_LOAD(pointSize, "glPointSize");
    VK_LOAD(enable, "glEnable");
    VK_LOAD(disable, "glDisable");
    VK_LOAD(depthFunc, "glDepthFunc");
    VK_LOAD(depthMask, "glDepthMask");
    VK_LOAD(genBuffers, "glGenBuffers");
    VK_LOAD(bindBuffer, "glBindBuffer");
    VK_LOAD(bufferData, "glBufferData");
    VK_LOAD(bufferSubData, "glBufferSubData");
    VK_LOAD(deleteBuffers, "glDeleteBuffers");
    VK_LOAD(bindBufferBase, "glBindBufferBase");
    VK_LOAD(genTextures, "glGenTextures");
    VK_LOAD(deleteTextures, "glDeleteTextures");
    VK_LOAD(bindTexture, "glBindTexture");
    VK_LOAD(activeTexture, "glActiveTexture");
    VK_LOAD(texParameteri, "glTexParameteri");
    VK_LOAD(pixelStorei, "glPixelStorei");
    VK_LOAD(texImage2D, "glTexImage2D");
    VK_LOAD(texSubImage2D, "glTexSubImage2D");
    VK_LOAD(genVertexArrays, "glGenVertexArrays");
    VK_LOAD(bindVertexArray, "glBindVertexArray");
    VK_LOAD(deleteVertexArrays, "glDeleteVertexArrays");
    VK_LOAD(enableVertexAttribArray, "glEnableVertexAttribArray");
    VK_LOAD(vertexAttribPointer, "glVertexAttribPointer");
    VK_LOAD(createShader, "glCreateShader");
    VK_LOAD(shaderSource, "glShaderSource");
    VK_LOAD(compileShader, "glCompileShader");
    VK_LOAD(getShaderiv, "glGetShaderiv");
    VK_LOAD(getShaderInfoLog, "glGetShaderInfoLog");
    VK_LOAD(deleteShader, "glDeleteShader");
    VK_LOAD(createProgram, "glCreateProgram");
    VK_LOAD(attachShader, "glAttachShader");
    VK_LOAD(linkProgram, "glLinkProgram");
    VK_LOAD(getProgramiv, "glGetProgramiv");
    VK_LOAD(getProgramInfoLog, "glGetProgramInfoLog");
    VK_LOAD(getActiveUniform, "glGetActiveUniform");
    VK_LOAD(getActiveAttrib, "glGetActiveAttrib");
    VK_LOAD(getAttribLocation, "glGetAttribLocation");
    VK_LOAD(getUniformBlockIndex, "glGetUniformBlockIndex");
    VK_LOAD(uniformBlockBinding, "glUniformBlockBinding");
    VK_LOAD(deleteProgram, "glDeleteProgram");
    VK_LOAD(useProgram, "glUseProgram");
    VK_LOAD(getUniformLocation, "glGetUniformLocation");
    VK_LOAD(uniform1i, "glUniform1i");
    VK_LOAD(uniform1f, "glUniform1f");
    VK_LOAD(uniform2fv, "glUniform2fv");
    VK_LOAD(uniform3fv, "glUniform3fv");
    VK_LOAD(uniform4fv, "glUniform4fv");
    VK_LOAD(uniformMatrix4fv, "glUniformMatrix4fv");
#undef VK_LOAD
    if (!missing.empty()) {
        std::string message = "Missing required OpenGL entry points:";
        for (const auto& name : missing) message += "\n  " + name;
        throw std::runtime_error(message);
    }
    return f;
}
