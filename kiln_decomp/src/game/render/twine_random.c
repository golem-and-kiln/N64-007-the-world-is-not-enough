/* Modular unit render/twine_random: TwineRandom_Next, TwineRandom_Range. */

#include "game_api.h"
#include "render/models_and_anim.h"

u32 TwineRandom_Next(void) {
    u32 next = gRandom_ResetSeed_State_1 + (u32)gRandom_ResetSeed_State_2;
    u32 carry = (u32)gRandom_ResetSeed_State_2 + next + (next >> 31);
    gRandom_ResetSeed_State_1 = next;
    gRandom_ResetSeed_State_2 = (s32)carry;
    return next;
}

u32 TwineRandom_Range(u32 max_exclusive) {
    u32 rand_u16 = TwineRandom_Next() & 0xFFFFU;
    return (rand_u16 * max_exclusive) >> 16;
}
