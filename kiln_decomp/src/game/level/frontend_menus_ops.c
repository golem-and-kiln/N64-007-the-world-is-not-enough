/* Modular unit level/frontend_menus_ops: Menu_DrawCharacterOrWeaponRow, Menu_DrawSimpleLabelRow, Menu_FreeSingleLabelRow and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void Menu_DrawCharacterOrWeaponRow(void *row_data, s32 highlight_flag, s32 unused_param) {
    StageMenuListRow *row = row_data;
    StageTableOverlayNode *overlay = StageMenu_GetNodeFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    s16 *weapon_sel = StageMenu_GetMpWeaponSelection();
    s16 *char_sel = StageMenu_GetMpCharacterSelection();
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];

    if (overlay != NULL) {
        overlay->coord_x = row->pos_x;
        overlay->text_flags = 0x40U;
        StageMenu_OverlaySetBlendBits(overlay, ((highlight_flag & 0xFF) == 0) ? 0x1CU : 0U);
        overlay->coord_y = row->pos_y;
        OverlayElement_SetPairBlendMode(0);
        StageMenu_OverlaySetColorWithAlpha(overlay, gMenu_OpenMainFrontend_State_5, menu_ctx->text_alpha);
        OverlayText_SetBlendMode(0);
        OverlayText_SetColorIndex(menu_ctx->text_alpha);

        if ((unused_param & 0xFF) != 0) {
            OverlayText_SetPositionAndAlign(
                (s16)((row->pos_x - 2U) & 0xFFFFU),
                (s32)((StageMenu_GetRowLowY(row) - 4U) & 0xFFU),
                (s8)((Font_GetOverlayElementTextWidth(overlay) * 0xC) & 0xFC)
            );
            StageMenu_OverlaySetColorWithAlpha(overlay, gStageMenu_ResetGlobalState_State, menu_ctx->text_alpha);
        } else {
            switch ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State) {
                case STAGE_MP_LIST_WEAPON_SET:
                    if ((u16)weapon_sel[slot_idx] == row->item_id) {
                        StageMenu_OverlaySetColorWithAlpha(overlay, gMenuPageGroup_Init_State, menu_ctx->text_alpha);
                    }
                    break;
                case STAGE_MP_LIST_CHARACTER:
                    if ((u16)char_sel[slot_idx] == row->item_id) {
                        StageMenu_OverlaySetColorWithAlpha(overlay, gMenuPageGroup_Init_State, menu_ctx->text_alpha);
                    }
                    break;
                default:
                    break;
            }
        }
        StageMenu_OverlaySetColorWithAlpha(overlay, overlay->color_rgba, menu_ctx->text_alpha);
    }
}

void Menu_DrawSimpleLabelRow(void *row_data, s32 highlight_flag) {
    StageMenuListRow *row = row_data;
    StageTableOverlayNode *overlay = StageMenu_GetNodeFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    if (overlay != NULL) {
        overlay->coord_x = row->pos_x;
        StageMenu_OverlaySetBlendBits(overlay, ((highlight_flag & 0xFF) == 0) ? 0x1CU : 0U);
        overlay->coord_y = row->pos_y;
        StageMenu_OverlaySetColorWithAlpha(overlay, gMenu_OpenMainFrontend_State_5, menu_ctx->text_alpha);
        OverlayElement_SetPairBlendMode(0);
    }
}

void Menu_FreeSingleLabelRow(s32 *row_ptr) {
    StageTableOverlayNode *overlay = StageMenu_GetNodeFromS32Slot(row_ptr);

    if (overlay != NULL) {
        TwineListNode_UnlinkAndNotify(overlay);
        *row_ptr = 0;
        TwineOverlayElement_ClearPair();
    }
}

void Menu_UpdateMultiplayerMatchSetup(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();
    s32 i;

    if (menu_ctx->confirm_flag == 0U) {
        StageMenu_HandleNavigationInput();
        return;
    }

    SaveData_GetLastError();
    SaveData_ResetControllerPak();
    if (gStageMenu_BootConfig == 0) {
        if ((SaveData_IsValidBlockType(0xA3, 0) & 0xFFFFU) == 0U) {
            menu_ctx->confirm_flag = 0U;
            Sfx_PlayUiSound(0xEA);
            return;
        }
    } else {
        for (i = 0; i < gGame_MainLoopTick_State_5; i++) {
            if ((SaveData_IsValidBlockType(0xA3, i + 1) & 0xFFFFU) == 0U) {
                menu_ctx->confirm_flag = 0U;
                Sfx_PlayUiSound(0xEA);
                return;
            }
        }
    }

    if ((pause_actor != NULL) && (pause_actor->state_code != 0xF)) {
        if (pause_actor->state_code != 0xE) {
            pause_actor->state_code = 0xE;
        }
        return;
    }

    Game_ResetFrameTimer();
    for (i = 0; i < 4; i++) {
        Input_SetControllerMask(i, 0);
        Mission_ClearLevelConfig(i);
        if (gAi_ApplyCollisionStep_State == 0x19) {
            Stats_MarkPlayerActive(i);
        }
    }
    MenuPreview_ClearActor();
    MenuPreview_FreeCamera();
    gStage_ProfileSlotStats[0] = 0U;
}

void Menu_ConfirmExitGame(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    if (gMenu_ResetExitFlags_Buffer_2[0] != 0U) {
        GameMode_Set(0x13U);
        return;
    }
    StageMenu_HandleNavigationInput();
    if (menu_ctx->confirm_flag == 1U) {
        gPak_MapPfsError_State = 0x109U;
        TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
    }
}

void Menu_FinishMultiplayerSetup(void) {
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    u16 *stage_weapons = StageMenu_GetStageSelectWeaponSlots();
    s32 i;
    u8 target_stage;

    gGame_MainLoopTick_Buffer_3[0] = 1U;
    if (gGame_MainLoopTick_Flag != 0) {
        return;
    }

    if ((pause_actor != NULL) && (pause_actor->state_code != 0xF)) {
        if (pause_actor->state_code != 0xE) {
            pause_actor->state_code = 0xE;
        }
        return;
    }

    gMenu_MissionStats = 0;
    gSaveData_ResetPlayerProfile_State_8 = 0;
    gSaveData_ResetPlayerProfile_Counter = 0;
    gGuardAI_StepMainState_Counter_2 = 0;
    gSaveData_ResetPlayerProfile_State_9 = 0;
    gGame_MainLoopTick_Buffer_2[0] = 0xBU;
    for (i = 0; i < 4; i++) {
        Input_SetControllerMask(i, 0);
    }

    TimeCounter_Init(&gStage_MissionTimer, 0x1E);
    if (gStageMenu_BootConfig != 0) {
        gGame_MainLoopTick_Buffer_1[0] = 0U;
        gPickup_Update_Buffer[0] = 0U;
        gMenu_UpdateMissionSelect_Buffer[0] = 0U;
        gStage_ProfileTimerB = gStage_ProfileTimerA;
        gMenu_UpdatePauseScreen_Flag = (s16)gMenu_UpdatePauseScreen_State_1;
        gMenu_UpdatePauseScreen_State_2 = 0;
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            u16 remapped = (u16)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);
            u32 weapon_id = WeaponRegistry_GetIdBySlot(player_slots[remapped].character_id);
            u16 *bank_table = StageMenu_GetWeaponBankTable((s32)weapon_id);
            stage_weapons[i] = bank_table[0];
        }
        stage_weapons[i] = 0xFFFFU;
        target_stage = gMenu_OpenPauseScreen_Buffer_1[0];
    } else {
        target_stage = gMenu_UpdatePauseScreen_Buffer[0];
        gMenu_UpdatePauseScreen_State_2 = 1;
    }

    LevelLoader_RequestStageTransition((s8)target_stage);
    gTitleMenuActor_Spawn_Buffer[0] = 0U;
    StageMenu_ExitToGameplay();
    Audio_StopAll();
    MenuPreview_ClearActor();
    MenuPreview_FreeCamera();
    MissionState_InitLevel((s8)gMenu_UpdatePauseScreen_Buffer[0], (s32)gOvl_Difficulty[0]);
}

void Menu_ConfirmEndMultiplayer(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    if (gMenu_ResetExitFlags_Buffer_1[0] != 0U) {
        Menu_AbortMultiplayerMatch();
        return;
    }
    StageMenu_HandleNavigationInput();
    if (menu_ctx->confirm_flag == 1U) {
        gPak_MapPfsError_State = 0x108U;
        TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
    }
}

void Menu_AbortMultiplayerMatch(void) {
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();
    u16 was_paused = gMenu_AbortMultiplayerMatch_State;
    s32 i;

    if (gGame_MainLoopTick_Flag != 0) {
        return;
    }
    if ((pause_actor != NULL) && (pause_actor->state_code != 0xF)) {
        if (pause_actor->state_code != 0xE) {
            pause_actor->state_code = 0xE;
        }
        return;
    }

    LevelLoader_RequestStageTransition(0x24);
    for (i = 0; i < 4; i++) {
        Input_SetControllerMask(i, 0);
    }
    StageMenu_ExitToGameplay();
    MissionState_SetOutcome(7);
    gTitleMenuActor_Spawn_Buffer[0] = (was_paused != 0U) ? 0xCU : 0x10U;
    Audio_StopAll();
    MenuPreview_ClearActor();
    MenuPreview_FreeCamera();
}

void Menu_RequestEndMultiplayer(void) {
    Rumble_StopAll();
    gMenu_ResetExitFlags_Buffer_1[0] = 1U;
}

void Menu_RequestExitGame(void) {
    Rumble_StopAll();
    gMenu_ResetExitFlags_Buffer_2[0] = 1U;
}

void Menu_UpdateMultiplayerSubmenu(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *container = StageMenu_GetCurrentOptionContainer();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    s16 *weapon_sel = StageMenu_GetMpWeaponSelection();
    s16 *char_sel = StageMenu_GetMpCharacterSelection();
    StageWeaponPreviewEntry *weapon_table = StageMenu_GetWeaponPreviewTable();
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];

    StageMenu_HandleNavigationInput();
    menu_ctx->confirm_flag = 0U;
    if (menu_ctx->locked_flag != 0U) {
        return;
    }

    if ((StageMenu_PopulateOptionList(container, 2, 0) & 0xFFFFU) != 0U) {
        StageMenuListRow *selected_row = StageMenu_GetSelectedRow(container);

        if (players[slot_idx] != NULL) {
            switch ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State) {
                case STAGE_MP_LIST_WEAPON_SET: {
                    StageMenuWidget *w_info = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x62U);
                    StageMenuWidget *w_back = StageLookup_FindEntry(menu_ctx->current_page, 0x1E);

                    if (w_info != NULL) {
                        w_info[0].overlay->text_ptr = Text_GetStringPtr(
                            Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_SCENARIO, (s32)selected_row->item_id) & 0xFFFF,
                            NULL
                        );
                        w_info[0].overlay->text_len = (s16)strlen(w_info[0].overlay->text_ptr);
                        w_info[1].overlay->text_ptr = Text_GetStringPtr(
                            Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_WEAPON_SET, (s32)selected_row->item_id) & 0xFFFF,
                            NULL
                        );
                        w_info[1].overlay->text_len = (s16)strlen(w_info[1].overlay->text_ptr);
                    }
                    Menu_RenderCharacterPreview();
                    if ((w_back != NULL) && (w_back->overlay != NULL)) {
                        StageMenu_OverlaySetBlendBits(w_back->overlay, (selected_row->item_id == 0x24U) ? 0U : 0x1CU);
                    }
                    break;
                }
                case STAGE_MP_LIST_CHARACTER: {
                    StageMenuWidget *w_desc = StageLookup_FindEntryByIndex(menu_ctx->current_page, 0xA6, 2);

                    Menu_RenderCharacterPreview();
                    if (w_desc != NULL) {
                        w_desc[1].overlay->text_ptr = Text_GetStringPtr(
                            Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_CHARACTER, (s32)selected_row->item_id) & 0xFFFF,
                            NULL
                        );
                        w_desc[1].overlay->text_len = (s16)strlen(w_desc[1].overlay->text_ptr);
                    }
                    break;
                }
                default:
                    break;
            }
        }
    }

    {
        StageMenuListRow *selected_row = StageMenu_GetSelectedRow(container);

        if ((selected_row != NULL) && ((StageMenu_IsAnyInputPressed(0x2A) & 0xFF) != 0)) {
            Sfx_PlayUiSound(0xE8);
            switch ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State) {
                case STAGE_MP_LIST_WEAPON_SET: {
                    u8 chosen_wep = selected_row->item_id;
                    StagePlayerExt *ext = players[slot_idx]->player_ext;
                    u16 active_wep;

                    weapon_sel[slot_idx] = (s16)chosen_wep;
                    if (weapon_table[chosen_wep].weapon_category == 0x21U) {
                        ext->weapon_slots[33].slot_param = (u8)(chosen_wep - 0x21U);
                    }
                    active_wep = (u16)weapon_sel[slot_idx];
                    Player_ExecuteWeaponCommand(players[slot_idx], 0, (s8)ext->weapon_slots[active_wep].slot_param);
                    if (menu_ctx->active_widget != NULL) {
                        StageMenuWidget *target = StageLookup_FindEntry(menu_ctx->prev_page, 0xE);

                        menu_ctx->confirm_flag = 1U;
                        menu_ctx->active_widget = target;
                        target->on_update(menu_ctx);
                    }
                    break;
                }
                case STAGE_MP_LIST_CHARACTER: {
                    u8 chosen_char = selected_row->item_id;

                    char_sel[slot_idx] = (s16)chosen_char;
                    Menu_DispatchMultiplayerAction(slot_idx, chosen_char);
                    break;
                }
                default:
                    break;
            }
        }
    }
}

void Menu_UpdateMultiplayerScenarioList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *container = StageMenu_GetCurrentOptionContainer();

    IndexedContainer_RefreshScroll(container);
    StageMenu_HandleNavigationInput();
    if (menu_ctx->locked_flag == 0U) {
        StageMenu_PopulateOptionList(&gMenu_OpenMultiplayerOptionsList_Block_2, 2, 0);
    }
}

s32 Menu_DispatchMultiplayerAction(u8 player_idx, u8 action_code) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    StagePlayerBodySlot *player = players[player_idx];
    StageMpCharacterEntry *char_table = StageMenu_GetMpCharacterTable();

    if (player == NULL) {
        return 0;
    }

    if (char_table[action_code].on_select != NULL) {
        char_table[action_code].on_select(player);
    }

    if ((menu_ctx->confirm_flag == 0U) && (gMenu_DispatchMultiplayerAction_Buffer[0] == 1U)) {
        if (action_code == 0x13U) {
            StageMenuActor *pause_actor = StageMenu_GetPauseActor();

            StageMenu_SetActivePage(0xAU, gMenu_OpenMainFrontend_State_5, (u16)pause_actor->state_code);
            return (s32)action_code;
        }
        if (menu_ctx->active_widget != NULL) {
            StageMenuWidget *target = StageLookup_FindEntry(menu_ctx->prev_page, 0xE);

            menu_ctx->confirm_flag = 1U;
            menu_ctx->active_widget = target;
            target->on_update(menu_ctx);
        }
    }
    return (s32)action_code;
}

void Menu_UpdateFrontendAudioPanel(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *w_hires = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x1FU);
    StageMenuWidget *w_wide = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x19U);
    StageMenuWidget *w_sight = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x1CU);
    u16 text_id;

    if (w_sight == NULL) {
        w_sight = TwineStageLookup_FindPayload(menu_ctx->current_page, 3U);
    }

    if ((w_hires != NULL) && (w_wide != NULL) && (w_sight != NULL)) {
        text_id = (gWidescreenEnabledFlag[0] != 0U) ? 0x1BU : 0x1AU;
        StageMenu_FormatEntryText(w_wide, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        if (gVideo_ClearFramebuffers_Flag != 0) {
            w_sight[-1].text_id = 3U;
            Menu_SetWidgetFocusWithLabel(&w_sight[-1], StageMenu_PtrToU16Arg(w_sight), &w_wide[-1], &w_hires[-1], 1U, 9U);
            StageMenu_FormatEntryText(w_sight, &gMenu_UpdateFrontendAudioPanel_Block, 0, 0);
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(&w_hires[-1]),
                StageMenu_PtrToU16Arg(w_hires),
                &w_sight[-1],
                &w_wide[-1],
                0x1FU,
                1U
            );
            menu_ctx->current_page->focused_index = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0x1F);
        } else {
            w_sight[-1].text_id = 0x1CU;
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(&w_sight[-1]),
                StageMenu_PtrToU16Arg(w_sight),
                &w_wide[-1],
                &w_hires[-1],
                0x1CU,
                1U
            );
            text_id = (gMenu_OpenOptionsAudio_Buffer_2[0] != 0U) ? 0x1DU : 0x1B3U;
            StageMenu_FormatEntryText(w_sight, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
            Menu_SetWidgetFocusWithLabel(&w_hires[-1], StageMenu_PtrToU16Arg(w_hires), &w_sight[-1], &w_wide[-1], 1U, 0xDU);
            menu_ctx->current_page->focused_index = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0x19);
        }

        text_id = ((gStage_LiveGameFlags[0] != 0U) && (gStage_LiveGameFlags[0] == 1U)) ? 0x17U : 0x16U;
        StageMenu_FormatEntryText(w_hires, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
    }
}

void Menu_UpdateFrontendDisplayPanel(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *w_audio = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x24U);
    StageMenuWidget *w_music = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x22U);
    StageMenuWidget *w_sfx = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x23U);
    StageMenuWidget *w_subtitles = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x199U);
    u16 text_id;

    if ((w_audio != NULL) && (w_music != NULL) && (w_sfx != NULL) && (w_subtitles != NULL)) {
        switch ((StageAudioOutputMode)gSaveData_BackupConfigBlock_Buffer_3[0]) {
            case STAGE_AUDIO_STEREO:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr(0x25, NULL)), 0);
                break;
            case STAGE_AUDIO_MONO:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr(0x26, NULL)), 0);
                break;
            case STAGE_AUDIO_HEADPHONES:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr(0x27, NULL)), 0);
                break;
            default:
                break;
        }
        w_music->param = (s32)StageMenu_PackWidgetStyleParam(((s32)gSaveData_BackupConfigBlock_Buffer_2[0] * 0xF) + 2, 8);
        w_sfx->param = (s32)StageMenu_PackWidgetStyleParam(((s32)gSaveData_BackupConfigBlock_Buffer_1[0] * 0xF) + 2, 8);
        text_id = (gMusic_PlayAmbientStream_Buffer[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_subtitles, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
    }
}

void Menu_OpenMultiplayerLobby(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StagePlayerProfile *profiles = StageMenu_GetPlayerProfiles();
    StageTableOverlayNode **layer_overlays = StageMenu_GetOverlayLayerTable();
    StageMenuWidget *w_autoaim = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x78U);
    StageMenuWidget *w_invert = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x79U);
    StageMenuWidget *w_lookahead = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7AU);
    StageMenuWidget *w_radar = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7BU);
    StageMenuWidget *w_aim = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7DU);
    StageMenuWidget *w_crouch = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7CU);
    StageMenuWidget *w_wepswitch = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x162U);
    StageMenuWidget *w_sight = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7FU);
    u8 player_idx;
    u16 text_id;
    s8 ctrl_style;
    s32 i;

    if (w_lookahead == NULL) {
        w_lookahead = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x13U);
    }

    if ((w_autoaim != NULL) && (w_invert != NULL) && (w_lookahead != NULL) && (w_radar != NULL) &&
        (w_aim != NULL) && (w_crouch != NULL) && (w_sight != NULL) && (w_wepswitch != NULL)) {
        menu_ctx->current_page->focused_index = 1U;
        if (gStageMenu_BootConfig == 0) {
            gMenu_UpdateMissionSelect_Buffer[0] = 0U;
        }
        player_idx = gMenu_UpdateMissionSelect_Buffer[0];
        gMenu_OpenPauseRoot_Buffer_1[0] = player_idx;

        gMenu_OpenPauseRoot_Buffer_6[0] = profiles[player_idx].auto_aim;
        text_id = (gMenu_OpenPauseRoot_Buffer_6[0] != 0U) ? 0xFU : 0x10U;
        StageMenu_FormatEntryText(w_autoaim, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_9[0] = profiles[player_idx].look_invert;
        text_id = (gMenu_OpenPauseRoot_Buffer_9[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_invert, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        Menu_SetSplitWidgetFocus(
            StageMenu_PtrToU16Arg(&w_invert[-1]),
            StageMenu_PtrToU16Arg(w_invert),
            &w_autoaim[-1],
            &w_lookahead[-1],
            0x79U,
            1U
        );
        if ((gStageMenu_BootConfig == 0) && ((MissionState_GetDifficulty() & 0xFFFFU) == 2U)) {
            Menu_SetWidgetFocusWithLabel(&w_invert[-1], StageMenu_PtrToU16Arg(w_invert), &w_autoaim[-1], &w_lookahead[-1], 1U, 0xDU);
        }

        gMenu_OpenPauseRoot_Buffer_8[0] = profiles[player_idx].look_ahead;
        ctrl_style = (s8)player_slots[player_idx].control_style;
        if ((ctrl_style >= 0) && (ctrl_style < 2)) {
            Menu_SetWidgetFocusWithLabel(&w_lookahead[-1], StageMenu_PtrToU16Arg(w_lookahead), &w_invert[-1], &w_radar[-1], 1U, 0xDU);
        } else {
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(&w_lookahead[-1]),
                StageMenu_PtrToU16Arg(w_lookahead),
                &w_invert[-1],
                &w_radar[-1],
                0x7AU,
                1U
            );
            text_id = (gMenu_OpenPauseRoot_Buffer_8[0] != 0U) ? 0x12U : 0x11U;
            StageMenu_FormatEntryText(w_lookahead, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
        }

        gMenu_OpenPauseRoot_Buffer_3[0] = profiles[player_idx].radar_visible;
        text_id = (gMenu_OpenPauseRoot_Buffer_3[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_radar, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_2[0] = profiles[player_idx].aim_mode;
        text_id = (gMenu_OpenPauseRoot_Buffer_2[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_aim, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_7[0] = profiles[player_idx].crouch_toggle;
        text_id = (gMenu_OpenPauseRoot_Buffer_7[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_crouch, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_5[0] = profiles[player_idx].weapon_switch;
        ctrl_style = (s8)player_slots[player_idx].control_style;
        if (((ctrl_style >= 0) && (ctrl_style < 2)) || ((ctrl_style >= 4) && (ctrl_style < 6))) {
            Menu_SetWidgetFocusWithLabel(&w_wepswitch[-1], StageMenu_PtrToU16Arg(w_wepswitch), &w_crouch[-1], &w_sight[-1], 1U, 0xDU);
            if (menu_ctx->cursor_dirty == 0xDU) {
                StageMenu_DispatchSelection(0x100, 2U, NULL, NULL);
            }
        } else {
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(&w_wepswitch[-1]),
                StageMenu_PtrToU16Arg(w_wepswitch),
                &w_crouch[-1],
                &w_sight[-1],
                0x162U,
                1U
            );
            text_id = (gMenu_OpenPauseRoot_Buffer_5[0] != 0U) ? 9U : 0xAU;
            StageMenu_FormatEntryText(w_wepswitch, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
        }

        gMenu_OpenPauseRoot_Buffer_4[0] = profiles[player_idx].sight_visible;
        text_id = (gMenu_OpenPauseRoot_Buffer_4[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_sight, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        if (gStageMenu_BootConfig != 0) {
            IndexedContainer_Init(
                &gMenu_BriefingContainer,
                &gMenu_OpenPauseRoot_Block_2,
                0x1A4U,
                8,
                0x27U,
                0xB4U,
                0x4CU,
                0xEU,
                1U,
                Menu_DrawControlDiagramRow,
                Menu_FreeRowPair
            );
            gStage_LiveSessionState[0] = (u8)SaveData_FindSlotByType(0xA3);
            OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x25U, 0x48U, 0x32U, 0x76U);
            for (i = 0; i < gGame_MainLoopTick_State_5; i++) {
                layer_overlays[i] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                if (layer_overlays[i] != NULL) {
                    char *label_buf = Text_GetStringPtr((i + 0x400C) & 0xFFFF, NULL);
                    void *prefix_str;
                    s32 slot_num;

                    if ((u32)i < 4U) {
                        prefix_str = Text_GetStringPtr(0xAD, NULL);
                        slot_num = i + 1;
                    } else {
                        prefix_str = Text_GetStringPtr(0x158, NULL);
                        slot_num = i - 3;
                    }
                    sprintf(label_buf, kStr_s_d_2A88, prefix_str, slot_num);
                    OverlayElement_SetTextPtr(layer_overlays[i], (s32)(uintptr_t)(label_buf), 0x40);
                }
                IndexedContainer_AddEntry(&gMenu_BriefingContainer, layer_overlays[i], (s8)(i & 0xFF), 1);
            }
            OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
            IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, (s16)gMenu_UpdateMissionSelect_Buffer[0]);
            IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
        }
    }
}

void Menu_UpdateFrontendControlList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);
    if ((StageMenu_PopulateOptionList(&gMenu_BriefingContainer, 0, 0) & 0xFFFFU) != 0U) {
        StageMenuListRow *selected_row = StageMenu_GetSelectedRow(&gMenu_BriefingContainer);
        u8 next_player = gMenu_UpdateMissionSelect_Buffer[0];

        if (selected_row != NULL) {
            next_player = selected_row->item_id;
        }
        menu_ctx->current_page->on_close();
        gMenu_UpdateMissionSelect_Buffer[0] = next_player;
        menu_ctx->current_page->on_open();
    }
}

void Menu_OpenMultiplayerOptionsList(void) {
    StageTableOverlayNode **rule_overlays = StageMenu_GetMpRuleOverlayTable();
    StageMpOptionGroupDesc *groups = StageMenu_GetMpOptionGroups();
    s32 row_idx = 0;
    s32 entry_idx;
    u16 group_idx;

    gMenu_DrawCharacterOrWeaponRow_State = (u16)STAGE_MP_LIST_RULES;
    StageMenu_SetCurrentOptionContainer(&gMenu_OpenMultiplayerOptionsList_Block_2);
    IndexedContainer_Init(
        &gMenu_OpenMultiplayerOptionsList_Block_2,
        &gMenu_OpenMultiplayerRulesList_Block_2,
        0x1A4U,
        0xB,
        0x2DU,
        0xB4U,
        0x4CU,
        0xBU,
        0U,
        Menu_DrawSimpleLabelRow,
        Menu_FreeSingleLabelRow
    );
    gMenu_OpenMultiplayerRulesList_State = 0U;
    IndexedContainer_Destroy(&gMenu_OpenMultiplayerOptionsList_Block_2);
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x2DU, 0x46U, 0xDCU, 0x7FU);
    gMenu_OpenMultiplayerRulesList_State = 0U;

    for (group_idx = 0U; group_idx < gPool_ClearEntitySlots_Buffer[0]; group_idx++) {
        gMenu_OpenMultiplayerRulesList_State = group_idx;
        for (entry_idx = 0; entry_idx < (s32)groups[group_idx].count; entry_idx++) {
            if ((u32)(row_idx & 0xFFFF) < 0x23U) {
                s32 slot_idx = row_idx & 0xFFFF;

                rule_overlays[slot_idx] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                if (rule_overlays[slot_idx] != NULL) {
                    char *label_buf = Text_GetStringPtr((row_idx + 0x4000) & 0xFFFF, NULL);

                    sprintf(
                        label_buf,
                        (const char *)&gMenu_OpenMultiplayerOptionsList_Block_1,
                        Text_GetStringPtr((s32)groups[group_idx].entries[entry_idx].text_id, NULL)
                    );
                    OverlayElement_SetTextPtr(rule_overlays[slot_idx], (s32)(uintptr_t)(label_buf), 0x40);
                    IndexedContainer_AddEntry(
                        &gMenu_OpenMultiplayerOptionsList_Block_2,
                        rule_overlays[slot_idx],
                        (s8)(row_idx & 0xFF),
                        (s8)(Font_GetOverlayElementTextWidth(rule_overlays[slot_idx]) & 0xFF)
                    );
                }
                row_idx += 1;
            }
        }
        {
            s32 spacer_slot = row_idx & 0xFFFF;

            rule_overlays[spacer_slot] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            if (rule_overlays[spacer_slot] != NULL) {
                OverlayElement_SetTextPtr(rule_overlays[spacer_slot], (s32)(uintptr_t)(Text_GetStringPtr(3, NULL)), 0x40);
                IndexedContainer_AddEntry(&gMenu_OpenMultiplayerOptionsList_Block_2, rule_overlays[spacer_slot], (s8)(row_idx & 0xFF), 1);
            }
        }
    }

    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_OpenMultiplayerOptionsList_Block_2, 0);
    IndexedContainer_SetScrollOffset(&gMenu_OpenMultiplayerOptionsList_Block_2, 1);
}

void Menu_OpenMultiplayerWeaponSetList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    s16 *weapon_sel = StageMenu_GetMpWeaponSelection();
    StageWeaponPreviewEntry *weapon_table = StageMenu_GetWeaponPreviewTable();
    StageTableOverlayNode **wep_overlays = StageMenu_GetMpWeaponOverlayTable();
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];
    StageMenuListRow *selected_row = NULL;

    StageMenu_SetCurrentOptionContainer(&gMenu_OpenMultiplayerWeaponSetList_Block_1);
    gMenu_DrawCharacterOrWeaponRow_State = (u16)STAGE_MP_LIST_WEAPON_SET;
    IndexedContainer_Init(
        &gMenu_OpenMultiplayerWeaponSetList_Block_1,
        &gMenu_OpenMultiplayerWeaponSetList_Block_2,
        0x1D4U,
        6,
        0x22U,
        0xB4U,
        0x46U,
        0xDU,
        1U,
        Menu_DrawCharacterOrWeaponRow,
        Menu_FreeSingleLabelRow
    );

    if ((players[slot_idx] != NULL) && (players[slot_idx]->player_ext != NULL)) {
        StagePlayerExt *ext = players[slot_idx]->player_ext;
        s32 list_idx = 0;
        s32 wep_idx;

        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x20U, 0x42U, 0x72U, 0x50U);
        if ((u16)weapon_sel[slot_idx] >= 0x28U) {
            weapon_sel[slot_idx] = 0;
        }
        if (weapon_table[(u16)weapon_sel[slot_idx]].weapon_category != 0x21U) {
            weapon_sel[slot_idx] = (s16)weapon_table[(u16)weapon_sel[slot_idx]].weapon_category;
        }

        for (wep_idx = 0; wep_idx < 0x25; wep_idx++) {
            if ((ext->weapon_slots[wep_idx].unlocked != 0U) || (wep_idx == 0)) {
                wep_overlays[wep_idx] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                if (wep_overlays[wep_idx] != NULL) {
                    OverlayElement_SetTextPtr(wep_overlays[wep_idx], (s32)(uintptr_t)(Text_GetStringPtr(wep_idx | 0x6000, NULL)), 0x40);
                    IndexedContainer_AddEntry(
                        &gMenu_OpenMultiplayerWeaponSetList_Block_1,
                        wep_overlays[wep_idx],
                        (s8)(wep_idx & 0xFF),
                        (s8)(Font_GetOverlayElementTextWidth(wep_overlays[wep_idx]) & 0xFF)
                    );
                }
                if (wep_idx == weapon_sel[slot_idx]) {
                    selected_row = StageMenu_GetRowFromEntry(IndexedContainer_SetSelectedIndex(&gMenu_OpenMultiplayerWeaponSetList_Block_1, (s16)(u8)list_idx));
                }
                list_idx += 1;
            }
        }

        if (selected_row != NULL) {
            StageMenuWidget *w_info = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x62U);
            StageMenuWidget *w_back = StageLookup_FindEntry(menu_ctx->current_page, 0x1E);

            Menu_RenderCharacterPreview();
            if (w_info != NULL) {
                w_info[0].text_id = (u16)Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_SCENARIO, (s32)selected_row->item_id);
                w_info[1].text_id = (u16)Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_WEAPON_SET, (s32)selected_row->item_id);
            }
            if (w_back != NULL) {
                w_back->state_flags = (selected_row->item_id == 0x24U) ? 0x80U : 0x90U;
            }
            menu_ctx->text_alpha = 0xFFU;
        }
        OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetScrollOffset(&gMenu_OpenMultiplayerWeaponSetList_Block_1, 1);
    }
}

void Menu_UpdateMultiplayerCharacterPanel(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *container = StageMenu_GetCurrentOptionContainer();

    OverlayText_SetColorIndex(menu_ctx->text_alpha);
    MenuPreview_DestroyActor();
    StageMenu_UpdatePreviewScale(container);
    IndexedContainer_RefreshScroll(container);
}

void Menu_CloseMultiplayerCharacterPanel(void) {
    OverlayText_FreeSlot();
    gMenu_DispatchMultiplayerAction_Buffer[0] = 0U;
    IndexedContainer_Destroy(StageMenu_GetCurrentOptionContainer());
    MenuPreview_ClearActor();
    TwineOverlayElement_ClearPair();
}

void Menu_OpenMultiplayerCharacterList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    StageTableOverlayNode **char_overlays = StageMenu_GetMpWeaponOverlayTable();
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];
    StageMenuListRow *selected_row = NULL;

    gMenu_DrawCharacterOrWeaponRow_State = (u16)STAGE_MP_LIST_CHARACTER;
    gMenu_DispatchMultiplayerAction_Buffer[0] = 1U;
    StageMenu_SetCurrentOptionContainer(&gMenu_OpenMultiplayerWeaponSetList_Block_1);
    IndexedContainer_Init(
        &gMenu_OpenMultiplayerWeaponSetList_Block_1,
        &gMenu_OpenMultiplayerWeaponSetList_Block_2,
        0x1D4U,
        6,
        0x22U,
        0xB4U,
        0x46U,
        0xDU,
        1U,
        Menu_DrawCharacterOrWeaponRow,
        Menu_FreeSingleLabelRow
    );

    if ((players[slot_idx] != NULL) && (players[slot_idx]->player_ext != NULL)) {
        StagePlayerExt *ext = players[slot_idx]->player_ext;
        s32 list_idx = 0;
        s32 char_idx;

        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x20U, 0x42U, 0x72U, 0x50U);
        for (char_idx = 0; char_idx < 0x1E; char_idx++) {
            s32 item_id = (s32)(Inventory_GetItemState((s32)(uintptr_t)(ext), char_idx) & 0xFFU);

            if ((item_id != 0) || (char_idx == 0)) {
                char_overlays[char_idx] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                if (char_overlays[char_idx] != NULL) {
                    OverlayElement_SetTextPtr(char_overlays[char_idx], (s32)(uintptr_t)(Text_GetStringPtr(item_id | 0x7000, NULL)), 0x40);
                    IndexedContainer_AddEntry(
                        &gMenu_OpenMultiplayerWeaponSetList_Block_1,
                        char_overlays[char_idx],
                        (s8)(item_id & 0xFF),
                        (s8)(Font_GetOverlayElementTextWidth(char_overlays[char_idx]) & 0xFF)
                    );
                }
                if ((s32)ext->selected_character_slot == char_idx) {
                    selected_row = StageMenu_GetRowFromEntry(IndexedContainer_SetSelectedIndex(&gMenu_OpenMultiplayerWeaponSetList_Block_1, (s16)(u8)list_idx));
                }
                list_idx += 1;
            }
        }

        if (selected_row != NULL) {
            StageMenuWidget *w_desc = StageLookup_FindEntryByIndex(menu_ctx->current_page, 0xA6, 2);

            Menu_RenderCharacterPreview();
            if (w_desc != NULL) {
                w_desc[1].text_id = (u16)Menu_MapMultiplayerSlotOption(STAGE_MP_OPT_CHARACTER, (s32)selected_row->item_id);
            }
        }
        OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetScrollOffset(&gMenu_OpenMultiplayerWeaponSetList_Block_1, 1);
    }
}

void Menu_OpenMultiplayerArenaList(void) {
    StageMenuOverlayPair *arena_rows = StageMenu_GetArenaRowPairs();
    s32 row_idx;
    s32 obj_count;

    IndexedContainer_Init(
        &gMenu_DossierContainer,
        &gMenu_InitPauseStatusPanel_Block,
        0x90U,
        0xA,
        0x2DU,
        0xB4U,
        0x4CU,
        0xBU,
        0U,
        Menu_DrawArenaRow,
        Menu_FreeArenaRow
    );
    IndexedContainer_Destroy(&gMenu_DossierContainer);
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x2DU, 0x46U, 0xDCU, 0x7FU);

    arena_rows[0].left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
    if (arena_rows[0].left != NULL) {
        OverlayElement_SetTextPtr(
            arena_rows[0].left,
            (s32)(uintptr_t)(Text_GetStringPtr((s32)(MissionState_GetStageId() & 0xFFFFU), NULL)),
            1
        );
        arena_rows[0].right = NULL;
        IndexedContainer_AddEntry(
            &gMenu_DossierContainer,
            &arena_rows[0],
            (s8)STAGE_ARENA_ROW_HEADER,
            (s8)(Font_GetOverlayElementTextWidth(arena_rows[0].left) & 0xFF)
        );
    }

    arena_rows[1].left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
    if (arena_rows[1].left != NULL) {
        OverlayElement_SetTextPtr(
            arena_rows[1].left,
            (s32)(uintptr_t)(Text_GetStringPtr((s32)((MissionState_GetDifficulty() + 0x72U) & 0xFFFFU), NULL)),
            0x41
        );
        arena_rows[1].right = NULL;
        IndexedContainer_AddEntry(
            &gMenu_DossierContainer,
            &arena_rows[1],
            (s8)STAGE_ARENA_ROW_HEADER,
            (s8)(Font_GetOverlayElementTextWidth(arena_rows[1].left) & 0xFF)
        );
    }

    obj_count = (s32)(MissionState_GetBriefingParam(0, 1) & 0xFFFFU) + 2;
    for (row_idx = 2; row_idx < obj_count; row_idx++) {
        StageTableOverlayNode *left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

        arena_rows[row_idx].left = left;
        if (left != NULL) {
            StageTableOverlayNode *right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

            arena_rows[row_idx].right = right;
            if (right == NULL) {
                TwineListNode_UnlinkAndNotify(left);
            } else {
                s16 obj_idx = (s16)(row_idx - 1);
                s32 spacing;

                left->text_ptr = Text_GetStringPtr((s32)(MissionState_GetObjectiveFlags(obj_idx, 1) & 0xFFFFU), NULL);
                left->text_ptr[0] = 3;
                left->text_ptr[1] = 0x6F;
                right->text_ptr = Text_GetStringPtr(MissionState_IsObjectiveComplete(obj_idx, 1) & 0xFFFF, NULL);

                left->text_len = (s16)strlen(left->text_ptr);
                left->text_flags = 0x40U;
                StageMenu_OverlaySetBlendBits(left, 0x0CU);
                left->color_rgba = 0;

                right->text_len = (s16)strlen(right->text_ptr);
                right->text_flags = 0x40U;
                StageMenu_OverlaySetBlendBits(right, 0x0CU);
                right->color_rgba = 0;

                if ((row_idx - 1) == (s32)(MissionState_GetBriefingParam(0, 1) & 0xFFFFU)) {
                    spacing = Font_GetOverlayElementTextWidth(left) + 1;
                } else {
                    spacing = Font_GetOverlayElementTextWidth(left) + 2;
                }
                IndexedContainer_AddEntry(&gMenu_DossierContainer, &arena_rows[row_idx], (s8)(row_idx & 0xFF), (s8)(spacing & 0xFF));
            }
        }
    }

    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_DossierContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_DossierContainer, 1);
    IndexedContainer_RefreshScroll(&gMenu_DossierContainer);
}

void Menu_UpdateMultiplayerArenaList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_UpdatePreviewScale(&gMenu_DossierContainer);
    IndexedContainer_RefreshScroll(&gMenu_DossierContainer);
    StageLookup_FindEntry(menu_ctx->current_page, 4);
}

void Menu_CloseMultiplayerArenaList(void) {
    s32 obj_limit = (s32)(MissionState_GetBriefingParam(0, 0) & 0xFFFFU) + 1;
    s16 obj_idx;

    IndexedContainer_Destroy(&gMenu_DossierContainer);
    for (obj_idx = 1; (s32)obj_idx < obj_limit; obj_idx++) {
        char *text_ptr = Text_GetStringPtr((s32)(MissionState_GetObjectiveFlags(obj_idx, 0) & 0xFFFFU), NULL);

        if (text_ptr != NULL) {
            text_ptr[0] = 6;
            text_ptr[1] = 0x7D;
        }
    }
}
