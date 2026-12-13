# Generic native child-window embedding

Vishwakarma exposes native child-window embedding through its generic platform
`Window` API. It has no dependency on or knowledge of any editor or UI framework.

## API

```cpp
vishwakarma::platform::WindowDesc desc;
desc.width = 1280;
desc.height = 720;
desc.title = "Embedded Vishwakarma viewport";
desc.decorated = false;

vishwakarma::platform::Window viewport(desc);
viewport.setNativeParent(parentNativeWindowId);
```

On Linux, `parentNativeWindowId` is an X11 `Window` (XID) represented as
`std::uintptr_t`. The parent must be on the same X display as the GLFW window.
Create the parent first, create the Vishwakarma window with `decorated = false`,
then call `setNativeParent()`.

## Platform support

- **Linux/X11:** Implemented with `XReparentWindow`, `XMapWindow`, and `XFlush`.
- **Wayland:** Not supported by this implementation; GLFW's X11 native access
  must be active.
- **Windows/macOS:** `setNativeParent()` currently throws a runtime error.
  Platform-specific implementations can be added independently later.

## Build dependency

On Linux, CMake finds X11 and links `X11::X11` privately to
`vishwakarma_graphics`. GLFW remains the window/context owner.

## Lifecycle and threading

- Create, reparent, resize, poll, and destroy the window on its owning thread.
- The parent native window must outlive the embedded child.
- Call `setNativeParent()` only after both native windows exist.
- The application hosting the parent is responsible for arranging the child's
  size; use `Window::setSize()` when the host layout changes.

## Verification

This overlay has not been built or run against the target checkout here. After
applying it, configure and build the normal project and run the existing CTest
suite. A live X11 test should additionally create a parent X11 window, embed the
Vishwakarma child, resize both, and verify that rendering continues.
