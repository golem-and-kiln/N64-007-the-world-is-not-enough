/* Modular unit audio/audio_util: AudioUtil_BinarySearch, AudioUtil_ShiftRightByte. */

#include "game_api.h"
#include "audio/audio_sequencer.h"

s32 AudioUtil_BinarySearch(void *key, void *base, s32 count, s32 elem_size, void *compare_fn) {
    if (count != 0) {
        s32 lo = 1;
        s32 hi = count;

        while (lo <= hi) {
            s32 mid_one_based = (lo + hi) >> 1;
            s32 mid_idx = mid_one_based - 1;
            void *elem = Audio_ByteOffset(base, elem_size * mid_idx);
            s32 cmp = AudioUtil_CallComparator(compare_fn, key, elem);

            if (cmp == 0) {
                return (s32)(uintptr_t)(elem);
            }
            if (cmp >= 0) {
                lo = mid_one_based + 1;
            } else {
                hi = mid_idx;
            }
        }
    }
    return 0;
}

u32 AudioUtil_ShiftRightByte(u32 value) {
    return value >> 8;
}
