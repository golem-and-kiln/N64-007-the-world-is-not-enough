/* Modular unit audio/audio_sfx: AudioSfx_PlayMappedId. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

s32 AudioSfx_PlayMappedId(s32 sfx_id, u8 channel, u8 group_id) {
    AudioMapEntry *entry = AudioBank_LookupMapEntry((s16)(sfx_id & 0xFFFF));
    u8 ch = channel;
    u8 grp = group_id;

    if (entry != NULL) {
        u32 packed;

        if (ch == 0xFFU) {
            ch = entry->channel;
        }
        if (grp == 0xFFU) {
            grp = entry->group_id;
        }
        packed = ((u32)entry->sfx_id << 16) | ((u32)entry->param_05 << 8) | (u32)entry->param_04;
        return AudioVoice_StartSfx(packed, (s32)(entry->note | 0x80U), ch, (s32)grp, 0xFFU, 0xFFU, 0U, 0xFFU, entry->group_flag, 0);
    }
    return -1;
}
