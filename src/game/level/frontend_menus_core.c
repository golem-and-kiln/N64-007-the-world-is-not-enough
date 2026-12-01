/* Modular unit level/frontend_menus_core: Menu_InitPauseStatusPanel, Menu_CheckUnlockablesAndCheats, Menu_FormatOptionToggleRow and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

static void StageMenu_ApplyStageReward(u16 *reward_slot, s32 weapon_id, u16 banner_id);

static void StageMenu_ApplyStageReward(u16 *reward_slot, s32 weapon_id, u16 banner_id) {
    WeaponRegistry_DispatchWeaponAction(weapon_id, 1);
    *reward_slot = banner_id;
}

void Menu_InitPauseStatusPanel(void) {
    StageLevelSessionHeader *session_hdr = StageMenu_GetLevelSessionHeader();
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *resume_widget;
    StageMenuWidget *title_widget;
    StageMenuWidget *difficulty_widget;
    StageMenuWidget *action_widget;
    StageMenuWidget *quit_widget;
    u16 result_text_id;
    s32 result_str;

    if (gMenu_InitPauseStatusPanel_Buffer[0] != 0U) {
        MissionState_InitLevel((s8)session_hdr->level_id, (s32)session_hdr->difficulty);
        MissionState_Reset();
    } else {
        session_hdr->level_id = gMissionState_InitLevel_Buffer[0];
        session_hdr->difficulty = (u8)MissionState_GetDifficulty();
    }

    gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
    resume_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xE);
    title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    difficulty_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4001);
    action_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x55);
    quit_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xB);

    IndexedContainer_Init(
        &gMenu_DossierContainer,
        &gMenu_InitPauseStatusPanel_Block,
        0x90U,
        0xA,
        0x45U,
        0xB4U,
        0x4BU,
        0xBU,
        0U,
        Menu_DrawArenaRow,
        Menu_FreeArenaRow
    );
    gMenu_ResumeGameplay_State = 0x10;

    if ((title_widget != NULL) && (resume_widget != NULL) && (action_widget != NULL) && (quit_widget != NULL) && (difficulty_widget != NULL)) {
        gMenu_InitPauseStatusPanel_Counter = 0U;
        gMenu_InitPauseStatusPanel_Flag = 1U;
        StageMenu_FormatEntryText(
            title_widget,
            StageMenu_StrArg(kStr_s_2864),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)(MissionState_GetStageId() & 0xFFFFU), NULL)),
            0
        );

        result_text_id = (u16)MissionState_GetResultTextId();
        if (gMenu_InitPauseStatusPanel_Buffer[0] != 0U) {
            result_text_id = 0x9EU;
        }
        result_str = (s32)(uintptr_t)(Text_GetStringPtr((s32)result_text_id, NULL));
        StageMenu_FormatEntryText(
            difficulty_widget,
            StageMenu_StrArg(kStr_s_s_29C8),
            result_str,
            (s32)(uintptr_t)(Text_GetStringPtr((s32)((MissionState_GetDifficulty() + 0x72U) & 0xFFFFU), NULL))
        );

        action_widget->flags &= 0xFFF0U;
        if (MissionState_EvaluateStatus() != 5U) {
            Menu_SetWidgetFocusWithLabel(
                action_widget,
                0U,
                quit_widget,
                resume_widget,
                0U,
                9U
            );
            action_widget->pos_x_or_value = 0x190U;
            menu_ctx->current_page->focused_index = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0xE);
        } else {
            gPakMenu_HandleLoadError_Buffer[0] = 1;
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(action_widget),
                0U,
                quit_widget,
                resume_widget,
                0x55U,
                0U
            );
            action_widget->pos_x_or_value = 0xA0U;
            menu_ctx->current_page->focused_index = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0x55);
        }
    }
}

s32 Menu_CheckUnlockablesAndCheats(void) {
    u16 *reward_a = StageMenu_GetRewardBannerA();
    u16 *reward_b = StageMenu_GetRewardBannerB();
    u16 *reward_c = StageMenu_GetRewardBannerC();
    TwineTimeCounter *best_times = StageMenu_GetBestStageTimes();
    TwineTimeCounter *total_times = StageMenu_GetTotalBestTimes();
    TwineTimeCounter *par_times = StageMenu_GetParStageTimes();
    u8 *unlocked_diff = StageMenu_GetUnlockedDiffPerStage();
    u32 stage_idx;
    u32 next_stage;
    u32 diff;
    u32 best_idx;
    u32 saved_stage;
    u32 i;
    s16 elapsed_ticks;
    s16 par_ticks;

    *reward_a = 0U;
    *reward_b = 0U;
    *reward_c = 0U;
    if (MissionState_EvaluateStatus() != 5U) {
        return 0;
    }

    next_stage = (u32)((StageLookup_RemapLevelId((s32)gMenu_UpdatePauseScreen_Buffer[0]) + 1) & 0xFFFF);
    if (next_stage >= 0xEU) {
        next_stage = 0xDU;
    }
    gMenu_UpdatePauseScreen_Buffer[0] = (u8)StageLookup_RemapMenuItemId((s32)next_stage);

    stage_idx = (u32)(StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF);
    diff = MissionState_GetDifficulty() & 0xFFFFU;
    best_idx = (stage_idx * 3U) + diff;
    if (((s16)TwineTimeCounter_ToTotalTicks(&best_times[best_idx]) == 0) ||
        ((TimeCounter_CompareGreater(&best_times[best_idx], &gStage_MissionTimer) & 0xFF) != 0)) {
        diff = MissionState_GetDifficulty() & 0xFFFFU;
        TimeCounter_Copy(&best_times[(stage_idx * 3U) + diff], &gStage_MissionTimer);
    }

    diff = MissionState_GetDifficulty() & 0xFFFFU;
    TimeCounter_Init(&total_times[diff], 0x1E);
    for (i = 0U; i < 0xEU; i++) {
        u32 loop_diff = MissionState_GetDifficulty() & 0xFFFFU;
        TimeCounter_Add(&total_times[loop_diff], &best_times[(i * 3U) + loop_diff]);
    }

    diff = MissionState_GetDifficulty() & 0xFFFFU;
    if ((u32)unlocked_diff[stage_idx] < diff) {
        unlocked_diff[stage_idx] = (u8)MissionState_GetDifficulty();
    }

    saved_stage = (u32)(StageLookup_RemapLevelId(gMenu_SelectedMissionLevelId) & 0xFFFF);
    if (stage_idx >= saved_stage) {
        u32 unlocked_next = (stage_idx + 1U) & 0xFFFFU;
        if (unlocked_next >= 0xEU) {
            unlocked_next = 0xDU;
        }
        gMenu_SelectedMissionLevelId = StageLookup_RemapMenuItemId((s32)unlocked_next) & 0xFFFF;
    } else {
        gMenu_SelectedMissionLevelId = StageLookup_RemapMenuItemId((s32)saved_stage) & 0xFFFF;
    }

    if (MissionState_GetMissionType() == (u32)STAGE_UNLOCK_TURNCOAT) {
        if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
            StageMenu_ApplyStageReward(reward_a, 0xA, 0x2C4U);
        }
        if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
            StageMenu_ApplyStageReward(reward_b, 4, 0x2B3U);
        }
        if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
            *StageMenu_GetMissionSlotByte81() = 1U;
            *reward_c = 0x2BCU;
        }
    }

    elapsed_ticks = (s16)TwineTimeCounter_ToTotalTicks(&gStage_MissionTimer);
    diff = MissionState_GetDifficulty() & 0xFFFFU;
    par_ticks = (s16)TwineTimeCounter_ToTotalTicks(&par_times[(stage_idx * 3U) + diff]);
    if (par_ticks < elapsed_ticks) {
        return 0;
    }

    switch ((StageMissionUnlockId)MissionState_GetMissionType()) {
        case STAGE_UNLOCK_KING_RANSOM:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                StageMenu_ApplyStageReward(reward_a, 5, 0x2AFU);
            }
            break;
        case STAGE_UNLOCK_NIGHT_WATCH:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                *StageMenu_GetMissionSlotByte7F() = 1U;
                *reward_a = 0x2BAU;
            }
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                StageMenu_ApplyStageReward(reward_b, 8, 0x2B0U);
            }
            break;
        case STAGE_UNLOCK_UNDERGROUND_LAIR:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
                gStage_UnlockedCheatsC[0] = 1U;
                *reward_a = 0x2B7U;
            }
            break;
        case STAGE_UNLOCK_FALLING_OUT:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                gMenu_SelectRandomSecretCheat_Flag_3 = 1U;
                *reward_a = 0x2C0U;
            }
            break;
        case STAGE_UNLOCK_MASQUERADE:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
                StageMenu_ApplyStageReward(reward_a, 1, 0x2B4U);
            }
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                gMenu_SelectRandomSecretCheat_Flag_1 = 1U;
                *reward_a = 0x2BEU;
            }
            break;
        case STAGE_UNLOCK_MIDNIGHT_DEPARTURE:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
                *StageMenu_GetMissionSlotByte7B() = 1U;
                *reward_a = 0x2BDU;
            }
            break;
        case STAGE_UNLOCK_COURIER:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                StageMenu_ApplyStageReward(reward_a, 9, 0x2AEU);
            }
            break;
        case STAGE_UNLOCK_THAMES_CHASE:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                gMenu_SelectRandomSecretCheat_Flag_2 = 1U;
                *reward_a = 0x2BFU;
            }
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
                StageMenu_ApplyStageReward(reward_c, 2, 0x2B2U);
            }
            break;
        case STAGE_UNLOCK_A_NEW_DAY:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                StageMenu_ApplyStageReward(reward_a, 6, 0x2B6U);
            }
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                StageMenu_ApplyStageReward(reward_b, 3, 0x2B1U);
            }
            break;
        case STAGE_UNLOCK_MELTDOWN:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 0U) {
                gMenu_UpdateBriefingDifficulty_Flag_1 = 1U;
                *reward_a = 0x2B8U;
            }
            break;
        case STAGE_UNLOCK_CITY_WALKWAYS_1:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                *StageMenu_GetMissionSlotByte80() = 1U;
                *reward_a = 0x2BBU;
            }
            break;
        case STAGE_UNLOCK_COLD_RECEPTION:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 1U) {
                gMenu_UpdateBriefingDifficulty_Flag_2 = 1U;
                *reward_b = 0x2B9U;
            }
            break;
        case STAGE_UNLOCK_CITY_WALKWAYS_2:
            if ((MissionState_GetDifficulty() & 0xFFFFU) == 2U) {
                StageMenu_ApplyStageReward(reward_a, 7, 0x2B5U);
            }
            break;
        default:
            break;
    }
    return 0;
}

void Menu_FormatOptionToggleRow(void *row_data, s32 visible_flag, s32 selected_flag) {
    StageMenuListRow *row = row_data;
    StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuOverlayNode *left = pair->left;
    StageMenuOverlayNode *right;
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    s32 label_color;
    s32 value_color;
    u32 blend_bits;

    if (left != NULL) {
        left->coord_x = row->pos_x;
        left->coord_y = row->pos_y;
        if ((selected_flag & 0xFF) != 0) {
            label_color = (s32)(((u32)gMenuPageGroup_Init_State & ~0xFFU) | menu_ctx->text_alpha);
        } else {
            label_color = gMenu_OpenMainFrontend_State_5;
        }
        left->color_rgba = label_color;

        blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0x0CU;
        StageMenu_OverlaySetBlendBits(left, blend_bits);
        OverlayText_SetBlendMode(3);
        OverlayText_SetColorIndex(menu_ctx->text_alpha);

        if ((selected_flag & 0xFF) != 0) {
            OverlayText_SetPositionAndAlign(
                (s16)((row->pos_x - 2U) & 0xFFFFU),
                (s32)((StageMenu_GetRowLowY(row) - 4U) & 0xFFU),
                (s8)((Font_GetOverlayElementTextWidth(left) * 0xC) & 0xFC)
            );
            label_color = gStageMenu_ResetGlobalState_State;
        } else {
            label_color = gMenu_SetupTwoColumnRow_State;
        }
        StageMenu_OverlaySetColorWithAlpha(left, label_color, menu_ctx->text_alpha);

        right = pair->right;
        if (right != NULL) {
            right->coord_x = (u16)(row->pos_x + 0x7EU);
            right->coord_y = row->pos_y;
            if ((selected_flag & 0xFF) != 0) {
                value_color = gStageMenu_ResetGlobalState_State;
            } else if (player_slots[row->item_id].team_index == 0U) {
                value_color = gMenu_DrawToggleRow_State_2;
            } else {
                value_color = gMenu_DrawToggleRow_State_1;
            }
            StageMenu_OverlaySetColorWithAlpha(right, value_color, menu_ctx->text_alpha);
            StageMenu_OverlaySetBlendBits(right, left->style_flags);
        }
        OverlayElement_SetPairBlendMode(3);
    }
}

void Menu_FormatObjectiveSummaryRow(void *row_data, s32 visible_flag, s32 selected_flag) {
    StageMenuListRow *row = row_data;
    StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuOverlayNode *left = pair->left;
    StageMenuOverlayNode *right;
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    s32 label_color;
    s32 value_color;
    u32 blend_bits;
    u8 game_mode;

    if (left != NULL) {
        left->coord_x = row->pos_x;
        left->coord_y = row->pos_y;
        blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0x0CU;
        StageMenu_OverlaySetBlendBits(left, blend_bits);
        OverlayText_SetBlendMode(3);
        OverlayText_SetColorIndex(menu_ctx->text_alpha);

        if ((selected_flag & 0xFF) != 0) {
            OverlayText_SetPositionAndAlign(
                (s16)((row->pos_x - 2U) & 0xFFFFU),
                (s32)((StageMenu_GetRowLowY(row) - 4U) & 0xFFU),
                (s8)((Font_GetOverlayElementTextWidth(left) * 0xC) & 0xFC)
            );
            label_color = gStageMenu_ResetGlobalState_State;
        } else {
            label_color = gMenu_SetupTwoColumnRow_State;
        }
        StageMenu_OverlaySetColorWithAlpha(left, label_color, menu_ctx->text_alpha);

        right = pair->right;
        if (right != NULL) {
            right->text_ptr = Text_GetStringPtr(Menu_GetObjectiveStatusTextId((s32)row->item_id) & 0xFFFF, NULL);
            right->text_len = (s16)strlen(right->text_ptr);
            right->coord_x = (u16)(row->pos_x + 0x7EU);
            right->coord_y = row->pos_y;

            game_mode = gStage_ProfileDifficultyState[0];
            if ((game_mode >= 2U) && ((game_mode < 4U) || (game_mode == 6U))) {
                if ((selected_flag & 0xFF) != 0) {
                    value_color = gStageMenu_ResetGlobalState_State;
                } else if (player_slots[row->item_id].team_index == 0U) {
                    value_color = gMenu_DrawToggleRow_State_2;
                } else {
                    value_color = gMenu_FormatObjectiveSummaryRow_State;
                }
            } else if ((selected_flag & 0xFF) != 0) {
                value_color = gStageMenu_ResetGlobalState_State;
            } else {
                value_color = gMenu_OpenMainFrontend_State_5;
            }
            StageMenu_OverlaySetColorWithAlpha(right, value_color, menu_ctx->text_alpha);
            StageMenu_OverlaySetBlendBits(right, left->style_flags);
        }
        OverlayElement_SetPairBlendMode(3);
    }
}

void Menu_FreeTwoColumnRow(void **pair_ptr) {
    StageMenuOverlayPair *pair = StageMenu_GetPairFromPtrSlot(pair_ptr);

    if (pair->left != NULL) {
        TwineListNode_UnlinkAndNotify(pair->left);
    }
    if (pair->right != NULL) {
        TwineListNode_UnlinkAndNotify(pair->right);
    }
    *pair_ptr = NULL;
    TwineOverlayElement_ClearPair();
}

void Menu_UpdateBriefingDifficulty(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *widget;

    if (menu_ctx->refresh_flag == 0U) {
        StageMenu_HandleNavigationInput();
    }

    if (menu_ctx->dirty_flag != 0U) {
        widget = TwineStageLookup_FindPayload(&gMenu_EnterDifficultySelect_Block, 0x92U);
        if (widget != NULL) {
            s32 recurse = 0;

            switch ((StageBriefingCheatMode)gMenu_EnterDifficultySelect_TextPrompt[0]) {
                case STAGE_CHEAT_UNLOCK_A:
                    if (gStage_UnlockedCheatsC[0] == 0U) {
                        menu_ctx->refresh_flag = 1U;
                        if ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)(gMenu_EnterDifficultySelect_TextPrompt[0] + 1U);
                        } else {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)(gMenu_EnterDifficultySelect_TextPrompt[0] - 1U);
                        }
                        recurse = 1;
                    }
                    break;
                case STAGE_CHEAT_UNLOCK_B:
                    if (gMenu_UpdateBriefingDifficulty_Flag_1 == 0U) {
                        menu_ctx->refresh_flag = 1U;
                        if ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)(gMenu_EnterDifficultySelect_TextPrompt[0] + 1U);
                        } else {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)(gMenu_EnterDifficultySelect_TextPrompt[0] - 1U);
                        }
                        recurse = 1;
                    }
                    break;
                case STAGE_CHEAT_UNLOCK_C:
                    if (gMenu_UpdateBriefingDifficulty_Flag_2 == 0U) {
                        menu_ctx->refresh_flag = 1U;
                        if ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = 0U;
                        } else {
                            gMenu_EnterDifficultySelect_TextPrompt[0] = (u8)(gMenu_EnterDifficultySelect_TextPrompt[0] - 1U);
                        }
                        recurse = 1;
                    }
                    break;
                default:
                    break;
            }

            if (recurse != 0) {
                Menu_UpdateBriefingDifficulty();
                return;
            }

            StageMenu_FormatEntryText(
                &widget[0],
                StageMenu_StrArg(kStr_s_2864),
                (s32)(uintptr_t)(Text_GetStringPtr((s32)gMenu_EnterDifficultySelect_TextPrompt[0] + 0x16D, NULL)),
                0
            );
            StageMenu_FormatEntryText(
                &widget[1],
                StageMenu_StrArg(kStr_s_2864),
                (s32)(uintptr_t)(Text_GetStringPtr((s32)gMenu_EnterDifficultySelect_TextPrompt[0] + 0x177, NULL)),
                0
            );
        }
    }

    menu_ctx->refresh_flag = 0U;
}

void Menu_StubConfirmA(void) {
}

void Menu_ClearSubmenuConfirmFlag(void) {
    gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
}

void Menu_UnloadCurrentScreen(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    TitleMenuActor_Destroy(menu_ctx->backdrop_actor);
    menu_ctx->backdrop_actor = NULL;
}

void Menu_UpdateQWatchGadget(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();
    s32 *qwatch_seq = StageMenu_GetQWatchSequence();
    s32 pressed_up = StageMenu_IsAnyInputPressed(0x20);
    s32 pressed_down = StageMenu_IsAnyInputPressed(0x21);
    s32 pressed_left = StageMenu_IsAnyInputPressed(0x1E);
    s32 pressed_right = StageMenu_IsAnyInputPressed(0x1F);
    s32 expected_key;

    if ((StageMenu_IsAnyInputHeld(0x2A) & 0xFF) == 0) {
        gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
    }

    expected_key = qwatch_seq[gMenu_UpdateQWatchGadget_Buffer[0]];
    switch ((StageQWatchInputKey)expected_key) {
        case STAGE_QWATCH_KEY_UP:
            if ((((pressed_down & 0xFF) | (pressed_right & 0xFF)) == 0) && ((pressed_left & 0xFF) == 0)) {
                if ((StageMenu_IsAnyInputPressed(STAGE_QWATCH_KEY_UP) & 0xFF) != 0) {
                    Sfx_PlayUiSound(0xED);
                    gMenu_UpdateQWatchGadget_Buffer[0] = (u8)(gMenu_UpdateQWatchGadget_Buffer[0] + 1U);
                }
            } else {
                gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
                Sfx_PlayUiSound(0xED);
            }
            break;
        case STAGE_QWATCH_KEY_DOWN:
            if ((((pressed_up & 0xFF) | (pressed_right & 0xFF)) == 0) && ((pressed_left & 0xFF) == 0)) {
                if ((StageMenu_IsAnyInputPressed(STAGE_QWATCH_KEY_DOWN) & 0xFF) != 0) {
                    Sfx_PlayUiSound(0xED);
                    gMenu_UpdateQWatchGadget_Buffer[0] = (u8)(gMenu_UpdateQWatchGadget_Buffer[0] + 1U);
                }
            } else {
                gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
                Sfx_PlayUiSound(0xED);
            }
            break;
        case STAGE_QWATCH_KEY_LEFT:
            if ((((pressed_down & 0xFF) | (pressed_right & 0xFF)) == 0) && ((pressed_up & 0xFF) == 0)) {
                if ((StageMenu_IsAnyInputPressed(STAGE_QWATCH_KEY_LEFT) & 0xFF) != 0) {
                    Sfx_PlayUiSound(0xED);
                    gMenu_UpdateQWatchGadget_Buffer[0] = (u8)(gMenu_UpdateQWatchGadget_Buffer[0] + 1U);
                }
            } else {
                gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
                Sfx_PlayUiSound(0xED);
            }
            break;
        case STAGE_QWATCH_KEY_RIGHT:
            if ((((pressed_down & 0xFF) | (pressed_up & 0xFF)) == 0) && ((pressed_left & 0xFF) == 0)) {
                if ((StageMenu_IsAnyInputPressed(STAGE_QWATCH_KEY_RIGHT) & 0xFF) != 0) {
                    Sfx_PlayUiSound(0xED);
                    gMenu_UpdateQWatchGadget_Buffer[0] = (u8)(gMenu_UpdateQWatchGadget_Buffer[0] + 1U);
                }
            } else {
                gMenu_UpdateQWatchGadget_Buffer[0] = 0U;
                Sfx_PlayUiSound(0xED);
            }
            break;
        default:
            break;
    }

    if (gMenu_UpdateQWatchGadget_Buffer[0] == 5U) {
        StageOverlaySlotDesc *prompt_desc = StageMenu_GetOverlayPromptDesc();

        Sfx_PlayUiSound(0xE8);
        StageMenu_RebuildOverlayPrompt(prompt_desc);
        pause_actor->state_code = (s16)prompt_desc->layer_byte;
        pause_actor->state_duration = 0x78U;
        StageMenu_SetActivePage(1U, (s32)((u32)gMenu_OpenMainFrontend_State_6 & ~0xFFU), (u16)pause_actor->state_code);
        StageMenu_ClearAlphaAndFocus();
        menu_ctx->confirm_flag = 0U;
    }
}

void Menu_StubConfirmB(void) {
}

void Menu_ReturnToMissionFailedPause(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        void *label_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x5B);
        void *value_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x5C);

        Menu_FormatMissionTimer(label_widget, value_widget);
        Menu_OpenPauseScreen();
    }
}

void Menu_ReturnToPauseFromSubmenu(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        void *label_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x5B);
        void *value_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x5C);

        Menu_FormatMissionTimer(label_widget, value_widget);
        Menu_OpenPauseScreen();
    }
}

void Menu_OpenPauseRoot(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StagePlayerProfile *profiles = StageMenu_GetPlayerProfiles();
    StageMenuOverlayNode **layer_overlays = StageMenu_GetOverlayLayerTable();
    StageMenuWidget *w_autoaim = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x78U);
    StageMenuWidget *w_invert = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x79U);
    StageMenuWidget *w_lookahead = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x7AU);
    StageMenuWidget *w_radar = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x7BU);
    StageMenuWidget *w_aim = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x7DU);
    StageMenuWidget *w_crouch = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x7CU);
    StageMenuWidget *w_wepswitch = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x162U);
    StageMenuWidget *w_sight = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x7FU);
    u8 player_idx;
    u16 text_id;
    s8 ctrl_style;
    s32 i;

    if (w_lookahead == NULL) {
        w_lookahead = TwineStageLookup_FindPayload(&gMenu_OpenPauseRoot_Block_1, 0x13U);
    }

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    if ((w_autoaim != NULL) && (w_invert != NULL) && (w_lookahead != NULL) && (w_radar != NULL) &&
        (w_aim != NULL) && (w_crouch != NULL) && (w_sight != NULL) && (w_wepswitch != NULL)) {
        player_idx = gMenu_UpdateMissionSelect_Buffer[0];
        gMenu_OpenPauseRoot_Buffer_1[0] = player_idx;
        player_slots[player_idx].control_style = profiles[player_idx].control_style;

        gMenu_OpenPauseRoot_Buffer_6[0] = profiles[player_idx].auto_aim;
        text_id = (gMenu_OpenPauseRoot_Buffer_6[0] != 0U) ? 0xFU : 0x10U;
        StageMenu_FormatEntryText(w_autoaim, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_9[0] = profiles[player_idx].look_invert;
        text_id = (gMenu_OpenPauseRoot_Buffer_9[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_invert, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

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
            StageMenu_FormatEntryText(w_lookahead, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
        }

        gMenu_OpenPauseRoot_Buffer_3[0] = profiles[player_idx].radar_visible;
        text_id = (gMenu_OpenPauseRoot_Buffer_3[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_radar, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_2[0] = profiles[player_idx].aim_mode;
        text_id = (gMenu_OpenPauseRoot_Buffer_2[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_aim, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        gMenu_OpenPauseRoot_Buffer_7[0] = profiles[player_idx].crouch_toggle;
        text_id = (gMenu_OpenPauseRoot_Buffer_7[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_crouch, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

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
            StageMenu_FormatEntryText(w_wepswitch, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
        }

        gMenu_OpenPauseRoot_Buffer_4[0] = profiles[player_idx].sight_visible;
        text_id = (gMenu_OpenPauseRoot_Buffer_4[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_sight, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        IndexedContainer_Init(
            &gMenu_BriefingContainer,
            &gMenu_OpenPauseRoot_Block_2,
            0x1A4U,
            0xB,
            0x25U,
            0xB4U,
            0x34U,
            0xEU,
            1U,
            Menu_DrawControlDiagramRow,
            Menu_FreeRowPair
        );
        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x23U, 0x2CU, 0x33U, 0x9AU);
        gStage_LiveSessionState[0] = (u8)SaveData_FindSlotByType(0xA3);
        for (i = 0; i < (s32)gStage_LiveSessionState[0]; i++) {
            layer_overlays[i] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            if (layer_overlays[i] != NULL) {
                char *label_buf = Text_GetStringPtr((i + 0x400D) & 0xFFFF, NULL);
                void *prefix_str;
                s32 slot_num;

                if ((u32)i < 4U) {
                    prefix_str = Text_GetStringPtr(0xAD, NULL);
                    slot_num = i + 1;
                } else {
                    prefix_str = Text_GetStringPtr(0x158, NULL);
                    slot_num = i - 3;
                }
                sprintf(label_buf, kStr_s_d_285C, prefix_str, slot_num);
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

void Menu_OpenOptionsAudio(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *w_hires = TwineStageLookup_FindPayload(&gMenu_OpenOptionsAudio_Block_1, 0x1FU);
    StageMenuWidget *w_screen = TwineStageLookup_FindPayload(&gMenu_OpenOptionsAudio_Block_1, 0x20U);
    StageMenuWidget *w_wide = TwineStageLookup_FindPayload(&gMenu_OpenOptionsAudio_Block_1, 0x19U);
    StageMenuWidget *w_sight = TwineStageLookup_FindPayload(&gMenu_OpenOptionsAudio_Block_1, 0x1CU);
    u16 text_id;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    gMenu_OpenOptionsAudio_Flag = 1U;
    if (w_sight == NULL) {
        w_sight = TwineStageLookup_FindPayload(&gMenu_OpenOptionsAudio_Block_1, 3U);
    }

    if ((w_hires != NULL) && (w_screen != NULL) && (w_wide != NULL) && (w_sight != NULL)) {
        w_screen->param = (s32)StageMenu_PackWidgetStyleParam((s32)gVideo_ApplyBrightnessGamma_Buffer[0] * StageMenu_WidgetGetDataAsS32(w_screen) + 2, 8);
        text_id = (gMenu_OpenOptionsAudio_Buffer_1[0] != 0U) ? 0x1BU : 0x1AU;
        StageMenu_FormatEntryText(w_wide, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);

        if (gVideo_ClearFramebuffers_Flag != 0) {
            w_sight[-1].text_id = 3U;
            Menu_SetWidgetFocusWithLabel(&w_sight[-1], StageMenu_PtrToU16Arg(w_sight), &w_wide[-1], &w_hires[-1], 1U, 9U);
            StageMenu_FormatEntryText(w_sight, &gMenu_OpenOptionsAudio_Block_2, 0, 0);
            Menu_SetSplitWidgetFocus(
                StageMenu_PtrToU16Arg(&w_hires[-1]),
                StageMenu_PtrToU16Arg(w_hires),
                &w_sight[-1],
                &w_screen[-1],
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
            StageMenu_FormatEntryText(w_sight, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
            Menu_SetWidgetFocusWithLabel(&w_hires[-1], StageMenu_PtrToU16Arg(w_hires), &w_sight[-1], &w_screen[-1], 1U, 0xDU);
            menu_ctx->current_page->focused_index = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0x20);
        }

        text_id = ((gStage_LiveGameFlags[0] != 0U) && (gStage_LiveGameFlags[0] == 1U)) ? 0x17U : 0x16U;
        StageMenu_FormatEntryText(w_hires, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
    }
}

void Menu_OpenOptionsDisplay(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *w_audio = TwineStageLookup_FindPayload(&gMenu_OpenOptionsDisplay_Block, 0x24U);
    StageMenuWidget *w_music = TwineStageLookup_FindPayload(&gMenu_OpenOptionsDisplay_Block, 0x22U);
    StageMenuWidget *w_sfx = TwineStageLookup_FindPayload(&gMenu_OpenOptionsDisplay_Block, 0x23U);
    StageMenuWidget *w_subtitles = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x199U);
    u16 text_id;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    if ((w_audio != NULL) && (w_music != NULL) && (w_sfx != NULL) && (w_subtitles != NULL)) {
        switch ((StageAudioOutputMode)gSaveData_BackupConfigBlock_Buffer_3[0]) {
            case STAGE_AUDIO_STEREO:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x25, NULL)), 0);
                break;
            case STAGE_AUDIO_MONO:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x26, NULL)), 0);
                break;
            case STAGE_AUDIO_HEADPHONES:
                StageMenu_FormatEntryText(w_audio, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr(0x27, NULL)), 0);
                break;
            default:
                break;
        }
        w_music->param = (s32)StageMenu_PackWidgetStyleParam((s32)gSaveData_BackupConfigBlock_Buffer_2[0] * StageMenu_WidgetGetDataAsS32(w_music) + 2, 8);
        w_sfx->param = (s32)StageMenu_PackWidgetStyleParam((s32)gSaveData_BackupConfigBlock_Buffer_1[0] * StageMenu_WidgetGetDataAsS32(w_sfx) + 2, 8);
        text_id = (gMusic_PlayAmbientStream_Buffer[0] != 0U) ? 9U : 0xAU;
        StageMenu_FormatEntryText(w_subtitles, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)), 0);
    }
}

void Menu_OpenOptionsControls(void) {
    StageMenuWidget *ctrl_widget = TwineStageLookup_FindPayload(&gMenu_OpenOptionsControls_Block, 0x7EU);
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();

    gMenu_OpenMainFrontend_Buffer_2[0] = 1U;
    if (ctrl_widget != NULL) {
        u8 player_idx = gMenu_UpdateMissionSelect_Buffer[0];
        u8 ctrl_style = player_slots[player_idx].control_style;

        if (ctrl_style >= 8U) {
            ctrl_style = 7U;
        }
        ctrl_widget[-1].data_ptr = &player_slots[player_idx];
        StageMenu_FormatEntryText(ctrl_widget, StageMenu_StrArg(kStr_s_2864), (s32)(uintptr_t)(Text_GetStringPtr((s32)ctrl_style + 0x96, NULL)), 0);
        IndexedContainer_Init(
            &gMenu_BriefingContainer,
            &gMenu_OpenPauseRoot_Block_2,
            0x1A4U,
            0xB,
            0x1EU,
            0xB4U,
            0x34U,
            0xBU,
            1U,
            Menu_DrawControlDiagramRow,
            Menu_FreeRowPair
        );
        Menu_OpenControllerLayout();
        IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, (s16)gMenu_UpdateMissionSelect_Buffer[0]);
        IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
    }
}

void Menu_ConfirmQuitToTitle(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->confirm_flag != 0U) {
        TwineStageActor_SetStateCode(menu_ctx->backdrop_actor, 8);
        menu_ctx->confirm_flag = 0U;
        gStageMenu_SetActivePage_Buffer[0] = 0U;
    }
}

void Menu_ConfirmRestartMission(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->confirm_flag != 0U) {
        Text_LoadLanguageBank((s32)StageMenu_WidgetGetParamLo(menu_ctx->active_widget));
        SaveData_InitPlayerNames();
        menu_ctx->confirm_flag = 0U;
        TwineStagePlayer_TriggerAction((u16)pause_actor->state_code);
        StageMenu_SetActivePage(0U, 0, (u16)pause_actor->state_code);
    }
}

void Menu_UpdateCheatItem(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);

    if (title_widget != NULL) {
        StageMenu_FormatEntryText(
            title_widget,
            StageMenu_StrArg(kStr_s_2864),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)menu_ctx->active_widget->text_id, NULL)),
            0
        );
    }
    StageMenu_StepPageForward();
}

void Menu_SelectRandomSecretCheat(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    if (menu_ctx->locked_flag == 0U) {
        u32 rand_val = TwineRandom_Next();
        s32 cheat_idx = (s32)((rand_val % 13U) + 0xEU);

        if ((u32)cheat_idx < 0xEU) {
            cheat_idx = 0xE;
        } else if ((u32)cheat_idx >= 0x1CU) {
            cheat_idx = 0x1B;
        }

        switch ((StageSecretCheatIndex)(cheat_idx & 0xFFFF)) {
            case STAGE_SECRET_CHEAT_27:
                if (gMenu_SelectRandomSecretCheat_Flag_3 == 0U) {
                    cheat_idx -= 1;
                }
                break;
            case STAGE_SECRET_CHEAT_22:
                if (gMenu_SelectRandomSecretCheat_Flag_2 == 0U) {
                    cheat_idx -= 1;
                }
                break;
            case STAGE_SECRET_CHEAT_20:
                if (gMenu_SelectRandomSecretCheat_Flag_1 == 0U) {
                    cheat_idx -= 1;
                }
                break;
            case STAGE_SECRET_CHEAT_17:
                if (*StageMenu_GetMissionSlotByte7B() == 0U) {
                    cheat_idx -= 1;
                }
                break;
            default:
                break;
        }

        menu_ctx->active_widget->param = ((StageLookup_RemapMenuItemId(cheat_idx & 0xFFFF) & 0xFFFF) << 8) | 0xC;
    }
    Menu_UpdateCheatSelectScreen();
}

void Menu_UpdateCheatSelectScreen(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *active = menu_ctx->active_widget;
    void *title_widget;

    active->state_flags |= 0x10U;
    title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    if (title_widget != NULL) {
        StageMenu_FormatEntryText(
            title_widget,
            StageMenu_StrArg(kStr_s_2864),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)menu_ctx->active_widget->text_id, NULL)),
            0
        );
    }
    StageMenu_HandleNavigationInput();
    if ((menu_ctx->confirm_flag != 0U) || ((StageMenu_IsAnyInputPressed(0x23) & 0xFF) != 0)) {
        StageMenuWidget *selected = menu_ctx->active_widget;
        s8 *target = StageMenu_WidgetGetDataAsS8Ptr(selected);

        if (target != NULL) {
            if ((selected->flags & 0x800U) != 0U) {
                *target = (s8)((u32)selected->param >> 8);
            } else {
                *StageMenu_WidgetGetDataAsS32Ptr(selected) = (s32)StageMenu_WidgetGetParamLo(selected);
            }
        }
        Menu_EnterBriefingScreen();
    }
}

void Menu_ResumeGameplay(void) {
    gMenu_ResumeGameplay_State = 1;
    gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
}

void Menu_UpdateDifficultyHeader(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id;

        if (gHud_UpdatePlayerDisplay_Buffer[0] == 1U) {
            text_id = 0x2E2U;
        } else if (gHud_UpdatePlayerDisplay_Buffer[0] == 2U) {
            text_id = 0x2E3U;
        } else if (gHud_UpdatePlayerDisplay_Buffer[0] == 0U) {
            text_id = 0xAU;
        } else {
            text_id = 0x2E4U;
        }
        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2864),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

s32 Menu_MapMultiplayerSlotOption(s32 category, s32 item_idx) {
    s32 base_offset;

    switch ((StageMpSlotOptionCategory)(category & 0xFFFF)) {
        case STAGE_MP_OPT_SCENARIO:
            base_offset = item_idx & 0xFFFF;
            break;
        case STAGE_MP_OPT_WEAPON_SET:
            base_offset = (item_idx + 0x25) & 0xFFFF;
            break;
        default:
            base_offset = (item_idx + 0x4B) & 0xFFFF;
            break;
    }
    return base_offset | 0xB000;
}

void Menu_ResetExitFlags(void) {
    gMenu_ResetExitFlags_Buffer_1[0] = 0U;
    gMenu_ResetExitFlags_Buffer_2[0] = 0U;
}

void Menu_ApplyPlayerHeadOverride(s32 player_idx) {
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    StagePlayerBodySlot *player = players[player_idx & 0xFFFF];
    s16 *weapon_sel = StageMenu_GetMpWeaponSelection();
    s16 *char_sel = StageMenu_GetMpCharacterSelection();

    if (player != NULL) {
        StagePlayerExt *ext = player->player_ext;
        if (ext != NULL) {
            weapon_sel[player_idx & 0xFFFF] = (s16)player->head_config->head_id;
            char_sel[player_idx & 0xFFFF] = (s16)(Inventory_GetItemState((s32)(uintptr_t)(ext), (s32)ext->character_index) & 0xFFU);
        }
    }
}

void Menu_TickMultiplayerSetupList(void) {
    StageMenu_HandleNavigationInput();
    StageMenu_PopulateOptionList(&gMenu_DossierContainer, 2, 0);
}

void Menu_UpdateCharacterSelectList(void) {
    void *container = StageMenu_GetCurrentOptionContainer();

    StageMenu_UpdatePreviewScale(container);
    IndexedContainer_RefreshScroll(container);
    StageMenu_HandleNavigationInput();
    StageMenu_PopulateOptionList(container, 2, 0);
}
