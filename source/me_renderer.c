#include <EGL/egl.h>
#include <stdint.h>
#include <switch.h>
#include "error.h"
#include "gl_layer.h"
#include "me_renderer.h"
#include "me_cursor.h"
#include "rt_window.h"
#include "util.h"

static EGLDisplay g_display = EGL_NO_DISPLAY;
static EGLSurface g_surface = EGL_NO_SURFACE;
static EGLContext g_context = EGL_NO_CONTEXT;
static EGLBoolean (*g_swap)(EGLDisplay, EGLSurface);

void me_renderer_init(void) {
    if (g_context != EGL_NO_CONTEXT)
        return;
    if (log_console_active())
        debugPrintf("[me/gl] handing the display to EGL\n");
    log_console_close();
    dcr_window_prepare();

    g_display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (g_display == EGL_NO_DISPLAY)
        fatal_error("[me/gl] eglGetDisplay failed (0x%x)", eglGetError());

    EGLint major = 0, minor = 0;
    if (!eglInitialize(g_display, &major, &minor))
        fatal_error("[me/gl] eglInitialize failed (0x%x)", eglGetError());
    if (!eglBindAPI(EGL_OPENGL_ES_API))
        fatal_error("[me/gl] eglBindAPI(GLES) failed (0x%x)", eglGetError());

    static const EGLint config_attributes[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_NONE
    };
    EGLConfig config = NULL;
    EGLint config_count = 0;
    if (!eglChooseConfig(g_display, config_attributes, &config, 1, &config_count) ||
        config_count < 1)
        fatal_error("[me/gl] no RGBA8 GLES2 window config (0x%x)", eglGetError());

    NWindow *window = nwindowGetDefault();
    if (!nwindowIsValid(window))
        fatal_error("[me/gl] libnx default window is invalid");

    g_surface = eglCreateWindowSurface(g_display, config,
                                       (EGLNativeWindowType)window, NULL);
    if (g_surface == EGL_NO_SURFACE)
        fatal_error("[me/gl] eglCreateWindowSurface failed (0x%x)", eglGetError());

    static const EGLint context_attributes[] = {
        EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE
    };
    g_context = eglCreateContext(g_display, config, EGL_NO_CONTEXT,
                                 context_attributes);
    if (g_context == EGL_NO_CONTEXT)
        fatal_error("[me/gl] eglCreateContext(GLES2) failed (0x%x)", eglGetError());
    if (!eglMakeCurrent(g_display, g_surface, g_surface, g_context))
        fatal_error("[me/gl] eglMakeCurrent failed (0x%x)", eglGetError());

    g_swap = (EGLBoolean (*)(EGLDisplay, EGLSurface))dcr_gl_lookup("eglSwapBuffers");
    if (!g_swap)
        g_swap = eglSwapBuffers;

    me_cursor_init();
    debugPrintf("[me/gl] EGL %d.%d, GLES2 context=%p surface=%p\n",
                major, minor, (void *)g_context, (void *)g_surface);
}

void me_renderer_swap(void) {
    if (g_display == EGL_NO_DISPLAY || g_surface == EGL_NO_SURFACE ||
        g_context == EGL_NO_CONTEXT)
        return;
    if (!g_swap(g_display, g_surface))
        fatal_error("[me/gl] eglSwapBuffers failed (0x%x)", eglGetError());
}

void me_renderer_draw_cursor(float x, float y) {
    me_cursor_draw(x, y);
}

void me_renderer_close(void) {
    if (g_display == EGL_NO_DISPLAY)
        return;
    me_cursor_close();
    eglMakeCurrent(g_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    if (g_context != EGL_NO_CONTEXT)
        eglDestroyContext(g_display, g_context);
    if (g_surface != EGL_NO_SURFACE)
        eglDestroySurface(g_display, g_surface);
    eglTerminate(g_display);
    g_context = EGL_NO_CONTEXT;
    g_surface = EGL_NO_SURFACE;
    g_display = EGL_NO_DISPLAY;
    debugPrintf("[me/gl] renderer closed\n");
}
