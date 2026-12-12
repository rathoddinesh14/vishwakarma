# Interactive Camera Lab

Build and run:

```bash
cmake -S . -B build -DVISHWAKARMA_BUILD_SAMPLES=ON -DVISHWAKARMA_BUILD_TESTS=ON
cmake --build build -j"$(nproc)"
./build/samples/vishwakarma_interactive_camera
```

The sample opens a 3D scene containing colored cubes, a ground grid, and world
axes. It uses the camera facade, all three camera controllers, perspective
projection, and the OpenGL device's view-projection transform.

## Controls

- `1`: Orbit mode.
  - Left mouse drag: orbit.
  - Right mouse drag: pan.
  - Mouse wheel: zoom.
- `2`: First-person mode.
  - Left mouse drag: look.
  - `W/A/S/D`: move horizontally relative to view.
  - `Q/E`: move down/up along world Y.
  - Mouse wheel: move forward/back.
- `3`: Fly mode.
  - Left mouse drag: look.
  - `W/A/S/D`: move in camera-local horizontal directions.
  - `Q/E`: move down/up in camera-local coordinates.
  - `Z/C`: roll.
  - Mouse wheel: move forward/back.
- `Esc`: quit.

## Depth state

`graphics::DepthState` is backend-independent and exposes:
- `testEnabled`: enable/disable depth comparisons.
- `writeEnabled`: enable/disable depth-buffer writes.
- `compareOp`: `Never`, `Less`, `Equal`, `LessEqual`, `Greater`,
  `NotEqual`, `GreaterEqual`, or `Always`.

`platform::WindowDesc::depthBits` requests a depth buffer at window creation;
the default is 24 bits. The sample enables depth testing, depth writes, and
`Less` comparison.

## Architecture

Input is read in the sample and translated into explicit controller deltas.
The camera controllers remain independent of GLFW and OpenGL. The sample
includes GLFW because it is an application and needs keyboard/mouse state.
