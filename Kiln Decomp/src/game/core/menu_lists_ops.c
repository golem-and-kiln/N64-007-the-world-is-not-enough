/* Modular unit core/menu_lists_ops: Menu_OpenMainFrontend, Menu_SpawnFrontendBackdropActor, Menu_OpenStageSelectList and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void Menu_OpenMainFrontend(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *w_char_name;
    TwineStageWidget *w_slot_name;
    TwineStageWidget *w_timer;
    TwineStageWidget *w_status;
    TwineStageWidget *w_obj_row;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    TwineStageLookup_FindPayload(menu_ctx->current_page, 0x70U);
    w_char_name = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x65U);
    w_slot_name = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x64U);
    w_timer = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x6AU);
    w_status = StageLookup_FindEntry(menu_ctx->current_page, 0x400C);

    if ((w_char_name != NULL) && (w_slot_name != NULL) && (w_timer != NULL) && (w_status != NULL)) {
        TwineMissionSlot *slots = Core_GetMissionSlots();
        TwineWeaponEntry *weapons = Core_GetWeaponEntries();
        TwineStageWidget *slot_base;
        TwineStageWidget *char_base;
        TwineStageWidget *timer_base;
        TwineOverlayNode **opt_overlays = (TwineOverlayNode **)Core_GetStageOptionOverlays();
        s32 idx;
        TwineOverlayNode *cursor_overlay;
        TwineStageWidget *active;
        TwineActor *backdrop;
        s16 anim_id;

        IndexedContainer_Init(
            &gMenu_BriefingContainer,
            &gMenu_OpenPauseRoot_Block_2,
            0x1A4U,
            11,
            0x2CU,
            0xB4U,
            0x32U,
            0xEU,
            1U,
            Menu_DrawControlDiagramRow,
            Menu_FreeRowPair);
        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x27U, 0x2EU, 0x3CU, 0x98U);

        for (idx = 0; idx < gHud_DrawRadarAndMarkers_State; idx += 1) {
            u16 remapped = (u16)(TwineStageLookup_RemapIndex(idx) & 0xFFFF);
            TwineOverlayNode *row_overlay = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

            opt_overlays[idx] = row_overlay;
            if (row_overlay != NULL) {
                char *buf = Text_GetStringPtr((s32)((u16)(idx + 0x4008)), NULL);
                void *prefix;
                s32 display_num;

                if (remapped < 4U) {
                    prefix = Text_GetStringPtr(0xAD, NULL);
                    display_num = (s32)remapped + 1;
                } else {
                    prefix = Text_GetStringPtr(0x158, NULL);
                    display_num = (s32)remapped - 3;
                }
                sprintf(buf, kStr_s_d_285C, prefix, display_num);
                OverlayElement_SetTextPtr(opt_overlays[idx], (s32)(uintptr_t)(buf), 0x40);
            }
            IndexedContainer_AddEntry(
                &gMenu_BriefingContainer,
                opt_overlays[idx],
                (s8)remapped,
                (s8)(Font_GetOverlayElementTextWidth(opt_overlays[idx]) & 0xFF));
        }

        OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, (s16)StageLookup_MapMissionId((s32)gMenu_UpdateMissionSelect_Buffer[0]));
        IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
        IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);

        w_obj_row = w_status;
        StageMenu_FormatEntryText(
            w_char_name,
            Core_GetStringArgPtr(kStr_s_2864),
            (s32)(uintptr_t)(Core_GetWeaponNameText(slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id)),
            0);
        char_base = &w_char_name[-1];
        char_base->data_ptr = &slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id;
        Menu_FormatObjectiveRow(w_obj_row);

        StageMenu_FormatEntryText(
            w_slot_name,
            Core_GetStringArgPtr(kStr_s_2864),
            (s32)(uintptr_t)(slots[gMenu_UpdateMissionSelect_Buffer[0]].label),
            0);
        slot_base = &w_slot_name[-1];
        slot_base->data_ptr = slots[gMenu_UpdateMissionSelect_Buffer[0]].label;

        gMenu_OpenMainFrontend_State_8 = (u8)(slots[gMenu_UpdateMissionSelect_Buffer[0]].timer_val / 10U);
        StageMenu_FormatEntryText(
            w_timer,
            Core_GetStringArgPtr(kStr_d_2858),
            (s32)slots[gMenu_UpdateMissionSelect_Buffer[0]].timer_val,
            0);
        timer_base = &w_timer[-1];
        timer_base->data_ptr = &slots[gMenu_UpdateMissionSelect_Buffer[0]].status_code;

        {
            u8 status_code = slots[gMenu_UpdateMissionSelect_Buffer[0]].status_code;
            s32 status_text_id = -1;

            switch ((TwineMissionSlotStatus)status_code) {
            case TWINE_SLOT_STATUS_0:
                status_text_id = 0xA;
                break;
            case TWINE_SLOT_STATUS_1:
                status_text_id = 9;
                break;
            case TWINE_SLOT_STATUS_2:
                status_text_id = 0x6B;
                break;
            case TWINE_SLOT_STATUS_3:
                status_text_id = 0x6C;
                break;
            case TWINE_SLOT_STATUS_4:
                status_text_id = 0x296;
                break;
            case TWINE_SLOT_STATUS_5:
                status_text_id = 0x297;
                break;
            default:
                break;
            }
            if (status_text_id >= 0) {
                StageMenu_FormatEntryText(w_obj_row, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(status_text_id, NULL)), 0);
            }
        }

        if (menu_ctx->cursor_dirty != 1U) {
            TwineStageWidget *cur_active = menu_ctx->active_widget;
            TwineOverlayNode *overlay = cur_active->overlay;

            if (cur_active->flags & 0xFU) {
                overlay->color_or_state = (gMenu_OpenMainFrontend_State_1 & ~0xFF) | (s32)menu_ctx->text_alpha;
            } else if (cur_active->flags & 0x80U) {
                overlay->color_or_state = (gMenu_OpenMainFrontend_State_5 & ~0xFF) | (overlay->color_or_state & 0xFF);
            } else {
                overlay->color_or_state = (gMenu_OpenMainFrontend_State_7 & ~0xFF) | (overlay->color_or_state & 0xFF);
            }

            menu_ctx->cursor_dirty = 1U;
            menu_ctx->active_widget = slot_base;
            active = menu_ctx->active_widget;
            cursor_overlay = active->overlay;
            if (cursor_overlay != NULL) {
                if (active->flags & 0xFU) {
                    cursor_overlay->color_or_state = (gMenu_OpenMainFrontend_State_1 & ~0xFF) | (s32)menu_ctx->text_alpha;
                } else {
                    cursor_overlay->color_or_state = (gMenu_OpenMainFrontend_State_6 & ~0xFF) | (cursor_overlay->color_or_state & 0xFF);
                }
            }
            StageMenu_UpdateCursorOverlay(menu_ctx->cursor_overlay, menu_ctx->active_widget);
        }

        if (gGame_MainLoopTick_State_5 < (s32)gMenu_UpdateMissionSelect_Buffer[0]) {
            slot_base->nav_right = 7;
            char_base->nav_left = 1;
            gMenu_OpenMainFrontend_State_3 = 7;
            gMenu_OpenMainFrontend_State_4 = 7;
            gStage_MenuNavBackupBytes[0] = 1;
            gMenu_OpenMainFrontend_State_2 = 1;
            Menu_SetWidgetFocusState(timer_base, 0xDU);
            Menu_SetWidgetFocusState(w_timer, 0xDU);
            Menu_SetWidgetFocusState(&w_obj_row[-1], 0xDU);
            Menu_SetWidgetFocusState(w_obj_row, 0xDU);
            StageMenu_FormatEntryText(
                w_timer,
                Core_GetStringArgPtr(kStr_d_2858),
                (s32)weapons[slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id].reward_weight * 5,
                0);
            StageMenu_FormatEntryText(w_obj_row, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x13, NULL)), 0);
        } else {
            slot_base->nav_right = 3;
            char_base->nav_left = 5;
            gMenu_OpenMainFrontend_State_3 = 7;
            gMenu_OpenMainFrontend_State_4 = 3;
            gStage_MenuNavBackupBytes[0] = 1;
            gMenu_OpenMainFrontend_State_2 = 1;
            Menu_SetWidgetFocusState(timer_base, 0U);
            Menu_SetWidgetFocusState(w_timer, 0U);
            Menu_SetWidgetFocusState(&w_obj_row[-1], 0U);
            Menu_SetWidgetFocusState(w_obj_row, 0U);
        }

        backdrop = Core_GetBackdropActor();
        if (backdrop == NULL) {
            backdrop = Actor_AllocAndInsertHead(0, 0, 0);
            Core_SetBackdropActor(backdrop);
            if (backdrop == NULL) {
                return;
            }
        }
        backdrop->type_id = TWINE_ACTOR_TYPE_PROP;
        backdrop->flags |= 0x400U;
        backdrop->draw_layer = 1;
        backdrop->sub_state = 0;
        backdrop->scale = 1.05f;
        backdrop->tint_r = 0xFFU;
        backdrop->tint_g = 0xFFU;
        backdrop->tint_b = 0xFFU;
        backdrop->pos.x = 1.25f;
        backdrop->pos.y = 0.15f;
        backdrop->pos.z = -3.0f;
        WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), backdrop, 1U);

        Core_PreloadAndInitActorWeapon(
            backdrop,
            (s32)WeaponRegistry_GetIdBySlot(slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id),
            0,
            (u32)slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx);
        anim_id = (WeaponRegistry_HasFlagBit7(slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id) & 0xFF) ? 0x327 : 0x2A9;
        Core_ResetActorQueuedClipAndLoop(backdrop, anim_id);
    }
}

void Menu_SpawnFrontendBackdropActor(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    TwineActor *backdrop = Core_GetBackdropActor();

    if (backdrop == NULL) {
        backdrop = Actor_AllocAndInsertHead(0, 0, 0);
        Core_SetBackdropActor(backdrop);
        if (backdrop == NULL) {
            return;
        }
    }

    backdrop->type_id = TWINE_ACTOR_TYPE_PROP;
    backdrop->flags |= 0x400U;
    backdrop->draw_layer = 1;
    backdrop->sub_state = 0;
    backdrop->scale = 1.05f;
    backdrop->tint_r = 0xFFU;
    backdrop->tint_g = 0xFFU;
    backdrop->tint_b = 0xFFU;
    backdrop->pos.x = 0.85f;
    backdrop->pos.y = 0.25f;
    backdrop->pos.z = -3.0f;

    WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), backdrop, 1U);
    IndexedContainer_Init(
        &gMenu_BriefingContainer,
        &gMenu_OpenPauseRoot_Block_2,
        0x1A4U,
        1,
        0x32U,
        0xB4U,
        0x34U,
        0xFU,
        1U,
        Menu_DrawControlDiagramRow,
        Menu_FreeRowPair);
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x30U, 0x30U, 0x6EU, 0xFU);

    {
        TwineRewardItem *rewards = (OpaquePtr)(uintptr_t)(u32)(MissionState_GetActiveFlags());
        u32 reward_count = MissionState_GetRewardFlags() & 0xFFFFU;
        void **opt_overlays = Core_GetStageOptionOverlays();
        u32 idx;

        if (rewards != NULL) {
            for (idx = 0U; idx < reward_count; idx += 1U) {
                void *elem = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

                opt_overlays[idx] = elem;
                if (elem != NULL) {
                    s32 slot = WeaponRegistry_GetSlotById((s32)rewards[idx].weapon_id);

                    OverlayElement_SetTextPtr(elem, (s32)(uintptr_t)(Core_GetWeaponNameText(slot)), 0x40);
                }
                IndexedContainer_AddEntry(
                    &gMenu_BriefingContainer,
                    opt_overlays[idx],
                    (s8)(idx & 0xFFU),
                    (s8)(Font_GetOverlayElementTextWidth(opt_overlays[idx]) & 0xFF));
            }
        }

        OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, 0);
        IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
        IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);

        if (title_widget != NULL) {
            StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)rewards[0].title_text_id, NULL)), 0);
        }
        Core_PreloadAndInitActorWeapon(backdrop, WeaponRegistry_GetSlotById((s32)rewards[0].weapon_id), 0, 0U);
    }
}

void Menu_OpenStageSelectList(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineActor *backdrop = Core_GetBackdropActor();

    IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);
    if (backdrop != NULL) {
        Anim_AdvanceActorPose(backdrop);
        backdrop->pos.x = 0.85f;
        backdrop->pos.y = 0.25f;
        backdrop->pos.z = -3.0f;
        backdrop->scale = 1.05f;
        Core_ResetActorQueuedClipAndLoop(backdrop, 0x14D);

        if (StageMenu_PopulateOptionList(&gMenu_BriefingContainer, 2, 0) & 0xFFFF) {
            TwineContainerSelection *sel = TwineIndexedContainer_GetSelectedElement(&gMenu_BriefingContainer);

            if (sel != NULL) {
                TwineStageWidget *title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
                TwineRewardItem *rewards = (OpaquePtr)(uintptr_t)(u32)(MissionState_GetActiveFlags());

                if (rewards != NULL) {
                    TwineRewardItem *chosen = &rewards[sel->item_index];

                    if (title_widget != NULL) {
                        StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)chosen->title_text_id, NULL)), 0);
                    }
                    Core_PreloadAndInitActorWeapon(backdrop, WeaponRegistry_GetSlotById((s32)chosen->weapon_id), 0, 0U);
                }
            }
        }
    }
}

void Menu_OpenStageSelectCompact(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineActor *backdrop = Core_GetBackdropActor();

    IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);
    if (backdrop != NULL) {
        TwineCameraRoomSlot **cam_slots = Core_GetCameraSlots();

        Anim_AdvanceActorPose(backdrop);
        backdrop->pos.x = 1.25f;
        backdrop->pos.y = 0.15f;
        backdrop->pos.z = -3.0f;
        backdrop->scale = 1.05f;
        Anim_UpdateActorBlendAndHeading(backdrop, &cam_slots[4], 1, 0x80);
        Anim_UpdateActorBlendAndHeading(backdrop, &cam_slots[4], 0, 0x800);

        if (StageMenu_PopulateOptionList(&gMenu_BriefingContainer, 0, 0) & 0xFFFF) {
            TwineContainerSelection *sel = TwineIndexedContainer_GetSelectedElement(&gMenu_BriefingContainer);
            u8 slot_idx = gMenu_UpdateMissionSelect_Buffer[0];

            if (sel != NULL) {
                slot_idx = sel->item_index;
            }
            if (menu_ctx->current_page->on_close != NULL) {
                menu_ctx->current_page->on_close();
            }
            gMenu_UpdateMissionSelect_Buffer[0] = slot_idx;
            if (menu_ctx->current_page->on_open != NULL) {
                menu_ctx->current_page->on_open();
            }
        }
    }
}

void Menu_CloseStageSelectList(void) {
    TwineActor *backdrop = Core_GetBackdropActor();

    IndexedContainer_Destroy(&gMenu_BriefingContainer);
    OverlayText_FreeSlot();
    if (backdrop != NULL) {
        backdrop->state_flags |= 1U;
        Core_SetBackdropActor(NULL);
    }
}

void Menu_OpenPauseScreen(void) {
    TwineStageWidget *w_5b;
    TwineStageWidget *w_5c;
    TwineStageWidget *w_e7;
    TwineStageWidget *w_66;
    TwineStageWidget *w_b1;
    TwineStageWidget *w_1ad;
    TwineStageWidget *w_61;
    TwineStageWidget *w_0c;
    s32 stage_opt;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    w_5b = StageLookup_FindEntry(&gMenu_OpenPauseScreen_Block, 0x5B);
    w_5c = StageLookup_FindEntry(&gMenu_OpenPauseScreen_Block, 0x5C);
    w_e7 = TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0xE7U);
    w_66 = TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0x66U);
    w_b1 = TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0xB1U);
    w_1ad = w_b1;
    if (w_1ad == NULL) {
        w_1ad = TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0x1ADU);
    }
    TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0x16CU);
    w_61 = TwineStageLookup_FindPayload(&gMenu_OpenPauseScreen_Block, 0x61U);
    w_0c = StageLookup_FindEntry(&gMenu_OpenPauseScreen_Block, 0xC);
    stage_opt = Menu_MapStageOptionIndex(gStage_ProfileTimerA);
    gMenu_OpenPauseScreen_State_1 = (u32)stage_opt;

    if ((w_5c != NULL) && (w_e7 != NULL) && (w_61 != NULL) && (w_b1 != NULL) &&
        (w_1ad != NULL) && (w_0c != NULL) && (w_66 != NULL) && (stage_opt != 0)) {
        u32 *preset_ptr = (OpaquePtr)(uintptr_t)(u32)(gCore_EnemyHealthPresets);
        u32 max_health_presets;
        u16 *health_presets;
        u16 health_val;
        s32 aim_text_id;
        s32 lock_text_id;
        void *timer_str;
        void *radar_str;

        (void)w_5b;
        switch ((TwinePauseDiffMode)gStage_ProfileDifficultyState[0]) {
        case TWINE_PAUSE_DIFF_EASY:
        case TWINE_PAUSE_DIFF_MEDIUM:
        case TWINE_PAUSE_DIFF_HARD:
            if (preset_ptr != &gStage_DifficultyPresetTable_2) {
                gMenu_OpenPauseScreen_State_2 = 0;
            }
            preset_ptr = &gStage_DifficultyPresetTable_2;
            max_health_presets = 0x14U;
            break;
        case TWINE_PAUSE_DIFF_EXTRA_A:
        case TWINE_PAUSE_DIFF_EXTRA_B:
            if (preset_ptr != &gStage_DifficultyPresetTable_3) {
                gMenu_OpenPauseScreen_State_2 = 0;
            }
            preset_ptr = &gStage_DifficultyPresetTable_3;
            max_health_presets = 0x19U;
            break;
        case TWINE_PAUSE_DIFF_SPECIAL:
            if (preset_ptr != &gStage_DifficultyPresetTable_4) {
                gMenu_OpenPauseScreen_State_2 = 9;
            }
            preset_ptr = &gStage_DifficultyPresetTable_4;
            max_health_presets = 0xFU;
            break;
        default:
            if (preset_ptr != &gStage_DifficultyPresetTable_1) {
                gMenu_OpenPauseScreen_State_2 = 0;
            }
            preset_ptr = &gStage_DifficultyPresetTable_1;
            max_health_presets = 0xBU;
            break;
        }

        Core_SetEnemyHealthPresetPtr(preset_ptr);
        w_1ad[-1].param = (s32)max_health_presets;
        w_1ad[-1].text_id = (gStage_ProfileDifficultyState[0] == 7U) ? 0x1ADU : 0xB1U;

        if (max_health_presets < (u32)gMenu_OpenPauseScreen_State_2) {
            gMenu_OpenPauseScreen_State_2 = (s32)max_health_presets;
        }

        health_presets = Core_GetEnemyHealthPresets();
        health_val = health_presets[gMenu_OpenPauseScreen_State_2];
        gMenu_OpenPauseScreen_Flag = (s32)health_val;
        Menu_FormatMissionTimer(w_5c, w_e7);
        MissionState_InitLevel((s8)gMenu_OpenPauseScreen_Buffer_1[0], (s32)gOvl_Difficulty[0]);

        if ((TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerA) & 0xFFFF) != 0) {
            timer_str = TimeCounter_FormatGlobalBuffer(&gStage_ProfileTimerA);
        } else {
            timer_str = Text_GetStringPtr(0x5F, NULL);
        }
        StageMenu_FormatEntryText(w_0c, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(timer_str), 0);

        if (gMenu_OpenPauseScreen_Flag != 0) {
            StageMenu_FormatEntryText(w_1ad, Core_GetStringArgPtr(kStr_d_2858), gMenu_OpenPauseScreen_Flag, 0);
        } else {
            StageMenu_FormatEntryText(w_1ad, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x5F, NULL)), 0);
        }

        aim_text_id = (gHud_QueueTextMessage_Buffer[0] != 0U) ? 0x68 : 0x67;
        StageMenu_FormatEntryText(w_b1, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(aim_text_id, NULL)), 0);

        lock_text_id = (gMenu_OpenPauseScreen_Buffer_2[0] != 0U) ? 9 : 0xA;
        StageMenu_FormatEntryText(w_61, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(lock_text_id, NULL)), 0);

        if (gHud_UpdatePlayerDisplay_Buffer[0] == 1U) {
            radar_str = Text_GetStringPtr(0x2E2, NULL);
        } else if (gHud_UpdatePlayerDisplay_Buffer[0] == 2U) {
            radar_str = Text_GetStringPtr(0x2E3, NULL);
        } else if (gHud_UpdatePlayerDisplay_Buffer[0] == 0U) {
            radar_str = Text_GetStringPtr(0xA, NULL);
        } else {
            radar_str = Text_GetStringPtr(0x2E4, NULL);
        }
        StageMenu_FormatEntryText(w_66, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(radar_str), 0);

        if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
            Menu_SetSplitWidgetFocus((u16)(s32)(uintptr_t)(&w_61[-1]), (u16)(s32)(uintptr_t)(w_61), &w_66[-1], &w_0c[-1], 0x16CU, 1U);
        } else {
            Menu_SetWidgetFocusWithLabel(&w_61[-1], (u16)(s32)(uintptr_t)(w_61), &w_66[-1], &w_0c[-1], 1U, 0xDU);
        }

        if (gGame_MainLoopTick_State_5 == 2) {
            Menu_SetSplitWidgetFocus((u16)(s32)(uintptr_t)(&w_b1[-1]), (u16)(s32)(uintptr_t)(w_b1), w_e7, &w_66[-1], 0x66U, 1U);
        } else {
            Menu_SetWidgetFocusWithLabel(&w_b1[-1], (u16)(s32)(uintptr_t)(w_b1), w_e7, &w_66[-1], 1U, 0xDU);
        }

        if (gStage_ProfileDifficultyState[0] == 8U) {
            Menu_SetWidgetFocusWithLabel(&w_1ad[-1], (u16)(s32)(uintptr_t)(w_1ad), &w_0c[-1], (OpaquePtr)(uintptr_t)(u32)(stage_opt), 1U, 0xDU);
        } else {
            u16 focus_id = (gStage_ProfileDifficultyState[0] == 7U) ? 0x1ADU : 0xB1U;

            Menu_SetSplitWidgetFocus((u16)(s32)(uintptr_t)(&w_1ad[-1]), (u16)(s32)(uintptr_t)(w_1ad), &w_0c[-1], (OpaquePtr)(uintptr_t)(u32)(stage_opt), focus_id, 1U);
        }
    }
}

void Menu_RefreshPauseTimer(void) {
    void *label_widget = StageLookup_FindEntry(&gMenu_OpenPauseScreen_Block, 0x5B);
    void *value_widget = StageLookup_FindEntry(&gMenu_OpenPauseScreen_Block, 0x5C);

    if ((label_widget != NULL) && (value_widget != NULL)) {
        Menu_FormatMissionTimer(label_widget, value_widget);
    }
}
