#include <math.h>
#include <stdint.h>
#include "error.h"
#include "jni.h"
#include "me_input.h"
#include "rt_pad.h"
#include "so_util.h"
#include "util.h"

enum {
    KEY_DPAD_UP=19, KEY_DPAD_DOWN=20, KEY_DPAD_LEFT=21, KEY_DPAD_RIGHT=22,
    KEY_A=96, KEY_B=97, KEY_X=99, KEY_Y=100,
    KEY_L1=102, KEY_R1=103, KEY_L2=104, KEY_R2=105,
    KEY_THUMBL=106, KEY_THUMBR=107, KEY_START=108, KEY_SELECT=109,
    MODULE_KEYBOARD=600
};
enum { MOTION_LEFT=0, MOTION_RIGHT=1, MOTION_LEFT_STOP=2, MOTION_RIGHT_STOP=3 };

typedef void (*MeKeyFn)(void *, void *, int, int, int);
typedef void (*MeMotionFn)(void *, void *, float, float, float, float, int);
typedef struct { u64 button; int key; } MeKeyMap;

static const MeKeyMap k_key_map[] = {
    {HidNpadButton_Up, KEY_DPAD_UP}, {HidNpadButton_Down, KEY_DPAD_DOWN},
    {HidNpadButton_Left, KEY_DPAD_LEFT}, {HidNpadButton_Right, KEY_DPAD_RIGHT},
    {HidNpadButton_A, KEY_A}, {HidNpadButton_B, KEY_B},
    {HidNpadButton_X, KEY_X}, {HidNpadButton_Y, KEY_Y},
    {HidNpadButton_L, KEY_L1}, {HidNpadButton_R, KEY_R1},
    {HidNpadButton_ZL, KEY_L2}, {HidNpadButton_ZR, KEY_R2},
    {HidNpadButton_StickL, KEY_THUMBL}, {HidNpadButton_StickR, KEY_THUMBR},
    {HidNpadButton_Plus, KEY_START}, {HidNpadButton_Minus, KEY_SELECT}
};

static PadState g_handheld, g_player;
static MeKeyFn g_key_down, g_key_up;
static MeMotionFn g_motion;
static u64 g_previous_buttons;
static int g_left_active, g_right_active;
static PadState *g_active_pad;

static float me_deadzone(float v) {
    const float dz=0.14f;
    if (v>1.0f) v=1.0f;
    if (v< -1.0f) v= -1.0f;
    if (fabsf(v)<=dz) return 0.0f;
    float a=(fabsf(v)-dz)/(1.0f-dz);
    if (a>1.0f) a=1.0f;
    return v<0.0f ? -a : a;
}

static void me_key(int key, int down) {
    MeKeyFn fn=down ? g_key_down : g_key_up;
    if (fn) fn(g_jni_env, NULL, MODULE_KEYBOARD, key, 0);
}

static void me_button_changes(u64 buttons) {
    u64 changed=buttons ^ g_previous_buttons;
    for (unsigned i=0;i<sizeof(k_key_map)/sizeof(k_key_map[0]);i++) {
        if (changed & k_key_map[i].button)
            me_key(k_key_map[i].key, (buttons & k_key_map[i].button)!=0);
    }
    g_previous_buttons=buttons;
}

static void me_motion(float lx,float ly,float rx,float ry) {
    if (!g_motion) return;
    int l=(lx!=0.0f || ly!=0.0f);
    int r=(rx!=0.0f || ry!=0.0f);
    if (l) {
        g_motion(g_jni_env,NULL,lx,ly,rx,ry,MOTION_LEFT);
        g_left_active=1;
    } else if (g_left_active) {
        g_motion(g_jni_env,NULL,0.0f,0.0f,rx,ry,MOTION_LEFT_STOP);
        g_left_active=0;
    }
    if (r) {
        g_motion(g_jni_env,NULL,lx,ly,rx,ry,MOTION_RIGHT);
        g_right_active=1;
    } else if (g_right_active) {
        g_motion(g_jni_env,NULL,lx,ly,0.0f,0.0f,MOTION_RIGHT_STOP);
        g_right_active=0;
    }
}

void me_input_init(so_module *module) {
    if (!module) fatal_error("[me/input] no game module");
    uintptr_t kd=so_try_find_addr_rx(module,"Java_com_ea_blast_KeyboardAndroid_NativeOnKeyDown");
    uintptr_t ku=so_try_find_addr_rx(module,"Java_com_ea_blast_KeyboardAndroid_NativeOnKeyUp");
    uintptr_t mo=so_try_find_addr_rx(module,"Java_com_ea_games_meinfiltrator_1gamepad_MassEffectActivity_NativeDispatchGenericMotionEvent");
    if (!kd || !ku || !mo)
        fatal_error("[me/input] donor is missing keyboard/Gamepad JNI exports");
    g_key_down=(MeKeyFn)kd; g_key_up=(MeKeyFn)ku; g_motion=(MeMotionFn)mo;
    rt_pad_setup(1,1);
    rt_pad_slot(&g_handheld,RT_PAD_HANDHELD);
    rt_pad_slot(&g_player,0);
    g_previous_buttons=0; g_left_active=0; g_right_active=0; g_active_pad=NULL;
    debugPrintf("[me/input] keyboard and Gamepad JNI callbacks bound\n");
}

void me_input_poll(void) {
    padUpdate(&g_handheld);
    padUpdate(&g_player);
    u64 hs=padGetStyleSet(&g_handheld), ps=padGetStyleSet(&g_player);
    PadState *pad=ps ? &g_player : (hs ? &g_handheld : NULL);
    if (!pad) {
        if (g_active_pad) {
            me_button_changes(0);
            me_motion(0,0,0,0);
        }
        g_active_pad=NULL;
        return;
    }
    if (pad!=g_active_pad) {
        if (g_active_pad) {
            me_button_changes(0);
            me_motion(0.0f,0.0f,0.0f,0.0f);
        }
        debugPrintf("[me/input] active controller: %s\n",rt_pad_style_name(padGetStyleSet(pad)));
        g_active_pad=pad;
        g_previous_buttons=0;
    }
    float sticks[4]={0};
    u64 buttons=rt_pad_read(pad,sticks);
    me_button_changes(buttons);
    me_motion(me_deadzone(sticks[0]),me_deadzone(sticks[1]),
              me_deadzone(sticks[2]),me_deadzone(sticks[3]));
}

void me_input_reset(void) {
    if (g_active_pad) {
        me_button_changes(0);
        me_motion(0.0f,0.0f,0.0f,0.0f);
    }
    g_active_pad=NULL;
    g_previous_buttons=0;
    g_left_active=0;
    g_right_active=0;
}
