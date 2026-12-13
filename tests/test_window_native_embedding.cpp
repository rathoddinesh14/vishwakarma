#include <catch2/catch_test_macros.hpp>
#include <vishwakarma/platform/Window.hpp>

#if defined(__linux__)
#  include <X11/Xlib.h>
#  include <cstdint>
#  include <stdexcept>

TEST_CASE("Window reparents into a valid native X11 window", "[window][x11]") {
    Display* hostDisplay = XOpenDisplay(nullptr);
    if (!hostDisplay) SKIP("Requires an X11 display");
    const ::Window parent = XCreateSimpleWindow(
        hostDisplay, DefaultRootWindow(hostDisplay), 0, 0, 640, 480, 0, 0, 0);
    REQUIRE(parent != 0);
    XMapWindow(hostDisplay, parent);
    XSync(hostDisplay, False);
    {
        vishwakarma::platform::WindowDesc desc;
        desc.decorated = false;
        desc.visible = false;
        vishwakarma::platform::Window child(desc);
        REQUIRE_NOTHROW(child.setNativeParent(static_cast<std::uintptr_t>(parent)));
        child.pollEvents();
        REQUIRE(child.width() > 0);
        REQUIRE(child.height() > 0);
    }
    XDestroyWindow(hostDisplay, parent);
    XCloseDisplay(hostDisplay);
}

TEST_CASE("Window rejects a zero native parent handle", "[window][x11]") {
    vishwakarma::platform::WindowDesc desc;
    desc.visible = false;
    vishwakarma::platform::Window child(desc);
    REQUIRE_THROWS_AS(child.setNativeParent(0), std::invalid_argument);
}

TEST_CASE("Window rejects a stale native X11 parent handle", "[window][x11]") {
    Display* hostDisplay = XOpenDisplay(nullptr);
    if (!hostDisplay) SKIP("Requires an X11 display");
    const ::Window stale = static_cast<::Window>(0xFFFFFFFEU);
    vishwakarma::platform::WindowDesc desc;
    desc.visible = false;
    vishwakarma::platform::Window child(desc);
    REQUIRE_THROWS_AS(
        child.setNativeParent(static_cast<std::uintptr_t>(stale)), std::runtime_error);
    XCloseDisplay(hostDisplay);
}
#endif
