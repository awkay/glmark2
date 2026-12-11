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

#include "gl-state-glfw.h"
#include "gl-headers.h"
#include "gl-visual-config.h"
#include "options.h"
#include "log.h"

#include <cstdlib>
#include <cstring>
#include <map>

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>

/*
 * Some OpenGL implementations rewrite a shader's source before storing it, and
 * answer GL_SHADER_SOURCE_LENGTH with the length of the rewritten text instead
 * of the strings given to glShaderSource (MooGL in a compatibility context did,
 * until it was fixed). libmatrix refuses any shader whose length differs, so
 * these two wrappers answer that one query with the length that was passed.
 * GLMARK2_GLFW_REAL_SOURCE_LENGTH=1 turns this off.
 */
static void (*real_shader_source)(GLuint, GLsizei, const GLchar* const*, const GLint*);
static void (*real_get_shaderiv)(GLuint, GLenum, GLint*);
static std::map<GLuint, GLint> source_length;

static void
shader_source(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length)
{
    GLint n = 1;
    for (GLsizei i = 0; i < count; i++)
        n += (length && length[i] >= 0) ? length[i] : (GLint)strlen(string[i]);
    source_length[shader] = n;
    real_shader_source(shader, count, string, length);
}

static void
get_shaderiv(GLuint shader, GLenum pname, GLint* params)
{
    real_get_shaderiv(shader, pname, params);
    if (pname == GL_SHADER_SOURCE_LENGTH) {
        auto it = source_length.find(shader);
        if (it != source_length.end())
            *params = it->second;
    }
}

static GLADapiproc
load_proc(void*, const char* name)
{
    static const bool fix = getenv("GLMARK2_GLFW_REAL_SOURCE_LENGTH") == nullptr;
    GLADapiproc p = (GLADapiproc)glfwGetProcAddress(name);
    if (fix && p && !strcmp(name, "glShaderSource")) {
        real_shader_source = reinterpret_cast<decltype(real_shader_source)>(p);
        return (GLADapiproc)shader_source;
    }
    if (fix && p && !strcmp(name, "glGetShaderiv")) {
        real_get_shaderiv = reinterpret_cast<decltype(real_get_shaderiv)>(p);
        return (GLADapiproc)get_shaderiv;
    }
    return p;
}

/*
 * The generated loader covers GL 2.1, so the framebuffer and mipmap entry
 * points (core since 3.0) are looked up from the context directly.
 */
template <typename T> static bool
load(T& fn, const char* name)
{
    fn = reinterpret_cast<T>(glfwGetProcAddress(name));
    if (!fn)
        Log::error("GLStateGLFW: no %s\n", name);
    return fn != nullptr;
}

bool
GLStateGLFW::init_display(void*, GLVisualConfig&)
{
    return true;
}

bool
GLStateGLFW::init_surface(void* native_window)
{
    window_ = static_cast<GLFWwindow*>(native_window);
    return window_ != nullptr;
}

bool
GLStateGLFW::init_gl_extensions()
{
    GLExtensions::MapBuffer = glMapBuffer;
    GLExtensions::UnmapBuffer = glUnmapBuffer;
    return load(GLExtensions::GenFramebuffers, "glGenFramebuffers") &&
           load(GLExtensions::DeleteFramebuffers, "glDeleteFramebuffers") &&
           load(GLExtensions::BindFramebuffer, "glBindFramebuffer") &&
           load(GLExtensions::FramebufferTexture2D, "glFramebufferTexture2D") &&
           load(GLExtensions::FramebufferRenderbuffer, "glFramebufferRenderbuffer") &&
           load(GLExtensions::CheckFramebufferStatus, "glCheckFramebufferStatus") &&
           load(GLExtensions::GenRenderbuffers, "glGenRenderbuffers") &&
           load(GLExtensions::DeleteRenderbuffers, "glDeleteRenderbuffers") &&
           load(GLExtensions::BindRenderbuffer, "glBindRenderbuffer") &&
           load(GLExtensions::RenderbufferStorage, "glRenderbufferStorage") &&
           load(GLExtensions::GenerateMipmap, "glGenerateMipmap");
}

bool
GLStateGLFW::valid()
{
    if (!window_)
        return false;
    if (glfwGetCurrentContext() != window_)
        glfwMakeContextCurrent(window_);
    if (!loaded_) {
        if (gladLoadGLUserPtr(load_proc, this) == 0) {
            Log::error("Failed to load GL entry points\n");
            return false;
        }
        if (!init_gl_extensions())
            return false;
        loaded_ = true;
        glfwSwapInterval(Options::swap_mode == Options::SwapModeFIFO ? 1 : 0);
    }
    return true;
}

bool
GLStateGLFW::reset()
{
    return true;
}

void
GLStateGLFW::swap()
{
    glfwSwapBuffers(window_);
}

bool
GLStateGLFW::gotNativeConfig(intptr_t& vid, std::vector<uint64_t>& mods)
{
    vid = 0;
    mods.clear();
    return true;
}

void
GLStateGLFW::getVisualConfig(GLVisualConfig& vc)
{
    vc.buffer = 32;
    vc.red = vc.green = vc.blue = vc.alpha = 8;
    vc.depth = 24;
    vc.stencil = 8;
    vc.samples = 0;
}

bool
GLStateGLFW::supports_sync()
{
    return false;
}

std::unique_ptr<GLStateSync>
GLStateGLFW::sync()
{
    return nullptr;
}
