/* Modular unit math/demo_input: Input_ClearControllerState_2164. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void Input_ClearControllerState_2164(void) {
    TwineControllerPad *pads = MathUtil_GetControllerPads();
    s16 *profile_states = MathUtil_GetInputProfileStates();
    s32 idx;

    for (idx = 0; idx < TWINE_MAX_PLAYERS; idx++) {
        pads[idx].changed_buttons = 0U;
        pads[idx].held_buttons = 0U;
    }
    for (idx = 3; idx >= 0; idx--) {
        profile_states[idx] = 0;
    }
}
