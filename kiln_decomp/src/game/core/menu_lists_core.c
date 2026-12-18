/* Modular unit core/menu_lists_core: Menu_MapStageOptionIndex, Menu_FormatMissionTimer, Menu_ExitMissionAbortConfirm and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

static void Core_StartCutsceneWithMode(s32 cutscene_id);

void Core_ResetActorQueuedClipAndLoop(TwineActor *actor, s16 clip_id) {
    actor->anim_state->queued_clip = 0;
    Anim_StartLoopingClip(actor, clip_id);
}

void *Core_GetWeaponNameText(s32 weapon_slot) {
    TwineWeaponEntry *entries = Core_GetWeaponEntries();

    return Text_GetStringPtr(entries[weapon_slot].name_text_id, NULL);
}

void Core_PreloadAndInitActorWeapon(TwineActor *actor, s32 weapon_slot, s32 preset_id, u32 flags) {
    u16 *bank_table = Core_GetWeaponBankTable(weapon_slot);

    WeaponRegistry_UnloadUnusedModels();
    gFrontend_SetupBackdropModel_Block = -1;
    gFrontend_SetupBackdropModel_Buffer[0] = 1;
    gCore_StageSelectWeaponSlots = bank_table[0];
    ModelAsset_PreloadBankList(&gFrontend_SetupBackdropModel_Block + 1 - 1);
    gFrontend_SetupBackdropModel_Buffer[0] = 0;
    Anim_InitActorRig(actor, (s32)WeaponRegistry_GetIdBySlot(weapon_slot), preset_id, (s32)flags);
    Anim_StartActorClip(actor, 0x14D);
    actor->anim_state->playback_speed = 0.05f;
}

static void Core_StartCutsceneWithMode(s32 cutscene_id) {
    if (cutscene_id >= 0) {
        if (Cutscene_BeginLoad((s8)cutscene_id, 0) != 0) {
            GameMode_Set(5U);
        }
    }
}

s32 Menu_MapStageOptionIndex(s32 option_id) {
    switch ((TwineMenuStageOptionCode)option_id) {
    case TWINE_MENU_OPT_0:
        return 0;
    case TWINE_MENU_OPT_1:
        return 1;
    case TWINE_MENU_OPT_2:
        return 2;
    case TWINE_MENU_OPT_3:
        return 3;
    case TWINE_MENU_OPT_4:
        return 4;
    case TWINE_MENU_OPT_5:
        return 5;
    case TWINE_MENU_OPT_10:
        return 6;
    case TWINE_MENU_OPT_15:
        return 7;
    case TWINE_MENU_OPT_20:
        return 8;
    case TWINE_MENU_OPT_25:
        return 9;
    default:
        return 10;
    }
}

void Menu_FormatMissionTimer(void *label_widget, void *value_widget) {
    TwineStageWidget *label = label_widget;
    TwineStageWidget *value = value_widget;

    if ((label != NULL) && (value != NULL)) {
        u8 slot_count = (u8)SaveData_FindSlotByType(0xA3);
        s32 sum;

        gStage_LiveSessionState[0] = slot_count;
        if (slot_count != 0U) {
            label->param = (s32)slot_count | 0x10000;
        } else {
            label->param = 0x10001;
        }

        if ((slot_count != 0U) && ((s32)slot_count < gGame_MainLoopTick_State_5)) {
            gGame_MainLoopTick_State_5 = (s32)slot_count;
        }
        if ((gGame_MainLoopTick_State_5 == 1) && (gMenu_FormatMissionTimer_Flag == 0)) {
            gMenu_FormatMissionTimer_Flag = gGame_MainLoopTick_State_5;
        }

        sum = gGame_MainLoopTick_State_5 + gMenu_FormatMissionTimer_Flag;
        gHud_DrawRadarAndMarkers_State = sum;
        if (sum >= 5) {
            gMenu_FormatMissionTimer_Flag = 4 - gGame_MainLoopTick_State_5;
            gHud_DrawRadarAndMarkers_State = 4;
        }

        gHud_QueueTextMessage_State_2 = gGame_MainLoopTick_State_5;
        if (gGame_MainLoopTick_State_5 == 0) {
            gHud_QueueTextMessage_State_2 = gHud_DrawRadarAndMarkers_State;
        }
        if (gHud_QueueTextMessage_State_2 >= 5) {
            gHud_QueueTextMessage_State_2 = 4;
        }

        if (gGame_MainLoopTick_State_5 != 1) {
            value->param = 4 - gGame_MainLoopTick_State_5;
        } else {
            value->param = 0x10003;
        }

        StageMenu_FormatEntryText(&label[1], Core_GetStringArgPtr(kStr_d_2858), gGame_MainLoopTick_State_5, 0);
        StageMenu_FormatEntryText(&value[1], Core_GetStringArgPtr(kStr_d_2858), gMenu_FormatMissionTimer_Flag, 0);
    }
}

void Menu_ExitMissionAbortConfirm(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();

    StageMenu_HandleNavigationInput();
    if ((menu_ctx->confirm_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        gMenu_UpdateMissionSelect_Flag = 0U;
        gPak_MapPfsError_State = 0x10AU;
        TwineStageActor_SetStateCodeWithBackup(Core_GetPauseMenuActor(), 0x18U);
    }
}

void Menu_UpdateMissionSelect(void) {
    TwineTextEntry *entry = Core_GetMissionSelectEntry();
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineMissionSlot *slots = Core_GetMissionSlots();

    if (entry != NULL) {
        TwineStageWidget *base_widget = entry->widgets_base;
        TwineStageWidget *sel_widget = entry->selected_widget;
        char *text_buf = (OpaquePtr)(uintptr_t)(u32)(base_widget->overlay->text_ptr);
        char *slot_name = slots[gMenu_UpdateMissionSelect_Buffer[0]].label;
        char upper_buf[16];
        char decoded_cheat[32];
        const char *cheat_cursor;
        s32 update_len = TRUE;

        if (sel_widget == base_widget) {
            entry->selected_widget = &sel_widget[1];
            sprintf(text_buf, "%s", slot_name);
            gMenu_UpdateMissionSelect_Flag = (u16)strlen(text_buf);
        }

        StageMenu_PollDirectionalInput(&menu_ctx->nav_button, &menu_ctx->repeat_delay, &menu_ctx->repeat_dir);
        StageMenu_ClearHintFlagIfDone(entry->cursor_overlay);

        if (StageMenu_IsAnyInputPressed(0x24) & 0xFF) {
            TwineStageWidget *confirm_widget;

            entry->edit_active = 0U;
            sprintf(text_buf, "%s", slot_name);
            confirm_widget = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x65U);
            if (confirm_widget != NULL) {
                StageMenu_FormatEntryText(confirm_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(text_buf), 0);
            }
            entry->submit_flag = 1U;
            Sfx_PlayUiSound(0xE8);
            return;
        }

        if (StageMenu_IsAnyInputPressed(0x2A) & 0xFF) {
            s32 key_code;

            Sfx_PlayUiSound(0xE8);
            key_code = entry->selected_widget->param;
            if (key_code == 0x7D0) {
                TwineStageWidget *confirm_widget;

                sprintf(slot_name, "%s", text_buf);
                confirm_widget = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x65U);
                if (confirm_widget != NULL) {
                    StageMenu_FormatEntryText(confirm_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(text_buf), 0);
                }
                entry->submit_flag = 1U;
                Sfx_PlayUiSound(0xE8);
                update_len = FALSE;
            } else {
                if (key_code == 0x3E8) {
                    if (gMenu_UpdateMissionSelect_Flag == 0U) {
                        Sfx_PlayUiSound(0xEA);
                    } else {
                        gMenu_UpdateMissionSelect_Flag -= 1U;
                    }
                } else {
                    text_buf[gMenu_UpdateMissionSelect_Flag] = (char)key_code;
                    gMenu_UpdateMissionSelect_Flag += 1U;
                }
                if (gMenu_UpdateMissionSelect_Flag == 9U) {
                    Sfx_PlayUiSound(0xEA);
                    gMenu_UpdateMissionSelect_Flag -= 1U;
                }
                text_buf[gMenu_UpdateMissionSelect_Flag] = '\0';
            }
        }

        if (update_len) {
            if ((StageMenu_IsAnyInputHeld(0x20) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
                Sfx_PlayUiSound(0xED);
                entry->selected_widget = &entry->widgets_base[entry->selected_widget->nav_up];
            }
            if ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
                Sfx_PlayUiSound(0xED);
                entry->selected_widget = &entry->widgets_base[entry->selected_widget->nav_down];
            }
            if ((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
                Sfx_PlayUiSound(0xED);
                entry->selected_widget = &entry->widgets_base[entry->selected_widget->nav_left];
            }
            if ((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
                Sfx_PlayUiSound(0xED);
                entry->selected_widget = &entry->widgets_base[entry->selected_widget->nav_right];
            }

            cheat_cursor = (const char *)&gMenu_UpdateMissionSelect_Block;
            StageMenu_UpdateCursorOverlay(entry->cursor_overlay, entry->selected_widget);
            strcpy(upper_buf, text_buf);
            Core_StrToUpper(upper_buf);

            while (cheat_cursor[0] != '\0') {
                s32 idx = 0;

                do {
                    decoded_cheat[idx] = (char)((u8)cheat_cursor[idx] - 1U);
                    idx += 1;
                } while (cheat_cursor[idx] != '\0');
                decoded_cheat[idx] = '\0';

                if (strstr(upper_buf, decoded_cheat) != NULL) {
                    void *prefix_str;
                    u32 slot_num;

                    if (gMenu_UpdateMissionSelect_Buffer[0] < 4U) {
                        prefix_str = Text_GetStringPtr(0xAD, NULL);
                        slot_num = (u32)gMenu_UpdateMissionSelect_Buffer[0] + 1U;
                    } else {
                        prefix_str = Text_GetStringPtr(0x158, NULL);
                        slot_num = (u32)gMenu_UpdateMissionSelect_Buffer[0] - 3U;
                    }
                    sprintf(text_buf, kStr_s_d_285C, prefix_str, slot_num);
                    gMenu_UpdateMissionSelect_Flag = (u16)strlen(text_buf);
                    break;
                }
                cheat_cursor += strlen(cheat_cursor) + 1U;
            }

            entry->widgets_base->overlay->text_len = (s16)strlen(text_buf);
        }
    }
}

void Menu_EnterBriefingScreen(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *active = menu_ctx->active_widget;

    active->state_flags |= 0x10U;
    menu_ctx->refresh_flag = 1U;
    menu_ctx->confirm_flag = 1U;
    if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
        active->param = (active->param & ~0xFF) | 0x17;
        StageMenu_StepSelection();
    } else if (Menu_AreAllObjectivesComplete() & 0xFF) {
        Menu_UpdatePauseScreen();
    } else {
        active->param = (active->param & ~0xFF) | 0x18;
        StageMenu_StepSelection();
    }
}

void Menu_LaunchSelectedStage(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *widgets;

    MissionState_InitLevel((s8)gMenu_UpdatePauseScreen_Buffer[0], (s32)gOvl_Difficulty[0]);
    widgets = StageLookup_FindEntry(menu_ctx->current_page, 0x72);
    gMenu_LaunchSelectedStage_State = gOvl_Difficulty[0];

    if (widgets != NULL) {
        widgets[0].flags &= 0xFFF0U;
        widgets[1].flags &= 0xFFF0U;
        widgets[2].flags &= 0xFFF0U;

        widgets[0].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);
        widgets[1].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x74);
        widgets[2].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
        widgets[0].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x74);
        widgets[1].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
        widgets[2].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);

        if ((MissionState_GetMissionType() != 2U) && (gMenu_LaunchSelectedStage_Buffer[0] == 0U)) {
            s32 mapped_id = StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF;
            u8 stage_mode = *(&gMenu_LaunchSelectedStage_Block + mapped_id);

            switch ((TwineStageSetupMode)stage_mode) {
            case TWINE_STAGE_MODE_SINGLE:
                widgets[0].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[0].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[1].flags |= 0xDU;
                widgets[2].flags |= 0xDU;
                break;
            case TWINE_STAGE_MODE_DUAL:
                widgets[0].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);
                widgets[1].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[0].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);
                widgets[1].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[2].flags |= 0xDU;
                break;
            default:
                widgets[0].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);
                widgets[1].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x74);
                widgets[2].nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[0].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x74);
                widgets[1].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x72);
                widgets[2].nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, 0x73);
                break;
            }
            gMenu_LaunchSelectedStage_State = *(&gMenu_LaunchSelectedStage_Block + (StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF));
        }
    }
}

void Menu_UpdatePauseScreen(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineActor *pause_actor;
    TwineStageWidget *active = menu_ctx->active_widget;
    u16 idx;

    active->state_flags |= 0x10U;
    if (StageMenu_IsAnyInputPressed(0x23) & 0xFF) {
        menu_ctx->confirm_flag = 1U;
        menu_ctx->refresh_flag = 1U;
    }

    if (menu_ctx->confirm_flag == 0U) {
        StageMenu_HandleNavigationInput();
        return;
    }

    if ((menu_ctx->active_widget->param != 0) && (gHud_DrawRadarAndMarkers_State < 2)) {
        menu_ctx->confirm_flag = 0U;
        Sfx_PlayUiSound(0xEA);
        return;
    }

    pause_actor = Core_GetPauseMenuActor();
    if ((pause_actor != NULL) && (pause_actor->sub_state != 0xF)) {
        if (pause_actor->sub_state != 0xE) {
            pause_actor->sub_state = 0xE;
            gPak_MapPfsError_State = 0x60U;
            TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
            gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
        }
        return;
    }

    MissionState_InitLevel((s8)gMenu_UpdatePauseScreen_Buffer[0], (s32)gOvl_Difficulty[0]);
    gGame_MainLoopTick_Buffer_3[0] = 1U;
    active = menu_ctx->active_widget;
    if (active->data_ptr != NULL) {
        gStageMenu_BootConfig = active->param;
    }

    if (gStageMenu_BootConfig != 0) {
        TwineMissionSlot *slots = Core_GetMissionSlots();
        u16 *stage_weapons = Core_GetStageSelectWeaponSlots();

        gGame_MainLoopTick_Buffer_1[0] = 0U;
        gPickup_Update_Buffer[0] = 0U;
        gMenu_UpdateMissionSelect_Buffer[0] = 0U;
        gStage_ProfileTimerB = gStage_ProfileTimerA;
        gMenu_UpdatePauseScreen_Flag = (s16)gMenu_UpdatePauseScreen_State_1;
        gMenu_UpdatePauseScreen_State_2 = 0;

        for (idx = 0U; (s32)idx < gHud_DrawRadarAndMarkers_State; idx += 1U) {
            u16 remapped = (u16)(TwineStageLookup_RemapIndex(idx) & 0xFFFF);
            s32 weapon_slot = (s32)WeaponRegistry_GetIdBySlot(slots[remapped].item_id);
            u16 *bank_ids = Core_GetWeaponBankTable(weapon_slot);

            stage_weapons[idx] = bank_ids[0];
        }
        stage_weapons[idx] = 0xFFFFU;
    } else {
        gMenu_UpdatePauseScreen_State_2 = 1;
    }

    for (idx = 0U; idx < 4U; idx += 1U) {
        Mission_ClearLevelConfig((s32)idx);
        Input_SetControllerMask((s32)idx, 0);
    }

    TimeCounter_Reset(&gStage_MissionTimer);
    Music_StopCurrentTrack();
    gStageMenu_RewardBannerA = 0U;
    gStageMenu_RewardBannerB = 0U;
    gStageMenu_RewardBannerC = 0U;
    gStageMenu_HiResModeWords = 0;

    if (gStageMenu_BootConfig != 0) {
        gAnim_InitActorRig_Buffer[0] = 0U;
        LevelLoader_RequestStageTransition((s8)gMenu_OpenPauseScreen_Buffer_1[0]);
        return;
    }

    gAnim_InitActorRig_Buffer[0] = 0U;
    LevelLoader_RequestStageTransition((s8)gMenu_UpdatePauseScreen_Buffer[0]);

    switch ((TwineStageId)gMenu_UpdatePauseScreen_Buffer[0]) {
    case TWINE_STAGE_COURIER:
        Core_StartCutsceneWithMode(1);
        break;
    case TWINE_STAGE_KING_RANSOM:
        Core_StartCutsceneWithMode(4);
        break;
    case TWINE_STAGE_THAMES_CHASE:
        Core_StartCutsceneWithMode(8);
        break;
    case TWINE_STAGE_UNDERGROUND_LAIR:
        Core_StartCutsceneWithMode(0xE);
        break;
    case TWINE_STAGE_COLD_RECEPTION:
        Core_StartCutsceneWithMode(0x25);
        break;
    case TWINE_STAGE_NIGHT_WATCH:
        Core_StartCutsceneWithMode(0x10);
        break;
    case TWINE_STAGE_MASQUERADE:
        Core_StartCutsceneWithMode(0x2C);
        break;
    case TWINE_STAGE_CITY_OF_WALKWAYS_1:
        Core_StartCutsceneWithMode(0x18);
        break;
    case TWINE_STAGE_CITY_OF_WALKWAYS_2:
        Core_StartCutsceneWithMode(0x1A);
        break;
    case TWINE_STAGE_TURNCOAT:
        Core_StartCutsceneWithMode(0x1A);
        break;
    case TWINE_STAGE_FALLING_OUT:
        Core_StartCutsceneWithMode(0x11);
        break;
    case TWINE_STAGE_MIDNIGHT_DEPARTURE:
        Core_StartCutsceneWithMode(0x22);
        break;
    case TWINE_STAGE_MELTDOWN:
        Core_StartCutsceneWithMode(0x31);
        break;
    case TWINE_STAGE_A_NEW_DAY:
        Core_StartCutsceneWithMode(0x2F);
        break;
    default:
        break;
    }
}

s32 Menu_CountCompletedObjectives(void) {
    TwineMissionSlot *slots = Core_GetMissionSlots();
    u16 target_val;

    for (target_val = 0U; target_val < 2U; target_val += 1U) {
        s32 found = 0;
        s32 idx;

        for (idx = 0; idx < gGame_MainLoopTick_State_5; idx += 1) {
            if ((u32)slots[idx].completed_flag == (u32)target_val) {
                found = 1;
                break;
            }
        }
        for (idx = 0; idx < gMenu_FormatMissionTimer_Flag; idx += 1) {
            if ((u32)slots[idx + 4].completed_flag == (u32)target_val) {
                found = 1;
                break;
            }
        }
        if (found == 0) {
            return 0;
        }
    }
    return 1;
}

s32 Menu_GetObjectiveStatusTextId(s32 objective_idx) {
    TwineMissionSlot *slots = Core_GetMissionSlots();
    u16 target_idx = (u16)(objective_idx & 0xFFFF);
    s32 target_item = slots[target_idx].item_id;
    s32 idx;

    for (idx = 0; idx < gGame_MainLoopTick_State_5; idx += 1) {
        if ((idx != (s32)target_idx) && (slots[idx].item_id == target_item)) {
            return 0x15A;
        }
    }
    for (idx = 4; idx < (gMenu_FormatMissionTimer_Flag + 4); idx += 1) {
        if ((idx != (s32)target_idx) && (slots[idx].item_id == target_item)) {
            return 0x15A;
        }
    }

    if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
        if (!(WeaponRegistry_HasFlagBit7(target_item) & 0xFF)) {
            if (slots[target_idx].completed_flag == 0U) {
                return 0x15A;
            }
        }
        return 0x159;
    }

    if (!(WeaponRegistry_HasFlagBit7(target_item) & 0xFF)) {
        for (idx = 0; idx < gGame_MainLoopTick_State_5; idx += 1) {
            if ((idx != (s32)target_idx) && (WeaponRegistry_HasFlagBit7(slots[idx].item_id) & 0xFF)) {
                return 0x15A;
            }
        }
        for (idx = 4; idx < (gMenu_FormatMissionTimer_Flag + 4); idx += 1) {
            if ((idx != (s32)target_idx) && (WeaponRegistry_HasFlagBit7(slots[idx].item_id) & 0xFF)) {
                return 0x15A;
            }
        }
    }
    return 0x159;
}

s32 Menu_AreAllObjectivesComplete(void) {
    s32 idx;

    for (idx = 0; idx < gGame_MainLoopTick_State_5; idx += 1) {
        if ((Menu_GetObjectiveStatusTextId(idx) & 0xFFFF) != 0x159) {
            return 0;
        }
    }
    for (idx = 4; idx < (gMenu_FormatMissionTimer_Flag + 4); idx += 1) {
        if ((Menu_GetObjectiveStatusTextId(idx) & 0xFFFF) != 0x159) {
            return 0;
        }
    }
    return 1;
}

void Menu_FormatObjectiveRow(void *widget) {
    TwineMissionSlot *slots = Core_GetMissionSlots();
    TwineWeaponEntry *weapons = Core_GetWeaponEntries();
    u8 cur_slot = gMenu_UpdateMissionSelect_Buffer[0];
    char row_buf[32];
    void *formatted_ptr;

    if ((s32)cur_slot < gGame_MainLoopTick_State_5) {
        u16 text_id = (WeaponRegistry_HasFlagBit7(slots[cur_slot].item_id) & 0xFF) ? 0x15CU : 0x15BU;

        formatted_ptr = Text_GetStringPtr((s32)text_id, NULL);
    } else {
        TwineStatusIdQuad status_ids = *(const TwineStatusIdQuad *)(uintptr_t)&gMenu_FormatObjectiveRow_Block;
        s32 item_id = slots[cur_slot].item_id;
        u32 status_idx = (u32)(weapons[item_id].status_bits & 3U);
        u16 primary_id = (WeaponRegistry_HasFlagBit7(item_id) & 0xFF) ? 0x15CU : 0x15BU;
        void *primary_str = Text_GetStringPtr((s32)primary_id, NULL);
        void *status_str = Text_GetStringPtr((s32)status_ids.ids[status_idx], NULL);

        sprintf(row_buf, kStr_s_s_291C, primary_str, status_str);
        formatted_ptr = row_buf;
    }

    StageMenu_FormatEntryText(widget, Core_GetStringArgPtr(kStr_s_290C), (s32)(uintptr_t)(formatted_ptr), 0);
}

void Menu_UpdateMissionDebrief(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineMissionSlot *slots = Core_GetMissionSlots();
    TwineWeaponEntry *weapons = Core_GetWeaponEntries();
    TwineStageWidget *active = menu_ctx->active_widget;
    TwineStageWidget *objective_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x400C);
    TwineStageWidget *label_widget = &active[1];
    TwineIntBox *slot_box;
    s32 weapon_slot;

    StageMenu_HandleNavigationInput();
    slot_box = active->data_ptr;
    weapon_slot = slot_box->value;

    if ((menu_ctx->dirty_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx = 0U;
        if (StageMenu_IsAnyInputHeld(0x20) & 0xFF) {
            weapon_slot = WeaponRegistry_ClampAndValidateIndex(weapon_slot, -1);
        }
        if (StageMenu_IsAnyInputHeld(0x21) & 0xFF) {
            weapon_slot = WeaponRegistry_ClampAndValidateIndex(weapon_slot, 1);
        }
        slot_box->value = weapon_slot;

        if (Core_GetBackdropActor() != NULL) {
            TwineActor *backdrop = Core_GetBackdropActor();
            s16 anim_id;

            Core_PreloadAndInitActorWeapon(backdrop, weapon_slot, 0, (u32)slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx);
            anim_id = (WeaponRegistry_HasFlagBit7(slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id) & 0xFF) ? 0x327 : 0x2A9;
            Core_ResetActorQueuedClipAndLoop(backdrop, anim_id);
        } else {
            return;
        }
    }

    menu_ctx->dirty_flag = 0U;
    if (StageMenu_IsAnyInputPressed(0x28) & 0xFF) {
        u8 cur_variant = slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx;

        if (cur_variant != 0U) {
            slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx = (u8)(cur_variant - 1U);
            menu_ctx->dirty_flag = 1U;
        }
    }
    if (StageMenu_IsAnyInputPressed(0x29) & 0xFF) {
        u8 cur_variant = slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx;
        s32 max_variants = Anim_GetCharacterRigFlags((s32)Core_GetWeaponBankTable((s32)WeaponRegistry_GetIdBySlot(weapon_slot))[0]);

        if ((s32)cur_variant < max_variants) {
            slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx = (u8)(cur_variant + 1U);
            menu_ctx->dirty_flag = 1U;
        }
    }

    if ((menu_ctx->dirty_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        TwineActor *backdrop = Core_GetBackdropActor();

        if (backdrop == NULL) {
            return;
        }
        Core_PreloadAndInitActorWeapon(backdrop, weapon_slot, 0, (u32)slots[gMenu_UpdateMissionSelect_Buffer[0]].variant_idx);
    }

    StageMenu_FormatEntryText(label_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Core_GetWeaponNameText(weapon_slot)), 0);
    if (objective_widget != NULL) {
        Menu_FormatObjectiveRow(objective_widget);
    }
    if (gGame_MainLoopTick_State_5 < (s32)gMenu_UpdateMissionSelect_Buffer[0]) {
        StageMenu_FormatEntryText(
            StageLookup_FindEntry(menu_ctx->current_page, 0x4004),
            Core_GetStringArgPtr(kStr_d_2858),
            (s32)weapons[slots[gMenu_UpdateMissionSelect_Buffer[0]].item_id].reward_weight * 5,
            0);
    }
}

void Menu_EnterDifficultySelect(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *payload_widget = TwineStageLookup_FindPayload(&gMenu_EnterDifficultySelect_Block, 0x92U);

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    if (payload_widget != NULL) {
        menu_ctx->refresh_flag = 1U;
        menu_ctx->dirty_flag = 1U;
        Menu_UpdateDifficultySelect();
        menu_ctx->refresh_flag = 0U;
        StageMenu_FormatEntryText(&payload_widget[0], Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)gMenu_EnterDifficultySelect_TextPrompt[0] + 0x16D, NULL)), 0);
        StageMenu_FormatEntryText(&payload_widget[1], Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)gMenu_EnterDifficultySelect_TextPrompt[0] + 0x177, NULL)), 0);
    }
}

s32 Menu_UpdateDifficultySelect(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();

    if (menu_ctx->refresh_flag == 0U) {
        StageMenu_HandleNavigationInput();
    }

    if (menu_ctx->dirty_flag != 0U) {
        TwineStageWidget *title_widget = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x5DU);

        if (title_widget == NULL) {
            return 0;
        }
        else {
            TwineStageWidget *desc_widget = &title_widget[1];
            s32 re_eval = FALSE;

            gMenu_EnterBriefingScreen_Buffer[0] = 0U;
            switch ((TwineDifficultyIndex)gStage_ProfileDifficultyState[0]) {
            case TWINE_DIFF_007:
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x81, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8A, NULL)), 0);
                break;
            case TWINE_DIFF_AGENT:
                gMenu_EnterBriefingScreen_Buffer[0] = 1U;
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x82, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8B, NULL)), 0);
                break;
            case TWINE_DIFF_SECRET_AGENT:
                gMenu_EnterBriefingScreen_Buffer[0] = 1U;
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x84, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8D, NULL)), 0);
                break;
            case TWINE_DIFF_UNLOCK_A:
                gMenu_EnterBriefingScreen_Buffer[0] = 1U;
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x85, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8E, NULL)), 0);
                if (Core_GetDifficultyFlag80() == 0U) {
                    menu_ctx->refresh_flag = 1U;
                    if (StageMenu_IsAnyInputHeld(0x21) & 0xFF) {
                        gStage_ProfileDifficultyState[0] += 1U;
                    } else {
                        gStage_ProfileDifficultyState[0] -= 1U;
                    }
                    re_eval = TRUE;
                }
                break;
            case TWINE_DIFF_CLASSIC:
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x83, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8C, NULL)), 0);
                break;
            case TWINE_DIFF_UNLOCK_B:
                gMenu_EnterBriefingScreen_Buffer[0] = 1U;
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x182, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x183, NULL)), 0);
                if (Core_GetDifficultyFlag7F() == 0U) {
                    menu_ctx->refresh_flag = 1U;
                    if (StageMenu_IsAnyInputHeld(0x21) & 0xFF) {
                        gStage_ProfileDifficultyState[0] += 1U;
                    } else {
                        gStage_ProfileDifficultyState[0] -= 1U;
                    }
                    re_eval = TRUE;
                }
                break;
            case TWINE_DIFF_SPECIAL_A:
                gMenu_EnterBriefingScreen_Buffer[0] = 1U;
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x87, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x90, NULL)), 0);
                break;
            case TWINE_DIFF_SPECIAL_B:
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x86, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x8F, NULL)), 0);
                break;
            case TWINE_DIFF_UNLOCK_C:
                StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x88, NULL)), 0);
                StageMenu_FormatEntryText(desc_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x91, NULL)), 0);
                if (Core_GetDifficultyFlag81() == 0U) {
                    menu_ctx->refresh_flag = 1U;
                    if (StageMenu_IsAnyInputHeld(0x21) & 0xFF) {
                        gStage_ProfileDifficultyState[0] = 0U;
                    } else {
                        gStage_ProfileDifficultyState[0] -= 1U;
                    }
                    re_eval = TRUE;
                }
                break;
            default:
                break;
            }

            if (re_eval) {
                Menu_UpdateDifficultySelect();
            }
        }
    }
    menu_ctx->refresh_flag = 0U;
    return 0;
}

void Menu_UpdateCheatsSelect(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u32 minutes;
        void *text_ptr;

        switch ((TwineMenuTimerPreset)gMenu_OpenPauseScreen_State_1) {
        case TWINE_TIMER_OFF_0:
        case TWINE_TIMER_OFF_1:
        case TWINE_TIMER_OFF_2:
        case TWINE_TIMER_OFF_3:
        case TWINE_TIMER_OFF_4:
        case TWINE_TIMER_OFF_5:
            minutes = gMenu_OpenPauseScreen_State_1;
            break;
        case TWINE_TIMER_10:
            minutes = 10U;
            break;
        case TWINE_TIMER_15:
            minutes = 15U;
            break;
        case TWINE_TIMER_20:
            minutes = 20U;
            break;
        case TWINE_TIMER_25:
            minutes = 25U;
            break;
        case TWINE_TIMER_30:
        default:
            minutes = 30U;
            break;
        }

        gStage_ProfileTimerA = (s32)minutes;
        if ((TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerA) & 0xFFFF) == 0) {
            text_ptr = Text_GetStringPtr(0x5F, NULL);
        } else {
            text_ptr = TimeCounter_FormatGlobalBuffer(&gStage_ProfileTimerA);
        }
        StageMenu_FormatEntryText(&menu_ctx->active_widget[1], Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(text_ptr), 0);
    }
}

void Menu_UpdateTimerOption(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineMissionSlot *slots = Core_GetMissionSlots();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u8 cur_slot = gMenu_UpdateMissionSelect_Buffer[0];

        slots[cur_slot].timer_val = (u8)(gMenu_OpenMainFrontend_State_8 * 10U);
        StageMenu_FormatEntryText(&menu_ctx->active_widget[1], Core_GetStringArgPtr(kStr_d_2858), (s32)slots[cur_slot].timer_val, 0);
    }
}

void Menu_UpdateEnemyHealthOption(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 *presets = Core_GetEnemyHealthPresets();
        u16 health_val = presets[gMenu_OpenPauseScreen_State_2];

        gMenu_OpenPauseScreen_Flag = (s32)health_val;
        if (health_val != 0U) {
            StageMenu_FormatEntryText(&menu_ctx->active_widget[1], Core_GetStringArgPtr(kStr_d_2858), (s32)health_val, 0);
        } else {
            StageMenu_FormatEntryText(&menu_ctx->active_widget[1], Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x5F, NULL)), 0);
        }
    }
}

s32 Menu_UpdateMissionStatusLabel(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineMissionSlot *slots = Core_GetMissionSlots();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        TwineStageWidget *label_widget = &menu_ctx->active_widget[1];
        u8 cur_slot = gMenu_UpdateMissionSelect_Buffer[0];
        u8 status_code = slots[cur_slot].status_code;
        s32 text_id = -1;

        switch ((TwineMissionSlotStatus)status_code) {
        case TWINE_SLOT_STATUS_0:
            text_id = 0xA;
            break;
        case TWINE_SLOT_STATUS_1:
            text_id = 9;
            break;
        case TWINE_SLOT_STATUS_2:
            text_id = 0x6B;
            break;
        case TWINE_SLOT_STATUS_3:
            text_id = 0x6C;
            break;
        case TWINE_SLOT_STATUS_4:
            text_id = 0x296;
            break;
        case TWINE_SLOT_STATUS_5:
            text_id = 0x297;
            break;
        default:
            break;
        }

        if (text_id >= 0) {
            StageMenu_FormatEntryText(label_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(text_id, NULL)), 0);
        }
        slots[cur_slot].status_code = status_code;
    }
    return 0;
}

void Menu_SetupTwoColumnRow(void *row_data, s32 highlight_flag) {
    TwineMenuRowData *row = row_data;
    TwineOverlayNode *overlay = row->label_overlay;

    if (overlay != NULL) {
        TwineMenuContext *menu_ctx = Core_GetMenuContext();
        s32 color_base = (row->mode_byte == 0xFFU) ? gMenu_OpenMainFrontend_State_1 : gMenu_SetupTwoColumnRow_State;
        u32 blend_bits = ((highlight_flag & 0xFF) == 0) ? 7U : 0U;

        overlay->coord_x = row->coord_x;
        overlay->coord_y = (s16)row->coord_y;
        overlay->color_or_state = (color_base & ~0xFF) | (s32)menu_ctx->text_alpha;
        if (gGame_MainLoopTick_Buffer_3[0] == 0U) {
            OverlayElement_SetPairBlendMode(3);
            overlay->style_flags = (overlay->style_flags & ~0xFCU) | ((blend_bits | 3U) * 4U);
        } else {
            overlay->style_flags = (overlay->style_flags & ~0xFCU) | ((blend_bits | 2U) * 4U);
            OverlayElement_SetPairBlendMode(2);
        }
    }
}

void Menu_FreeRowPair(s32 *pair_ptr) {
    TwineOverlayNode *node = (OpaquePtr)(uintptr_t)(u32)(*pair_ptr);

    if (node != NULL) {
        TwineListNode_UnlinkAndNotify(node);
        *pair_ptr = 0;
        TwineOverlayElement_ClearPair();
        OverlayText_FreeSlot();
    }
}

void Menu_UpdateControlsPresetSelect(void) {
    TwineMenuContext *menu_ctx = Core_GetMenuContext();
    TwineStageWidget *title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    TwineStageWidget *preset_widgets = StageLookup_FindEntry(menu_ctx->current_page, 0x39);

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    if (title_widget != NULL) {
        TwineMenuPage *page = menu_ctx->current_page;

        StageMenu_FormatEntryText(title_widget, Core_GetStringArgPtr(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)page->focused_widget->text_id, NULL)), 0);
    }
    if (preset_widgets != NULL) {
        u16 idx;

        for (idx = 0U; idx < 4U; idx += 1U) {
            u8 unlocked = gStage_UnlockedCheatsA[idx];

            preset_widgets[idx].flags &= 0xFFF0U;
            if (unlocked != 0U) {
                preset_widgets[idx].on_update = Menu_UpdateCheatSelectScreen;
                preset_widgets[idx].flags |= 1U;
            } else {
                preset_widgets[idx].on_update = Menu_UpdateOptionNavigation;
                preset_widgets[idx].flags |= 5U;
            }
        }
    }
}
