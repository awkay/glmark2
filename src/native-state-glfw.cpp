/*
 * Copyright © 2026 Tony Kay
 *
 * This file is part of the glmark2 OpenGL (ES) 2.0 benchmark.
 *
 * glmark2 is free software: you can redistribute it and/or modify it under the
 * terms of the GNU General Public License as published by the Free Software
 * Foundation, either version 3 of the License, or (at your option) any later
 * version.
 *
 * glmark2 is distributed in the hope that it will be useful, but WITHOUT ANY
 * WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS
 * FOR A PARTICULAR PURPOSE.  See the GNU General Public License for more
 * details.
 *
 * You should have received a copy of the GNU General Public License along with
 * glmark2.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "native-state-glfw.h"
#include "log.h"

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

NativeStateGLFW::~NativeStateGLFW()
{
    if (window_)
        glfwDestroyWindow(window_);
    glfwTerminate();
}

bool
NativeStateGLFW::init_display()
{
    if (!glfwInit()) {
        Log::error("glfwInit failed\n");
        return false;
    }
    return true;
}

void*
NativeStateGLFW::display()
{
    return this;
}

/*
 * glmark2's --size is the framebuffer in pixels; GLFW sizes windows in screen
 * units, and on a high-density display the framebuffer has more pixels than
 * that, so the requested size is divided by the monitor's content scale.
 */
bool
NativeStateGLFW::create_window(WindowProperties const& properties)
{
    if (window_) {
        glfwDestroyWindow(window_);
        window_ = nullptr;
    }
    float sx = 1.0f, sy = 1.0f;
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (monitor)
        glfwGetMonitorContentScale(monitor, &sx, &sy);
    int w = properties.width > 0 ? properties.width : 800;
    int h = properties.height > 0 ? properties.height : 600;

    glfwDefaultWindowHints();
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
    glfwWindowHint(GLFW_DEPTH_BITS, 24);
    glfwWindowHint(GLFW_STENCIL_BITS, 8);
    /*
     * No profile hint: the desktop-GL shaders are GLSL 1.x, which needs a
     * compatibility (or legacy) context.
     */
    window_ = glfwCreateWindow((int)(w / sx + 0.5f), (int)(h / sy + 0.5f),
                               "glmark2", nullptr, nullptr);
    if (!window_) {
        Log::error("glfwCreateWindow failed\n");
        return false;
    }
    properties_ = properties;
    return true;
}

void*
NativeStateGLFW::window(WindowProperties& properties)
{
    properties = properties_;
    if (window_) {
        glfwGetFramebufferSize(window_, &properties.width, &properties.height);
        properties.fullscreen = false;
    } else {
        properties.width = properties.height = 0;
    }
    return window_;
}

void
NativeStateGLFW::visible(bool v)
{
    if (window_ && v)
        glfwShowWindow(window_);
}

bool
NativeStateGLFW::should_quit()
{
    glfwPollEvents();
    return window_ && glfwWindowShouldClose(window_);
}

void
NativeStateGLFW::flip()
{
}
