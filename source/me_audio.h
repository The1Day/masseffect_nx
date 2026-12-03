/* Mass Effect AudioTrack / AudioCore bridge for android32 audout. */
#ifndef ME_AUDIO_H
#define ME_AUDIO_H

#include "jni.h"
#include "so_util.h"

jvalue me_audio_track_ctor(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_min_buffer(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_play(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_stop(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_release(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_write_shorts(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_write_bytes(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_write_shorts_mode(JObj *self, const jvalue *args, const JMethod *method);
jvalue me_audio_track_write_bytes_mode(JObj *self, const jvalue *args, const JMethod *method);

void me_audio_core_start(so_module *module);
void me_audio_core_stop(so_module *module);

#endif
