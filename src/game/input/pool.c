/* Modular unit input/pool: Pool_Stub, Pool_ClearEntitySlots. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Pool_Stub(void) {
}

void Pool_ClearEntitySlots(void) {
    u8 *slot_flags = Input_GetEntitySlotFlags();
    u32 i;

    for (i = 0; i < 0x2FU; i++) {
        slot_flags[i] = 0;
    }
    GuardAI_ResetGlobalState();
    gPool_ClearEntitySlots_Buffer[0] = 0;
}
