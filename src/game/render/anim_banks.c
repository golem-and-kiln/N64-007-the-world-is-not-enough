/* Modular unit render/anim_banks: AnimBank_ResetAllSlots, AnimBank_IsSlotLoaded. */

#include "game_api.h"
#include "render/models_and_anim.h"

void AnimBank_ResetAllSlots(void) {
    RenderBankRegistrySlot *slots = Render_GetBankRegistry();
    u32 i;

    gAnimBank_ResetAllSlots_State = 0x1FCU;
    for (i = 0; i < 0x1FCU; i++) {
        slots[i].bank_meta = NULL;
        slots[i].entries = NULL;
    }
    Render_ResetGbiTextureState();
}

s32 AnimBank_IsSlotLoaded(s32 bank_index) {
    return Render_GetBankRegistry()[bank_index].bank_meta != NULL;
}
