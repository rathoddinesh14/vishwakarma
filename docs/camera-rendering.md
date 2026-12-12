# Camera Rendering Integration

The graphics device accepts a view-projection matrix through
`IDevice::setViewProjectionMatrix`. The matrix is backend-independent and uses
Aryabhatta/GLM's column-major storage and column-vector convention.

## Matrix composition

For a camera and projection:

```cpp
const auto viewProjection =
    projection.projection_matrix() * camera.view_matrix();

device->setViewProjectionMatrix(viewProjection);
```

The OpenGL vertex shader applies:

```glsl
gl_Position = uViewProjection * vec4(aPos, 1.0);
```

The supplied vertex positions are therefore world-space positions. If an
object has a model transform, compose it on the right:

```cpp
const auto modelViewProjection =
    projection.projection_matrix() * camera.view_matrix() * modelMatrix;
```

The current device API accepts only view-projection state; per-object model
matrices and material state are intentionally left for a later rendering API.

## Backward compatibility

The device initializes its view-projection matrix to identity. Existing
primitive samples that provide normalized-device-coordinate vertices continue
to render without setting a camera matrix.

## Validation

The OpenGL backend rejects a view-projection matrix containing NaN or infinity.
The matrix is uploaded immediately before each draw using the OpenGL uniform
matrix API. Matrix upload uses `transpose = GL_FALSE`, matching the
column-major convention.

## Sample

Build and run:

```bash
cmake -S . -B build
cmake --build build -j"$(nproc)"
./build/samples/vishwakarma_camera_triangle
```

The sample renders a triangle in world space using `Camera` and
`PerspectiveProjection`, and updates the projection aspect ratio on resize.
