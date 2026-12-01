/* Modular unit core/overlay_elements: OverlayElement_SetTextPtr, OverlayElement_ApplyLayoutDesc, OverlayElement_AllocAndInsert. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void OverlayElement_SetTextPtr(void *elem, s32 text_ptr, s16 flags) {
    TwineOverlayNode *node = elem;

    if (node != NULL) {
        s16 len;

        node->text_ptr = text_ptr;
        len = (s16)strlen((OpaquePtr)(uintptr_t)(u32)(text_ptr));
        node->style_flags &= ~0x00FF0000U;
        node->text_len = len;
        node->text_flags = (u16)flags;
        node->color_or_state = 0;
        node->width = 0;
        node->style_flags = (node->style_flags & ~0xFCU) | 0x1CU;
    }
}

void OverlayElement_ApplyLayoutDesc(void *elem, void *desc) {
    TwineOverlayNode *node = elem;
    TwineOverlayLayoutDesc *layout = desc;

    if ((node != NULL) && (layout != NULL)) {
        u16 width_val;
        u8 alpha_val;
        u32 hi_nibble;
        u32 lo_nibble;
        u32 updated_flags;

        node->color_or_state = layout->pos_x;
        node->pos_y_or_flags = layout->pos_y;
        node->style_flags = (node->style_flags & ~0xFCU) | ((layout->align_packed >> 29) * 4U);
        node->text_flags = layout->text_flags;

        if (layout->string_id != 0U) {
            void *str_ptr = Text_GetStringPtr((s32)layout->string_id, NULL);

            node->text_ptr = (s32)(uintptr_t)(str_ptr);
            node->text_len = (s16)strlen(str_ptr);
        } else if (layout->bank_index >= 0) {
            TwineAnimObject_ApplyBankEntry(node, layout->entry_index, layout->bank_index);
        } else {
            node->text_ptr = (s32)(uintptr_t)(Text_GetStringPtr(3, NULL));
            node->text_len = 0;
        }

        node->coord_x = layout->coord_x;
        node->coord_y = (s16)layout->coord_y;

        width_val = layout->width;
        if (width_val == 0U) {
            width_val = node->default_width;
        }
        node->width = width_val;

        alpha_val = layout->alpha;
        if (alpha_val == 0U) {
            alpha_val = (u8)(node->style_flags >> 24);
        }
        node->style_flags = (node->style_flags & ~0x00FF0000U) | ((u32)alpha_val << 16);

        hi_nibble = (layout->blend_nibble_pair >> 4) & 0xFU;
        if (hi_nibble == 0U) {
            hi_nibble = 1U;
        }
        updated_flags = (node->style_flags & 0xFFFF0FFFU) | ((hi_nibble & 0xFU) << 12);
        node->style_flags = updated_flags;

        lo_nibble = layout->blend_nibble_pair & 0xFU;
        if (lo_nibble == 0U) {
            lo_nibble = 1U;
        }
        node->style_flags = (updated_flags & ~0xF00U) | (lo_nibble << 8);
    }
}

void *OverlayElement_AllocAndInsert(s32 layer_id) {
    void *node = OverlayPool_PopFreeNode();

    if (node != NULL) {
        TwineCameraRoomSlot **layer_heads = Core_GetCameraSlots();

        ListNode_InsertBefore(node, layer_heads[layer_id]);
        return node;
    }
    return NULL;
}
