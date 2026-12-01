/* Modular unit audio/audio_cache: AudioCache_InvalidateRange, AudioCache_WriteAndInvalidateQuad. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

void AudioCache_InvalidateRange(void *addr, s32 halfword_count) {
    osWritebackDCache(addr, halfword_count * 2);
}

void AudioCache_WriteAndInvalidateQuad(void *buffer, s32 index) {
    AudioCacheQuad *src = buffer;
    u16 *base = buffer;
    AudioCacheQuad *dst = (OpaquePtr)(uintptr_t)(u32)((s32)(uintptr_t)(base + index));

    dst->words[0] = src->words[0];
    dst->words[1] = src->words[1];
    dst->words[2] = src->words[2];
    dst->words[3] = src->words[3];
    osWritebackDCache(dst, 8);
}
