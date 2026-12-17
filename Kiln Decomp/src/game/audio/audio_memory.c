/* Modular unit audio/audio_memory: AudioMemory_PhysicalToVirtual. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

s32 AudioMemory_PhysicalToVirtual(s32 addr) {
    u32 seg = (u32)addr & 0xFF000000U;

    if ((seg != 0x80000000U) && (seg != 0xB0000000U)) {
        return Audio_TranslatePhysicalAddr(addr);
    }
    return addr;
}
