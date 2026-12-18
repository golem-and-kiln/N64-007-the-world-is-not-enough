/* Modular unit audio/twine_bit_stream: TwineBitStream_ShiftLeftByte. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

u32 TwineBitStream_ShiftLeftByte(u32 *word_slot) {
    u32 shifted = *word_slot << 8;

    *word_slot = shifted;
    return shifted;
}
