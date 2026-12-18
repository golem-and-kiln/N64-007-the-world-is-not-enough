/* Modular unit render/random: Random_ResetSeed, Random_Float, Random_FloatSigned. */

#include "game_api.h"
#include "render/models_and_anim.h"

void Random_ResetSeed(void) {
    gRandom_ResetSeed_State_1 = 0xC587C1U;
    gRandom_ResetSeed_State_2 = 0x0573CEC9;
}

f32 Random_Float(f32 range) {
    s32 rand_u16 = (s32)(TwineRandom_Next() & 0xFFFFU);
    f64 val = (f64)rand_u16;
    if (rand_u16 < 0) {
        val += 4294967296.0;
    }
    return range * ((f32)val * 0.000015259022f);
}

f32 Random_FloatSigned(f32 range, f32 bias) {
    return Random_Float(range) - bias;
}
