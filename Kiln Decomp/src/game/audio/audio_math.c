/* Modular unit audio/audio_math: AudioMath_ConvertSampleRateFixed, AudioMath_StepSemitonePitch, AudioMath_ComputeNotePitch and helpers. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

s32 AudioMath_ConvertSampleRateFixed(s32 sample_rate) {
    f64 rate_f64 = (f64)(u32)sample_rate;
    f32 ratio = ((f32)rate_f64 * 4096.0f) / (f32)gAudioEngine_StepFrame_State;

    if (ratio >= AUDIO_S32_OVERFLOW_F32) {
        return (s32)(ratio - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U;
    }
    return (s32)ratio;
}

s32 AudioMath_StepSemitonePitch(s32 pitch_fixed) {
    f32 scaled = (f32)(pitch_fixed & 0xFFFF) * AUDIO_SEMITONE_RATIO;
    s32 result;

    if (scaled >= AUDIO_S32_OVERFLOW_F32) {
        result = (s32)(scaled - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U;
    } else {
        result = (s32)scaled;
    }
    return result & 0xFFFF;
}

s32 AudioMath_ComputeNotePitch(s32 note_index, u32 sample_rate_packed) {
    f32 *up_tbl = Audio_GetPitchUpTable();
    f32 *down_tbl = Audio_GetPitchDownTable();
    u32 packed = sample_rate_packed;
    u32 note = (u32)note_index & 0xFFU;
    u32 root_note;
    f32 base_freq;
    f32 pitch_f;

    if (packed == 0xFFFFFFFFU) {
        packed = 0x40005622U;
    }
    root_note = packed >> 24;
    if (note != root_note) {
        f32 raw_freq = (f32)(packed & 0xFFFFFFU);

        if (root_note < note) {
            base_freq = raw_freq * up_tbl[note - root_note];
        } else {
            base_freq = raw_freq * down_tbl[root_note - note];
        }
    } else {
        base_freq = (f32)(packed & 0xFFFFFFU);
    }
    pitch_f = (base_freq * 4096.0f) / (f32)gAudioEngine_StepFrame_State;
    if (pitch_f >= AUDIO_S32_OVERFLOW_F32) {
        return (s32)(pitch_f - AUDIO_S32_OVERFLOW_F32) | (s32)0x80000000U;
    }
    return (s32)pitch_f;
}

f32 AudioMath_FloorDouble(f64 value) {
    s32 truncated;
    f64 floored;

    if (kConstFloat_Audio_6800 <= value) {
        truncated = (s32)(value - kConstFloat_Audio_6800) | (s32)0x80000000U;
    } else {
        truncated = (s32)value;
    }
    floored = (f64)(u32)truncated;
    return (f32)floored;
}

void AudioMath_TransformPoint3x4(void *mat3x4, void *in_vec3, void *out_vec3) {
    AudioMatrix3x4 *mat = mat3x4;
    Vec3f *in_v = in_vec3;
    Vec3f *out_v = out_vec3;

    out_v->x = (mat->rot[0][0] * in_v->x) + (mat->rot[0][1] * in_v->y) + (mat->rot[0][2] * in_v->z) + mat->trans.x;
    out_v->y = (mat->rot[1][0] * in_v->x) + (mat->rot[1][1] * in_v->y) + (mat->rot[1][2] * in_v->z) + mat->trans.y;
    out_v->z = (mat->rot[2][0] * in_v->x) + (mat->rot[2][1] * in_v->y) + (mat->rot[2][2] * in_v->z) + mat->trans.z;
}

void AudioMath_NormalizeVec3(void *vec3) {
    Vec3f *v = vec3;
    f32 x = v->x;
    f32 y = v->y;
    f32 z = v->z;
    f32 inv_or_len = sqrtf((x * x) + (y * y) + (z * z));

    v->x = x / inv_or_len;
    v->y = v->y / inv_or_len;
    v->z = v->z / inv_or_len;
}

void AudioMath_CrossProductVec3(void *out_vec3, void *vec_a, void *vec_b) {
    Vec3f *out_v = out_vec3;
    Vec3f *a = vec_a;
    Vec3f *b = vec_b;

    out_v->x = (a->y * b->z) - (a->z * b->y);
    out_v->y = (a->z * b->x) - (a->x * b->z);
    out_v->z = (a->x * b->y) - (a->y * b->x);
}

void AudioMath_InvertRigidMatrix3x4(void *out_mat3x4, void *in_mat3x4) {
    AudioMatrix3x4 *out_m = out_mat3x4;
    AudioMatrix3x4 *in_m = in_mat3x4;
    f32 r11 = in_m->rot[1][1];
    f32 r22 = in_m->rot[2][2];
    f32 r21 = in_m->rot[2][1];
    f32 r12 = in_m->rot[1][2];
    f32 r10 = in_m->rot[1][0];
    f32 r20 = in_m->rot[2][0];
    f32 cof00 = (r11 * r22) - (r21 * r12);
    f32 cof01 = (r20 * r12) - (r10 * r22);
    f32 cof02 = (r10 * r21) - (r20 * r11);
    f32 inv_det = 1.0f / ((in_m->rot[0][0] * cof00) + (in_m->rot[0][1] * cof01) + (in_m->rot[0][2] * cof02));
    f32 neg_inv_det = -inv_det;

    out_m->rot[0][0] = inv_det * cof00;
    out_m->rot[1][0] = inv_det * cof01;
    out_m->rot[2][0] = inv_det * cof02;

    out_m->rot[0][1] = neg_inv_det * ((in_m->rot[0][1] * in_m->rot[2][2]) - (in_m->rot[2][1] * in_m->rot[0][2]));
    out_m->rot[1][1] = inv_det * ((in_m->rot[0][0] * in_m->rot[2][2]) - (in_m->rot[2][0] * in_m->rot[0][2]));
    out_m->rot[2][1] = neg_inv_det * ((in_m->rot[0][0] * in_m->rot[2][1]) - (in_m->rot[2][0] * in_m->rot[0][1]));

    out_m->rot[0][2] = inv_det * ((in_m->rot[0][1] * in_m->rot[1][2]) - (in_m->rot[1][1] * in_m->rot[0][2]));
    out_m->rot[1][2] = neg_inv_det * ((in_m->rot[0][0] * in_m->rot[1][2]) - (in_m->rot[1][0] * in_m->rot[0][2]));
    out_m->rot[2][2] = inv_det * ((in_m->rot[0][0] * in_m->rot[1][1]) - (in_m->rot[1][0] * in_m->rot[0][1]));

    out_m->trans.x = ((-in_m->trans.x * out_m->rot[0][0]) - (in_m->trans.y * out_m->rot[0][1])) - (in_m->trans.z * out_m->rot[0][2]);
    out_m->trans.y = ((-in_m->trans.x * out_m->rot[1][0]) - (in_m->trans.y * out_m->rot[1][1])) - (in_m->trans.z * out_m->rot[1][2]);
    out_m->trans.z = ((-in_m->trans.x * out_m->rot[2][0]) - (in_m->trans.y * out_m->rot[2][1])) - (in_m->trans.z * out_m->rot[2][2]);
}

s32 AudioMath_NextRandom16(void) {
    u32 next_seed = gAudioMath_NextRandom16_State * AUDIO_RAND_LCG_MULT;

    gAudioMath_NextRandom16_State = next_seed;
    return (s32)((next_seed >> 6) & 0xFFFFU);
}

s32 AudioMath_LookupSin12Bit(s32 angle_idx) {
    s16 *sin_table = Audio_GetSin12BitTable();
    u32 quadrant_idx = (u32)angle_idx & 0xFFFU;
    s32 table_idx;

    if (quadrant_idx < 0x400U) {
        return (s32)sin_table[quadrant_idx];
    }
    if (quadrant_idx < 0x800U) {
        return (s32)sin_table[(~angle_idx) & 0x3FF];
    }
    if (quadrant_idx < 0xC00U) {
        table_idx = angle_idx & 0x3FF;
    } else {
        table_idx = (~angle_idx) & 0x3FF;
    }
    return -(s32)sin_table[table_idx];
}
