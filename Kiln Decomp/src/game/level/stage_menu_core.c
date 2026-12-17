/* Modular unit level/stage_menu_core: StageMenu_FormatEntryText, TwineStageActor_SetStateCodeWithBackup, StageMenu_ResetAudioAndFlags and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void StageMenu_FormatEntryText(void *entry_node, void *format_spec, s32 value_a, s32 value_b) {
    StageMenuEntry *entry = (StageMenuEntry *)entry_node;
    s32 args[2];
    StageMenuOverlayNode *overlay;

    if (entry != NULL) {
        args[0] = value_a;
        args[1] = value_b;
        StageActors_CallPrintf(Text_GetStringPtr((s32)entry->text_id, NULL), format_spec, args);
        overlay = entry->overlay;
        if (overlay != NULL) {
            overlay->text_len = (s16)strlen((const char *)overlay->text_ptr);
        }
    }
}

void TwineStageActor_SetStateCodeWithBackup(void *actor_ptr, u16 state_code) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    if (actor == NULL) {
        return;
    }
    if (state_code == STAGE_MENU_STATE_MEMCARD_RESULT) {
        gStageMenu_HandleMemoryCardResult_Ptr = (u16)actor->state_code;
    }
    actor->state_code = (s16)state_code;
}

void StageMenu_ResetAudioAndFlags(void) {
    StagePlayerHeadBackup *saved_head = StageActors_GetSavedHeadBackup();
    StagePlayerHeadBackup *active_head = StageActors_GetActiveHeadConfig();
    u8 *head_colors = StageActors_GetHeadColorsArray();
    u8 bit_mask;

    gAi_ExplosionPlayerBits[0] = 0U;
    gRender_DrawFrameScene_Buffer_1[0] = 0U;
    Music_StopAmbientStream();
    if (gGame_MainLoopTick_Buffer_3[0] == 0U) {
        gAi_ExplosionPlayerBits[0] |= 1U;
        gRender_DrawFrameScene_Buffer_1[0] |= 1U;
    } else {
        *saved_head = *active_head;
        head_colors[0] = 0xFFU;
        head_colors[1] = 0xFFU;
        head_colors[2] = 0xFFU;
        bit_mask = (u8)(1U << gMenu_OpenMainFrontend_Buffer_1[0]);
        if (gStageMenu_BootConfig != 0) {
            gRender_DrawFrameScene_Buffer_1[0] |= bit_mask;
        } else {
            gRender_DrawFrameScene_Buffer_1[0] |= bit_mask;
            gAi_ExplosionPlayerBits[0] |= bit_mask;
        }
    }
    if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
        Audio_StartMenuAlertLoop();
        Menu_ApplyPlayerHeadOverride((s32)gStageMenu_ResetGlobalState_Buffer_1[0]);
        return;
    }
    Audio_RestoreVolumesAndStopAlert();
}

void StageMenu_ConfigureViewportAndFlags(s32 mode_a, s32 mode_b, u8 *config_bytes, s32 *out_flags) {
    StagePlayerHeadBackup *saved_head = StageActors_GetSavedHeadBackup();
    StagePlayerHeadBackup *active_head = StageActors_GetActiveHeadConfig();
    s32 i;

    (void)mode_a;
    (void)mode_b;
    (void)config_bytes;
    (void)out_flags;

    gAi_ExplosionPlayerBits[0] = 0U;
    gRender_DrawFrameScene_Buffer_1[0] = 0U;
    if (gStageMenu_BootConfig != 0) {
        for (i = 0; i < gHud_QueueTextMessage_State_2; i++) {
            gAi_ExplosionPlayerBits[0] |= (u8)(1U << i);
        }
        for (i = 0; i < gHud_QueueTextMessage_State_2; i++) {
            gRender_DrawFrameScene_Buffer_1[0] |= (u8)(1U << i);
        }
        gRender_DrawFrameScene_Buffer_1[0] |= 0x30U;
    } else {
        gAi_ExplosionPlayerBits[0] = 1U;
        gRender_DrawFrameScene_Buffer_1[0] = 0x21U;
    }
    Audio_RestoreVolumesAndStopAlert();
    if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
        *active_head = *saved_head;
    }
}

void StageMenu_RebuildOverlayPrompt(void *prompt_def_ptr) {
    StageMenuPromptDef *prompt_def = (StageMenuPromptDef *)prompt_def_ptr;
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuOverlayNode *title_overlay;
    StageMenuOverlayNode *icon_overlay;
    u32 sprite_packed;

    if (ctrl->prompt_icon != NULL) {
        TwineListNode_UnlinkAndNotify(ctrl->prompt_icon);
    }
    ctrl->prompt_icon = NULL;
    if (prompt_def == NULL) {
        return;
    }
    if (ctrl->title_overlay == NULL) {
        ctrl->title_overlay = (StageMenuOverlayNode *)OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
    }
    title_overlay = ctrl->title_overlay;
    if (title_overlay != NULL) {
        title_overlay->text_flags = prompt_def->text_flags;
        title_overlay->style_flags = (title_overlay->style_flags & ~0xFCU) | 0x0CU;
        title_overlay->coord_x = prompt_def->text_x;
        title_overlay->coord_y = (s16)prompt_def->text_y;
        title_overlay->color_rgba = -0x100;
        title_overlay->text_ptr = Text_GetStringPtr((s32)prompt_def->text_id, NULL);
        title_overlay->text_len = 0;
        if (title_overlay->text_ptr != NULL) {
            title_overlay->text_len = (s16)strlen((const char *)title_overlay->text_ptr);
        }
    }
    ctrl->prompt_icon = NULL;
    if (prompt_def->sprite_packed >= 0) {
        icon_overlay = (StageMenuOverlayNode *)OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        icon_overlay->color_rgba = prompt_def->icon_color;
        icon_overlay->style_flags = (icon_overlay->style_flags & ~0xFCU) | 0x14U;
        icon_overlay->pos_y_or_flags = prompt_def->icon_param;
        icon_overlay->text_flags = prompt_def->text_flags;
        sprite_packed = (u32)prompt_def->sprite_packed;
        TwineAnimObject_ApplyBankEntry(icon_overlay, (s32)(sprite_packed >> 16), (s32)(sprite_packed & 0xFFU));
        icon_overlay->coord_x = prompt_def->icon_x;
        icon_overlay->coord_y = (s16)prompt_def->icon_y;
        ctrl->prompt_icon = icon_overlay;
    }
}

void StageMenu_UpdatePromptScale(s16 hold_ticks) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuOverlayNode *prompt_icon = ctrl->prompt_icon;
    StageMenuOverlayNode *title_overlay = ctrl->title_overlay;
    f32 ticks_f = (f32)hold_ticks;
    u8 alpha;

    if (prompt_icon != NULL) {
        alpha = StageMenuOverlay_GetAlphaByte(prompt_icon);
        if (ticks_f > 90.0f) {
            StageMenuOverlay_SetAlphaByte(prompt_icon, (u8)(alpha + 8U));
        }
        if (ticks_f < 30.0f) {
            StageMenuOverlay_SetAlphaByte(prompt_icon, (u8)(alpha - 8U));
        }
    }
    if (title_overlay != NULL) {
        alpha = StageMenuOverlay_GetAlphaByte(title_overlay);
        if (ticks_f > 90.0f) {
            StageMenuOverlay_SetAlphaByte(title_overlay, (u8)(alpha + 8U));
        }
        if (ticks_f < 30.0f) {
            StageMenuOverlay_SetAlphaByte(title_overlay, (u8)(alpha - 8U));
        }
    }
}

void StageMenu_ReplaceOverlaySlot(void **overlay_slot, u32 text_id, s32 style_id) {
    StageMenuOverlayNode **slot = (StageMenuOverlayNode **)overlay_slot;
    StageMenuOverlayNode *node;

    TwineListNode_UnlinkAndNotify(*slot);
    *slot = NULL;
    node = (StageMenuOverlayNode *)OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
    if (node != NULL) {
        node->text_flags = 0U;
        node->style_flags = (node->style_flags & ~0xFCU) | 0x0CU;
        node->pos_y_or_flags = 0;
        node->coord_x = 0U;
        node->coord_y = 0;
        node->color_rgba = gMenuPageGroup_Init_State;
        TwineAnimObject_ApplyBankEntry(node, (s32)text_id, style_id);
        node->width = 0U;
        *slot = node;
    }
}

void *StageMenu_CreatePromptElement(void *entry_desc_ptr, s32 render_ctx) {
    StageMenuEntry *entry = (StageMenuEntry *)entry_desc_ptr;
    StageMenuOverlayNode *overlay;
    s32 *color_table = StageActors_GetMenuColorTable();
    s32 base_color;
    u32 color_idx;
    u16 text_id;

    if (entry == NULL) {
        return NULL;
    }
    overlay = (StageMenuOverlayNode *)OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
    if (overlay == NULL) {
        return NULL;
    }
    if (gGame_MainLoopTick_Buffer_3[0] == 0U) {
        overlay->style_flags = (overlay->style_flags & ~0xFCU) | 8U;
    } else {
        overlay->style_flags = (overlay->style_flags & ~0xFCU) | 4U;
    }
    overlay->coord_x = entry->pos_x;
    overlay->color_rgba = render_ctx;
    overlay->text_flags = 0U;
    overlay->coord_y = (s16)entry->pos_y;
    if ((entry->style_flags & 0x2000U) != 0U) {
        overlay->style_flags = (overlay->style_flags & ~0xFCU) | 0x10U;
    }
    switch ((StageMenuFontMode)(entry->layout_flags & 3U)) {
    case STAGE_MENU_FONT_SMALL:
        overlay->text_flags |= 0x40U;
        break;
    case STAGE_MENU_FONT_LARGE:
        overlay->text_flags |= 0x800U;
        break;
    case STAGE_MENU_FONT_TITLE:
        overlay->text_flags |= 0x840U;
        break;
    default:
        overlay->text_flags &= 0xF7BFU;
        break;
    }
    if ((entry->style_flags & 0x20U) != 0U) {
        overlay->text_flags |= 1U;
    }
    if ((entry->style_flags & 0x40U) != 0U) {
        overlay->text_flags |= 0x200U;
    }
    if ((entry->style_flags & 0x4000U) != 0U) {
        overlay->text_flags |= 2U;
    }
    if ((entry->style_flags & 0x100U) != 0U) {
        overlay->text_flags |= 0x20U;
    }
    base_color = ((entry->style_flags & 0x80U) != 0U) ? gMenu_OpenMainFrontend_State_5 : gMenu_OpenMainFrontend_State_7;
    overlay->color_rgba = (s32)(((u32)base_color & ~0xFFU) | ((u32)render_ctx & 0xFFU));
    color_idx = (u32)(entry->style_flags & 0x0FU);
    if (color_idx != 0U) {
        overlay->color_rgba = (s32)(((u32)color_table[color_idx] & ~0xFFU) | ((u32)render_ctx & 0xFFU));
    }
    if ((entry->layout_flags & 0x20U) != 0U) {
        overlay->text_flags |= 0x80U;
    }
    if ((entry->layout_flags & 0x40U) != 0U) {
        overlay->text_flags |= 0x100U;
    }
    if ((entry->layout_flags & 0x80U) != 0U) {
        TwineAnimObject_ApplyBankEntry(overlay,
            (s32)(entry->sprite_packed >> 16),
            (s32)(entry->sprite_packed & 0xFFU));
        overlay->text_ptr = NULL;
        if (((entry->layout_flags & 0x10U) != 0U) && (gGame_MainLoopTick_Buffer_3[0] != 0U)) {
            overlay->style_flags = (overlay->style_flags & ~0xFCU) | 0x1CU;
        }
    } else {
        text_id = entry->text_id;
        if (text_id == 0U) {
            text_id = 3U;
        }
        overlay->text_ptr = Text_GetStringPtr((s32)text_id, NULL);
        overlay->text_len = (s16)strlen((const char *)overlay->text_ptr);
    }
    if (((entry->style_flags & 0x8000U) != 0U) && (entry->param_14 != 0U)) {
        overlay->width = (u16)(entry->param_14 >> 16);
        StageMenuOverlay_SetHeightByte(overlay, (u8)(entry->param_14 & 0xFFU));
    }
    return overlay;
}

void StageMenu_RebuildPageElements(void **overlay_slots, s32 render_ctx) {
    StageMenuPageDef *new_page = (StageMenuPageDef *)overlay_slots;
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *old_page = ctrl->current_page;
    StageMenuEntry *entry;
    s32 i;

    if (old_page != NULL) {
        if (old_page->on_exit != NULL) {
            old_page->on_exit();
        }
        for (i = 0; i < (s32)old_page->entry_count; i++) {
            entry = &old_page->entries[i];
            if (entry->overlay != NULL) {
                TwineListNode_UnlinkAndNotify(entry->overlay);
                entry->overlay = NULL;
            }
        }
    }
    ctrl->current_page = new_page;
    if (new_page != NULL) {
        if (new_page->on_enter != NULL) {
            new_page->on_enter(ctrl);
        }
        for (i = 0; i < (s32)new_page->entry_count; i++) {
            entry = &new_page->entries[i];
            entry->overlay = (StageMenuOverlayNode *)StageMenu_CreatePromptElement(entry, render_ctx);
        }
    }
}

void StageMenu_SetElementsAlpha(u8 alpha) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page = ctrl->current_page;
    StageMenuEntry *entry;
    StageMenuOverlayNode *overlay;
    s32 i;

    if (page != NULL) {
        for (i = 0; i < (s32)page->entry_count; i++) {
            entry = &page->entries[i];
            overlay = entry->overlay;
            if ((overlay != NULL) && ((entry->style_flags & 0x40U) == 0U)) {
                StageMenuOverlay_SetAlphaByte(overlay, alpha);
            }
        }
        if (ctrl->cursor_overlay != NULL) {
            StageMenuOverlay_SetAlphaByte(ctrl->cursor_overlay, alpha);
        }
    }
}

void StageMenu_ResetGlobalState(u8 reset_mode) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    void **player_actors = StageActors_GetPlayerActors();
    u8 *nav_backup = StageActors_GetMenuNavBackupBytes();
    u8 *skin_ids = StageActors_GetSavedSkinIndices();
    u8 *model_ids = StageActors_GetSavedPlayerModelIds();
    s32 slot;
    s32 i;

    if (gStageMenu_ResetGlobalState_Flag != 0) {
        for (i = 0; i < 6; i++) {
            skin_ids[i] = 0xFF;
        }
        gPakMenu_HandleLoadError_Buffer[0] = 0;
        gStageMenu_ResetGlobalState_Flag = 0;
        gStageMenu_ResetGlobalState_Buffer_1[0] = 0;
        for (i = 0; i < 3; i++) {
            model_ids[i] = 0;
        }
        for (i = 0; i < 4; i++) {
            nav_backup[i] = 0xFF;
        }
        StageActors_SetMenuController(NULL);
        ctrl = NULL;
        SaveData_ResetPlayerProfile();
        SaveData_BackupConfigBlock();
    }
    gStage_LiveSessionState[0] = (u8)SaveData_FindSlotByType(0xA3);
    gStageMenu_ResetGlobalState_Buffer_2[0] = 1;
    slot = (s32)reset_mode;
    if (ctrl != NULL) {
        ctrl->prev_entry_idx = 0;
        ctrl->sub_step_handled = 0;
        ctrl->bg_actor = NULL;
        ctrl->prompt_icon = NULL;
        ctrl->current_page_id = 0;
        ctrl->prev_page_id = 0;
        ctrl->repeat_delay = 0;
        ctrl->title_overlay = NULL;
        ctrl->input_step_ready = 0;
        ctrl->confirm_toggled = 0;
        ctrl->active_dir_button = 0x1D;
        ctrl->value_changed = 0;
        ctrl->cursor_overlay = NULL;
        ctrl->current_page = NULL;
        ctrl->page_table = StageActors_GetMainMenuPageTable();
    }
    gStage_ProfileSlotStats[0] = 0;
    gMenu_OpenMainFrontend_Buffer_2[0] = 1;
    if (player_actors[slot] != NULL) {
        gStageMenu_ResetGlobalState_Buffer_1[0] = reset_mode;
    } else {
        gStageMenu_ResetGlobalState_Buffer_1[0] = 0;
    }
    gStageMenu_Tick_Buffer[0] = (u8)Mission_CountActivePickups((s32)gStageMenu_ResetGlobalState_Buffer_1[0]);
    if (gGame_MainLoopTick_Buffer_3[0] != 0) {
        gMenu_OpenMainFrontend_Buffer_1[0] = 4;
    } else {
        gMenu_OpenMainFrontend_Buffer_1[0] = gStageMenu_ResetGlobalState_Buffer_1[0];
    }
    gMenu_OpenMainFrontend_State_6 = gStageMenu_ResetGlobalState_State;
    gMenu_OpenMainFrontend_State_5 = gMenu_SetupTwoColumnRow_State;
    gMenu_OpenMainFrontend_State_7 = gPakMenu_DrawFileSlotRow_State_2;
}

void StageMenu_InitSession(u8 slot_index) {
    StageActorObject *actor;
    StageMenuController *ctrl;

    Rumble_StopAll();
    if (StageActors_GetMenuController() == NULL) {
        actor = (StageActorObject *)Actor_AllocAndInsertHead(0x34, 0, 0);
        gStageMenu_ResetGlobalState_Buffer_1[0] = slot_index;
        if (actor != NULL) {
            ctrl = (StageMenuController *)actor->ext_data;
            StageActors_SetMenuController(ctrl);
            StageMenu_ResetGlobalState(slot_index);
            gStage_ProfileSlotStats[0] = 1U;
            ctrl->player_idx = gStageMenu_ResetGlobalState_Buffer_1[0];
            ctrl->pickup_count = gStageMenu_Tick_Buffer[0];
            ctrl->audio_slot = gMenu_OpenMainFrontend_Buffer_1[0];
            actor->actor_type = (u16)STAGE_ACTOR_TYPE_STAGE_MENU;
            actor->state_code = (s16)gGame_MainLoopTick_Buffer_2[0];
        }
    }
}

void StageMenu_Tick(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;
    StageMenuController *ctrl;

    if ((actor->state_flags & 1U) != 0U) {
        return;
    }
    ctrl = (StageMenuController *)actor->ext_data;
    gStageMenu_ResetGlobalState_Buffer_1[0] = ctrl->player_idx;
    gStageMenu_Tick_Buffer[0] = ctrl->pickup_count;
    gMenu_OpenMainFrontend_Buffer_1[0] = ctrl->audio_slot;
    StageActors_SetMenuActor(actor);
    StageActors_SetMenuController(ctrl);

    switch ((StageMenuActorState)actor->state_code) {
    case STAGE_MENU_STATE_IDLE:
        StageMenu_EnterIdleState();
        break;
    case STAGE_MENU_STATE_SAVE_PROMPT:
        StageMenu_ProcessSavePrompt();
        break;
    case STAGE_MENU_STATE_PROMPT_HOLD_2:
    case STAGE_MENU_STATE_PROMPT_HOLD_3:
    case STAGE_MENU_STATE_PROMPT_HOLD_4:
    case STAGE_MENU_STATE_PROMPT_HOLD_5:
    case STAGE_MENU_STATE_PROMPT_HOLD_6:
    case STAGE_MENU_STATE_PROMPT_HOLD_7:
    case STAGE_MENU_STATE_PROMPT_HOLD_8:
        StageMenu_TickPromptHold();
        break;
    case STAGE_MENU_STATE_TRANSITION_SUBMENU:
        StageMenu_TransitionToSubmenu();
        break;
    case STAGE_MENU_STATE_OVERLAY_INPUT:
        StageMenu_TickOverlayInput();
        break;
    case STAGE_MENU_STATE_ENTER_PAUSE:
        StageMenu_EnterPauseMode();
        break;
    case STAGE_MENU_STATE_ENTER_BRIEFING:
        StageMenu_EnterBriefingMode();
        break;
    case STAGE_MENU_STATE_FADE_IN:
        StageMenu_TickFadeInTransition();
        break;
    case STAGE_MENU_STATE_FADE_OUT:
        StageMenu_TickFadeOutTransition();
        break;
    case STAGE_MENU_STATE_EXIT_GAMEPLAY:
        StageMenu_ExitToGameplay();
        break;
    case STAGE_MENU_STATE_RUN_CALLBACK:
        StageMenu_RunActivePageCallback();
        break;
    case STAGE_MENU_STATE_CONFIRM:
        StageMenu_EnterConfirmState();
        break;
    case STAGE_MENU_STATE_POLL_SAVE:
        StageMenu_PollSaveStatus();
        break;
    case STAGE_MENU_STATE_HANDLE_CANCEL:
        StageMenu_HandleCancelInput();
        break;
    case STAGE_MENU_STATE_TICK_ACTIVE_PAGE:
        StageMenu_TickActivePage();
        break;
    case STAGE_MENU_STATE_TICK_PAGE_ACTION:
        StageMenu_TickPageAction();
        break;
    case STAGE_MENU_STATE_PAK_CHECK:
        StageMenu_TickControllerPakCheck();
        break;
    case STAGE_MENU_STATE_MAIN_MENU_INPUT:
        StageMenu_TickMainMenuInput();
        break;
    case STAGE_MENU_STATE_MEMCARD_RESULT:
        StageMenu_HandleMemoryCardResult();
        break;
    default:
        break;
    }
}

void *StageMenu_FindEntryForCurrentActor(s32 unused_a, s32 unused_b, s16 filter_id, s32 unused_c) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page = ctrl->current_page;
    StageMenuEntry *entry;
    s32 i;

    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
    if ((page != NULL) && (page->entry_count != 0U)) {
        for (i = 0; i < (s32)page->entry_count; i++) {
            entry = &page->entries[i];
            if ((entry->nav_targets[0] == (s8)filter_id) && ((entry->style_flags & 0x04U) != 0U)) {
                return entry;
            }
        }
    }
    return NULL;
}

void StageMenu_DispatchSelection(s32 actor_ctx, u8 action_code, void *entry_desc, s8 *option_state) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page = ctrl->current_page;
    StageMenuEntry *entry = ctrl->current_entry;
    u8 *nav_backup = StageActors_GetMenuNavBackupBytes();
    StageMenuEntry *next_entry;
    s32 step_idx;
    u32 entry_idx;
    s32 tries;
    s32 i;

    (void)actor_ctx;
    (void)entry_desc;
    (void)option_state;

    if (page == NULL) {
        return;
    }

    ctrl->prev_entry_idx = ctrl->cur_entry_idx;
    if (entry != NULL) {
        if ((ctrl->sub_step_handled == 0U) && (entry->nav_targets[action_code] == -3)) {
            if (entry->overlay != NULL) {
                entry->overlay->text_flags |= 0x400U;
            }
            for (i = 0; i < 4; i++) {
                nav_backup[i] = (u8)entry->nav_targets[i];
            }
            ctrl->sub_step_handled = 1U;
            return;
        }
        if (ctrl->sub_step_handled != 0U) {
            if (nav_backup[action_code] == 0xFD) {
                ctrl->sub_step_handled = 0U;
                return;
            }
            if (nav_backup[action_code] == 0xFF) {
                return;
            }
        }
        if (entry->nav_targets[action_code] == -1) {
            return;
        }
        if ((entry->nav_targets[action_code] >= 0) &&
            ((entry->style_flags & 0x80U) == 0U)) {
            ctrl->cur_entry_idx = (u8)entry->nav_targets[action_code];
            if (ctrl->cur_entry_idx >= page->entry_count) {
                ctrl->cur_entry_idx = (u8)(page->entry_count - 1U);
            }
            if ((page->entries[ctrl->cur_entry_idx].style_flags & 0x04U) == 0U) {
                ctrl->cur_entry_idx = ctrl->prev_entry_idx;
            } else {
                ctrl->current_entry = &page->entries[ctrl->cur_entry_idx];
            }
        } else {
            step_idx = (s32)ctrl->cur_entry_idx;
            tries = 0;
            do {
                if ((action_code == 2U) || (action_code == 0U)) {
                    step_idx--;
                    if (step_idx < 0) {
                        step_idx = (s32)page->entry_count - 1;
                    }
                } else {
                    step_idx++;
                    if (step_idx >= (s32)page->entry_count) {
                        step_idx = 0;
                    }
                }
                next_entry = &page->entries[step_idx];
                if ((next_entry->style_flags & 0x04U) != 0U) {
                    break;
                }
                tries++;
            } while (tries < (s32)page->entry_count);

            if ((next_entry->style_flags & 0x04U) != 0U) {
                ctrl->cur_entry_idx = (u8)step_idx;
                ctrl->current_entry = next_entry;
            }
        }
    } else {
        ctrl->cur_entry_idx = page->default_entry_idx;
        if (ctrl->cur_entry_idx >= page->entry_count) {
            ctrl->cur_entry_idx = 0;
        }
        ctrl->current_entry = &page->entries[ctrl->cur_entry_idx];
        entry_idx = ctrl->cur_entry_idx;
        while ((page->entries[entry_idx].style_flags & 0x04U) == 0U) {
            entry_idx++;
            if (entry_idx >= page->entry_count) {
                entry_idx = 0;
            }
            ctrl->cur_entry_idx = (u8)entry_idx;
            ctrl->current_entry = &page->entries[entry_idx];
            if (entry_idx == page->default_entry_idx) {
                break;
            }
        }
    }

    if ((entry != ctrl->current_entry) || (ctrl->sub_step_handled != 0U)) {
        ctrl->sub_step_handled = 0U;
        if (ctrl->cur_entry_idx != ctrl->prev_entry_idx) {
            Sfx_PlayUiSound(0xA4);
        }
        StageMenu_UpdateCursorOverlay(ctrl->cursor_overlay, ctrl->current_entry);
        if ((entry != NULL) && (entry->overlay != NULL)) {
            entry->overlay->text_flags &= 0xFBFFU;
        }
        if ((ctrl->current_entry != NULL) && (ctrl->current_entry->overlay != NULL)) {
            ctrl->current_entry->overlay->text_flags |= 0x400U;
        }
    }
}

void StageMenu_ClearAlphaAndFocus(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page;

    ctrl->master_alpha = 0U;
    StageMenu_SetElementsAlpha(0U);
    if (ctrl != NULL) {
        page = ctrl->current_page;
        if ((page != NULL) && (page->on_tick != NULL)) {
            page->on_tick();
        }
    }
}

s32 StageMenu_FadeInAlpha(s32 step_alpha) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    u8 cur = ctrl->master_alpha;

    if (((s32)cur + (step_alpha & 0xFF)) < 0xFF) {
        ctrl->master_alpha = (u8)((s32)cur + step_alpha);
        StageMenu_SetElementsAlpha(ctrl->master_alpha);
        return 0;
    }
    ctrl->master_alpha = 0xFFU;
    StageMenu_SetElementsAlpha(0xFFU);
    return 1;
}

s32 StageMenu_FadeOutAlpha(s32 step_alpha) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    u8 cur = ctrl->master_alpha;

    if (((s32)cur - (step_alpha & 0xFF)) > 0) {
        ctrl->master_alpha = (u8)((s32)cur - step_alpha);
        StageMenu_SetElementsAlpha(ctrl->master_alpha);
        return 0;
    }
    ctrl->master_alpha = 0U;
    StageMenu_SetElementsAlpha(0U);
    return 1;
}

void StageMenu_SetActivePage(u16 page_id, s32 render_ctx, u16 return_state) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    u16 prev_id = ctrl->current_page_id;

    ctrl->current_page_id = page_id;
    ctrl->prev_page_id = prev_id;
    if (page_id != 0U) {
        StageActors_SetPendingMenuPage(&ctrl->page_table[page_id - 1U]);
    } else {
        StageActors_SetPendingMenuPage(NULL);
    }
    gStageMenu_SetActivePage_State_2 = render_ctx;
    gStageMenu_SetActivePage_State_1 = return_state;
    gStageMenu_SetActivePage_Buffer[0] = (page_id == 1U) ? 1U : 0U;
    actor->state_code = (s16)STAGE_MENU_STATE_TICK_ACTIVE_PAGE;
    ctrl->scroll_anim_step = 0U;
    StageMenu_FindEntryForCurrentActor(0, 0, 0, 0);
}

void StageMenu_ShutdownSession(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page;
    StageMenuEntry *entry;
    s32 i;

    if (ctrl == NULL) {
        return;
    }
    TitleMenuActor_Destroy(ctrl->bg_actor);
    ctrl->bg_actor = NULL;
    TwineListNode_UnlinkAndNotify(ctrl->prompt_icon);
    ctrl->prompt_icon = NULL;
    TwineListNode_UnlinkAndNotify(ctrl->cursor_overlay);
    ctrl->cursor_overlay = NULL;
    TwineListNode_UnlinkAndNotify(ctrl->title_overlay);
    ctrl->title_overlay = NULL;
    page = ctrl->current_page;
    if (page != NULL) {
        if (page->on_exit != NULL) {
            page->on_exit();
        }
        for (i = 0; i < (s32)page->entry_count; i++) {
            entry = &page->entries[i];
            TwineListNode_UnlinkAndNotify(entry->overlay);
            entry->overlay = NULL;
        }
    }
    TwineOverlayElement_ClearPair();
}

void StageMenu_UpdateCursorOverlay(void *cursor_overlay_ptr, void *entry_desc_ptr) {
    StageMenuOverlayNode *cursor = (StageMenuOverlayNode *)cursor_overlay_ptr;
    StageMenuEntry *entry = (StageMenuEntry *)entry_desc_ptr;
    StageMenuOverlayNode *target_overlay;
    s32 width;
    s32 pos_x;
    s32 style;

    if ((cursor == NULL) || (entry == NULL)) {
        return;
    }
    target_overlay = entry->overlay;
    if (target_overlay != NULL) {
        style = (s32)(entry->style_flags & 0x20U);
        if ((style != 0) || ((entry->style_flags & 0x01U) != 0U)) {
            cursor->width = 0;
            return;
        }
        if (entry->text_id != 0U) {
            cursor->coord_y = (s16)(target_overlay->coord_y - 2);
            if ((entry->layout_flags & 0x04U) != 0U) {
                pos_x = (s32)target_overlay->coord_x - (s32)target_overlay->width;
            } else if ((entry->layout_flags & 0x08U) != 0U) {
                pos_x = (s32)target_overlay->coord_x - ((s32)target_overlay->width / 2);
            } else {
                pos_x = (s32)target_overlay->coord_x;
            }
            cursor->coord_x = (u16)(pos_x - 3);
            cursor->width = (u16)(target_overlay->width + 6U);
            StageMenuOverlay_SetHeightByte(cursor, (u8)(StageMenuOverlay_GetHeightByte(target_overlay) + 3U));
        } else {
            cursor->coord_y = (s16)(target_overlay->coord_y - 3);
            cursor->coord_x = (u16)(target_overlay->coord_x - 3);
            width = (s32)target_overlay->width + 6;
            cursor->width = (u16)width;
            StageMenuOverlay_SetHeightByte(cursor, (u8)(StageMenuOverlay_GetHeightByte(target_overlay) + 6U));
        }
    } else {
        cursor->width = 0;
    }
}

s32 StageMenu_IsAnyInputPressed(s32 button_mask) {
    s32 i;

    if (gMenu_OpenMainFrontend_Buffer_2[0] != 0U) {
        for (i = 0; i < 4; i++) {
            if (Stats_GetCounterC(i, button_mask) != 0) {
                return 1;
            }
        }
        return 0;
    }
    return (Stats_GetCounterC((s32)gStageMenu_Tick_Buffer[0], button_mask) != 0) ? 1 : 0;
}

s32 StageMenu_IsAnyInputHeld(s32 button_mask) {
    s32 i;

    if (gMenu_OpenMainFrontend_Buffer_2[0] != 0U) {
        for (i = 0; i < 4; i++) {
            if (Stats_GetCounterA(i, button_mask) != 0) {
                return 1;
            }
        }
        return 0;
    }
    return (Stats_GetCounterA((s32)gStageMenu_Tick_Buffer[0], button_mask) != 0) ? 1 : 0;
}

void TwineStagePlayer_TriggerAction(u16 action_id) {
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPromptDef *prompts = StageActors_GetPromptDefs();
    StageMenuPromptDef *def;

    if (actor == NULL) {
        return;
    }
    if (action_id == 4U) {
        gTwineStagePlayer_TriggerAction_State = (gVideo_ClearFramebuffers_Flag != 0) ? 3U : 5U;
    }
    def = &prompts[action_id];
    actor->state_code = (s16)def->next_state_id;
    actor->duration_ticks = 0x78;
    StageMenu_RebuildOverlayPrompt(&prompts[actor->state_code]);
}

void StageMenu_EnterIdleState(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();

    StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
    StageMenuOverlay_SetAlphaByte(ctrl->cursor_overlay, 0U);
    Input_SetControllerMask(0, 1);
    Input_SetControllerMask(1, 1);
    Input_SetControllerMask(2, 1);
    Input_SetControllerMask(3, 1);
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
}

void StageMenu_EnterConfirmState(void) {
    StageActorObject *actor = StageActors_GetMenuActor();

    Text_LoadLanguageBank(1);
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
}

void StageMenu_RunActivePageCallback(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();

    if ((ctrl != NULL) && (ctrl->current_entry != NULL) && (ctrl->current_entry->on_tick != NULL)) {
        ctrl->current_entry->on_tick();
    }
}

void StageMenu_ProcessSavePrompt(void) {
    StageActorObject *actor = StageActors_GetMenuActor();

    SaveData_RefreshSlotsAndState();
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
    if ((SaveData_GetStateCode() & 0xFFFF) != 0) {
        TwineStageActor_SetStateCodeWithBackup(actor, (u16)STAGE_MENU_STATE_MEMCARD_RESULT);
    }
}

void StageMenu_TickPromptHold(void) {
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPromptDef *prompts = StageActors_GetPromptDefs();

    StageMenu_UpdatePromptScale(actor->duration_ticks);
    if ((prompts[actor->state_code].mode_byte != 0U) &&
        (((StageMenu_IsAnyInputPressed(0x2A) & 0xFF) != 0) ||
         ((StageMenu_IsAnyInputPressed(0x23) & 0xFF) != 0))) {
        actor->duration_ticks = 0;
    }
    if (actor->duration_ticks > 0) {
        actor->duration_ticks--;
        return;
    }
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
}

void StageMenu_TransitionToSubmenu(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    u8 mode;

    if (ctrl->bg_actor == NULL) {
        if (gGame_MainLoopTick_Buffer_3[0] == 0U) {
            ctrl->bg_actor = (StageActorObject *)TitleMenuActor_Spawn((s16)gMenu_OpenMainFrontend_Buffer_1[0]);
        } else {
            ctrl->bg_actor = (StageActorObject *)PauseOverlayActor_Spawn((s16)gMenu_OpenMainFrontend_Buffer_1[0]);
        }
    }
    StageMenu_ResetAudioAndFlags();
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
    if (ctrl->current_page == NULL) {
        mode = gTitleMenuActor_Spawn_Buffer[0];
        switch ((StageMenuSubmenuEntryMode)mode) {
        case STAGE_SUBMENU_ENTRY_MAIN_DIRECT:
            ctrl->page_table = StageActors_GetAltMenuPageTable();
            Stats_SetWeaponUsedFlag(0, 0x2A);
            Stats_SetWeaponUsedFlag(0, 0x24);
            Stats_SetWeaponUsedFlag(0, 0x23);
            StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 0x26U, 0x24);
            TwineStageActor_SetStateCode(ctrl->bg_actor, 9);
            ctrl->scroll_anim_step = 0U;
            StageMenu_SetActivePage(STAGE_MAIN_PAGE_01,
                (s32)((u32)gMenu_OpenMainFrontend_State_5 & ~0xFFU),
                (u16)STAGE_MENU_STATE_PAK_CHECK);
            StageMenu_ClearAlphaAndFocus();
            return;
        case STAGE_SUBMENU_ENTRY_DEFAULT:
            mode = 1U;
            /* fallthrough */
        default:
            StageMenu_SetActivePage((u16)mode,
                (s32)((u32)gMenu_OpenMainFrontend_State_5 & ~0xFFU),
                (u16)actor->state_code);
            break;
        }
    }
}

void StageMenu_TickFadeInTransition(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();

    if ((StageActor_GetStateCodeOrDefault(ctrl->bg_actor) & 0xFFFFU) == 4U) {
        if ((StageMenu_FadeInAlpha(0x10) & 0xFF) != 0) {
            TwineStagePlayer_TriggerAction((u16)actor->state_code);
        }
        ctrl = StageActors_GetMenuController();
        if ((ctrl != NULL) && (ctrl->current_page != NULL) && (ctrl->current_page->on_tick != NULL)) {
            ctrl->current_page->on_tick();
        }
    }
}

void StageMenu_TickOverlayInput(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();

    if (ctrl == NULL) {
        return;
    }
    ctrl->selection_changed = 0U;
    if ((gGame_MainLoopTick_Buffer_3[0] != 0U) && (gGame_MainLoopTick_Buffer_1[0] == 0U)) {
        if ((StageMenu_IsAnyInputPressed(0x23) & 0xFF) != 0) {
            ctrl->confirm_toggled = 1U;
            if (ctrl->current_entry != NULL) {
                ctrl->current_entry = StageActors_LookupEntryAsMenuEntry(
                    StageLookup_FindEntry(ctrl->page_table, 0x0E));
            }
        }
    }
    if ((ctrl->current_entry != NULL) && (ctrl->current_entry->on_tick != NULL)) {
        ctrl->current_entry->on_tick();
    }
    ctrl = StageActors_GetMenuController();
    if ((ctrl != NULL) && (ctrl->current_page != NULL) && (ctrl->current_page->on_tick != NULL)) {
        ctrl->current_page->on_tick();
    }
}

void StageMenu_TickFadeOutTransition(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    u32 bg_state;

    gAnim_InitSystem_Flag = 0;
    bg_state = StageActor_GetStateCodeOrDefault(ctrl->bg_actor) & 0xFFFFU;
    if ((bg_state != 1U) && (bg_state != 2U)) {
        TwineStageActor_SetStateCode(ctrl->bg_actor, 3);
    }
    ctrl->input_step_ready = 0;
    if ((ctrl->current_page != NULL) && (ctrl->current_page->on_tick != NULL)) {
        ctrl->current_page->on_tick();
    }
    if (((StageMenu_FadeOutAlpha(0x20) & 0xFF) != 0) &&
        ((StageActor_GetStateCodeOrDefault(ctrl->bg_actor) & 0xFFFFU) == 2U)) {
        TwineStagePlayer_TriggerAction((u16)actor->state_code);
    }
}

void StageMenu_ExitToGameplay(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();

    if ((ctrl != NULL) && (ctrl->current_entry != NULL) && (ctrl->current_entry->on_tick != NULL)) {
        ctrl->current_entry->on_tick();
    }
    StageMenu_ShutdownSession();
    StageMenu_ConfigureViewportAndFlags(0, 0, NULL, NULL);
    ctrl = StageActors_GetMenuController();
    if (ctrl != NULL) {
        ctrl->current_entry = NULL;
        ctrl->current_page = NULL;
    }
    actor = StageActors_GetMenuActor();
    if (actor != NULL) {
        actor->state_flags |= 1U;
    }
    StageActors_SetMenuActor(NULL);
    StageActors_SetMenuController(NULL);
    Player_ClearAllRenderFlags();
    Rumble_UpdateTimers();
}

void StageMenu_EnterPauseMode(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageCameraView *cam0 = StageActors_GetCameraSlot0();

    if (cam0 != NULL) {
        cam0->scale_12C = 1.0f;
    }
    gMenu_OpenMainFrontend_Buffer_2[0] = 0U;
    MenuPreview_InitCamera();
    if (gStageMenu_BootConfig == 0) {
        ctrl->page_table = StageActors_GetPauseSpPageTable();
    } else {
        ctrl->page_table = StageActors_GetPauseMpPageTable();
    }
    StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
    Input_SetControllerMask(0, 1);
    Input_SetControllerMask(1, 1);
    Input_SetControllerMask(2, 1);
    Input_SetControllerMask(3, 1);
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
}

void StageMenu_EnterBriefingMode(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageCameraView *cam0 = StageActors_GetCameraSlot0();

    if (cam0 != NULL) {
        cam0->scale_12C = 1.0f;
    }
    Music_StopCurrentTrack();
    StageMenu_RebuildOverlayPrompt(StageActors_GetBriefingPromptDef());
    StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
    Input_SetControllerMask(0, 1);
    Input_SetControllerMask(1, 1);
    Input_SetControllerMask(2, 1);
    Input_SetControllerMask(3, 1);
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
}
