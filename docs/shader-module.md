# Shader Module

## Overview

The shader module provides a backend-independent public API with an OpenGL
implementation. It covers source ownership/loading, stage validation,
compilation and linking, program lifetime, typed uniforms, reflection,
resource caching, file watching/reload, uniform buffers, textures, and
vertex-layout metadata validation.

## End-to-end sample

Build and run the complete shader workflow sample:

```sh
cmake -S . -B build -DVISHWAKARMA_BUILD_SAMPLES=ON -DVISHWAKARMA_BUILD_TESTS=ON
cmake --build build --target vishwakarma_shader_workflow --parallel
./build/samples/vishwakarma_shader_workflow
```

The sample demonstrates the supported workflow in this order:

1. Construct owning `ShaderSource` objects.
2. Call `validateShaderSources()` and report all stage-composition issues.
3. Use `ShaderProgramLibrary::getOrCreate()` to cache a linked program.
4. Read `IShaderProgram::diagnostics()` to inspect reflected active inputs.
5. Validate the interleaved CPU vertex record using `validateVertexLayout()`.
6. Set a typed uniform and submit geometry through the custom-program draw API.

The sample uses the current device vertex convention: position `x y z` followed
by color `r g b a`. It does not claim to configure arbitrary vertex arrays;
`VertexLayout` currently validates metadata only.

## Public API map

| Concern | Public API |
|---|---|
| Stage and source ownership | `ShaderStage`, `ShaderSource` |
| File loading | `ShaderSource::fromFile()` |
| Stage-set checks | `validateShaderSources()` |
| Program creation | `IDevice::createShaderProgram()` |
| Program operations | `IShaderProgram` |
| Reflection | `ShaderProgramDiagnostics` |
| Named caching | `ShaderProgramLibrary` |
| File change detection | `ShaderFileWatcher` |
| Vertex metadata checks | `VertexLayout`, `validateVertexLayout()` |
| Uniform buffers | `IUniformBuffer`, `IDevice::createUniformBuffer()` |
| 2D textures | `ITexture2D`, `IDevice::createTexture2D()` |

## Resource and thread lifetime

- Create, bind, update, reload, and destroy OpenGL-backed resources on the
  owning context thread.
- Keep the device/context alive while using its shader library and resources.
- `ShaderProgramLibrary` is thread-confined and the device must outlive it.
- `ShaderFileWatcher` performs filesystem polling only. Poll it from the
  application loop; call `IShaderProgram::reload()` on the context thread.
- A watcher change is acknowledged with `markReloaded()` only after reload
  succeeds. A failed reload remains pending for another attempt.
- Successful reload replaces the pipeline only after the replacement links;
  failed reload leaves the prior linked program intact.

## Uniforms, UBOs, and textures

For ordinary uniforms, bind the program before calling a setter. Inactive or
missing uniform names are harmless no-ops in the OpenGL implementation.

For a uniform buffer:
1. Create it with `IDevice::createUniformBuffer()`.
2. Associate the shader block using `IShaderProgram::bindUniformBlock()`.
3. Bind the buffer to the same indexed binding point using `bindBase()`.
4. Update byte ranges using `IUniformBuffer::update()`.

For a 2D texture:
1. Create an RGBA8 texture with `IDevice::createTexture2D()`.
2. Bind it to a texture unit using `ITexture2D::bind()`.
3. Set the GLSL sampler uniform to that same unit using `setUniform(name, int)`.

The current texture interface is 2D RGBA8; it is not a general image/texture
asset system.

## Validation and driver diagnostics

`validateShaderSources()` checks stage composition only. It does not parse GLSL
or guarantee version/profile support. The OpenGL compiler/linker remain
authoritative for source syntax, stage interfaces, and hardware limits. Their
failure exceptions include the relevant driver information log.

`IShaderProgram::diagnostics()` exposes the most recently linked program's
reflection snapshot. The snapshot is replaced after successful reload and
preserved when reload fails.

## Current limitations

- OpenGL is the implemented backend for shader resources.
- Vertex-layout validation supports scalar and vector float/int/uint inputs;
  matrix, boolean, double, sampler, unknown, and attribute-array inputs are
  reported as unsupported.
- `VertexLayout` is validation metadata only; custom VAO creation, arbitrary
  vertex-buffer management, and indexed drawing are not part of this milestone.
- Shader file watching is application-polled and does not create a worker
  thread or issue OpenGL calls.
- The texture API currently supports 2D RGBA8 textures only.
