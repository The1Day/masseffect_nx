/*
 * me_input.c -- Switch controls for the Mass Effect Gamepad Android build.
 *
 * Buttons are delivered through KeyboardAndroid JNI. The Gamepad APK has a
 * separate native motion callback for both sticks. Menus are touch-oriented:
 * d-pad input moves a local cursor, and Nintendo B taps that cursor through
 * TouchSurfaceAndroid JNI.
 */
#include <math.h>
#include <stdint.h>
#include <switch.h>

#include "error.h"
#include "jni.h"
#include "me_input.h"
#include "rt_pad.h"
#include "rt_window.h"
#include "so_util.h"
#include "util.h"

enum {
    KEY_DPAD_UP = 19,
    KEY_DPAD_DOWN = 20,
    KEY_DPAD_LEFT = 21,
    KEY_DPAD_RIGHT = 22,
    KEY_B = 30,
    KEY_Y = 53,
    KEY_BUTTON_A = 96,
    KEY_BUTTON_B = 97,
    KEY_L1 = 102,
    KEY_R1 = 103,
    KEY_START = 108,
    KEY_SELECT = 109,
    MODULE_KEYBOARD = 600,
    MODULE_TOUCHSCREEN = 1000
};

enum {
    POINTER_DOWN = 0x6000e,
    POINTER_MOVE = 0x4000e,
    POINTER_UP = 0x8000e,
    POINTER_ID_CURSOR = 0,
    MAX_TOUCH_POINTS = 16
};

enum {
    MOTION_LEFT_MOVE = 0,
    MOTION_RIGHT_MOVE = 1,
    MOTION_LEFT_STOP = 2,
    MOTION_RIGHT_STOP = 3
};

typedef void (*MeKeyFn)(void *, void *, int, int, int);
typedef void (*MeMotionFn)(void *, void *, float, float, float, float, int);
typedef void (*MePointerFn)(void *, void *, int, int, int, float, float);

typedef struct MeKeyMap {
    u64 mask;
    int key;
} MeKeyMap;

/*
 * Nintendo face positions -> the actual Android codes the donor handles:
 * A (right) confirms, B (bottom) cancels, X (top) cloaks, Y (left) uses
 * biotics. L2/R2 share L1/R1 because the donor's trigger-only keycodes are
 * not mapped to gameplay actions.
 */
static const MeKeyMap k_key_map[] = {
    {HidNpadButton_Up, KEY_DPAD_UP},
    {HidNpadButton_Down, KEY_DPAD_DOWN},
    {HidNpadButton_Left, KEY_DPAD_LEFT},
    {HidNpadButton_Right, KEY_DPAD_RIGHT},
    {HidNpadButton_A, KEY_BUTTON_A},
    {HidNpadButton_B, KEY_BUTTON_B},
    {HidNpadButton_X, KEY_B},
    {HidNpadButton_Y, KEY_Y},
    {HidNpadButton_L | HidNpadButton_ZL, KEY_L1},
    {HidNpadButton_R | HidNpadButton_ZR, KEY_R1},
    {HidNpadButton_Plus, KEY_START},
    {HidNpadButton_Minus, KEY_SELECT}
};

static PadState g_handheld;
static PadState g_player;
static PadState *g_active_pad;

static MeKeyFn g_key_down;
static MeKeyFn g_key_up;
static MeMotionFn g_motion;
static MePointerFn g_pointer;

static u64 g_previous_raw_buttons;
static u64 g_previous_logical_buttons;

static float g_last_lx, g_last_ly, g_last_rx, g_last_ry;
static float g_prev_lx, g_prev_ly, g_prev_rx, g_prev_ry;

/* Menu cursor. Coordinates use the current android32 window dimensions. */
static int g_cursor_visible;
static int g_cursor_down;
static int g_touch_active[MAX_TOUCH_POINTS];
static float g_touch_x[MAX_TOUCH_POINTS];
static float g_touch_y[MAX_TOUCH_POINTS];
static int g_cursor_dx;
static int g_cursor_dy;
static float g_cursor_x;
static float g_cursor_y;
static uint64_t g_cursor_last_tick;

static float me_axis_curve(float value, float inner, float outer) {
    if (value > 1.0f) value = 1.0f;
    if (value < -1.0f) value = -1.0f;
    const float magnitude = fabsf(value);
    if (magnitude < inner)
        return 0.0f;
    const float sign = value < 0.0f ? -1.0f : 1.0f;
    if (magnitude > outer)
        return sign;
    const float scaled = (magnitude - inner) / (outer - inner);
    return sign * (scaled > 1.0f ? 1.0f : scaled);
}

static void me_dispatch_key(int key, int down) {
    MeKeyFn fn = down ? g_key_down : g_key_up;
    if (fn)
        fn(g_jni_env, (void *)0x42424242, MODULE_KEYBOARD, key, 1);
}

static void me_dispatch_pointer(int raw_event, int pointer_id) {
    if (g_pointer)
        g_pointer(g_jni_env, (void *)0x42424242, raw_event,
                  MODULE_TOUCHSCREEN, pointer_id, g_cursor_x, g_cursor_y);
}

static void me_cursor_hide(void);

static void me_touch_poll(void) {
    HidTouchScreenState state = {0};
    const size_t samples = hidGetTouchScreenStates(&state, 1);
    int seen[MAX_TOUCH_POINTS] = {0};

    if (samples > 0 && state.count > 0) {
        int width = 1280, height = 720;
        dcr_window_size(&width, &height);
        if (width < 1) width = 1280;
        if (height < 1) height = 720;

        /* The game accepts independent Android pointer IDs. Reserve ID 0
         * for the controller cursor and map hardware finger IDs to 1..16. */
        for (u32 i = 0; i < state.count; i++) {
            const HidTouchState *touch = &state.touches[i];
            const u32 finger_id = touch->finger_id;
            if (finger_id >= MAX_TOUCH_POINTS)
                continue;

            const int pointer_id = (int)finger_id + 1;
            float x = (float)touch->x * (float)width / 1280.0f;
            float y = (float)touch->y * (float)height / 720.0f;
            if (x < 0.0f) x = 0.0f;
            if (y < 0.0f) y = 0.0f;
            if (x > (float)(width - 1)) x = (float)(width - 1);
            if (y > (float)(height - 1)) y = (float)(height - 1);

            seen[finger_id] = 1;
            g_touch_x[finger_id] = x;
            g_touch_y[finger_id] = y;
            g_cursor_x = x;
            g_cursor_y = y;

            if (!g_touch_active[finger_id]) {
                if (!finger_id)
                    me_cursor_hide();
                me_dispatch_pointer(POINTER_DOWN, pointer_id);
                g_touch_active[finger_id] = 1;
            } else {
                me_dispatch_pointer(POINTER_MOVE, pointer_id);
            }
        }
    }

    /* Send UP independently for every finger that disappeared this sample. */
    for (int i = 0; i < MAX_TOUCH_POINTS; i++) {
        if (g_touch_active[i] && !seen[i]) {
            g_cursor_x = g_touch_x[i];
            g_cursor_y = g_touch_y[i];
            me_dispatch_pointer(POINTER_UP, i + 1);
            g_touch_active[i] = 0;
        }
    }
}

static void me_cursor_show(void) {
    if (g_cursor_visible)
        return;
    int width = 640, height = 480;
    dcr_window_size(&width, &height);
    if (width < 1) width = 640;
    if (height < 1) height = 480;
    g_cursor_x = (float)width * 0.5f;
    g_cursor_y = (float)height * 0.5f;
    g_cursor_visible = 1;
    g_cursor_last_tick = armGetSystemTick();
    debugPrintf("[me/input] menu cursor shown at %.0f,%.0f\n",
                g_cursor_x, g_cursor_y);
}

static void me_cursor_hide(void) {
    if (g_cursor_down) {
        me_dispatch_pointer(POINTER_UP, POINTER_ID_CURSOR);
        g_cursor_down = 0;
    }
    g_cursor_visible = 0;
    g_cursor_dx = 0;
    g_cursor_dy = 0;
}

static void me_cursor_tap(int down) {
    if (!g_cursor_visible)
        return;
    me_dispatch_pointer(down ? POINTER_DOWN : POINTER_UP, POINTER_ID_CURSOR);
    g_cursor_down = down;
}

static void me_cursor_poll(void) {
    if (!g_cursor_visible || (!g_cursor_dx && !g_cursor_dy))
        return;

    const uint64_t now = armGetSystemTick();
    float dt = (float)armTicksToNs(now - g_cursor_last_tick) / 1000000000.0f;
    g_cursor_last_tick = now;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.1f) dt = 0.1f;

    int width = 640, height = 480;
    dcr_window_size(&width, &height);
    if (width < 1) width = 640;
    if (height < 1) height = 480;

    const float speed = 420.0f;
    g_cursor_x += (float)g_cursor_dx * speed * dt;
    g_cursor_y += (float)g_cursor_dy * speed * dt;
    if (g_cursor_x < 0.0f) g_cursor_x = 0.0f;
    if (g_cursor_y < 0.0f) g_cursor_y = 0.0f;
    if (g_cursor_x > (float)(width - 1)) g_cursor_x = (float)(width - 1);
    if (g_cursor_y > (float)(height - 1)) g_cursor_y = (float)(height - 1);

    if (g_cursor_down)
        me_dispatch_pointer(POINTER_MOVE, POINTER_ID_CURSOR);
}

static void me_dispatch_button_changes(u64 raw_buttons) {
    const u64 raw_changed = raw_buttons ^ g_previous_raw_buttons;
    const u64 cursor_clicks = HidNpadButton_StickL | HidNpadButton_StickR;

    if ((raw_changed & cursor_clicks) &&
        (raw_buttons & raw_changed & cursor_clicks)) {
        if (g_cursor_visible)
            me_cursor_hide();
        else
            me_cursor_show();
    }

    /* Start is also the recovery path from gameplay to menu navigation. */
    if ((raw_changed & HidNpadButton_Plus) &&
        (raw_buttons & HidNpadButton_Plus) && !g_cursor_visible)
        me_cursor_show();

    u64 logical_buttons = raw_buttons;
    const u64 dpad = HidNpadButton_Up | HidNpadButton_Down |
                     HidNpadButton_Left | HidNpadButton_Right;
    if (g_cursor_visible) {
        g_cursor_dx = (raw_buttons & HidNpadButton_Right) ? 1 :
                      (raw_buttons & HidNpadButton_Left) ? -1 : 0;
        g_cursor_dy = (raw_buttons & HidNpadButton_Down) ? 1 :
                      (raw_buttons & HidNpadButton_Up) ? -1 : 0;

        /* In menu mode d-pad and A belong to the pointer, not keyboard focus. */
        logical_buttons &= ~dpad;
        logical_buttons &= ~HidNpadButton_A;
        if ((raw_changed & HidNpadButton_A) &&
            (raw_buttons & HidNpadButton_A))
            me_cursor_tap(1);
        else if ((raw_changed & HidNpadButton_A) &&
                 !(raw_buttons & HidNpadButton_A))
            me_cursor_tap(0);
    } else {
        g_cursor_dx = 0;
        g_cursor_dy = 0;
    }

    for (unsigned i = 0; i < sizeof(k_key_map) / sizeof(k_key_map[0]); i++) {
        const int down = (logical_buttons & k_key_map[i].mask) != 0;
        const int was_down =
            (g_previous_logical_buttons & k_key_map[i].mask) != 0;
        if (down != was_down)
            me_dispatch_key(k_key_map[i].key, down);
    }

    g_previous_raw_buttons = raw_buttons;
    g_previous_logical_buttons = logical_buttons;
}

static void me_dispatch_motion(float lx, float ly, float rx, float ry) {
    if (!g_motion)
        return;

    const int left_centered = (lx == 0.0f && ly == 0.0f);
    const int right_centered = (rx == 0.0f && ry == 0.0f);
    const int left_was_centered = (g_last_lx == 0.0f && g_last_ly == 0.0f);
    const int right_was_centered = (g_last_rx == 0.0f && g_last_ry == 0.0f);

    if (!left_centered || !right_centered)
        me_cursor_hide();

    /* Preserve the donor's two-centred-sample MOVE/STOP transition. */
    if (left_centered && left_was_centered &&
        (g_prev_lx != 0.0f || g_prev_ly != 0.0f))
        g_motion(g_jni_env, (void *)0x42424242,
                 lx, ly, rx, ry, MOTION_LEFT_STOP);
    if (right_centered && right_was_centered &&
        (g_prev_rx != 0.0f || g_prev_ry != 0.0f))
        g_motion(g_jni_env, (void *)0x42424242,
                 lx, ly, rx, ry, MOTION_RIGHT_STOP);
    if (!left_centered || !left_was_centered)
        g_motion(g_jni_env, (void *)0x42424242,
                 lx, ly, rx, ry, MOTION_LEFT_MOVE);
    if (!right_centered || !right_was_centered)
        g_motion(g_jni_env, (void *)0x42424242,
                 lx, ly, rx, ry, MOTION_RIGHT_MOVE);

    g_prev_lx = g_last_lx; g_prev_ly = g_last_ly;
    g_prev_rx = g_last_rx; g_prev_ry = g_last_ry;
    g_last_lx = lx; g_last_ly = ly;
    g_last_rx = rx; g_last_ry = ry;
}

void me_input_init(so_module *module) {
    if (!module)
        fatal_error("[me/input] no game module");

    const uintptr_t key_down = so_try_find_addr_rx(
        module, "Java_com_ea_blast_KeyboardAndroid_NativeOnKeyDown");
    const uintptr_t key_up = so_try_find_addr_rx(
        module, "Java_com_ea_blast_KeyboardAndroid_NativeOnKeyUp");
    const uintptr_t motion = so_try_find_addr_rx(
        module, "Java_com_ea_games_meinfiltrator_1gamepad_MassEffectActivity_NativeDispatchGenericMotionEvent");
    const uintptr_t pointer = so_try_find_addr_rx(
        module, "Java_com_ea_blast_TouchSurfaceAndroid_NativeOnPointerEvent");

    if (!key_down || !key_up || !motion || !pointer)
        fatal_error("[me/input] donor is missing a keyboard, Gamepad or pointer JNI export");

    g_key_down = (MeKeyFn)key_down;
    g_key_up = (MeKeyFn)key_up;
    g_motion = (MeMotionFn)motion;
    g_pointer = (MePointerFn)pointer;

    hidInitializeTouchScreen();
    rt_pad_setup(1, 1);
    rt_pad_slot(&g_handheld, RT_PAD_HANDHELD);
    rt_pad_slot(&g_player, 0);

    g_active_pad = NULL;
    g_previous_raw_buttons = 0;
    g_previous_logical_buttons = 0;
    g_last_lx = g_last_ly = g_last_rx = g_last_ry = 0.0f;
    g_prev_lx = g_prev_ly = g_prev_rx = g_prev_ry = 0.0f;
    g_cursor_visible = 1;
    g_cursor_down = 0;
    for (int i = 0; i < MAX_TOUCH_POINTS; i++) {
        g_touch_active[i] = 0;
        g_touch_x[i] = g_touch_y[i] = 0.0f;
    }
    g_cursor_dx = g_cursor_dy = 0;
    g_cursor_x = 320.0f;
    g_cursor_y = 240.0f;
    g_cursor_last_tick = armGetSystemTick();

    int width = 640, height = 480;
    dcr_window_size(&width, &height);
    g_cursor_x = (float)width * 0.5f;
    g_cursor_y = (float)height * 0.5f;

    debugPrintf("[me/input] Nintendo face layout: A=accept, B=back; "
                "X=cloak, Y=biotic; ZL/L=cover, ZR/R=fire\n");
    debugPrintf("[me/input] Gamepad motion, virtual menu pointer and native touchscreen bound\n");
}

void me_input_poll(void) {
    me_touch_poll();
    padUpdate(&g_handheld);
    padUpdate(&g_player);

    const u64 handheld_style = padGetStyleSet(&g_handheld);
    const u64 player_style = padGetStyleSet(&g_player);
    PadState *pad = player_style ? &g_player :
                    handheld_style ? &g_handheld : NULL;

    if (!pad) {
        if (g_active_pad) {
            me_dispatch_button_changes(0);
            me_dispatch_motion(0.0f, 0.0f, 0.0f, 0.0f);
            me_cursor_hide();
        }
        g_active_pad = NULL;
        return;
    }

    if (pad != g_active_pad) {
        if (g_active_pad) {
            me_dispatch_button_changes(0);
            me_dispatch_motion(0.0f, 0.0f, 0.0f, 0.0f);
            me_cursor_hide();
        }
        debugPrintf("[me/input] active controller: %s\n",
                    rt_pad_style_name(padGetStyleSet(pad)));
        g_active_pad = pad;
        g_previous_raw_buttons = 0;
        g_previous_logical_buttons = 0;
    }

    float sticks[4] = {0};
    const u64 buttons = rt_pad_read(pad, sticks);
    me_dispatch_button_changes(buttons);

    const float lx = me_axis_curve(sticks[0], 0.13f, 0.992f);
    /* Switch HID reports positive Y downward; the donor expects forward/up negative. */
    const float ly = -me_axis_curve(sticks[1], 0.13f, 0.992f);
    const float rx = me_axis_curve(sticks[2], 0.12f, 1.0f);
    /* Match the donor's expected vertical direction, as with the left stick. */
    const float ry = -me_axis_curve(sticks[3], 0.12f, 1.0f);

    me_dispatch_motion(lx, ly, rx, ry);
    me_cursor_poll();
}

void me_input_reset(void) {
    if (g_active_pad) {
        me_dispatch_button_changes(0);
        me_dispatch_motion(0.0f, 0.0f, 0.0f, 0.0f);
    }
    me_cursor_hide();
    for (int i = 0; i < MAX_TOUCH_POINTS; i++) {
        if (g_touch_active[i]) {
            g_cursor_x = g_touch_x[i];
            g_cursor_y = g_touch_y[i];
            me_dispatch_pointer(POINTER_UP, i + 1);
            g_touch_active[i] = 0;
        }
    }
    g_active_pad = NULL;
    g_previous_raw_buttons = 0;
    g_previous_logical_buttons = 0;
    g_last_lx = g_last_ly = g_last_rx = g_last_ry = 0.0f;
    g_prev_lx = g_prev_ly = g_prev_rx = g_prev_ry = 0.0f;
}

int me_input_cursor_position(float *x, float *y) {
    if (x) *x = g_cursor_x;
    if (y) *y = g_cursor_y;
    return g_cursor_visible;
}
