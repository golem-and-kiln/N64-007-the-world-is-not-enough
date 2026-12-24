/* Modular unit level/pak_menus: PakMenu_GetSlotStatusText, PakMenu_DrawFileSlotRow, PakMenu_FreeFileSlotRow and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

static void StageMenu_ExitPakFileManagerPage(void);
static u8 StageMenu_GetPakFadeTargetAlpha(void);
static void StageMenu_ResolvePakAbortDestination(void);

static void StageMenu_ResolvePakAbortDestination(void) {
    u16 target_page;
    s32 render_ctx;
    u16 return_state;

    StageMenu_ClearAlphaAndFocus();
    if ((gStageMenu_HandleMemoryCardResult_Ptr < 0xAU) || (gStageMenu_HandleMemoryCardResult_Ptr == 0x13U)) {
        target_page = 0x19U;
        render_ctx = gMenu_OpenMainFrontend_State_5;
        return_state = 0x13U;
    } else {
        target_page = 0x1BU;
        render_ctx = gMenu_OpenMainFrontend_State_5;
        return_state = 0xAU;
    }
    StageMenu_SetActivePage(target_page, render_ctx, return_state);
}

static void StageMenu_ExitPakFileManagerPage(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    u16 page_id = menu_ctx->page_id;
    u16 target_page;
    s32 render_ctx;
    u16 return_state;

    StageMenu_ClearAlphaAndFocus();
    gPak_MapPfsError_State = 0U;
    if (page_id == 0x19U) {
        target_page = 0U;
        render_ctx = 0;
        return_state = 0x12U;
    } else if (page_id == 0x1AU) {
        target_page = 0x10U;
        render_ctx = gMenu_OpenMainFrontend_State_5;
        return_state = 0xAU;
    } else {
        target_page = 1U;
        render_ctx = gMenu_OpenMainFrontend_State_5;
        return_state = 0xAU;
    }
    StageMenu_SetActivePage(target_page, render_ctx, return_state);
}

static u8 StageMenu_GetPakFadeTargetAlpha(void) {
    if ((gStageMenu_HandleMemoryCardResult_Ptr >= 0xAU) && (gStageMenu_HandleMemoryCardResult_Ptr != 0x13U)) {
        return 0xFFU;
    }
    return 0U;
}

u32 PakMenu_GetSlotStatusText(u16 flags) {
    u16 base_flags = flags & 0xEFFFU;
    StageMenuListRow *selected_row = StageMenu_GetSelectedRow(&gPakMenu_OpenFileManager_Block_1);

    if (selected_row != NULL) {
        StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(selected_row);

        if ((pair != NULL) && (pair->left != NULL) && (pair->left->text_ptr != NULL)) {
            char *slot_text = pair->left->text_ptr;

            switch ((PakMenuSlotAction)base_flags) {
                case PAK_ACTION_LOAD:
                    if ((strstr(slot_text, kStr_TWINE_2AC0) != NULL) &&
                        (Pak_IsSlotValidGameNote((s32)gPakMenu_GetSlotStatusText_Buffer[0]) != 0)) {
                        return (u32)base_flags;
                    }
                    return (u32)(base_flags | 0x1000U);
                case PAK_ACTION_SAVE:
                    if (((strstr(slot_text, kStr_TWINE_2AC0) != NULL) &&
                         (Pak_IsSlotValidGameNote((s32)gPakMenu_GetSlotStatusText_Buffer[0]) != 0)) ||
                        (strstr(slot_text, Text_GetStringPtr(0x3004, NULL)) != NULL)) {
                        if (strstr(slot_text, kStr_TWINE_2AC0) == NULL) {
                            s8 check_idx;

                            for (check_idx = (s8)(gPakMenu_GetSlotStatusText_Buffer[0] - 1); check_idx >= 0; check_idx--) {
                                StageMenuListRow *prev_row = StageMenu_GetRowFromEntry(IndexedContainer_GetEntry(&gPakMenu_OpenFileManager_Block_1, check_idx));
                                StageMenuOverlayPair *prev_pair;

                                if (prev_row == NULL) {
                                    return (u32)(base_flags | 0x1000U);
                                }
                                prev_pair = StageMenu_GetPairFromRow(prev_row);
                                if ((prev_pair == NULL) || (prev_pair->left == NULL) || (prev_pair->left->text_ptr == NULL)) {
                                    return (u32)(base_flags | 0x1000U);
                                }
                                if (strstr(prev_pair->left->text_ptr, Text_GetStringPtr(0x3004, NULL)) != NULL) {
                                    return (u32)(base_flags | 0x1000U);
                                }
                            }
                        }
                        return (u32)base_flags;
                    }
                    return (u32)(base_flags | 0x1000U);
                case PAK_ACTION_DELETE:
                    if (strstr(slot_text, Text_GetStringPtr(0x3004, NULL)) != NULL) {
                        return (u32)(base_flags | 0x1000U);
                    }
                    return (u32)base_flags;
                default:
                    return (u32)base_flags;
            }
        }
    }
    return (u32)(base_flags | 0x1000U);
}

void PakMenu_DrawFileSlotRow(void *row_data, s32 unused_param, s32 highlight_flag) {
    StageMenuListRow *row = row_data;
    StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    if (pair != NULL) {
        StageTableOverlayNode *right = pair->right;
        StageTableOverlayNode *left = pair->left;

        if ((right != NULL) && (left != NULL)) {
            u32 blend_bits = ((unused_param & 0xFF) == 0) ? 0x1CU : 0x0CU;

            StageMenu_OverlaySetBlendBits(right, blend_bits);
            StageMenu_OverlaySetBlendBits(left, blend_bits);
            StageMenu_OverlaySetColorWithAlpha(right, gMenu_OpenMainFrontend_State_1, menu_ctx->text_alpha);
            StageMenu_OverlaySetColorWithAlpha(left, gPakMenu_DrawFileSlotRow_State_2, menu_ctx->text_alpha);
            right->coord_y = row->pos_y;
            left->coord_y = (u16)(row->pos_y + 8U);
            right->coord_x = row->pos_x;
            left->coord_x = (u16)(row->pos_x + 4U);
        }

        if (((highlight_flag & 0xFF) != 0) && (gPakMenu_DrawFileSlotRow_Buffer[0] != 0U)) {
            gPakMenu_DrawFileSlotRow_State_1 = (u16)PakMenu_GetSlotStatusText(gPakMenu_DrawFileSlotRow_State_1);
            PakMenu_SetSlotHighlight(gPakMenu_DrawFileSlotRow_State_1, row->pos_x, (u8)(row->pos_y & 0xFFU), unused_param & 0xFF);
        }
        OverlayElement_SetPairBlendMode(3);
    }
}

void PakMenu_FreeFileSlotRow(void **row_ptr) {
    StageMenuOverlayPair *pair = StageMenu_GetPairFromPtrSlot(row_ptr);

    if (pair != NULL) {
        TwineListNode_UnlinkAndNotify(pair->right);
        pair->right = NULL;
        TwineListNode_UnlinkAndNotify(pair->left);
        pair->left = NULL;
        *row_ptr = NULL;
        TwineOverlayElement_ClearPair();
    }
}

void PakMenu_OpenFileManager(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageOverlayDesc *pak_descs = StageMenu_GetPakOverlayDescs();
    StageMenuOverlayPair *slot_pairs = StageMenu_GetPakSlotPairs();
    s32 i;
    u16 page_id;

    SaveData_EnablePakAccess();
    gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
    IndexedContainer_Init(
        &gPakMenu_OpenFileManager_Block_1,
        &gPakMenu_OpenFileManager_Block_2,
        0xC0U,
        6,
        0x58U,
        0xB2U,
        0x3CU,
        0x14U,
        1U,
        PakMenu_DrawFileSlotRow,
        PakMenu_FreeFileSlotRow
    );
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x20U, 0x3CU, 0xF8U, 0x78U);
    StageMenu_SetPakHeaderPrimary(OverlayElement_CreateFromDesc(&pak_descs[3]));
    StageMenu_SetPakHeaderSecondary(OverlayElement_CreateFromDesc(&pak_descs[2]));

    for (i = 0; i < 0x10; i++) {
        pak_descs[1].layer_id = (s16)gMenu_OpenMainFrontend_Buffer_1[0];
        pak_descs[2].layer_id = (s16)gMenu_OpenMainFrontend_Buffer_1[0];
        slot_pairs[i].left = NULL;
        slot_pairs[i].right = NULL;
        pak_descs[0].entry_index = ((SaveData_GetSlotSize(i) & 0xFFFF) == 0) ? 0x10 : 0x0F;
        pak_descs[1].string_id = (u16)(i + 0x4000);
        slot_pairs[i].left = OverlayElement_CreateFromDesc(&pak_descs[1]);
        slot_pairs[i].right = OverlayElement_CreateFromDesc(&pak_descs[0]);
        IndexedContainer_AddEntry(&gPakMenu_OpenFileManager_Block_1, &slot_pairs[i], (s8)(i & 0xFF), 1);
    }

    PakMenu_RefreshAllSlotLabels();
    gPakMenu_DrawFileSlotRow_Buffer[0] = 0U;
    gPakMenu_DrawFileSlotRow_State_1 = (u16)PAK_ACTION_LOAD;
    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);

    page_id = menu_ctx->page_id;
    if (page_id == 0x1AU) {
        gPakMenu_DrawFileSlotRow_State_1 = (u16)PAK_ACTION_SAVE;
    } else if ((page_id == 0x19U) || (page_id == 0x1BU)) {
        gPakMenu_DrawFileSlotRow_State_1 = (u16)PAK_ACTION_DELETE;
    } else {
        gPakMenu_DrawFileSlotRow_State_1 = (u16)PAK_ACTION_LOAD;
    }

    PakMenu_SetSlotHighlight(gPakMenu_DrawFileSlotRow_State_1, gPakMenu_OpenFileManager_State_1, gPakMenu_OpenFileManager_State_2, 1);
    IndexedContainer_SetSelectedIndex(&gPakMenu_OpenFileManager_Block_1, 0);
    IndexedContainer_SetScrollOffset(&gPakMenu_OpenFileManager_Block_1, 1);
    if ((u32)(menu_ctx->page_id - 0x19U) < 2U) {
        IndexedContainer_SetSelectedIndex(&gPakMenu_OpenFileManager_Block_1, (s16)(PakMenu_FindNextOccupiedSlot(gPakMenu_DrawFileSlotRow_State_1) & 0xFF));
    }
    menu_ctx->confirm_flag = 0U;
}

void PakMenu_OpenFileManagerFromPause(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    PakMenu_OpenFileManager();
    menu_ctx->current_page->return_page_id = menu_ctx->return_page_id;
}

void PakMenu_CloseFileManager(void) {
    IndexedContainer_Destroy(&gPakMenu_OpenFileManager_Block_1);
    TwineListNode_UnlinkAndNotify(StageMenu_GetPakHeaderSecondary());
    StageMenu_SetPakHeaderSecondary(NULL);
    TwineListNode_UnlinkAndNotify(StageMenu_GetPakHeaderPrimary());
    StageMenu_SetPakHeaderPrimary(NULL);
    SaveData_DisablePakAccess();
}

void PakMenu_UpdateFileManagerList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageTableOverlayNode *hdr_secondary = StageMenu_GetPakHeaderSecondary();
    StageTableOverlayNode *hdr_primary = StageMenu_GetPakHeaderPrimary();

    StageMenu_UpdatePreviewScale(&gPakMenu_OpenFileManager_Block_1);
    if (hdr_secondary != NULL) {
        StageMenu_OverlaySetColorWithAlpha(hdr_secondary, hdr_secondary->color_rgba, menu_ctx->text_alpha);
    }
    if (hdr_primary != NULL) {
        StageMenu_OverlaySetColorWithAlpha(hdr_primary, hdr_primary->color_rgba, menu_ctx->text_alpha);
    }
    IndexedContainer_RefreshScroll(&gPakMenu_OpenFileManager_Block_1);
}

void PakMenu_SetSlotHighlight(u16 slot_flags, u16 pos_x, u8 color_idx, s32 show_flag) {
    StageTableOverlayNode *hdr_secondary = StageMenu_GetPakHeaderSecondary();
    StageTableOverlayNode *hdr_primary = StageMenu_GetPakHeaderPrimary();

    if (gPakMenu_DrawFileSlotRow_State_1 != slot_flags) {
        gPakMenu_DrawFileSlotRow_State_1 = slot_flags;
    }
    if ((hdr_secondary != NULL) && (hdr_primary != NULL)) {
        StageMenu_OverlaySetBlendBits(hdr_secondary, 0x0CU);
        StageMenu_OverlaySetBlendBits(hdr_primary, 0x1CU);

        switch ((PakMenuSlotAction)(slot_flags & 0xFFFU)) {
            case PAK_ACTION_LOAD:
                TwineAnimObject_ApplyBankEntry(hdr_secondary, 0x1B, 0x24);
                break;
            case PAK_ACTION_SAVE:
                TwineAnimObject_ApplyBankEntry(hdr_secondary, 0x1A, 0x24);
                break;
            case PAK_ACTION_DELETE:
                TwineAnimObject_ApplyBankEntry(hdr_secondary, 0x1C, 0x24);
                break;
            default:
                break;
        }

        if (gPakMenu_DrawFileSlotRow_Buffer[0] != 0U) {
            if ((slot_flags & 0x1000U) != 0U) {
                StageMenu_OverlaySetBlendBits(hdr_primary, 0x0CU);
            }
            hdr_secondary->coord_x = (u16)(pos_x - 8U);
            hdr_secondary->coord_y = (u16)(color_idx + 1U);
        } else {
            hdr_secondary->coord_x = pos_x;
            hdr_secondary->coord_y = (u16)color_idx;
        }
        hdr_primary->coord_x = (u16)(hdr_secondary->coord_x + 8U);
        hdr_primary->coord_y = hdr_secondary->coord_y;

        if ((show_flag & 0xFF) == 0) {
            StageMenu_OverlaySetBlendBits(hdr_primary, 0x1CU);
            StageMenu_OverlaySetBlendBits(hdr_secondary, 0x1CU);
        }
    }
}

void PakMenu_UpdateSlotSelection(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();
    StageMenuWidget *active = menu_ctx->active_widget;

    menu_ctx->confirm_flag = 0U;
    gPakMenu_DrawFileSlotRow_Buffer[0] = 0U;
    PakMenu_SetSlotHighlight(gPakMenu_DrawFileSlotRow_State_1, active->pos_x_or_value, active->color_idx, 1);
    StageMenu_HandleNavigationInput();
    if ((menu_ctx->confirm_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        if ((SaveData_CheckPakPresent() & 0xFFFF) != 0) {
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
        }
        active = menu_ctx->active_widget;
        PakMenu_SetSlotHighlight((u16)active->param, active->pos_x_or_value, active->color_idx, 1);
        IndexedContainer_SetSelectedIndex(
            &gPakMenu_OpenFileManager_Block_1,
            (s16)(PakMenu_FindNextOccupiedSlot(gPakMenu_DrawFileSlotRow_State_1) & 0xFF)
        );
        menu_ctx->cursor_dirty = (u8)StageLookup_HasEntry(menu_ctx->current_page, 3);
        menu_ctx->confirm_flag = 0U;
        StageMenu_DispatchSelection(0x101, 0xFFU, NULL, NULL);
    }
}

u32 PakMenu_HandleLoadError(s32 error_code, u8 retry_state) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    switch ((PakMenuErrorFlag)(error_code & 0xFFFF)) {
        case PAK_ERR_FLAG_NONE:
            StageMenu_BuildPakSlotHeader(kStr_TWINE_2AC8);
            return 0x2001U;
        case PAK_ERR_FLAG_EXECUTE:
            SaveData_LoadSlot((s32)retry_state);
            if (gPak_MapPfsError_State == 1U) {
                gPakMenu_HandleLoadError_Buffer[0] = 1;
            }
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            return 0x8001U;
        case PAK_ERR_FLAG_REFRESH:
            menu_ctx->confirm_flag = 0U;
            return 1U;
        default:
            return 1U;
    }
}

u32 PakMenu_HandleSaveError(s32 error_code, s8 retry_state) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    switch ((PakMenuErrorFlag)(error_code & 0xFFFF)) {
        case PAK_ERR_FLAG_NONE: {
            StageMenuListRow *row;
            StageMenuOverlayPair *pair;

            StageMenu_BuildPakSlotHeader(kStr_TWINE_2AC8);
            if ((SaveData_CheckPakPresent() & 0xFFFF) != 0) {
                TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
                return 2U;
            }
            row = StageMenu_GetRowFromEntry(IndexedContainer_GetEntry(&gPakMenu_OpenFileManager_Block_1, retry_state));
            if (row == NULL) {
                return 0x8002U;
            }
            pair = StageMenu_GetPairFromRow(row);
            if ((pair != NULL) && (pair->left != NULL) && (pair->left->text_ptr != NULL)) {
                if (strstr(pair->left->text_ptr, Text_GetStringPtr(0x3004, NULL)) != NULL) {
                    return 0x2002U;
                }
                gPak_MapPfsError_State = 0x10EU;
                TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
                return 0x4002U;
            }
            return 0x8002U;
        }
        case PAK_ERR_FLAG_EXECUTE:
            SaveData_WriteSlot((s32)(u8)retry_state);
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            return 0x8002U;
        case PAK_ERR_FLAG_CONFIRM:
            if ((MenuPageGroup_GetActiveIndex(&gPakMenu_HandleSaveError_Block) & 0xFFU) == 1U) {
                return 0x2002U;
            }
            return 0x8002U;
        case PAK_ERR_FLAG_REFRESH:
            PakMenu_RefreshAllSlotLabels();
            menu_ctx->confirm_flag = 0U;
            return 2U;
        default:
            return 2U;
    }
}

u32 PakMenu_HandleDeleteError(s32 error_code, u8 retry_state) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    switch ((PakMenuErrorFlag)(error_code & 0xFFFF)) {
        case PAK_ERR_FLAG_NONE:
            if ((SaveData_CheckPakPresent() & 0xFFFF) != 0) {
                menu_ctx->confirm_flag = 0U;
                TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
                return 3U;
            }
            gPak_MapPfsError_State = 0x10DU;
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            return 0x4003U;
        case PAK_ERR_FLAG_EXECUTE:
            SaveData_FormatPak((s32)retry_state);
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            return 0x8003U;
        case PAK_ERR_FLAG_CONFIRM:
            if ((MenuPageGroup_GetActiveIndex(&gPakMenu_HandleSaveError_Block) & 0xFFU) == 1U) {
                return 0x2003U;
            }
            return 0x8003U;
        case PAK_ERR_FLAG_REFRESH:
            PakMenu_RefreshAllSlotLabels();
            menu_ctx->confirm_flag = 0U;
            return 3U;
        default:
            return 3U;
    }
}

void PakMenu_ExecuteSlotAction(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    gPakMenu_DrawFileSlotRow_Buffer[0] = 1U;
    if (StageLookup_FindEntry(menu_ctx->current_page, 0x54) != NULL) {
        if (menu_ctx->locked_flag == 0U) {
            menu_ctx->active_widget->nav_up = (s8)((gPakMenu_ExecuteSlotAction_State + StageLookup_HasEntry(menu_ctx->current_page, 0x54)) - 1);
        }
    }

    if ((menu_ctx->confirm_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        s32 error_flags;

        PakMenu_GetSlotStatusText(gPakMenu_DrawFileSlotRow_State_1);
        error_flags = (s32)(gPakMenu_DrawFileSlotRow_State_1 & 0xE000U);
        if ((gPakMenu_DrawFileSlotRow_State_1 & 0x1000U) != 0U) {
            StageMenu_HandleNavigationInput();
            if ((SaveData_CheckPakPresent() & 0xFFFF) != 0) {
                TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            }
        } else {
            switch ((PakMenuSlotAction)(gPakMenu_DrawFileSlotRow_State_1 & 0xFFFU)) {
                case PAK_ACTION_LOAD:
                    gPakMenu_DrawFileSlotRow_State_1 = (u16)PakMenu_HandleLoadError(error_flags, gPakMenu_GetSlotStatusText_Buffer[0]);
                    return;
                case PAK_ACTION_SAVE:
                    gPakMenu_DrawFileSlotRow_State_1 = (u16)PakMenu_HandleSaveError(error_flags, (s8)gPakMenu_GetSlotStatusText_Buffer[0]);
                    return;
                case PAK_ACTION_DELETE:
                    gPakMenu_DrawFileSlotRow_State_1 = (u16)PakMenu_HandleDeleteError(error_flags, gPakMenu_GetSlotStatusText_Buffer[0]);
                    return;
                default:
                    break;
            }
        }
    } else {
        StageMenu_HandleNavigationInput();
        StageMenu_PopulateOptionList(&gPakMenu_OpenFileManager_Block_1, 2, 0);
        PakMenu_GetSlotStatusText(gPakMenu_DrawFileSlotRow_State_1);
    }
}

void PakMenu_RefreshAllSlotLabels(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *free_blocks_widget;
    s8 i;

    for (i = 0; i < 0x10; i++) {
        StageMenuListRow *row = StageMenu_GetRowFromEntry(IndexedContainer_GetEntry(&gPakMenu_OpenFileManager_Block_1, i));

        if (row != NULL) {
            StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);

            if ((pair != NULL) && (pair->left != NULL) && (pair->left->text_ptr != NULL)) {
                char status_dot[4];
                s32 slot_idx = (s32)i & 0xFFFF;
                s8 slot_status;
                void *note_name;
                s32 anim_entry;

                status_dot[2] = '\0';
                slot_status = (s8)SaveData_GetSlotStatus(slot_idx);
                status_dot[1] = slot_status;
                status_dot[0] = (slot_status == 0) ? ' ' : '.';
                note_name = StageMenu_ProbePakNote(slot_idx);
                sprintf(
                    pair->left->text_ptr,
                    (const char *)&gPakMenu_RefreshAllSlotLabels_Block,
                    slot_idx + 1,
                    note_name,
                    status_dot,
                    SaveData_DeleteSlot(slot_idx) & 0xFFFF
                );
                pair->left->text_len = (s16)strlen(pair->left->text_ptr);
                anim_entry = ((SaveData_GetSlotSize(slot_idx) & 0xFFFF) != 0) ? 0x0F : 0x10;
                TwineAnimObject_ApplyBankEntry(pair->right, anim_entry, 0x24);
            }
        }
    }

    free_blocks_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4010);
    if (free_blocks_widget != NULL) {
        StageMenu_FormatEntryText(
            free_blocks_widget,
            StageMenu_StrArg(kStr_s_d_2AE0),
            (s32)(uintptr_t)(Text_GetStringPtr(0x300E, NULL)),
            SaveData_GetMaxSlots() & 0xFFFF
        );
    }
}

s32 PakMenu_FindNextOccupiedSlot(u16 start_mask) {
    s32 action = (s32)(start_mask & 0xFFFU);
    s8 i;

    for (i = 0; i < 0x10; i++) {
        StageMenuListRow *row = StageMenu_GetRowFromEntry(IndexedContainer_GetEntry(&gPakMenu_OpenFileManager_Block_1, i));

        if (row != NULL) {
            StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);

            if ((pair != NULL) && (pair->left != NULL) && (pair->left->text_ptr != NULL)) {
                char *slot_text = pair->left->text_ptr;

                if (action == (s32)PAK_ACTION_LOAD) {
                    if (gPak_ClearFileTable_State_1 != -1) {
                        return gPak_ClearFileTable_State_1 & 0xFF;
                    }
                    return 0;
                }
                if (action == (s32)PAK_ACTION_SAVE) {
                    if (strstr(slot_text, Text_GetStringPtr(0x3004, NULL)) != NULL) {
                        return (s32)i & 0xFF;
                    }
                    if (strstr(slot_text, kStr_TWINE_2AC0) != NULL) {
                        return (s32)i & 0xFF;
                    }
                } else if (action == (s32)PAK_ACTION_DELETE) {
                    if (strstr(slot_text, Text_GetStringPtr(0x3004, NULL)) == NULL) {
                        return (s32)i & 0xFF;
                    }
                }
            }
        }
    }
    return 0;
}

s32 PakMenu_UpdateVirtualKeyboard(s16 *key_table, s16 mode) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    PakVirtualKeyboardCtx *vk = StageMenu_GetVirtualKeyboardCtx();
    void *entries_ptr = NULL;
    u8 entry_count = 0U;
    s8 page_flag = 0;

    switch ((PakVirtualKeyboardState)vk->state) {
        case PAK_VK_STATE_WAIT_COUNTDOWN:
            if (vk->delay_frames == 0U) {
                vk->state = (u16)PAK_VK_STATE_COMPLETE;
            } else {
                vk->delay_frames = (u16)(vk->delay_frames - 1U);
                vk->state = (u16)PAK_VK_STATE_WAIT_COUNTDOWN;
            }
            return 1;
        case PAK_VK_STATE_IDLE:
            gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
            vk->delay_frames = 0U;
            vk->state = (u16)PAK_VK_STATE_ACTIVE;
            vk->active_mode = mode;
            if (key_table != NULL) {
                *key_table = 0;
            }
            StageMenu_ClearAlphaAndFocus();

            switch ((PakVirtualKeyboardMode)mode) {
                case PAK_VK_MODE_CLOSE:
                    vk->state = (u16)PAK_VK_STATE_IDLE;
                    StageMenu_FadeInAlpha((s32)StageMenu_GetPakFadeTargetAlpha());
                    if (menu_ctx->page_id == 0x19U) {
                        StageMenu_FadeInAlpha(0xFF);
                    }
                    return 0xFF;
                case PAK_VK_MODE_PROMPT_1:
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_10;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PROMPT_3:
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_9;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PROMPT_4:
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_12;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PAK_INIT_F:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_2;
                    entry_count = 0xEU;
                    break;
                case PAK_VK_MODE_PAK_CHECK_10:
                    if ((gStageMenu_HandleMemoryCardResult_Ptr < 0xAU) || (gStageMenu_HandleMemoryCardResult_Ptr == 0x13U)) {
                        vk->active_mode = (s16)PAK_VK_MODE_PAK_INIT_F;
                        MenuPageGroup_Init(&gPakMenu_HandleSaveError_Block, (s32)(uintptr_t)(&gPakMenu_UpdateVirtualKeyboard_Block_2), 0xEU, 0);
                    } else {
                        MenuPageGroup_Init(&gPakMenu_HandleSaveError_Block, (s32)(uintptr_t)(&gPakMenu_UpdateVirtualKeyboard_Block_1), 0xCU, 0);
                    }
                    vk->delay_frames = 3U;
                    return 2;
                case PAK_VK_MODE_PAK_FORMAT_12:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_8;
                    entry_count = 0xCU;
                    break;
                case PAK_VK_MODE_PAK_READY_20:
                    vk->delay_frames = 3U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_13;
                    entry_count = 0x10U;
                    break;
                case PAK_VK_MODE_PAK_FULL_21:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_15;
                    entry_count = 0x10U;
                    break;
                case PAK_VK_MODE_PAK_RETRY_22:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_14;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PAK_SAVE_24:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_11;
                    entry_count = 0xDU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PAK_NAME_25:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_18;
                    entry_count = 0x10U;
                    break;
                case PAK_VK_MODE_PAK_WRITE_30:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_7;
                    entry_count = 0xEU;
                    break;
                case PAK_VK_MODE_KEYBOARD_40:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_5;
                    entry_count = 0xAU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_KEYBOARD_41:
                    entries_ptr = StageMenu_StrArg(kStr_0_9DB0);
                    entry_count = 0xAU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_PAK_CONFIRM_60:
                    StageActor_SetPrimaryOverlayAlpha(menu_ctx->backdrop_actor, 0x80);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_6;
                    entry_count = 3U;
                    break;
                case PAK_VK_MODE_PAK_PROMPT_62:
                    vk->delay_frames = 3U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_16;
                    entry_count = 0x10U;
                    break;
                case PAK_VK_MODE_PAK_PROMPT_63:
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_17;
                    entry_count = 0xEU;
                    break;
                case PAK_VK_MODE_PAK_CORRUPT_94:
                    vk->state = (u16)PAK_VK_STATE_IDLE;
                    StageMenu_ResolvePakAbortDestination();
                    return 0x80;
                case PAK_VK_MODE_CONFIRM_END_MP:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_19;
                    entry_count = 0x14U;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_CONFIRM_EXIT:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_20;
                    entry_count = 0x14U;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_CONFIRM_10A:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = StageMenu_StrArg(kStr_Str_C1C8);
                    entry_count = 0x4BU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_CONFIRM_10B:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_21;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_CONFIRM_10C:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    entries_ptr = (gMenu_EnterBriefingScreen_Buffer[0] == 1U) ? &gPakMenu_UpdateVirtualKeyboard_Block_22 : &gPakMenu_UpdateVirtualKeyboard_Block_23;
                    entry_count = 0xCU;
                    page_flag = 1;
                    break;
                case PAK_VK_MODE_CONFIRM_DELETE:
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_4;
                    entry_count = 0xEU;
                    break;
                case PAK_VK_MODE_CONFIRM_OVERWRITE:
                    StageMenu_FadeInAlpha(0xFF);
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_3;
                    entry_count = 0xEU;
                    break;
                case PAK_VK_MODE_CONFIRM_QUIT:
                    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
                    entries_ptr = &gPakMenu_UpdateVirtualKeyboard_Block_24;
                    entry_count = 0xEU;
                    break;
                default:
                    StageMenu_FadeInAlpha(0xFF);
                    vk->state = (u16)PAK_VK_STATE_IDLE;
                    if (key_table != NULL) {
                        *key_table = 0;
                    }
                    return 0xFF;
            }

            MenuPageGroup_Init(&gPakMenu_HandleSaveError_Block, (s32)(uintptr_t)(entries_ptr), entry_count, page_flag);
            return 2;
        case PAK_VK_STATE_ACTIVE:
            gStageMenu_SetActivePage_Buffer[0] = 0U;
            if ((MenuPageGroup_Activate(&gPakMenu_HandleSaveError_Block) & 0xFFU) == 1U) {
                return 2;
            }
            if (key_table != NULL) {
                *key_table = (s16)(MenuPageGroup_GetActiveIndex(&gPakMenu_HandleSaveError_Block) & 0xFFU);
            }
            gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
            vk->state = (u16)PAK_VK_STATE_WAIT_COUNTDOWN;
            return 1;
        case PAK_VK_STATE_COMPLETE:
            StageMenu_FadeInAlpha((s32)StageMenu_GetPakFadeTargetAlpha());
            vk->state = (u16)PAK_VK_STATE_IDLE;
            switch ((PakVirtualKeyboardMode)vk->active_mode) {
                case PAK_VK_MODE_PAK_INIT_F:
                    if (gStage_VirtualKeyboardTable != 2U) {
                        StageTableOverlayNode *root_overlay = menu_ctx->root_overlay;

                        gStageMenu_HandleMemoryCardResult_Ptr = 2U;
                        if (root_overlay->text_ptr != NULL) {
                            root_overlay->text_len = (s16)strlen(root_overlay->text_ptr);
                        }
                        return 0xFF;
                    }
                    {
                        s32 ready_mode = SaveData_IsPakReady();

                        if (gPak_ScanDirectory_Flag_2 != 0) {
                            u16 low = (u16)(ready_mode & 0xFFFF);
                            if ((low == 0U) || (low == 0x30U)) {
                                ready_mode = 0x94;
                            }
                        }
                        return PakMenu_UpdateVirtualKeyboard(key_table, (s16)ready_mode) & 0xFFFF;
                    }
                case PAK_VK_MODE_PAK_CHECK_10:
                    if (gSaveData_EnablePakAccess_Flag != 0) {
                        StageMenu_ExitPakFileManagerPage();
                        return 0x80;
                    }
                    return 0xFF;
                case PAK_VK_MODE_PAK_FORMAT_12:
                case PAK_VK_MODE_PAK_RETRY_22: {
                    s32 ready_mode = SaveData_IsPakReady();

                    if (gPak_ScanDirectory_Flag_2 != 0) {
                        u16 low = (u16)(ready_mode & 0xFFFF);
                        if ((low == 0U) || (low == 0x30U)) {
                            ready_mode = 0x94;
                        }
                    }
                    PakMenu_RefreshAllSlotLabels();
                    StageMenu_FadeInAlpha((s32)StageMenu_GetPakFadeTargetAlpha());
                    return PakMenu_UpdateVirtualKeyboard(key_table, (s16)ready_mode) & 0xFFFF;
                }
                case PAK_VK_MODE_PAK_READY_20:
                case PAK_VK_MODE_PAK_FULL_21:
                case PAK_VK_MODE_PAK_NAME_25:
                    switch ((PakPromptResult)gStage_VirtualKeyboardTable) {
                        case PAK_PROMPT_RES_YES:
                            return PakMenu_UpdateVirtualKeyboard(key_table, (s16)SaveData_GetFreeBlocks()) & 0xFFFF;
                        case PAK_PROMPT_RES_NO: {
                            s32 ready_mode = SaveData_IsPakReady();

                            if (gPak_ScanDirectory_Flag_2 != 0) {
                                u16 low = (u16)(ready_mode & 0xFFFF);
                                if ((low == 0U) || (low == 0x30U)) {
                                    ready_mode = 0x94;
                                }
                            }
                            return PakMenu_UpdateVirtualKeyboard(key_table, (s16)ready_mode) & 0xFFFF;
                        }
                        default:
                            if (gSaveData_EnablePakAccess_Flag != 0) {
                                StageMenu_ExitPakFileManagerPage();
                                return 0x80;
                            }
                            return 0xFF;
                    }
                case PAK_VK_MODE_PAK_WRITE_30:
                    if (gStage_VirtualKeyboardTable == (u16)PAK_PROMPT_RES_YES) {
                        s32 state_code;

                        StageMenu_ClearAlphaAndFocus();
                        SaveData_CheckPakPresent();
                        state_code = SaveData_GetStateCode();
                        if (((state_code & 0xFFFF) == 0) || (state_code == (s32)PAK_VK_MODE_PAK_WRITE_30)) {
                            StageMenu_ResolvePakAbortDestination();
                            return 0x80;
                        }
                        return 0x80;
                    }
                    if (gSaveData_EnablePakAccess_Flag != 0) {
                        StageMenu_ExitPakFileManagerPage();
                        return 0x80;
                    }
                    return 0xFF;
                case PAK_VK_MODE_PAK_CONFIRM_60:
                    StageMenu_ClearAlphaAndFocus();
                    SaveData_IsPakReady();
                    return 0xFF;
                case PAK_VK_MODE_CONFIRM_END_MP:
                    if (gStage_VirtualKeyboardTable == (u16)PAK_PROMPT_RES_YES) {
                        StageMenu_ClearAlphaAndFocus();
                        Menu_RequestEndMultiplayer();
                    }
                    return 0xFF;
                case PAK_VK_MODE_CONFIRM_EXIT:
                    if (gStage_VirtualKeyboardTable == (u16)PAK_PROMPT_RES_YES) {
                        StageMenu_ClearAlphaAndFocus();
                        Menu_RequestExitGame();
                    }
                    return 0xFF;
                case PAK_VK_MODE_CONFIRM_QUIT:
                    if (gStage_VirtualKeyboardTable == (u16)PAK_PROMPT_RES_YES) {
                        StageMenu_ClearAlphaAndFocus();
                        gPakMenu_HandleLoadError_Buffer[0] = 0;
                        StageMenu_SetActivePage(1U, gMenu_OpenMainFrontend_State_5, 0xAU);
                        return 0x80;
                    }
                    return 0xFF;
                default:
                    return 0xFF;
            }
        default:
            return 0xFF;
    }
}

void PakMenu_UpdateAgentNameEntry(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    PakVirtualKeyboardCtx *vk = StageMenu_GetVirtualKeyboardCtx();

    if ((menu_ctx->confirm_flag == 0U) || (menu_ctx->locked_flag != 0U)) {
        vk->name_entry_step = (u16)PAK_NAME_STEP_CHECK;
        gStageMenu_SetActivePage_Buffer[0] = (u8)(menu_ctx->page_id == 1U);
        StageMenu_HandleNavigationInput();
        return;
    }

    switch ((PakNameEntryStep)vk->name_entry_step) {
        case PAK_NAME_STEP_CHECK:
            gStageMenu_SetActivePage_Buffer[0] = 0U;
            if ((SaveData_IsPakReady() & 0xFFFF) == 0) {
                vk->name_entry_step = (u16)PAK_NAME_STEP_ADVANCE;
                return;
            }
            vk->name_entry_step = (u16)PAK_NAME_STEP_CHECK;
            menu_ctx->confirm_flag = 0U;
            TwineStageActor_SetStateCodeWithBackup(StageMenu_GetPauseActor(), 0x18U);
            return;
        case PAK_NAME_STEP_ADVANCE:
            menu_ctx->refresh_flag = 1U;
            vk->name_entry_step = (u16)PAK_NAME_STEP_CHECK;
            StageMenu_StepSelection();
            menu_ctx->confirm_flag = 1U;
            return;
        default:
            return;
    }
}
