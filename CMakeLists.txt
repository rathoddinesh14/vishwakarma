cmake_minimum_required(VERSION 3.25)
project(Vishwakarma VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VISHWAKARMA_BUILD_SAMPLES "Build the OpenGL triangle sample" ON)
option(VISHWAKARMA_BUILD_TESTS "Build unit tests" ON)

include(cmake/Dependencies.cmake)
include(cmake/CompilerWarnings.cmake)

find_package(OpenGL REQUIRED)
find_package(Threads REQUIRED)

vishwakarma_resolve_aryabhatta()
vishwakarma_resolve_glfw()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(X11 REQUIRED)
endif()

# Automatically discover Camera Core, Projection and Controller sources.
file(
    GLOB_RECURSE VISHWAKARMA_CAMERA_SOURCES
    CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/src/camera/*.cpp"
)

add_library(vishwakarma_graphics STATIC
    src/platform/Window.cpp
    src/graphics/DeviceFactory.cpp
    src/graphics/ShaderSource.cpp
    src/graphics/ShaderFileWatcher.cpp
    src/graphics/ShaderProgramLibrary.cpp
    src/graphics/VertexLayout.cpp
    src/graphics/ShaderValidation.cpp
    src/backends/opengl/OpenGLDevice.cpp
    src/backends/opengl/OpenGLShader.cpp
    src/backends/opengl/OpenGLShaderProgram.cpp
    src/backends/opengl/OpenGLShaderPipeline.cpp
    src/backends/opengl/OpenGLShaderProgramResource.cpp
    src/backends/opengl/OpenGLUniformBuffer.cpp
    src/backends/opengl/OpenGLUniformBufferResource.cpp
    src/backends/opengl/OpenGLTexture2D.cpp
    src/backends/opengl/OpenGLTexture2DResource.cpp
    src/backends/opengl/GlLoader.cpp

    ${VISHWAKARMA_CAMERA_SOURCES}
)
add_library(Vishwakarma::Graphics ALIAS vishwakarma_graphics)

target_include_directories(vishwakarma_graphics
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_link_libraries(vishwakarma_graphics
    PUBLIC
        Aryabhatta::Math

    PRIVATE
        ${VISHWAKARMA_GLFW_TARGET}
        OpenGL::GL
        Threads::Threads
)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    target_link_libraries(vishwakarma_graphics PRIVATE X11::X11)
endif()
target_compile_definitions(vishwakarma_graphics PRIVATE GLFW_INCLUDE_NONE=1)
vishwakarma_set_warnings(vishwakarma_graphics)

if(VISHWAKARMA_BUILD_TESTS)
    include(CTest)
endif()

if(VISHWAKARMA_BUILD_SAMPLES)
    add_subdirectory(samples)
endif()

if(VISHWAKARMA_BUILD_TESTS)
    add_subdirectory(tests)
endif()

message(STATUS "Vishwakarma configured")
message(STATUS "  Samples: ${VISHWAKARMA_BUILD_SAMPLES}")
message(STATUS "  Tests  : ${VISHWAKARMA_BUILD_TESTS}")
