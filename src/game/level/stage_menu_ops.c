/* Modular unit level/stage_menu_ops: StageMenu_TickActivePage, StageMenu_TickPageAction, StageMenu_TickControllerPakCheck and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void StageMenu_TickActivePage(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPageDef *pending_page;

    if ((StageMenu_FadeOutAlpha(0x2D) & 0xFF) == 0) {
        ctrl->input_step_ready = 0;
        if ((ctrl != NULL) && (ctrl->current_page != NULL) && (ctrl->current_page->on_tick != NULL)) {
            ctrl->current_page->on_tick();
        }
        return;
    }
    if ((ctrl->current_page != NULL) && (ctrl->current_entry != NULL)) {
        StageActors_RestoreEntryNavTargets(ctrl->current_entry);
    }
    pending_page = StageActors_GetPendingMenuPage();
    StageMenu_RebuildPageElements(StageActors_CastPageToSlots(pending_page),
        (s32)((u32)gStageMenu_SetActivePage_State_2 & ~0xFFU));
    if (pending_page != NULL) {
        if (pending_page->default_entry_idx <= pending_page->entry_count) {
            ctrl->cur_entry_idx = pending_page->default_entry_idx;
        } else {
            ctrl->cur_entry_idx = 0U;
        }
        ctrl->current_entry = &pending_page->entries[ctrl->cur_entry_idx];
        StageMenu_DispatchSelection(0x101, 0xFFU, NULL, NULL);
        if (pending_page->on_tick != NULL) {
            pending_page->on_tick();
        }
        ctrl->prev_entry_idx = ctrl->cur_entry_idx;
        StageMenu_UpdateCursorOverlay(ctrl->cursor_overlay, ctrl->current_entry);
    } else {
        StageMenu_ClearAlphaAndFocus();
    }
    actor->state_code = (s16)STAGE_MENU_STATE_TICK_PAGE_ACTION;
}

void StageMenu_TickPageAction(void) {
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPageDef *pending_page = StageActors_GetPendingMenuPage();

    if (gStageMenu_TickPageAction_Flag != 0U) {
        if ((pending_page != NULL) && (pending_page->on_tick != NULL)) {
            pending_page->on_tick();
        }
        if ((StageMenu_FadeInAlpha(0x2D) & 0xFF) == 0) {
            return;
        }
    }
    actor->state_code = (s16)gStageMenu_SetActivePage_State_1;
}

void StageMenu_TickControllerPakCheck(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPageDef *page = ctrl->current_page;
    StageMenuEntry *entry;
    StageMenuOverlayNode *overlay;
    s32 i;
    s32 delta_y;
    s32 fade_val;
    s32 alpha;

    StageActor_SetPrimaryOverlayAlpha(ctrl->bg_actor, 0x80);
    if ((StageMenu_IsAnyInputPressed(0x24) & 0xFF) != 0) {
        StageActor_SetPrimaryOverlayAlpha(ctrl->bg_actor, 0xFF);
        ctrl->page_table = StageActors_GetMainMenuPageTable();
        StageMenu_SetActivePage(STAGE_MAIN_PAGE_01, gMenu_OpenMainFrontend_State_5, STAGE_MENU_STATE_OVERLAY_INPUT);
        TwineStageActor_SetStateCode(ctrl->bg_actor, 4);
        StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
        if (ctrl->cursor_overlay != NULL) {
            ctrl->cursor_overlay->width = 0U;
        }
        return;
    }

    if (ctrl->cursor_overlay != NULL) {
        ctrl->cursor_overlay->color_rgba = gPakMenu_DrawFileSlotRow_State_2 | 0xFF;
        ctrl->cursor_overlay->coord_y = (s16)ctrl->scroll_anim_step;
        ctrl->cursor_overlay->coord_x = 0U;
        ctrl->cursor_overlay->width = 0x140U;
        StageMenuOverlay_SetHeightByte(ctrl->cursor_overlay, 0x16U);
        ctrl->cursor_overlay->text_flags = 2U;
    }
    if (ctrl->scroll_anim_step < 0xFAU) {
        for (i = 0; i < (s32)page->entry_count; i++) {
            entry = &page->entries[i];
            overlay = entry->overlay;
            if (overlay != NULL) {
                delta_y = (s16)(ctrl->scroll_anim_step - entry->pos_y);
                alpha = 0xFF;
                if (delta_y < 0) {
                    fade_val = delta_y * -0x16;
                    if (fade_val >= 0) {
                        alpha = (fade_val >= 0x100) ? 0 : (0xFF - fade_val);
                    }
                }
                overlay->color_rgba = (s32)(((u32)gMenu_SetupTwoColumnRow_State & ~0xFFU) | (u32)(alpha & 0xFFFF));
            }
        }
        ctrl->scroll_anim_step += 6U;
        actor->duration_ticks = 0x96;
        return;
    }
    if (actor->duration_ticks == 0) {
        TwineStageActor_SetStateCodeWithBackup(actor, STAGE_MENU_STATE_MAIN_MENU_INPUT);
        ctrl->scroll_anim_step = 0U;
        return;
    }
    actor->duration_ticks--;
}

void StageMenu_TickMainMenuInput(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuPageDef *page = ctrl->current_page;
    StageMenuEntry *entry;
    StageMenuOverlayNode *overlay;
    s32 i;
    s32 delta_y;
    s32 fade_val;
    s32 alpha;

    if ((StageMenu_IsAnyInputPressed(0x24) & 0xFF) != 0) {
        StageActor_SetPrimaryOverlayAlpha(ctrl->bg_actor, 0xFF);
        ctrl->page_table = StageActors_GetMainMenuPageTable();
        StageMenu_SetActivePage(STAGE_MAIN_PAGE_01, gMenu_OpenMainFrontend_State_5, STAGE_MENU_STATE_OVERLAY_INPUT);
        TwineStageActor_SetStateCode(ctrl->bg_actor, 4);
        StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
        if (ctrl->cursor_overlay != NULL) {
            ctrl->cursor_overlay->width = 0U;
        }
        return;
    }

    if (ctrl->cursor_overlay != NULL) {
        ctrl->cursor_overlay->color_rgba = gPakMenu_DrawFileSlotRow_State_2 | 0xFF;
        ctrl->cursor_overlay->coord_y = (s16)ctrl->scroll_anim_step;
        ctrl->cursor_overlay->coord_x = 0U;
        ctrl->cursor_overlay->width = 0x140U;
        StageMenuOverlay_SetHeightByte(ctrl->cursor_overlay, 0x16U);
        ctrl->cursor_overlay->text_flags = 2U;
    }
    if (actor->duration_ticks == 0) {
        for (i = 0; i < (s32)page->entry_count; i++) {
            entry = &page->entries[i];
            overlay = entry->overlay;
            if (overlay != NULL) {
                delta_y = (s16)(ctrl->scroll_anim_step - entry->pos_y);
                alpha = 0;
                if (delta_y <= 0) {
                    fade_val = delta_y * -14;
                    if (fade_val < 0) {
                        alpha = 0;
                    } else if (fade_val >= 0x100) {
                        alpha = 0xFF;
                    } else {
                        alpha = fade_val;
                    }
                }
                overlay->color_rgba = (s32)(((u32)gMenu_SetupTwoColumnRow_State & ~0xFFU) | (u32)(alpha & 0xFFFF));
            }
        }
        ctrl->scroll_anim_step += 6U;
        if (ctrl->scroll_anim_step >= 0xF6U) {
            if (ctrl->current_page_id == (u16)STAGE_MAIN_PAGE_RETURN_TITLE) {
                actor->duration_ticks = 0x4B;
            } else {
                actor->duration_ticks = 1;
            }
        }
    }
    if ((ctrl->scroll_anim_step >= 0xF6U) && (actor->duration_ticks > 0)) {
        actor->duration_ticks--;
        if (actor->duration_ticks <= 0) {
            switch ((StageMenuMainPageIndex)ctrl->current_page_id) {
            case STAGE_MAIN_PAGE_01:
            case STAGE_MAIN_PAGE_02:
            case STAGE_MAIN_PAGE_03:
            case STAGE_MAIN_PAGE_04:
            case STAGE_MAIN_PAGE_05:
            case STAGE_MAIN_PAGE_06:
            case STAGE_MAIN_PAGE_07:
            case STAGE_MAIN_PAGE_08:
            case STAGE_MAIN_PAGE_09:
            case STAGE_MAIN_PAGE_10:
            case STAGE_MAIN_PAGE_11:
            case STAGE_MAIN_PAGE_12:
            case STAGE_MAIN_PAGE_13:
            case STAGE_MAIN_PAGE_14:
            case STAGE_MAIN_PAGE_15:
                StageMenu_SetActivePage((u16)(ctrl->current_page_id + 1U),
                    (s32)((u32)gMenu_OpenMainFrontend_State_5 & 0xFFFFFF00U),
                    STAGE_MENU_STATE_MAIN_MENU_INPUT);
                break;
            case STAGE_MAIN_PAGE_RETURN_TITLE:
                StageActor_SetPrimaryOverlayAlpha(ctrl->bg_actor, 0xFF);
                ctrl->page_table = StageActors_GetMainMenuPageTable();
                StageMenu_SetActivePage(STAGE_MAIN_PAGE_01, gMenu_OpenMainFrontend_State_5, STAGE_MENU_STATE_OVERLAY_INPUT);
                TwineStageActor_SetStateCode(ctrl->bg_actor, 4);
                StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 3U, 0x2A);
                if (ctrl->cursor_overlay != NULL) {
                    ctrl->cursor_overlay->width = 0U;
                }
                break;
            default:
                break;
            }
            StageMenu_ClearAlphaAndFocus();
            ctrl->scroll_anim_step = 0U;
        }
    }
}

void StageMenu_HandleMemoryCardResult(void) {
    u16 status = (u16)PakMenu_UpdateVirtualKeyboard(StageActors_GetVirtualKeyboardTable(), SaveData_GetStateCode());

    if ((status != 0x80U) && (status == 0xFFU)) {
        TwineStageActor_SetStateCodeWithBackup(StageActors_GetMenuActor(), gStageMenu_HandleMemoryCardResult_Ptr);
    }
}

void StageMenu_HandleCancelInput(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuEntry *entry;
    StageMenuPageDef *page;

    if (((StageMenu_IsAnyInputPressed(0x23) & 0xFF) != 0) ||
        ((StageMenu_IsAnyInputPressed(0x24) & 0xFF) != 0)) {
        StageMenu_ClearAlphaAndFocus();
        StageMenu_SetActivePage(0, 0, STAGE_MENU_STATE_POLL_SAVE);
        return;
    }
    ctrl->selection_changed = 0U;
    if (ctrl != NULL) {
        entry = ctrl->current_entry;
        if ((entry->on_tick != NULL) && ((entry->style_flags & 0x80U) != 0U)) {
            entry->on_tick();
        }
        ctrl = StageActors_GetMenuController();
        if (ctrl != NULL) {
            page = ctrl->current_page;
            if ((page != NULL) && (page->on_tick != NULL)) {
                page->on_tick();
            }
        }
    }
}

void StageMenu_PollSaveStatus(void) {
    StageActorObject *actor = StageActors_GetMenuActor();

    SaveData_RefreshSlotsAndState();
    TwineStagePlayer_TriggerAction((u16)actor->state_code);
    SaveData_IsPakReady();
    if (SaveData_GetStateCode() == 0x30) {
        TwineStageActor_SetStateCodeWithBackup(actor, STAGE_MENU_STATE_MEMCARD_RESULT);
        return;
    }
    gPak_ScanDirectory_Flag_2 = 0;
}

void StageMenu_ClearHintFlagIfDone(void *overlay_ptr) {
    StageMenuOverlayNode *overlay = (StageMenuOverlayNode *)overlay_ptr;
    u8 alpha;

    if (overlay == NULL) {
        return;
    }
    alpha = StageMenuOverlay_GetAlphaByte(overlay);
    if (gStageMenu_ResetGlobalState_Buffer_2[0] != 0U) {
        if (alpha < 0x81U) {
            gStageMenu_ResetGlobalState_Buffer_2[0] = 0U;
            return;
        }
        overlay->color_rgba -= 9;
        return;
    }
    if (alpha < 0xC0U) {
        overlay->color_rgba += 9;
        return;
    }
    gStageMenu_ResetGlobalState_Buffer_2[0] = 1U;
}

void StageMenu_HandleNavigationInput(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();
    StageMenuEntry *entry;
    u8 *val_u8;
    f32 *val_f32;
    s32 *val_s32;
    u16 style_flags;

    if ((actor == NULL) ||
        (actor->state_code == STAGE_MENU_STATE_FADE_OUT) ||
        (actor->state_code == STAGE_MENU_STATE_EXIT_GAMEPLAY)) {
        return;
    }

    StageMenu_UpdateCursorOverlay(ctrl->cursor_overlay, ctrl->current_entry);
    ctrl->value_changed = 0;
    ctrl->confirm_toggled = 0U;
    StageMenu_ClearHintFlagIfDone(ctrl->cursor_overlay);
    StageMenu_PollDirectionalInput(&ctrl->active_dir_button, &ctrl->repeat_delay, &ctrl->input_step_ready);

    actor = StageActors_GetMenuActor();
    if ((actor == NULL) ||
        (actor->state_code == STAGE_MENU_STATE_CONFIRM) ||
        (actor->state_code == STAGE_MENU_STATE_OVERLAY_INPUT) ||
        (actor->state_code == STAGE_MENU_STATE_HANDLE_CANCEL)) {
        if ((StageMenu_IsAnyInputPressed(0x24) & 0xFF) != 0) {
            if (ctrl->current_page->parent_page_id != 0U) {
                ctrl->confirm_toggled = 0U;
                Sfx_PlayUiSound(0xED);
                StageMenu_SetActivePage(ctrl->current_page->parent_page_id,
                    gMenu_OpenMainFrontend_State_5,
                    (u16)actor->state_code);
            }
            return;
        }
        if (ctrl->selection_changed != 0U) {
            return;
        }
        if ((StageMenu_IsAnyInputPressed(0x2A) & 0xFF) != 0) {
            ctrl->confirm_toggled ^= 1U;
            if ((ctrl->current_entry->layout_flags & 0x10U) != 0U) {
                Sfx_PlayUiSound((ctrl->confirm_toggled == 0U) ? 0xE9 : 0xE8);
            }
            if (ctrl->confirm_toggled != 0U) {
                return;
            }
        }
        entry = ctrl->current_entry;
        if (entry->value_ptr != NULL) {
            style_flags = entry->style_flags;
            if ((style_flags & 0x800U) != 0U) {
                val_u8 = StageActors_GetOverlaySlotValueU8(entry);
                gStageMenu_HandleNavigationInput_State_1 = *val_u8;
            } else if ((style_flags & 0x1000U) != 0U) {
                val_f32 = StageActors_GetOverlaySlotValueF32(entry);
                gStageMenu_HandleNavigationInput_Value = *val_f32;
            } else {
                val_s32 = StageActors_GetOverlaySlotValueS32(entry);
                gStageMenu_HandleNavigationInput_State_2 = *val_s32;
            }
        }
        if (((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
            StageMenu_DispatchSelection(0x100, 2U, NULL, NULL);
        }
        if (((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
            StageMenu_DispatchSelection(0x100, 3U, NULL, NULL);
        }
        entry = ctrl->current_entry;
        if ((entry->layout_flags & 0x10U) != 0U) {
            if (((StageMenu_IsAnyInputHeld(0x20) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
                StageMenu_DispatchSelection(0x100, 0U, NULL, NULL);
            }
            if (((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
                StageMenu_DispatchSelection(0x100, 1U, NULL, NULL);
            }
        } else if ((ctrl->selection_changed == 0U) && (entry->value_ptr != NULL)) {
            if (((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
                style_flags = ctrl->current_entry->style_flags;
                if ((style_flags & 0x800U) != 0U) {
                    StageMenu_DrawOptionValue(1);
                } else if ((style_flags & 0x1000U) != 0U) {
                    StageMenu_DrawIndexedOptionLabel(1);
                } else {
                    StageMenu_DrawSignedOptionValue(1);
                }
            }
            if (((StageMenu_IsAnyInputHeld(0x20) & 0xFF) != 0) && (ctrl->input_step_ready != 0)) {
                style_flags = ctrl->current_entry->style_flags;
                if ((style_flags & 0x800U) != 0U) {
                    StageMenu_DrawOptionValue(-1);
                    return;
                }
                if ((style_flags & 0x1000U) != 0U) {
                    StageMenu_DrawIndexedOptionLabel(-1);
                    return;
                }
                StageMenu_DrawSignedOptionValue(-1);
            }
        }
    }
}

void StageMenu_StepPageForward(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageActorObject *actor = StageActors_GetMenuActor();

    if (ctrl->confirm_toggled != 0U) {
        Sfx_PlayUiSound(0xE8);
        StageMenu_SetActivePage((u16)(ctrl->current_page_id + 1U),
            gMenu_OpenMainFrontend_State_5,
            (u16)actor->state_code);
    }
}

void StageMenu_StepSelection(void) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuPageDef *page = ctrl->current_page;
    StageActorObject *actor = StageActors_GetMenuActor();

    if ((ctrl->confirm_toggled != 0U) && (page != NULL)) {
        if (page->parent_page_id != 0U) {
            Sfx_PlayUiSound(0xED);
            StageMenu_SetActivePage(page->parent_page_id,
                gMenu_OpenMainFrontend_State_5,
                (u16)actor->state_code);
            return;
        }
        StageMenu_SetActivePage(0, 0, STAGE_MENU_STATE_FADE_OUT);
    }
}

void StageMenu_AdvanceItemIfChanged(s8 *unused_ptr) {
    StageMenuController *ctrl = StageActors_GetMenuController();

    (void)unused_ptr;
    if (ctrl->confirm_toggled != 0U) {
        StageMenu_DispatchSelection(0x100, 1U, NULL, NULL);
    }
}

void StageMenu_DrawOptionValue(s32 delta) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuEntry *entry = ctrl->current_entry;
    u8 *val_ptr = StageActors_GetOverlaySlotValueU8(entry);
    StageMenuEntry *label_entry = &ctrl->current_page->entries[ctrl->cur_entry_idx + 1U];
    u32 max_val;
    u32 min_val;
    s16 next_val;
    const char *fmt;
    s32 fmt_val;

    if ((entry->style_flags & 0x400U) != 0U) {
        max_val = entry->param_14 & 0xFFFFU;
        min_val = entry->param_14 >> 16;
    } else {
        max_val = 1U;
        min_val = 0U;
    }
    Sfx_PlayUiSound(0xE8);
    next_val = (s16)((s32)*val_ptr + delta);
    if ((s32)max_val < (s32)next_val) {
        next_val = (s16)min_val;
    } else if ((s32)next_val < (s32)min_val) {
        next_val = (s16)max_val;
    }
    ctrl->value_changed = (*val_ptr != (u8)next_val) ? 1 : 0;
    *val_ptr = (u8)next_val;
    if (label_entry->overlay->text_ptr != NULL) {
        if ((entry->style_flags & 0x400U) != 0U) {
            fmt = kStr_d_2CB8;
            fmt_val = (s32)next_val;
        } else {
            fmt = kStr_s_2AF0;
            fmt_val = (s32)(uintptr_t)(Text_GetStringPtr((next_val != 0) ? 9 : 10, NULL));
        }
        StageMenu_FormatEntryText(label_entry, StageActors_ConstStrPtr(fmt), fmt_val, 0);
    }
}

void StageMenu_DrawSignedOptionValue(s16 delta) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuEntry *entry = ctrl->current_entry;
    s32 *val_ptr = StageActors_GetOverlaySlotValueS32(entry);
    StageMenuEntry *label_entry = &ctrl->current_page->entries[ctrl->cur_entry_idx + 1U];
    u32 max_val;
    u32 min_val;
    s32 next_val;
    const char *fmt;
    s32 fmt_val;

    if ((entry->style_flags & 0x400U) != 0U) {
        max_val = entry->param_14 & 0xFFFFU;
        min_val = entry->param_14 >> 16;
    } else {
        max_val = 1U;
        min_val = 0U;
    }
    Sfx_PlayUiSound(0xE8);
    next_val = *val_ptr + (s32)delta;
    if ((s32)max_val < next_val) {
        next_val = (s32)min_val;
    } else if (next_val < (s32)min_val) {
        next_val = (s32)max_val;
    }
    ctrl->value_changed = (*val_ptr != next_val) ? 1 : 0;
    *val_ptr = next_val;
    if (label_entry->overlay->text_ptr != NULL) {
        if ((entry->style_flags & 0x400U) != 0U) {
            fmt = kStr_d_2CB8;
            fmt_val = (s32)(s16)next_val;
        } else {
            fmt = kStr_s_2AF0;
            fmt_val = (s32)(uintptr_t)(Text_GetStringPtr((next_val != 0) ? 9 : 10, NULL));
        }
        StageMenu_FormatEntryText(label_entry, StageActors_ConstStrPtr(fmt), fmt_val, 0);
    }
}

void StageMenu_DrawIndexedOptionLabel(s16 delta) {
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuEntry *entry = ctrl->current_entry;
    f32 *val_ptr = StageActors_GetOverlaySlotValueF32(entry);
    StageMenuEntry *label_entry = &ctrl->current_page->entries[ctrl->cur_entry_idx + 1U];
    f32 max_val;
    f32 min_val;
    s32 next_val;
    f32 next_f32;
    const char *fmt;
    s32 fmt_val;

    if ((entry->style_flags & 0x400U) != 0U) {
        max_val = (f32)(entry->param_14 & 0xFFFFU);
        min_val = (f32)(entry->param_14 >> 16);
    } else {
        max_val = 1.0f;
        min_val = 0.0f;
    }
    Sfx_PlayUiSound(0xE8);
    next_val = (s32)*val_ptr + (s32)delta;
    if (max_val < (f32)next_val) {
        next_val = (s32)min_val;
    } else if ((f32)next_val < min_val) {
        next_val = (s32)max_val;
    }
    next_f32 = (f32)next_val;
    ctrl->value_changed = (*val_ptr != next_f32) ? 1 : 0;
    *val_ptr = next_f32;
    if (label_entry->overlay->text_ptr != NULL) {
        if ((entry->style_flags & 0x400U) != 0U) {
            fmt = kStr_d_2CB8;
            fmt_val = (s32)(s16)next_val;
        } else {
            fmt = kStr_s_2AF0;
            fmt_val = (s32)(uintptr_t)(Text_GetStringPtr((next_val != 0) ? 9 : 10, NULL));
        }
        StageMenu_FormatEntryText(label_entry, StageActors_ConstStrPtr(fmt), fmt_val, 0);
    }
}

void StageMenu_PollDirectionalInput(u16 *out_button, u8 *out_repeat_delay, s8 *out_dir) {
    if ((StageMenu_IsAnyInputHeld((s32)*out_button) & 0xFF) == 0) {
        *out_repeat_delay = 8U;
        if ((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) != 0) {
            *out_button = 0x1EU;
        } else if ((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) != 0) {
            *out_button = 0x1FU;
        } else if ((StageMenu_IsAnyInputHeld(0x20) & 0xFF) != 0) {
            *out_button = 0x20U;
        } else if ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) {
            *out_button = 0x21U;
        } else if ((StageMenu_IsAnyInputHeld(0x25) & 0xFF) != 0) {
            *out_button = 0x25U;
        } else if ((StageMenu_IsAnyInputHeld(0x26) & 0xFF) != 0) {
            *out_button = 0x26U;
        } else {
            *out_button = 0x1DU;
        }
        *out_dir = (*out_button != 0x1DU) ? 1 : 0;
        return;
    }
    if (*out_repeat_delay == 0U) {
        *out_dir = 1;
        *out_repeat_delay = 2U;
        return;
    }
    *out_repeat_delay = (u8)(*out_repeat_delay - 1U);
    *out_dir = 0;
}

s32 StageMenu_PopulateOptionList(void *menu_ctx_ptr, s32 filter_mode, s32 lookup_mode) {
    IndexedContainer *container = (IndexedContainer *)menu_ctx_ptr;
    StageMenuController *ctrl = StageActors_GetMenuController();
    StageMenuEntry *prev_entry;
    StageMenuEntry *next_entry;
    StageMenuEntry *thumb_entry;
    StageMenuOverlayNode *overlay;
    s32 prev_held;
    s32 next_held;
    s32 dir_sfx;
    s32 bar_color;
    u8 clamped_alpha;
    u8 cur_sel;
    f32 bar_h_f;
    u8 bar_h;
    s32 bar_y;

    if (container == NULL) {
        return 0;
    }
    cur_sel = container->selected_idx;
    if ((lookup_mode & 0xFF) == 0) {
        next_entry = (StageMenuEntry *)StageLookup_FindEntry(ctrl->current_page, 0xAC);
        prev_entry = (StageMenuEntry *)StageLookup_FindEntry(ctrl->current_page, 0xAB);
        thumb_entry = (StageMenuEntry *)StageLookup_FindEntry(ctrl->current_page, 4);
    } else {
        next_entry = (StageMenuEntry *)StageLookup_FindEntryByIndex(ctrl->current_page, 0xAC, 2);
        prev_entry = (StageMenuEntry *)StageLookup_FindEntryByIndex(ctrl->current_page, 0xAB, 2);
        thumb_entry = (StageMenuEntry *)StageLookup_FindEntryByIndex(ctrl->current_page, 4, 2);
    }

    switch ((StageMenuOptionFilterMode)(filter_mode & 0xFF)) {
    case STAGE_OPT_FILTER_LR_TRIGGERS:
        prev_held = StageMenu_IsAnyInputHeld(0x25) & 0xFF;
        next_held = StageMenu_IsAnyInputHeld(0x26) & 0xFF;
        break;
    case STAGE_OPT_FILTER_DPAD_UPDOWN:
        prev_held = StageMenu_IsAnyInputHeld(0x1E) & 0xFF;
        next_held = StageMenu_IsAnyInputHeld(0x1F) & 0xFF;
        break;
    default:
        prev_held = (StageMenu_IsAnyInputHeld(0x25) | StageMenu_IsAnyInputHeld(0x1E)) & 0xFF;
        next_held = (StageMenu_IsAnyInputHeld(0x26) | StageMenu_IsAnyInputHeld(0x1F)) & 0xFF;
        break;
    }

    if ((prev_entry == NULL) || (next_entry == NULL)) {
        return 0;
    }
    if ((prev_held != 0) && (ctrl->input_step_ready != 0)) {
        dir_sfx = ((IndexedContainer_IsAtStart(container) & 0xFF) != 0) ? 0xEC : 0xEB;
        Sfx_PlayUiSound(dir_sfx);
        prev_entry->overlay->color_rgba = (s32)(((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | ctrl->master_alpha);
        if (container->wrap_or_mode == 0U) {
            IndexedContainer_StepPrevTwo(container);
        } else {
            IndexedContainer_StepPrev(container);
        }
    } else if ((next_held != 0) && (ctrl->input_step_ready != 0)) {
        dir_sfx = ((IndexedContainer_IsAtEnd(container) & 0xFF) != 0) ? 0xEC : 0xEB;
        Sfx_PlayUiSound(dir_sfx);
        next_entry->overlay->color_rgba = (s32)(((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | ctrl->master_alpha);
        if (container->wrap_or_mode == 0U) {
            IndexedContainer_StepNextTwo(container);
        } else {
            IndexedContainer_StepNext(container);
        }
    } else {
        bar_color = (next_entry->sprite_packed != 0x00390024U) ? gMenuPageGroup_Init_State : gMenu_SetupTwoColumnRow_State;
        clamped_alpha = (ctrl->master_alpha < 0xFFU) ? ctrl->master_alpha : 0xFFU;
        overlay = prev_entry->overlay;
        overlay->color_rgba = (s32)(((u32)bar_color & ~0xFFU) |
            (((IndexedContainer_IsAtStart(container) & 0xFF) != 0) ? (u32)clamped_alpha : StageMenuOverlay_GetAlphaByte(ctrl->cursor_overlay)));
        overlay = next_entry->overlay;
        overlay->color_rgba = (s32)(((u32)bar_color & ~0xFFU) |
            (((IndexedContainer_IsAtEnd(container) & 0xFF) != 0) ? (u32)clamped_alpha : StageMenuOverlay_GetAlphaByte(ctrl->cursor_overlay)));
    }

    if ((thumb_entry != NULL) && (thumb_entry->overlay != NULL)) {
        overlay = thumb_entry->overlay;
        bar_h_f = container->scroll_scale * (f32)thumb_entry->param_14;
        bar_h = (u8)((u32)bar_h_f + 1U);
        StageMenuOverlay_SetHeightByte(overlay, bar_h);
        if (thumb_entry->param_14 < (u32)StageMenuOverlay_GetHeightByte(overlay)) {
            StageMenuOverlay_SetHeightByte(overlay, (u8)thumb_entry->param_14);
        }
        bar_y = (s32)(container->scroll_pos * (f32)thumb_entry->param_14);
        overlay->coord_y = (s16)(bar_y + (s32)thumb_entry->pos_y);
    }
    return (cur_sel != container->selected_idx) ? 1 : 0;
}

void StageMenu_UpdatePreviewScale(void *overlay_ptr) {
    StageMenuOverlayNode *overlay = (StageMenuOverlayNode *)overlay_ptr;
    u8 alpha;

    if (overlay == NULL) {
        return;
    }
    alpha = StageMenuOverlay_GetAlphaByte(overlay);
    if (gStageMenu_ResetGlobalState_Buffer_2[0] != 0U) {
        if (alpha < 0x81U) {
            gStageMenu_ResetGlobalState_Buffer_2[0] = 0U;
            return;
        }
        overlay->color_rgba -= 9;
        return;
    }
    if (alpha < 0xC0U) {
        overlay->color_rgba += 9;
        return;
    }
    gStageMenu_ResetGlobalState_Buffer_2[0] = 1U;
}

void TwineStageActor_SetStateCode(void *actor_ptr, s16 state_code) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    if (actor != NULL) {
        actor->state_code = state_code;
    }
}
