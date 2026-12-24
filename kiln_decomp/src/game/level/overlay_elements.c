/* Modular unit level/overlay_elements: OverlayElement_SetupSecondary, TwineOverlayElement_SetupPrimary, OverlayElement_SetPairBlendMode and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void OverlayElement_SetupSecondary(u8 element_slot, u16 x, u16 y, u16 width, u16 alpha) {
    StageTableOverlayNode *node = StageMenu_GetSecondaryOverlay();

    if (node == NULL) {
        node = OverlayElement_AllocAndInsert((s32)element_slot);
        StageMenu_SetSecondaryOverlay(node);
    }
    if (node != NULL) {
        node->text_flags = 0x2000U;
        StageMenu_OverlaySetBlendBits(node, 0x1CU);
    }
    gOverlayElement_SetupSecondary_State_1 = x;
    gOverlayElement_SetupSecondary_State_2 = y;
    gOverlayElement_SetupSecondary_State_3 = width;
    gOverlayElement_SetupSecondary_State_4 = alpha;
}

void TwineOverlayElement_SetupPrimary(u8 element_slot) {
    StageTableOverlayNode *node = StageMenu_GetPrimaryOverlay();

    if (node == NULL) {
        node = OverlayElement_AllocAndInsert((s32)element_slot);
        StageMenu_SetPrimaryOverlay(node);
        if (node == NULL) {
            return;
        }
    }
    node->coord_x = gOverlayElement_SetupSecondary_State_1;
    node->text_flags = 0x1000U;
    node->coord_y = gOverlayElement_SetupSecondary_State_2;
    node->default_width = gOverlayElement_SetupSecondary_State_3;
    StageMenu_OverlaySetBlendBits(node, 0x1CU);
    StageMenu_OverlaySetByte28(node, (u8)gOverlayElement_SetupSecondary_State_4);
}

void OverlayElement_SetPairBlendMode(s32 blend_mode) {
    StageTableOverlayNode *primary = StageMenu_GetPrimaryOverlay();
    StageTableOverlayNode *secondary = StageMenu_GetSecondaryOverlay();
    u32 blend_bits = ((u32)blend_mode & 0x3FU) << 2;

    if (primary != NULL) {
        StageMenu_OverlaySetBlendBits(primary, blend_bits);
    }
    if (secondary != NULL) {
        StageMenu_OverlaySetBlendBits(secondary, blend_bits);
    }
}

void TwineOverlayElement_ClearPair(void) {
    StageTableOverlayNode *primary = StageMenu_GetPrimaryOverlay();
    StageTableOverlayNode *secondary = StageMenu_GetSecondaryOverlay();

    if (primary != NULL) {
        TwineListNode_UnlinkAndNotify(primary);
    }
    StageMenu_SetPrimaryOverlay(NULL);
    if (secondary != NULL) {
        TwineListNode_UnlinkAndNotify(secondary);
    }
    StageMenu_SetSecondaryOverlay(NULL);
}
