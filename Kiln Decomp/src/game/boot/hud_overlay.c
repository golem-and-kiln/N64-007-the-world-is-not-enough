/* Modular unit boot/hud_overlay: Hud_CreateOverlayElement. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

s32 Hud_CreateOverlayElement(s32 text_id, s32 slot_flags) {
    OverlayWidget *widget = OverlayElement_AllocAndInsert(5);

    if (widget != NULL) {
        widget->state = 0;
        widget->vel_x = 0;
        widget->vel_y = 0;
        widget->lifetime = -1;
        TwineAnimObject_ApplyBankEntry(widget, (u8)slot_flags, (u16)text_id);
        widget->pos_x = (s16)((0x140 - (s32)widget->width) >> 1);
        widget->pos_y = (s16)((0xF0 - (s32)widget->height) >> 1);
        widget->style_flags &= (u8)~0xFC;
        return 1;
    }
    return 0;
}
