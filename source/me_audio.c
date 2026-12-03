/*
 * me_audio.c -- Android AudioTrack/EA AudioCore to android32 audout.
 *
 * Producer: the game's 44.1 kHz signed PCM16 AudioTrack writes.
 * Consumer: android32's 48 kHz stereo audout pump.
 * A bounded SPSC frame ring and linear interpolation preserve pitch/rate
 * without putting blocking audio service calls on the game mixer thread.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>

#include "error.h"
#include "jni.h"
#include "me_audio.h"
#include "rt_audout.h"
#include "so_util.h"
#include "util.h"

#define ME_AUDIO_MAGIC 0x4d454154u
#define ME_AUDIO_RING_FRAMES 16384u
#define ME_AUDIO_RING_MASK (ME_AUDIO_RING_FRAMES - 1u)
#define ME_AUDIO_Q32_ONE (1ull << 32)

typedef struct MeAudioTrack {
    uint32_t magic;
    uint32_t sample_rate;
    uint32_t channels;
    uint32_t encoding;
    int playing;
} MeAudioTrack;

static int16_t g_audio_ring[ME_AUDIO_RING_FRAMES * 2];
static volatile uint32_t g_audio_write_frame;
static volatile uint32_t g_audio_read_frame;
static volatile uint32_t g_audio_underruns;
static uint64_t g_resample_phase;
static uint64_t g_resample_step = ((uint64_t)44100 << 32) / 48000;
static volatile int g_audio_active;
static int g_audio_pump_started;

static MeAudioTrack *me_audio_state(JObj *self) {
    if (!self)
        return NULL;
    MeAudioTrack *track = (MeAudioTrack *)self->p;
    if (track && track->magic == ME_AUDIO_MAGIC)
        return track;
    track = (MeAudioTrack *)calloc(1, sizeof(*track));
    if (!track)
        return NULL;
    track->magic = ME_AUDIO_MAGIC;
    track->sample_rate = 44100;
    track->channels = 2;
    track->encoding = 2; /* ENCODING_PCM_16BIT */
    self->p = track;
    return track;
}

static void me_audio_track_finalize(JObj *self) {
    if (!self || !self->p)
        return;
    MeAudioTrack *track = (MeAudioTrack *)self->p;
    if (track->magic == ME_AUDIO_MAGIC) {
        track->magic = 0;
        free(track);
    }
    self->p = NULL;
}

static void me_audio_set_rate(uint32_t rate) {
    if (rate < 8000 || rate > 192000)
        rate = 44100;
    unsigned out_rate = rt_audout_rate();
    if (!out_rate)
        out_rate = 48000;
    g_resample_step = ((uint64_t)rate << 32) / out_rate;
    if (!g_resample_step)
        g_resample_step = ME_AUDIO_Q32_ONE;
}

static int16_t me_audio_interpolate(int16_t a, int16_t b, uint32_t fraction) {
    int64_t delta = (int64_t)b - (int64_t)a;
    int64_t value = (int64_t)a + ((delta * (int64_t)fraction) >> 32);
    if (value > 32767)
        value = 32767;
    if (value < -32768)
        value = -32768;
    return (int16_t)value;
}

/* Called only by android32's dedicated audout pump thread. */
static void me_audio_fill(int16_t *output, int frames, void *userdata) {
    (void)userdata;
    uint32_t read_frame = __atomic_load_n(&g_audio_read_frame, __ATOMIC_RELAXED);
    for (int i = 0; i < frames; i++) {
        uint32_t write_frame =
            __atomic_load_n(&g_audio_write_frame, __ATOMIC_ACQUIRE);
        if ((uint32_t)(write_frame - read_frame) < 2u) {
            output[i * 2] = 0;
            output[i * 2 + 1] = 0;
            __atomic_add_fetch(&g_audio_underruns, 1, __ATOMIC_RELAXED);
            continue;
        }

        const uint32_t index0 = read_frame & ME_AUDIO_RING_MASK;
        const uint32_t index1 = (read_frame + 1u) & ME_AUDIO_RING_MASK;
        const int16_t left = me_audio_interpolate(
            g_audio_ring[index0 * 2], g_audio_ring[index1 * 2],
            (uint32_t)g_resample_phase);
        const int16_t right = me_audio_interpolate(
            g_audio_ring[index0 * 2 + 1], g_audio_ring[index1 * 2 + 1],
            (uint32_t)g_resample_phase);

        output[i * 2] = left;
        output[i * 2 + 1] = right;

        g_resample_phase += g_resample_step;
        uint32_t consumed = (uint32_t)(g_resample_phase >> 32);
        g_resample_phase &= 0xffffffffull;
        if (consumed) {
            read_frame += consumed;
            __atomic_store_n(&g_audio_read_frame, read_frame, __ATOMIC_RELEASE);
        }
    }
}

/* Copies interleaved stereo frames into the bounded ring. */
static jint me_audio_write_frames(const int16_t *source, jint frames,
                                  int blocking) {
    if (frames <= 0)
        return 0;
    if (!__atomic_load_n(&g_audio_active, __ATOMIC_ACQUIRE))
        return frames * 2; /* no audout device: discard, do not deadlock EA's mixer */

    uint32_t copied = 0;
    while (copied < (uint32_t)frames) {
        uint32_t write_frame =
            __atomic_load_n(&g_audio_write_frame, __ATOMIC_RELAXED);
        uint32_t read_frame =
            __atomic_load_n(&g_audio_read_frame, __ATOMIC_ACQUIRE);
        uint32_t used = write_frame - read_frame;
        if (used >= ME_AUDIO_RING_FRAMES) {
            if (!blocking ||
                !__atomic_load_n(&g_audio_active, __ATOMIC_ACQUIRE))
                break;
            svcSleepThread(500000ll);
            continue;
        }

        uint32_t available = ME_AUDIO_RING_FRAMES - used;
        uint32_t remaining = (uint32_t)frames - copied;
        uint32_t count = remaining < available ? remaining : available;
        uint32_t ring_index = write_frame & ME_AUDIO_RING_MASK;
        uint32_t first = ME_AUDIO_RING_FRAMES - ring_index;
        if (first > count)
            first = count;

        memcpy(&g_audio_ring[ring_index * 2], &source[copied * 2],
               (size_t)first * 2u * sizeof(int16_t));
        if (count > first) {
            memcpy(g_audio_ring, &source[(copied + first) * 2],
                   (size_t)(count - first) * 2u * sizeof(int16_t));
        }

        __atomic_store_n(&g_audio_write_frame, write_frame + count,
                         __ATOMIC_RELEASE);
        copied += count;
        if (!blocking && copied < (uint32_t)frames)
            break;
    }
    return (jint)(copied * 2u);
}

static jint me_audio_write_short_array(JObj *array, jint offset, jint count,
                                       int blocking) {
    if (!array || array->kind != JK_ARRAY || array->a.elem != 'S' ||
        offset < 0 || count < 0 || offset > array->a.len ||
        count > array->a.len - offset)
        return 0;

    /* The engine supplies stereo interleaved samples. Do not split a frame. */
    count &= ~1;
    const int16_t *pcm = (const int16_t *)array->a.data + offset;
    return me_audio_write_frames(pcm, count / 2, blocking);
}

static jint me_audio_write_byte_array(JObj *array, jint offset, jint count,
                                      int blocking) {
    if (!array || array->kind != JK_ARRAY || array->a.elem != 'B' ||
        offset < 0 || count < 0 || offset > array->a.len ||
        count > array->a.len - offset)
        return 0;

    count &= ~3; /* PCM16 stereo: four bytes per frame. */
    const int16_t *pcm = (const int16_t *)((const uint8_t *)array->a.data + offset);
    return me_audio_write_frames(pcm, count / 4, blocking) * 2;
}

jvalue me_audio_track_ctor(JObj *self, const jvalue *args,
                           const JMethod *method) {
    (void)method;
    MeAudioTrack *track = me_audio_state(self);
    if (!track)
        return jv_none();

    if (args) {
        track->sample_rate = (uint32_t)args[1].i;
        track->channels = args[2].i == 4 ? 1u : 2u;
        track->encoding = (uint32_t)args[3].i;
    }
    if (self->finalize != me_audio_track_finalize)
        self->finalize = me_audio_track_finalize;
    me_audio_set_rate(track->sample_rate);
    debugPrintf("[me/audio] AudioTrack ctor: %u Hz, %u channel(s), PCM format %u\n",
                (unsigned)track->sample_rate, (unsigned)track->channels,
                (unsigned)track->encoding);
    return jv_none();
}

jvalue me_audio_track_min_buffer(JObj *self, const jvalue *args,
                                 const JMethod *method) {
    (void)self; (void)method;
    if (args && args[2].i == 2)
        return jv_i(4096); /* 2048 PCM16 samples */
    return jv_i(2048);
}

jvalue me_audio_track_play(JObj *self, const jvalue *args,
                           const JMethod *method) {
    (void)args; (void)method;
    MeAudioTrack *track = me_audio_state(self);
    if (track)
        track->playing = 1;
    if (g_audio_pump_started)
        rt_audout_pause(0);
    return jv_none();
}

jvalue me_audio_track_stop(JObj *self, const jvalue *args,
                           const JMethod *method) {
    (void)args; (void)method;
    MeAudioTrack *track = me_audio_state(self);
    if (track)
        track->playing = 0;
    if (g_audio_pump_started)
        rt_audout_pause(1);
    return jv_none();
}

jvalue me_audio_track_release(JObj *self, const jvalue *args,
                              const JMethod *method) {
    (void)args; (void)method;
    MeAudioTrack *track = me_audio_state(self);
    if (track)
        track->playing = 0;
    if (g_audio_pump_started)
        rt_audout_pause(1);
    return jv_none();
}

jvalue me_audio_track_write_shorts(JObj *self, const jvalue *args,
                                   const JMethod *method) {
    (void)method;
    MeAudioTrack *track = me_audio_state(self);
    JObj *array = args ? (JObj *)args[0].l : NULL;
    jint offset = args ? args[1].i : 0;
    jint count = args ? args[2].i : 0;
    if (track && !track->playing) {
        track->playing = 1;
        if (g_audio_pump_started)
            rt_audout_pause(0);
    }
    return jv_i(me_audio_write_short_array(array, offset, count, 1));
}

jvalue me_audio_track_write_bytes(JObj *self, const jvalue *args,
                                  const JMethod *method) {
    (void)method;
    MeAudioTrack *track = me_audio_state(self);
    JObj *array = args ? (JObj *)args[0].l : NULL;
    jint offset = args ? args[1].i : 0;
    jint count = args ? args[2].i : 0;
    if (track && !track->playing) {
        track->playing = 1;
        if (g_audio_pump_started)
            rt_audout_pause(0);
    }
    return jv_i(me_audio_write_byte_array(array, offset, count, 1));
}

jvalue me_audio_track_write_shorts_mode(JObj *self, const jvalue *args,
                                        const JMethod *method) {
    (void)method;
    MeAudioTrack *track = me_audio_state(self);
    JObj *array = args ? (JObj *)args[0].l : NULL;
    jint offset = args ? args[1].i : 0;
    jint count = args ? args[2].i : 0;
    jint mode = args ? args[3].i : 0;
    if (track && !track->playing) {
        track->playing = 1;
        if (g_audio_pump_started)
            rt_audout_pause(0);
    }
    return jv_i(me_audio_write_short_array(array, offset, count, mode == 1 ? 0 : 1));
}

jvalue me_audio_track_write_bytes_mode(JObj *self, const jvalue *args,
                                       const JMethod *method) {
    (void)method;
    MeAudioTrack *track = me_audio_state(self);
    JObj *array = args ? (JObj *)args[0].l : NULL;
    jint offset = args ? args[1].i : 0;
    jint count = args ? args[2].i : 0;
    jint mode = args ? args[3].i : 0;
    if (track && !track->playing) {
        track->playing = 1;
        if (g_audio_pump_started)
            rt_audout_pause(0);
    }
    return jv_i(me_audio_write_byte_array(array, offset, count, mode == 1 ? 0 : 1));
}

void me_audio_core_start(so_module *module) {
    if (!module || !g_jni_env)
        fatal_error("AudioCore startup requires a loaded module and initialized JNI");

    uintptr_t address = so_try_find_addr_rx(
        module, "Java_com_ea_EAAudioCore_AndroidEAAudioCore_Init");
    if (!address)
        fatal_error("Mass Effect donor does not export AndroidEAAudioCore_Init");

    JObj *track_object = jni_new("android/media/AudioTrack");
    if (!track_object)
        fatal_error("Could not allocate AudioTrack Java object");

    jvalue ctor_args[6] = {
        jv_i(3), jv_i(44100), jv_i(3), jv_i(2), jv_i(1024 * 1024), jv_i(0)
    };
    JMethod ctor_method;
    memset(&ctor_method, 0, sizeof(ctor_method));
    ctor_method.magic = JMETH_MAGIC;
    ctor_method.cls = jni_class("android/media/AudioTrack");
    snprintf(ctor_method.name, sizeof(ctor_method.name), "<init>");
    snprintf(ctor_method.sig, sizeof(ctor_method.sig), "(IIIIII)V");
    ctor_method.is_static = 0;
    ctor_method.ret = 'V';
    me_audio_track_ctor(track_object, ctor_args, &ctor_method);

    /* Keep the audio track alive for as long as the native engine holds it. */
    (void)jni_retain(track_object);

    if (rt_audout_pump_start(me_audio_fill, NULL, 0x28, -2) == 0) {
        g_audio_pump_started = 1;
        __atomic_store_n(&g_audio_active, 1, __ATOMIC_RELEASE);
        me_audio_set_rate(44100);
        debugPrintf("[me/audio] audout pump active: input=44100 Hz output=%u Hz ring=%u frames\n",
                    (unsigned)rt_audout_rate(), (unsigned)ME_AUDIO_RING_FRAMES);
    } else {
        __atomic_store_n(&g_audio_active, 0, __ATOMIC_RELEASE);
        debugPrintf("[me/audio] WARNING: Switch audio output unavailable; audio writes will be dropped\n");
    }

    typedef void (*AudioCoreInitFn)(void *env, void *clazz, void *track,
                                    int buffer_bytes, int channels, int sample_rate);
    AudioCoreInitFn init = (AudioCoreInitFn)address;
    JClass *audio_core_class = jni_class("com/ea/EAAudioCore/AndroidEAAudioCore");
    debugPrintf("[me/audio] calling AndroidEAAudioCore.Init with AudioTrack=%p\n",
                (void *)track_object);
    init(g_jni_env, audio_core_class ? audio_core_class->obj : NULL,
         track_object, 1024 * 1024, 2, 44100);
    jni_exception_report("AndroidEAAudioCore.Init");
}

void me_audio_core_stop(so_module *module) {
    /* Stop accepting PCM first so a producer cannot remain blocked on a full
     * ring while the game is tearing down its mixer. */
    __atomic_store_n(&g_audio_active, 0, __ATOMIC_RELEASE);

    uintptr_t release_address = module
        ? so_try_find_addr_rx(module,
            "Java_com_ea_EAAudioCore_AndroidEAAudioCore_Release")
        : 0;
    if (release_address && g_jni_env) {
        typedef void (*AudioCoreReleaseFn)(void *env);
        debugPrintf("[me/audio] calling AndroidEAAudioCore.Release\\n");
        ((AudioCoreReleaseFn)release_address)(g_jni_env);
        jni_exception_report("AndroidEAAudioCore.Release");
    }

    if (g_audio_pump_started) {
        rt_audout_pause(1);
        rt_audout_pump_stop();
        g_audio_pump_started = 0;
    }
    rt_audout_close();
    debugPrintf("[me/audio] AudioCore and audout shut down\\n");
}
