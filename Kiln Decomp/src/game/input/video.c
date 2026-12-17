/* Modular unit input/video: Video_ApplyBrightnessGamma. */

#include "game_api.h"
#include "input/controller_and_save.h"

s32 Video_ApplyBrightnessGamma(s32 r, s32 g, s32 b) {
    f32 gamma = (200.0f - (2.0f * (f32)gVideo_ApplyBrightnessGamma_Buffer[0])) * 0.005f;
    f64 exp_val;
    f32 out_r;
    f32 out_g;
    f32 out_b;

    if (gamma > 1.0f) {
        gamma = 1.0f;
    }
    exp_val = (f64)gamma;
    out_r = Math_PowSafe((f64)((f32)r * 0.032258064f), exp_val);
    out_g = Math_PowSafe((f64)((f32)g * 0.032258064f), exp_val);
    out_b = Math_PowSafe((f64)((f32)b * 0.032258064f), exp_val);
    if (out_r > 1.0f) {
        out_r = 1.0f;
    }
    if (out_g > 1.0f) {
        out_g = 1.0f;
    }
    if (out_b > 1.0f) {
        out_b = 1.0f;
    }
    return (((s32)(out_r * 31.0f) & 0x1F) << 0xB)
        | (((s32)(out_g * 31.0f) & 0x1F) << 6)
        | (((s32)(out_b * 31.0f) & 0x1F) * 2);
}
