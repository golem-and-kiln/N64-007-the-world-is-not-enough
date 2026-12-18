/* Modular unit math/rumble_pak: Rumble_StartPulse, Rumble_StopAll, Rumble_UpdateTimers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void Rumble_StartPulse(s32 controller_id, s32 duration, s32 strength) {
    if (MathUtil_GetDemoMode() == TWINE_DEMO_MODE_OFF) {
        s16 scaled_strength = (s16)(((strength * 0xFF) / 100) & 0xFF);
        Input_SetRepeatState(controller_id & 0xFF, (u16)(duration & 0xFFFF), scaled_strength);
    }
}

void Rumble_StopAll(void) {
    Input_SnapshotAndClearAll();
    Input_PollSiAndPak();
    Input_PollSiAndPak();
}

void Rumble_UpdateTimers(void) {
    Input_RestoreAllSnapshots();
}
