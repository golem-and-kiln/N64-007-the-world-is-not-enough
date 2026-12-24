/* Modular unit level/overlay_text: OverlayText_InitSlot, OverlayText_SetColorIndex, OverlayText_SetBlendMode and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void OverlayText_InitSlot(s32 text_id) {
    if (StageMenu_GetOverlayTextSlot() == NULL) {
        StageOverlayDesc *slot_desc = StageMenu_GetOverlaySlotDesc();

        gStageMenu_OverlaySlotDesc = (s16)(text_id & 0xFF);
        StageMenu_SetOverlayTextSlot(OverlayElement_CreateFromDesc(slot_desc));
    }
}

void OverlayText_SetColorIndex(u8 color_idx) {
    StageTableOverlayNode *slot = StageMenu_GetOverlayTextSlot();

    if (slot != NULL) {
        StageMenu_OverlaySetColorWithAlpha(slot, slot->color_rgba, color_idx);
    }
}

void OverlayText_SetBlendMode(s32 blend_mode) {
    StageTableOverlayNode *slot = StageMenu_GetOverlayTextSlot();

    if (slot != NULL) {
        StageMenu_OverlaySetBlendBits(slot, ((u32)blend_mode & 0x3FU) << 2);
    }
}

void OverlayText_SetPositionAndAlign(s16 x, s32 y, s8 align) {
    StageTableOverlayNode *slot = StageMenu_GetOverlayTextSlot();

    if (slot != NULL) {
        slot->coord_x = (u16)x;
        slot->coord_y = (u16)(y & 0xFF);
        StageMenu_OverlaySetByte29(slot, align);
    }
}

void OverlayText_FreeSlot(void) {
    TwineListNode_UnlinkAndNotify(StageMenu_GetOverlayTextSlot());
    StageMenu_SetOverlayTextSlot(NULL);
}
