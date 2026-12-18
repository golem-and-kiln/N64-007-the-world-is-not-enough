/* Modular unit level/menu_pages: MenuPageGroup_Init, MenuPageGroup_Activate, MenuPageGroup_GetActiveIndex and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

s32 MenuPageGroup_Init(void *group_ptr, s32 entries_ptr, u8 entry_count, s8 page_id) {
    MenuPageGroup *group = (MenuPageGroup *)group_ptr;
    StageMenuEntry *entry;
    StageMenuOverlayNode *overlay;
    StageMenuController *ctrl;
    s32 i;
    s32 layer;

    if (group == NULL) {
        return 0;
    }
    group->entries = (StageMenuEntry *)(OpaquePtr)(uintptr_t)(u32)(entries_ptr);
    group->entry_count = entry_count;
    group->active_flag = 0U;
    group->dismissed_flag = 0U;
    group->page_id = page_id;
    group->overlay = NULL;
    if (group->entries == NULL) {
        return 0;
    }
    group->active_entry = group->entries;
    for (i = 0; i < (s32)group->entry_count; i++) {
        entry = &group->entries[i];
        overlay = (StageMenuOverlayNode *)StageMenu_CreatePromptElement(entry, gMenu_OpenMainFrontend_State_5);
        entry->overlay = overlay;
        if (overlay != NULL) {
            layer = (s32)((overlay->style_flags >> 2) & 0x3FU) - 3;
            if (layer < 0) {
                layer = 0;
            } else if (layer >= 8) {
                layer = 7;
            }
            overlay->style_flags = (overlay->style_flags & ~0xFCU) | ((u32)(layer & 0x3F) << 2);
        }
    }
    StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&group->overlay), 3U, 0x2A);
    if (group->overlay != NULL) {
        ctrl = StageActors_GetMenuController();
        group->overlay->color_rgba = (s32)(((u32)gMenuPageGroup_Init_State & ~0xFFU) | ctrl->master_alpha);
        group->overlay->style_flags &= ~0xFCU;
    }
    StageActors_SetActivePageGroup(NULL);
    return 1;
}

s32 MenuPageGroup_Activate(void *group_ptr) {
    MenuPageGroup *group = (MenuPageGroup *)group_ptr;
    s32 result = 0;

    StageActors_SetActivePageGroup(group);
    if (group != NULL) {
        if ((group->active_entry != NULL) && (group->active_entry->on_tick != NULL)) {
            group->active_entry->on_tick();
        }
        result = 1;
        if (group->dismissed_flag != 0U) {
            MenuPageGroup_ClearOverlays(group);
            result = 0;
        }
    }
    return result;
}

u32 MenuPageGroup_GetActiveIndex(void *group_ptr) {
    MenuPageGroup *group = (MenuPageGroup *)group_ptr;

    if (group == NULL) {
        return 0U;
    }
    return (u32)(u8)group->page_id;
}

void MenuPageGroup_ClearOverlays(void *group_ptr) {
    MenuPageGroup *group = (MenuPageGroup *)group_ptr;
    StageMenuEntry *entry;
    s32 i;

    if ((group != NULL) && (group->entries != NULL)) {
        for (i = 0; i < (s32)group->entry_count; i++) {
            entry = &group->entries[i];
            if (entry->overlay != NULL) {
                TwineListNode_UnlinkAndNotify(entry->overlay);
                entry->overlay = NULL;
            }
        }
    }
    if (group->overlay != NULL) {
        TwineListNode_UnlinkAndNotify(group->overlay);
        group->overlay = NULL;
    }
}
