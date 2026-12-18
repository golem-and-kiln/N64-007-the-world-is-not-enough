/* Modular unit input/overlay_element: OverlayElement_CreateFromDesc. */

#include "game_api.h"
#include "input/controller_and_save.h"

void *OverlayElement_CreateFromDesc(void *desc) {
    InputOverlayElement *elem = OverlayPool_PopFreeNode();
    InputOverlayLayoutDesc *layout = desc;
    InputCutsceneActor **player_slots = Input_GetPlayerSlotTable();

    if (elem == NULL) {
        return NULL;
    }
    if (layout != NULL) {
        u32 align_bits = (u32)(layout->align_packed >> 13);
        u16 width_val;
        u8 alpha_val;
        u32 blend_hi;
        u32 blend_lo;

        elem->pos_x = layout->pos_x;
        elem->pos_y = layout->pos_y;
        elem->style_flags = (elem->style_flags & ~0xFCU) | (align_bits * 4U);
        elem->text_flags = layout->text_flags;
        if (layout->string_id != 0U) {
            void *str_ptr = Text_GetStringPtr(layout->string_id, NULL);

            elem->text_ptr = (s32)(uintptr_t)(str_ptr);
            elem->text_len = (s16)strlen(str_ptr);
        } else if (layout->bank_index >= 0) {
            TwineAnimObject_ApplyBankEntry(elem, layout->entry_index, layout->bank_index);
        } else {
            elem->text_ptr = (s32)(uintptr_t)(Text_GetStringPtr(3, NULL));
            elem->text_len = 0;
        }
        elem->coord_x = layout->coord_x;
        elem->coord_y = (s16)layout->coord_y;
        width_val = layout->width;
        if (width_val == 0U) {
            width_val = elem->default_width;
        }
        elem->width = width_val;
        alpha_val = layout->alpha;
        if (alpha_val == 0U) {
            alpha_val = (u8)(elem->style_flags >> 24);
        }
        elem->style_flags = (elem->style_flags & 0xFF00FFFFU) | ((u32)alpha_val << 16);
        blend_hi = (layout->blend_nibble_pair & 0xF0U) != 0U
            ? ((u32)(layout->blend_nibble_pair >> 4) & 0xFU)
            : 1U;
        elem->style_flags = (elem->style_flags & 0xFFFF0FFFU) | (blend_hi << 12);
        blend_lo = (u32)(layout->blend_nibble_pair & 0xFU);
        if (blend_lo == 0U) {
            blend_lo = 1U;
        }
        elem->style_flags = (elem->style_flags & ~0xF00U) | (blend_lo << 8);
        if (layout->slot_index >= 0) {
            ListNode_InsertBefore(elem, player_slots[layout->slot_index]);
        }
    }
    return elem;
}
