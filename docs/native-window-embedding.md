# Generic native child-window embedding

Vishwakarma exposes native child-window embedding through its generic platform
`Window` API and has no dependency on an editor/UI framework.

## API

```cpp
vishwakarma::platform::WindowDesc desc;
desc.width = 1280;
desc.height = 720;
desc.title = "Embedded Vishwakarma viewport";
desc.decorated = false;
desc.visible = false; // avoid flashing as a top-level window

vishwakarma::platform::Window viewport(desc);
viewport.setNativeParent(parentNativeWindowId);
```

On Linux/X11, `parentNativeWindowId` is an X11 `Window` (XID) represented as
`std::uintptr_t`. The parent must be on the same X display as GLFW. Create the
host parent first, create the Vishwakarma window hidden and undecorated, then
call `setNativeParent()`. Successful reparenting maps the embedded child.

A zero handle throws `std::invalid_argument`. A stale/invalid XID or failed
reparent operation throws `std::runtime_error`.

## Platform support

- **Linux/X11:** Implemented using X11 native access, `XReparentWindow`,
  `XMapWindow`, and synchronized X error checking.
- **Wayland:** Not supported; GLFW's X11 native backend must be active.
- **Windows/macOS:** Native parenting is not implemented in this change.

## Build

The target `native-window` branch already finds X11 on Linux and links
`X11::X11` privately to `vishwakarma_graphics`; this overlay needs no CMake edit.

## Lifecycle and threading

- Create, reparent, resize, poll, and destroy on the owning thread.
- The parent native window must outlive the embedded child.
- Call `setNativeParent()` only after both native windows exist.
- Use `visible = false` before construction; successful reparenting maps the child.
- Resize the child with `Window::setSize()` when the host layout changes.
- Xlib's error handler is process-global. This API serializes its own temporary
  handler changes; applications making unrelated Xlib calls concurrently
  should coordinate error-handler use.

## Verification

An X11 integration test covers valid reparenting, zero handles, and stale
handles; tests skip without an X11 display. This overlay has not been compiled
or run here. Build and run `ctest --test-dir build --output-on-failure` in an
X11 session.
