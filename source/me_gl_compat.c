/*
 * me_gl_compat.c -- GLES extension compatibility for the Android donor.
 *
 * The ARM32 Android build imports NV_fence and QCOM_driver_control even on
 * devices whose GLES driver does not implement those vendor extensions.
 * Mesa on Switch does not expose either extension. Keep the compatibility
 * layer at the runtime's port_gl_wrap() seam rather than teaching the generic
 * android32 loader about one game's optional driver APIs.
 */
#include <stdint.h>
#include <string.h>

#include <EGL/egl.h>
#include <GLES2/gl2.h>

#include "gl_layer.h"

#ifndef GL_ALL_COMPLETED_NV
#define GL_ALL_COMPLETED_NV 0x84F2
#endif
#ifndef GL_FENCE_STATUS_NV
#define GL_FENCE_STATUS_NV 0x84F3
#endif
#ifndef GL_FENCE_CONDITION_NV
#define GL_FENCE_CONDITION_NV 0x84F4
#endif

/* NV_fence is a completion fence, not a cross-context synchronization API.
 * Complete the current GLES command stream at SetFence time. This is more
 * conservative (and slower) than an asynchronous GPU fence, but preserves
 * the observable ordering: after SetFence returns, TestFence is true and
 * FinishFence has nothing left to wait for.
 */
#define ME_NV_FENCE_CAPACITY 256

typedef struct {
    GLuint name;
    GLenum condition;
    uint8_t allocated;
    uint8_t is_fence;
    uint8_t signaled;
} me_nv_fence;

static me_nv_fence g_nv_fences[ME_NV_FENCE_CAPACITY];
static volatile uint32_t g_nv_fence_lock;
static GLuint g_nv_fence_next = 1;

static void me_nv_fence_lock(void) {
    while (__atomic_exchange_n(&g_nv_fence_lock, 1, __ATOMIC_ACQUIRE)) {
        /* The critical sections only scan/update a small fixed table. */
    }
}

static void me_nv_fence_unlock(void) {
    __atomic_store_n(&g_nv_fence_lock, 0, __ATOMIC_RELEASE);
}

static int me_nv_fence_find(GLuint name) {
    if (!name)
        return -1;
    for (unsigned i = 0; i < ME_NV_FENCE_CAPACITY; ++i) {
        if (g_nv_fences[i].allocated && g_nv_fences[i].name == name)
            return (int)i;
    }
    return -1;
}

static void GL_APIENTRY me_glGenFencesNV(GLsizei n, GLuint *fences) {
    if (n <= 0 || !fences)
        return;

    me_nv_fence_lock();
    for (GLsizei k = 0; k < n; ++k) {
        int slot = -1;
        for (unsigned i = 0; i < ME_NV_FENCE_CAPACITY; ++i) {
            if (!g_nv_fences[i].allocated) {
                slot = (int)i;
                break;
            }
        }

        if (slot < 0) {
            fences[k] = 0;
            continue;
        }

        GLuint name = 0;
        /* Keep zero reserved and avoid colliding with a still-live name. */
        for (unsigned attempt = 0; attempt <= ME_NV_FENCE_CAPACITY; ++attempt) {
            name = g_nv_fence_next++;
            if (!g_nv_fence_next)
                g_nv_fence_next = 1;
            if (name && me_nv_fence_find(name) < 0)
                break;
            name = 0;
        }

        if (!name) {
            fences[k] = 0;
            continue;
        }

        g_nv_fences[slot].name = name;
        g_nv_fences[slot].condition = GL_ALL_COMPLETED_NV;
        g_nv_fences[slot].allocated = 1;
        g_nv_fences[slot].is_fence = 0;
        g_nv_fences[slot].signaled = 0;
        fences[k] = name;
    }
    me_nv_fence_unlock();
}

static void GL_APIENTRY me_glDeleteFencesNV(GLsizei n, const GLuint *fences) {
    if (n <= 0 || !fences)
        return;

    me_nv_fence_lock();
    for (GLsizei k = 0; k < n; ++k) {
        int slot = me_nv_fence_find(fences[k]);
        if (slot >= 0)
            memset(&g_nv_fences[slot], 0, sizeof(g_nv_fences[slot]));
    }
    me_nv_fence_unlock();
}

static GLboolean GL_APIENTRY me_glIsFenceNV(GLuint fence) {
    GLboolean result = GL_FALSE;
    me_nv_fence_lock();
    int slot = me_nv_fence_find(fence);
    if (slot >= 0 && g_nv_fences[slot].is_fence)
        result = GL_TRUE;
    me_nv_fence_unlock();
    return result;
}

static void GL_APIENTRY me_glSetFenceNV(GLuint fence, GLenum condition) {
    me_nv_fence_lock();
    int slot = me_nv_fence_find(fence);
    if (slot >= 0) {
        g_nv_fences[slot].is_fence = 1;
        g_nv_fences[slot].condition = condition;
        g_nv_fences[slot].signaled = 0;
    }
    me_nv_fence_unlock();

    if (slot < 0)
        return;

    /* Synchronize real GPU work; do not silently report a fence as complete. */
    if (eglGetCurrentContext() != EGL_NO_CONTEXT)
        glFinish();

    me_nv_fence_lock();
    slot = me_nv_fence_find(fence);
    if (slot >= 0 && g_nv_fences[slot].is_fence)
        g_nv_fences[slot].signaled = 1;
    me_nv_fence_unlock();
}

static GLboolean GL_APIENTRY me_glTestFenceNV(GLuint fence) {
    GLboolean result = GL_FALSE;
    me_nv_fence_lock();
    int slot = me_nv_fence_find(fence);
    if (slot >= 0 && g_nv_fences[slot].is_fence && g_nv_fences[slot].signaled)
        result = GL_TRUE;
    me_nv_fence_unlock();
    return result;
}

static void GL_APIENTRY me_glFinishFenceNV(GLuint fence) {
    int should_finish = 0;
    me_nv_fence_lock();
    int slot = me_nv_fence_find(fence);
    if (slot >= 0 && g_nv_fences[slot].is_fence && !g_nv_fences[slot].signaled)
        should_finish = 1;
    me_nv_fence_unlock();

    if (should_finish && eglGetCurrentContext() != EGL_NO_CONTEXT)
        glFinish();

    if (should_finish) {
        me_nv_fence_lock();
        slot = me_nv_fence_find(fence);
        if (slot >= 0 && g_nv_fences[slot].is_fence)
            g_nv_fences[slot].signaled = 1;
        me_nv_fence_unlock();
    }
}

static void GL_APIENTRY me_glGetFenceivNV(GLuint fence, GLenum pname, GLint *params) {
    if (!params)
        return;

    me_nv_fence_lock();
    int slot = me_nv_fence_find(fence);
    if (slot >= 0 && g_nv_fences[slot].is_fence) {
        if (pname == GL_FENCE_STATUS_NV)
            params[0] = g_nv_fences[slot].signaled ? GL_TRUE : GL_FALSE;
        else if (pname == GL_FENCE_CONDITION_NV)
            params[0] = (GLint)g_nv_fences[slot].condition;
    }
    me_nv_fence_unlock();
}

/* QCOM_driver_control exposes Adreno-specific profiling switches. With no
 * such controls on Mesa, report an empty list/string and leave toggles inert.
 */
static void GL_APIENTRY me_glGetDriverControlsQCOM(GLint *num, GLsizei size,
                                                    GLuint *driverControls) {
    (void)size;
    (void)driverControls;
    if (num)
        *num = 0;
}

static void GL_APIENTRY me_glGetDriverControlStringQCOM(GLuint driverControl,
                                                         GLsizei bufSize,
                                                         GLsizei *length,
                                                         GLchar *driverControlString) {
    (void)driverControl;
    if (length)
        *length = 0;
    if (driverControlString && bufSize > 0)
        driverControlString[0] = '\0';
}

static void GL_APIENTRY me_glEnableDriverControlQCOM(GLuint driverControl) {
    (void)driverControl;
}

static void GL_APIENTRY me_glDisableDriverControlQCOM(GLuint driverControl) {
    (void)driverControl;
}

uintptr_t port_gl_wrap(const char *name, uintptr_t real) {
    if (!name || real)
        return 0;

    if (!strcmp(name, "glGenFencesNV"))
        return (uintptr_t)me_glGenFencesNV;
    if (!strcmp(name, "glDeleteFencesNV"))
        return (uintptr_t)me_glDeleteFencesNV;
    if (!strcmp(name, "glIsFenceNV"))
        return (uintptr_t)me_glIsFenceNV;
    if (!strcmp(name, "glSetFenceNV"))
        return (uintptr_t)me_glSetFenceNV;
    if (!strcmp(name, "glTestFenceNV"))
        return (uintptr_t)me_glTestFenceNV;
    if (!strcmp(name, "glFinishFenceNV"))
        return (uintptr_t)me_glFinishFenceNV;
    if (!strcmp(name, "glGetFenceivNV"))
        return (uintptr_t)me_glGetFenceivNV;

    if (!strcmp(name, "glGetDriverControlsQCOM"))
        return (uintptr_t)me_glGetDriverControlsQCOM;
    if (!strcmp(name, "glGetDriverControlStringQCOM"))
        return (uintptr_t)me_glGetDriverControlStringQCOM;
    if (!strcmp(name, "glEnableDriverControlQCOM"))
        return (uintptr_t)me_glEnableDriverControlQCOM;
    if (!strcmp(name, "glDisableDriverControlQCOM"))
        return (uintptr_t)me_glDisableDriverControlQCOM;

    return 0;
}
