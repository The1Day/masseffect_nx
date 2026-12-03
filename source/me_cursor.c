/*
 * me_cursor.c -- a tiny GLES2 menu pointer drawn after the game's frame.
 *
 * The Gamepad donor still sends menu interaction through touchscreen JNI.
 * This overlay gives the d-pad-driven pointer a visible shape on Switch.
 * It saves and restores the GLES state it changes, so the game's next frame
 * sees its own program, buffer and vertex-attribute configuration.
 */
#include <GLES2/gl2.h>
#include <stdint.h>
#include <string.h>

#include "me_cursor.h"
#include "util.h"

static GLuint g_program;
static GLuint g_vbo;
static GLint g_position = -1;
static GLint g_color = -1;
static int g_ready;

static const char *k_vertex_shader =
    "attribute vec2 aPosition;\n"
    "void main() { gl_Position = vec4(aPosition, 0.0, 1.0); }\n";

static const char *k_fragment_shader =
    "precision mediump float;\n"
    "uniform vec4 uColor;\n"
    "void main() { gl_FragColor = uColor; }\n";

static GLuint me_compile_shader(GLenum type, const char *source) {
    GLuint shader = glCreateShader(type);
    if (!shader)
        return 0;
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        char log[512] = {0};
        GLsizei written = 0;
        glGetShaderInfoLog(shader, sizeof(log) - 1, &written, log);
        debugPrintf("[me/cursor] shader compile failed: %s\n", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

void me_cursor_init(void) {
    if (g_ready)
        return;

    GLuint vs = me_compile_shader(GL_VERTEX_SHADER, k_vertex_shader);
    GLuint fs = me_compile_shader(GL_FRAGMENT_SHADER, k_fragment_shader);
    if (!vs || !fs) {
        if (vs) glDeleteShader(vs);
        if (fs) glDeleteShader(fs);
        debugPrintf("[me/cursor] disabled: shader unavailable\n");
        return;
    }

    GLuint program = glCreateProgram();
    if (!program) {
        glDeleteShader(vs);
        glDeleteShader(fs);
        debugPrintf("[me/cursor] disabled: glCreateProgram failed\n");
        return;
    }

    GLint max_attributes = 0;
    glGetIntegerv(GL_MAX_VERTEX_ATTRIBS, &max_attributes);
    if (max_attributes < 1) {
        glDeleteProgram(program);
        glDeleteShader(vs);
        glDeleteShader(fs);
        debugPrintf("[me/cursor] disabled: no vertex attributes\n");
        return;
    }

    /* Bind the last legal slot; its previous state is restored on every draw. */
    const GLuint position = (GLuint)(max_attributes - 1);
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glBindAttribLocation(program, position, "aPosition");
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        char log[512] = {0};
        GLsizei written = 0;
        glGetProgramInfoLog(program, sizeof(log) - 1, &written, log);
        debugPrintf("[me/cursor] program link failed: %s\n", log);
        glDeleteProgram(program);
        return;
    }

    GLint color = glGetUniformLocation(program, "uColor");
    if (color < 0) {
        glDeleteProgram(program);
        debugPrintf("[me/cursor] disabled: color uniform missing\n");
        return;
    }

    GLuint vbo = 0;
    glGenBuffers(1, &vbo);
    if (!vbo) {
        glDeleteProgram(program);
        debugPrintf("[me/cursor] disabled: vertex buffer allocation failed\n");
        return;
    }

    g_program = program;
    g_vbo = vbo;
    g_position = (GLint)position;
    g_color = color;
    g_ready = 1;
    debugPrintf("[me/cursor] GLES2 menu pointer ready\n");
}

static void me_cursor_vertices(float *out, float x, float y,
                               int width, int height,
                               const float *points, int count) {
    for (int i = 0; i < count; i++) {
        const float px = x + points[i * 2];
        const float py = y + points[i * 2 + 1];
        out[i * 2] = (px / (float)width) * 2.0f - 1.0f;
        out[i * 2 + 1] = 1.0f - (py / (float)height) * 2.0f;
    }
}

static void me_cursor_draw_fan(const float *vertices, int count,
                               float red, float green, float blue) {
    glBufferData(GL_ARRAY_BUFFER,
                 (GLsizeiptr)((size_t)count * 2u * sizeof(float)),
                 vertices, GL_STREAM_DRAW);
    glUniform4f(g_color, red, green, blue, 1.0f);
    glDrawArrays(GL_TRIANGLE_FAN, 0, count);
}

void me_cursor_draw(float x, float y) {
    if (!g_ready)
        return;

    GLint viewport[4] = {0, 0, 0, 0};
    glGetIntegerv(GL_VIEWPORT, viewport);
    const int width = viewport[2] > 0 ? viewport[2] : 640;
    const int height = viewport[3] > 0 ? viewport[3] : 480;

    /* Save the currently bound program and array buffer. */
    GLint old_program = 0, old_array_buffer = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &old_program);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &old_array_buffer);

    /* Save the vertex attribute slot used by our tiny overlay. */
    const GLuint attr = (GLuint)g_position;
    GLint attr_enabled = GL_FALSE, attr_size = 4, attr_type = GL_FLOAT;
    GLint attr_normalized = GL_FALSE, attr_stride = 0, attr_buffer = 0;
    void *attr_pointer = NULL;
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &attr_enabled);
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_SIZE, &attr_size);
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_TYPE, &attr_type);
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &attr_normalized);
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &attr_stride);
    glGetVertexAttribiv(attr, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &attr_buffer);
    glGetVertexAttribPointerv(attr, GL_VERTEX_ATTRIB_ARRAY_POINTER, &attr_pointer);

    /* Save the capabilities we turn off for the overlay. */
    const GLboolean blend_was = glIsEnabled(GL_BLEND);
    const GLboolean depth_was = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean cull_was = glIsEnabled(GL_CULL_FACE);
    const GLboolean scissor_was = glIsEnabled(GL_SCISSOR_TEST);
    const GLboolean stencil_was = glIsEnabled(GL_STENCIL_TEST);
    GLboolean color_mask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
    glGetBooleanv(GL_COLOR_WRITEMASK, color_mask);

    static const float outer_points[] = {
         0.0f,  0.0f,
         0.0f, 23.0f,
         5.0f, 18.0f,
        10.0f, 29.0f,
        14.0f, 27.0f,
         9.0f, 16.0f,
        19.0f, 16.0f
    };
    static const float inner_points[] = {
         2.0f,  4.0f,
         2.0f, 18.0f,
         5.0f, 14.0f,
        10.0f, 25.0f,
        11.5f, 24.0f,
         7.5f, 13.0f,
        15.0f, 13.0f
    };
    float vertices[14];

    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_STENCIL_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

    glUseProgram(g_program);
    glBindBuffer(GL_ARRAY_BUFFER, g_vbo);
    glEnableVertexAttribArray(attr);
    glVertexAttribPointer(attr, 2, GL_FLOAT, GL_FALSE, 0, (const void *)0);

    me_cursor_vertices(vertices, x, y, width, height,
                       outer_points, 7);
    me_cursor_draw_fan(vertices, 7, 0.0f, 0.0f, 0.0f);

    me_cursor_vertices(vertices, x, y, width, height,
                       inner_points, 7);
    me_cursor_draw_fan(vertices, 7, 1.0f, 1.0f, 1.0f);

    /* Restore the previous attribute pointer against its original VBO. */
    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)attr_buffer);
    glVertexAttribPointer(attr, attr_size, (GLenum)attr_type,
                          (GLboolean)attr_normalized, attr_stride,
                          attr_pointer);
    if (attr_enabled == GL_TRUE)
        glEnableVertexAttribArray(attr);
    else
        glDisableVertexAttribArray(attr);

    glBindBuffer(GL_ARRAY_BUFFER, (GLuint)old_array_buffer);
    glUseProgram((GLuint)old_program);

    glColorMask(color_mask[0], color_mask[1], color_mask[2], color_mask[3]);
    if (blend_was) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (depth_was) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (cull_was) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    if (scissor_was) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    if (stencil_was) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST);
}

void me_cursor_close(void) {
    if (!g_ready)
        return;
    glDeleteBuffers(1, &g_vbo);
    glDeleteProgram(g_program);
    g_program = 0;
    g_vbo = 0;
    g_position = -1;
    g_color = -1;
    g_ready = 0;
}
