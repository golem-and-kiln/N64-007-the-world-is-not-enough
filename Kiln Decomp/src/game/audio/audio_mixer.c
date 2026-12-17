/* Modular unit audio/audio_mixer: AudioMixer_GetDefaultReverbTable, AudioMixer_ComputePanVolumes. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void *AudioMixer_GetDefaultReverbTable(void) {
    return &gAudioMixer_GetDefaultReverbTable_Block;
}

void AudioMixer_ComputePanVolumes(s16 *out_left, s16 *out_right, u32 volume, u32 pan, u32 surround, s16 *out_aux_l, u32 flags, s16 *out_aux_r) {
    f32 *vol_tbl = Audio_GetVolumeTable();
    f32 *pan_tbl = Audio_GetPanTable();
    u32 clamped_vol = volume;
    u32 clamped_reverb = flags;
    f32 vol_frac;
    u32 vol_idx;
    f32 master_gain;
    f32 sur_frac;
    u32 sur_idx;
    u32 inv_sur;
    f32 inv_sur_frac;
    u32 inv_sur_idx;
    f32 dry_gain;
    f32 right_val;
    f32 rev_frac;
    u32 rev_idx;

    if (clamped_vol > 0x7F0000U) {
        clamped_vol = 0x7F0000U;
    }
    vol_frac = (f32)(clamped_vol & 0xFFFFU) * AUDIO_Q16_INV_SCALE;
    vol_idx = clamped_vol >> 16;
    master_gain = ((1.0f - vol_frac) * vol_tbl[vol_idx]) + (vol_frac * vol_tbl[vol_idx + 1U]);

    sur_frac = (f32)(surround & 0x3FFFFFU) * AUDIO_Q22_INV_SCALE;
    sur_idx = surround >> 22;
    *out_aux_l = (s16)(s32)(master_gain * (((1.0f - sur_frac) * pan_tbl[sur_idx]) + (sur_frac * pan_tbl[sur_idx + 1U])) * AUDIO_PAN_SCALE_FACTOR);

    inv_sur = 0x800000U - surround;
    if (inv_sur > 0x7FFFFFU) {
        inv_sur = 0x7F0000U;
    }
    inv_sur_frac = (f32)(inv_sur & 0x3FFFFFU) * AUDIO_Q22_INV_SCALE;
    inv_sur_idx = inv_sur >> 22;
    dry_gain = master_gain * (((1.0f - inv_sur_frac) * pan_tbl[inv_sur_idx]) + (inv_sur_frac * pan_tbl[inv_sur_idx + 1U]));

    if (pan == 0x800000U) {
        right_val = dry_gain * -AUDIO_PAN_SCALE_FACTOR;
        *out_left = (s16)(s32)(dry_gain * AUDIO_PAN_SCALE_FACTOR);
    } else {
        f32 pan_frac = (f32)(pan & 0x3FFFFFU) * AUDIO_Q22_INV_SCALE;
        u32 pan_idx = pan >> 22;
        u32 inv_pan = 0x800000U - pan;
        f32 inv_pan_frac;
        u32 inv_pan_idx;

        *out_left = (s16)(s32)(dry_gain * (((1.0f - pan_frac) * pan_tbl[pan_idx]) + (pan_frac * pan_tbl[pan_idx + 1U])) * AUDIO_PAN_FULL_SCALE);
        if (inv_pan > 0x7FFFFFU) {
            inv_pan = 0x7F0000U;
        }
        inv_pan_frac = (f32)(inv_pan & 0x3FFFFFU) * AUDIO_Q22_INV_SCALE;
        inv_pan_idx = inv_pan >> 22;
        right_val = dry_gain * (((1.0f - inv_pan_frac) * pan_tbl[inv_pan_idx]) + (inv_pan_frac * pan_tbl[inv_pan_idx + 1U])) * AUDIO_PAN_FULL_SCALE;
    }
    *out_right = (s16)(s32)right_val;

    if (clamped_reverb > 0x7F0000U) {
        clamped_reverb = 0x7F0000U;
    }
    rev_frac = (f32)(clamped_reverb & 0xFFFFU) * AUDIO_Q16_INV_SCALE;
    rev_idx = clamped_reverb >> 16;
    *out_aux_r = (s16)(s32)((((1.0f - rev_frac) * vol_tbl[rev_idx]) + (rev_frac * vol_tbl[rev_idx + 1U])) * AUDIO_PAN_SCALE_FACTOR);
}
