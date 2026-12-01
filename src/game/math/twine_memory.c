/* Modular unit math/twine_memory: TwineMemory_CopyWords. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void TwineMemory_CopyWords(u32 *dest_words, const u32 *src_words, u32 byte_count) {
    while (byte_count != 0U) {
        *dest_words++ = *src_words++;
        byte_count -= 4U;
    }
}
