/* Modular unit input/overlay_pool: OverlayPool_PopFreeNode. */

#include "game_api.h"
#include "input/controller_and_save.h"

void *OverlayPool_PopFreeNode(void) {
    InputOverlayElement *elem = ListNode_PopFrontOffset4(&gOverlayPool_Init_Block);

    if (elem != NULL) {
        elem->text_flags = 0;
        gOverlayPool_Init_Counter++;
        elem->style_flags = (((elem->style_flags & 0xFFFF0FFFU) | 0x1000U) & ~0xF00U) | 0x100U;
    }
    return elem;
}
