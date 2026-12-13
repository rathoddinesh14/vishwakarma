# Vishwakarma

Vishwakarma is an independent C++20 graphics foundation. It provides GLFW
window management, an OpenGL 4.5 core device, a minimal OpenGL function loader,
camera poses and controllers, perspective and orthographic projections, and
interactive rendering samples. Its public headers do not expose GLFW or OpenGL
types.

See [architecture](docs/architecture.md), [lifecycle](docs/lifecycle.md),
[native window embedding](docs/native-window-embedding.md),
[build instructions](docs/build.md), and the [roadmap](docs/roadmap.md).

## Requirements

- CMake 3.25 or newer
- A C++20 compiler
- OpenGL development libraries
- GLFW 3.3 or newer (CMake fetches GLFW 3.4 if it is not installed)
- Catch2 3 is fetched only when tests are enabled and no package is available

On Linux, building GLFW from source also requires the X11 development packages
for Xrandr, Xinerama, Xi, and Xcursor.

## Build

```sh
cmake -S . -B build -DVISHWAKARMA_BUILD_SAMPLES=ON -DVISHWAKARMA_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

The `Vishwakarma::Graphics` target can also be consumed from another CMake
project with `add_subdirectory()`. Public headers are available beneath
`include/vishwakarma`; GLFW, OpenGL, and thread dependencies are private to the
library's implementation and propagated only as link requirements when needed.

Run the triangle sample from a graphical desktop session. For an automated
one-frame render followed by normal RAII shutdown:

```sh
./build/samples/vishwakarma_triangle --frames 1
```

The camera and projection modules can be consumed independently of a window or
graphics backend:

- `camera/core`: `CameraPose`, immutable `CameraSnapshot`, and the public
  `Camera` facade.
- `camera/projection`: graphics-API-independent perspective and orthographic
  projections using OpenGL-style `[-1, 1]` depth.
- `camera/controller`: orbit, first-person, and unrestricted fly controllers.
- `camera-rendering`: `projection * view` is uploaded as a view-projection
  matrix through the graphics device.

Build the graphical demos with samples enabled:

```sh
./build/samples/vishwakarma_camera_triangle
./build/samples/vishwakarma_interactive_camera
```

The interactive lab demonstrates all camera controllers, mouse and keyboard
input, depth configuration, colored cubes, a ground grid, and world axes. See
[camera rendering](docs/camera-rendering.md) and
[interactive camera controls](docs/interactive-camera.md).

## Shader module

The shader module provides shader source loading and validation, OpenGL
compilation/linking, typed uniforms, program reflection, named program caching,
application-polled file watching/reload, uniform buffers, RGBA8 2D textures,
and vertex-layout metadata validation.

Build and run the end-to-end workflow sample:

```sh
cmake --build build --target vishwakarma_shader_workflow --parallel
./build/samples/vishwakarma_shader_workflow
```

See [Shader Module](docs/shader-module.md) for the public API map, resource
lifetime rules, UBO/texture usage, diagnostics, and current limitations.

## Extraction inventory

- `platform/Window`: GLFW window creation, OpenGL context setup, event polling,
  buffer swapping, native parent embedding, and framebuffer resize notifications.
- `graphics`: the minimal device contract, OpenGL device factory, and
  interleaved primitive vertex layout constant.
- `backends/opengl`: GL function loading and OpenGL device implementation,
  including view-projection upload, configurable depth state, frame clearing,
  viewport updates, and point/line/triangle draws.
- `camera`: camera pose/facade, immutable snapshots, projections, and
  device-independent orbit, first-person, and fly controllers.
- `samples/00_triangle`: standalone colored triangle rendering sample and its
  reusable primitive geometry/helper code.
- `samples/01_camera_triangle`: world-space triangle sample using a camera and
  perspective projection.
- `samples/02_interactive_camera`: interactive orbit, first-person, and fly
  camera modes.
- `tests`: graphics API, factory, vertex layout, and sample geometry tests.
- `cmake`: dependency resolution and compiler warning configuration.

## Excluded

Animation, asset, editor, and application-specific systems remain in AnimForge.
The AnimForge math library was not copied; the device API uses a small
`std::array<float, 4>` color value instead. Existing line/point primitive
geometries are retained as sample utilities, but separate line and point
applications are not included. Other graphics backends and advanced rendering
systems are outside the current scope.

## License

MIT. See [LICENSE](LICENSE).
