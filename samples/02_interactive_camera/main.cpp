#include <vishwakarma/camera/core/Camera.hpp>
#include <vishwakarma/camera/controller/OrbitController.hpp>
#include <vishwakarma/camera/controller/FirstPersonController.hpp>
#include <vishwakarma/camera/controller/FlyController.hpp>
#include <vishwakarma/camera/projection/PerspectiveProjection.hpp>
#include <vishwakarma/graphics/DeviceFactory.hpp>
#include <vishwakarma/graphics/IDevice.hpp>
#include <vishwakarma/platform/Window.hpp>

#include <GLFW/glfw3.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <exception>
#include <string_view>
#include <vector>

namespace {
using namespace vishwakarma;
using Vec3 = camera::Camera::Vec3;

enum class Mode { Orbit, FirstPerson, Fly };
double g_scroll = 0.0;

void scrollCallback(GLFWwindow*, double, double yOffset) { g_scroll += yOffset; }

void appendVertex(std::vector<float>& out, const Vec3& p,
                  const std::array<float, 4>& c) {
    out.insert(out.end(), {p.x, p.y, p.z, c[0], c[1], c[2], c[3]});
}
void appendTriangle(std::vector<float>& out, const Vec3& a, const Vec3& b,
                    const Vec3& c, const std::array<float, 4>& color) {
    appendVertex(out, a, color); appendVertex(out, b, color); appendVertex(out, c, color);
}
void appendCube(std::vector<float>& out, Vec3 center, float h) {
    const Vec3 p[8] = {
        {center.x-h,center.y-h,center.z-h},{center.x+h,center.y-h,center.z-h},
        {center.x+h,center.y+h,center.z-h},{center.x-h,center.y+h,center.z-h},
        {center.x-h,center.y-h,center.z+h},{center.x+h,center.y-h,center.z+h},
        {center.x+h,center.y+h,center.z+h},{center.x-h,center.y+h,center.z+h}
    };
    const std::array<std::array<int,6>,6> faces{{
        {{0,1,2,0,2,3}}, {{5,4,7,5,7,6}}, {{4,0,3,4,3,7}},
        {{1,5,6,1,6,2}}, {{3,2,6,3,6,7}}, {{4,5,1,4,1,0}}
    }};
    const std::array<std::array<float,4>,6> colors{{
        {{0.9F,0.25F,0.2F,1}},{{0.2F,0.65F,0.95F,1}},
        {{0.2F,0.8F,0.4F,1}},{{0.95F,0.7F,0.2F,1}},
        {{0.7F,0.35F,0.9F,1}},{{0.2F,0.85F,0.8F,1}}
    }};
    for (std::size_t f=0; f<faces.size(); ++f) {
        const auto& q=faces[f]; const auto& c=colors[f];
        appendTriangle(out,p[q[0]],p[q[1]],p[q[2]],c);
        appendTriangle(out,p[q[3]],p[q[4]],p[q[5]],c);
    }
}
std::vector<float> makeGrid() {
    std::vector<float> v;
    const std::array<float,4> c{0.28F,0.31F,0.36F,1};
    for (int i=-10;i<=10;++i) {
        const float x=static_cast<float>(i);
        appendVertex(v,{x,-1.02F,-10},c); appendVertex(v,{x,-1.02F,10},c);
        appendVertex(v,{-10,-1.02F,x},c); appendVertex(v,{10,-1.02F,x},c);
    }
    const std::array<float,4> xAxis{0.95F,0.2F,0.2F,1};
    const std::array<float,4> zAxis{0.2F,0.45F,1.0F,1};
    appendVertex(v,{-10,-1.0F,0},xAxis); appendVertex(v,{10,-1.0F,0},xAxis);
    appendVertex(v,{0,-1.0F,-10},zAxis); appendVertex(v,{0,-1.0F,10},zAxis);
    return v;
}
bool down(GLFWwindow* w, int key) { return glfwGetKey(w,key)==GLFW_PRESS; }
}

int main() {
    using namespace vishwakarma;
    try {
        platform::WindowDesc desc;
        desc.title = "Vishwakarma - Interactive Camera Lab";
        desc.width = 1440; desc.height = 900; desc.depthBits = 24;
        platform::Window window(desc);
        auto device = graphics::createDevice(graphics::Backend::OpenGL, window);
        auto* native = glfwGetCurrentContext();
        glfwSetScrollCallback(native, scrollCallback);

        camera::Camera camera;
        camera::OrbitController orbit{{0.0F,0.0F,0.0F},7.5F};
        camera::FirstPersonController firstPerson{{0.0F,1.0F,8.0F}};
        camera::FlyController fly{{0.0F,1.0F,8.0F}};
        camera::PerspectiveProjection projection{
            60.0F*3.14159265358979323846F/180.0F, 1440.0F/900.0F, 0.1F, 100.0F
        };
        graphics::DepthState depth;
        depth.testEnabled=true; depth.writeEnabled=true;
        depth.compareOp=graphics::DepthCompareOp::Less;
        device->setDepthState(depth);

        std::vector<float> cubes;
        appendCube(cubes,{-2.0F,0.0F,0.0F},0.85F);
        appendCube(cubes,{0.0F,-0.15F,-2.0F},0.85F);
        appendCube(cubes,{2.0F,0.0F,-4.0F},0.85F);
        appendCube(cubes,{0.0F,1.8F,-5.0F},0.65F);
        const auto grid=makeGrid();

        Mode mode=Mode::Orbit;
        bool wasLeft=false, wasRight=false;
        double lastX=0.0,lastY=0.0;
        bool haveCursor=false;
        auto previous=std::chrono::steady_clock::now();
        bool cursorCaptured=false;

        window.setResizeCallback([&](int w,int h){
            device->resize(w,h);
            if(w>0&&h>0) projection.set_aspect_ratio(static_cast<float>(w)/static_cast<float>(h));
        });

        std::printf(
            "Controls: 1 Orbit | 2 First-person | 3 Fly | ESC Quit\n"
            "Orbit: left-drag rotate, right-drag pan, wheel zoom\n"
            "FPS/Fly: left-drag look, WASD move, Q/E down/up, wheel forward/back\n"
            "Fly only: Z/C roll\n");

        while(!window.shouldClose()) {
            window.pollEvents();
            const auto now=std::chrono::steady_clock::now();
            const float dt=std::chrono::duration<float>(now-previous).count();
            previous=now;
            const float move=4.0F*std::min(dt,0.05F);
            const bool left=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_LEFT)==GLFW_PRESS;
            const bool right=glfwGetMouseButton(native,GLFW_MOUSE_BUTTON_RIGHT)==GLFW_PRESS;
            double x=0.0,y=0.0; glfwGetCursorPos(native,&x,&y);
            const double dx=haveCursor?x-lastX:0.0, dy=haveCursor?y-lastY:0.0;
            lastX=x;lastY=y;haveCursor=true;

            if(down(native,GLFW_KEY_ESCAPE)) glfwSetWindowShouldClose(native,GLFW_TRUE);
            if(down(native,GLFW_KEY_1)) mode=Mode::Orbit;
            if(down(native,GLFW_KEY_2)) mode=Mode::FirstPerson;
            if(down(native,GLFW_KEY_3)) mode=Mode::Fly;

            if(mode==Mode::Orbit) {
                if(left) orbit.orbit(static_cast<float>(-dx*0.006),static_cast<float>(-dy*0.006));
                if(right) orbit.pan(static_cast<float>(-dx*0.01),static_cast<float>(dy*0.01));
                if(g_scroll!=0.0) orbit.zoom(static_cast<float>(g_scroll)*0.12F);
                orbit.apply(camera);
            } else {
                const float yaw=left?static_cast<float>(-dx*0.004):0.0F;
                const float pitch=left?static_cast<float>(-dy*0.004):0.0F;
                if(mode==Mode::FirstPerson) {
                    if(left) firstPerson.look(yaw,pitch);
                    if(down(native,GLFW_KEY_W)) firstPerson.move_forward(move);
                    if(down(native,GLFW_KEY_S)) firstPerson.move_forward(-move);
                    if(down(native,GLFW_KEY_D)) firstPerson.move_right(move);
                    if(down(native,GLFW_KEY_A)) firstPerson.move_right(-move);
                    if(down(native,GLFW_KEY_E)) firstPerson.move_world_up(move);
                    if(down(native,GLFW_KEY_Q)) firstPerson.move_world_up(-move);
                    if(g_scroll!=0.0) firstPerson.move_forward(static_cast<float>(g_scroll)*0.5F);
                    firstPerson.apply(camera);
                } else {
                    if(left) fly.rotate_local(yaw,pitch,0.0F);
                    if(down(native,GLFW_KEY_Z)) fly.rotate_local(0,0,move*0.5F);
                    if(down(native,GLFW_KEY_C)) fly.rotate_local(0,0,-move*0.5F);
                    if(down(native,GLFW_KEY_W)) fly.move_forward(move);
                    if(down(native,GLFW_KEY_S)) fly.move_forward(-move);
                    if(down(native,GLFW_KEY_D)) fly.move_right(move);
                    if(down(native,GLFW_KEY_A)) fly.move_right(-move);
                    if(down(native,GLFW_KEY_E)) fly.move_up(move);
                    if(down(native,GLFW_KEY_Q)) fly.move_up(-move);
                    if(g_scroll!=0.0) fly.move_forward(static_cast<float>(g_scroll)*0.5F);
                    fly.apply(camera);
                }
            }
            g_scroll=0.0;
            (void)wasLeft;(void)wasRight;(void)cursorCaptured;
            const auto vp=projection.projection_matrix()*camera.view_matrix();
            device->setViewProjectionMatrix(vp);
            device->beginFrame({0.055F,0.065F,0.085F,1.0F});
            device->drawLines(grid.data(),grid.size()/7);
            device->drawTriangles(cubes.data(),cubes.size()/7);
            device->endFrame();
            window.swapBuffers();
        }
    } catch(const std::exception& e) {
        std::fprintf(stderr,"Interactive camera sample failed: %s\n",e.what());
        return 1;
    }
    return 0;
}
