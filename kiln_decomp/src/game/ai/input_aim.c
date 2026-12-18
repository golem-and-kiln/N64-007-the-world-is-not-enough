/* Modular unit ai/input_aim: Input_ApplyDigitalThresholdX, Input_ApplyDigitalThresholdY. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

f32 Input_ApplyDigitalThresholdX(f32 axis_value) {
    if (Math_Fabsf(axis_value) >= 0.75f) {
        return (axis_value > 0.0f) ? 1.0f : -1.0f;
    }
    return 0.0f;
}

f32 Input_ApplyDigitalThresholdY(f32 axis_value) {
    if (Math_Fabsf(axis_value) >= 0.75f) {
        return (axis_value > 0.0f) ? 1.0f : -1.0f;
    }
    return 0.0f;
}
