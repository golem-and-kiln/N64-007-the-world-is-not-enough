/* Modular unit input/sfx_dispatch: Sfx_StopVoiceAndUnregister, Sfx_StopAllActiveVoices, Sfx_ResetActiveVoiceTable and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Sfx_StopVoiceAndUnregister(s32 voice_handle) {
    AudioApi_StopVoice(voice_handle);
    Sfx_UnregisterActiveVoice(voice_handle);
}

void Sfx_StopAllActiveVoices(void) {
    Sfx_ClearAllActiveVoices();
}

void Sfx_ResetActiveVoiceTable(void) {
    s32 *voices = Input_GetActiveVoiceTable();
    u32 idx;

    for (idx = 0; idx < 0x10U; idx++) {
        voices[idx] = -1;
    }
    gSfx_RegisterActiveVoice_State = 0;
}

void Sfx_RegisterActiveVoice(s32 voice_handle) {
    s32 *voices = Input_GetActiveVoiceTable();
    s32 slot_idx;
    s32 remaining;

    if (voice_handle != -1) {
        slot_idx = gSfx_RegisterActiveVoice_State;
        remaining = 0xF;
        while (voices[slot_idx] != -1 && remaining != 0) {
            slot_idx = (slot_idx + 1) & 0xF;
            remaining--;
        }
        voices[slot_idx] = voice_handle;
        gSfx_RegisterActiveVoice_State = (slot_idx + 1) & 0xF;
    }
}

void Sfx_UnregisterActiveVoice(s32 voice_handle) {
    s32 *voices = Input_GetActiveVoiceTable();
    u32 idx;

    if (voice_handle != -1) {
        for (idx = 0; idx < 0x10U; idx++) {
            if (voices[idx] == voice_handle) {
                voices[idx] = -1;
                break;
            }
        }
    }
}

void Sfx_ClearAllActiveVoices(void) {
    s32 *voices = Input_GetActiveVoiceTable();
    u32 idx;

    for (idx = 0; idx < 0x10U; idx++) {
        if (voices[idx] != -1) {
            Sfx_StopVoiceAndUnregister(voices[idx]);
        }
    }
}

s32 Sfx_Play2D(s32 sfx_id, s32 volume, s32 pan) {
    const u8 *track_flags = Input_GetSfxTrackFlagsTable();
    s32 voice_handle;

    if (gSfx_Play2D_Flag == 0) {
        return -1;
    }
    voice_handle = AudioApi_PlaySfxId(sfx_id & 0xFFFF, volume & 0xFF, pan & 0xFF);
    if (track_flags[sfx_id] == 0) {
        return -1;
    }
    Sfx_RegisterActiveVoice(voice_handle);
    return voice_handle;
}

void Sfx_PlayUiSound(s32 sfx_id) {
    Sfx_Play2D(sfx_id, 0xFF, 0xFF);
}

s32 Sfx_PlayWithAttenuation(s32 sfx_id, f32 distance, s32 pan) {
    const u8 *min_dists = Input_GetSfxMinDistTable();
    const u8 *max_dists = Input_GetSfxMaxDistTable();
    const u8 *track_flags = Input_GetSfxTrackFlagsTable();
    f32 min_dist;
    f32 max_dist;
    f32 clamped_delta;
    f32 norm_dist;
    s32 scaled_vol;
    s32 voice_handle;

    if (gSfx_Play2D_Flag == 0) {
        return -1;
    }
    min_dist = (f32)min_dists[sfx_id];
    clamped_delta = distance - min_dist;
    max_dist = (f32)max_dists[sfx_id];
    if (clamped_delta < 0.0f) {
        clamped_delta = 0.0f;
    }
    if (max_dist <= distance) {
        return -1;
    }
    norm_dist = clamped_delta / (max_dist - min_dist);
    scaled_vol = (s32)(kConstFloat_Input_2168 - (f64)(norm_dist * norm_dist * 127.0f));
    voice_handle = AudioApi_PlaySfxId(sfx_id & 0xFFFF, pan & 0xFF, 0xFF);
    AudioApi_SetVoiceVolume(voice_handle, scaled_vol & 0xFF);
    if (track_flags[sfx_id] == 0) {
        return -1;
    }
    Sfx_RegisterActiveVoice(voice_handle);
    return voice_handle;
}

s32 Sfx_PlayWithVolume(s32 sfx_id, s32 volume, s32 pan) {
    const u8 *track_flags = Input_GetSfxTrackFlagsTable();
    s32 clamped_vol = volume;
    s32 voice_handle;

    if (gSfx_Play2D_Flag == 0) {
        return -1;
    }
    if (clamped_vol >= 0x80) {
        clamped_vol = 0x7F;
    }
    if (clamped_vol <= 0) {
        return -1;
    }
    voice_handle = AudioApi_PlaySfxId(sfx_id & 0xFFFF, pan & 0xFF, 0xFF);
    AudioApi_SetVoiceVolume(voice_handle, clamped_vol & 0xFF);
    if (track_flags[sfx_id] == 0) {
        return -1;
    }
    Sfx_RegisterActiveVoice(voice_handle);
    return voice_handle;
}

void Sfx_ComputeHorizontalAngle(void *listener, void *source, s32 *out_angle) {
    InputSoundListener *lis = listener;
    InputSoundSource *src = source;

    *out_angle = (s32)(Math_Atan2Fast(src->pos.x - lis->pos.x, src->pos.z - lis->pos.z) * 651.8986f);
}

void Sfx_UpdateSpatialPanAndVolume(s32 voice_handle, void *listener, void *source, f32 distance) {
    InputSoundListener *lis = listener;
    s32 source_angle;
    s32 scaled_diff;
    s32 pan_offset;
    s32 abs_pan;
    s32 surround_pan;
    f32 clamped_dist = distance;
    f32 pitch_val;
    s32 pitch_int;

    if (gSfx_Play2D_Flag == 0 || voice_handle == -1) {
        return;
    }
    Sfx_ComputeHorizontalAngle(listener, source, &source_angle);
    scaled_diff = Angle_Diff12Bit(source_angle, (s32)(lis->yaw * 651.8986f)) * 0x7F;
    if (scaled_diff < 0) {
        scaled_diff += 0x7FF;
    }
    pan_offset = scaled_diff >> 0xB;
    abs_pan = (pan_offset > 0) ? pan_offset : -pan_offset;
    if (pan_offset >= 0x40) {
        pan_offset = 0x7F - pan_offset;
    }
    if (pan_offset < -0x3F) {
        pan_offset = -0x7F - pan_offset;
    }
    if (gSaveData_BackupConfigBlock_Buffer_3[0] != 0) {
        AudioApi_SetVoicePan(voice_handle, (pan_offset + 0x40) & 0xFF);
        if (gSaveData_BackupConfigBlock_Buffer_3[0] >= 2U) {
            surround_pan = abs_pan & 0xFF;
        } else {
            surround_pan = 0;
        }
    } else {
        AudioApi_SetVoicePan(voice_handle, 0x40);
        surround_pan = 0;
    }
    AudioApi_SetVoiceSurroundPan(voice_handle, surround_pan);
    if (clamped_dist > 16.0f) {
        clamped_dist = 16.0f;
    }
    pitch_val = (clamped_dist * 512.0f) + 8192.0f;
    if (pitch_val >= 2.1474836e9f) {
        pitch_int = (s32)(pitch_val - 2.1474836e9f) | (s32)0x80000000U;
    } else {
        pitch_int = (s32)pitch_val;
    }
    AudioApi_SetVoicePitchScale(voice_handle, pitch_int & 0xFFFF);
}

s32 Sfx_SetVoiceAttenuation(s32 voice_handle, s32 sfx_id, f32 distance) {
    const u8 *min_dists = Input_GetSfxMinDistTable();
    const u8 *max_dists = Input_GetSfxMaxDistTable();
    f32 min_dist;
    f32 max_dist;
    f32 clamped_delta;
    f32 norm_dist;

    if (gSfx_Play2D_Flag == 0 || voice_handle == -1) {
        return -1;
    }
    min_dist = (f32)min_dists[sfx_id];
    clamped_delta = distance - min_dist;
    max_dist = (f32)max_dists[sfx_id];
    if (clamped_delta < 0.0f) {
        clamped_delta = 0.0f;
    }
    if (!(max_dist <= distance)) {
        norm_dist = clamped_delta / (max_dist - min_dist);
        AudioApi_SetVoiceVolume(
            voice_handle,
            (s32)(kConstFloat_Input_2170 - (f64)(norm_dist * norm_dist * 127.0f)) & 0xFF);
        return voice_handle;
    }
    Sfx_StopVoiceAndUnregister(voice_handle);
    return -1;
}

s32 Sfx_SetVoiceVolume(s32 voice_handle, s32 volume) {
    if (gSfx_Play2D_Flag == 0 || voice_handle == -1) {
        return -1;
    }
    if (volume > 0) {
        AudioApi_SetVoiceVolume(voice_handle, volume & 0xFF);
        return voice_handle;
    }
    Sfx_StopVoiceAndUnregister(voice_handle);
    return -1;
}
