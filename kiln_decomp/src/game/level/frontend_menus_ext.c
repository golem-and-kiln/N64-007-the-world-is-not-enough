/* Modular unit level/frontend_menus_ext: Menu_OpenMultiplayerRulesList, Menu_OpenFrontendControlList, Menu_RenderCharacterPreview and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void Menu_OpenMultiplayerRulesList(void) {
    StageTableOverlayNode **rule_overlays = StageMenu_GetMpRuleOverlayTable();
    void *title_widget = StageLookup_FindEntry(&gMenu_OpenMultiplayerRulesList_Block_1, 0x4000);
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];
    s16 *char_sel = StageMenu_GetMpCharacterSelection();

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

    if (title_widget != NULL) {
        StageMpRuleLabelEntry *table = NULL;
        u32 count = 0U;
        u32 i;

        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x2DU, 0x46U, 0xDCU, 0x7FU);
        StageMenu_FormatEntryText(
            title_widget,
            StageMenu_StrArg(kStr_s_2A80),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)((u16)char_sel[slot_idx] | 0x7000U), NULL)),
            0
        );

        switch ((StageMpRulesCategory)gOvl_Difficulty[0]) {
            case STAGE_MP_RULES_BASIC:
                table = StageMenu_GetMpRulesBasicTable();
                count = 5U;
                break;
            case STAGE_MP_RULES_EXTENDED_A:
            case STAGE_MP_RULES_EXTENDED_B:
                table = StageMenu_GetMpRulesExtendedTable();
                count = 6U;
                break;
            default:
                break;
        }

        for (i = 0U; i < count; i++) {
            rule_overlays[i] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            if (rule_overlays[i] != NULL) {
                char *label_buf = Text_GetStringPtr((s32)((i + 0x4002U) & 0xFFFFU), NULL);

                label_buf[0] = 3;
                label_buf[1] = 0x6E;
                sprintf(&label_buf[2], kStr_s_2A80, Text_GetStringPtr((s32)table[i].text_id, NULL));
                OverlayElement_SetTextPtr(rule_overlays[i], (s32)(uintptr_t)(label_buf), 0x40);
                IndexedContainer_AddEntry(
                    &gMenu_OpenMultiplayerOptionsList_Block_2,
                    rule_overlays[i],
                    (s8)(i & 0xFFU),
                    (s8)(Font_GetOverlayElementTextWidth(rule_overlays[i]) & 0xFF)
                );
            }
        }
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetSelectedIndex(&gMenu_OpenMultiplayerOptionsList_Block_2, 0);
        IndexedContainer_SetScrollOffset(&gMenu_OpenMultiplayerOptionsList_Block_2, 1);
        IndexedContainer_RefreshScroll(&gMenu_OpenMultiplayerOptionsList_Block_2);
    }
}

void Menu_OpenFrontendControlList(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StageMenuWidget *ctrl_widget = TwineStageLookup_FindPayload(menu_ctx->current_page, 0x7EU);

    if (ctrl_widget != NULL) {
        u8 player_idx = gMenu_UpdateMissionSelect_Buffer[0];
        u8 ctrl_style = player_slots[player_idx].control_style;

        if (ctrl_style >= 8U) {
            ctrl_style = 7U;
        }
        ctrl_widget[-1].data_ptr = &player_slots[player_idx];
        StageMenu_FormatEntryText(ctrl_widget, StageMenu_StrArg(kStr_s_2A80), (s32)(uintptr_t)(Text_GetStringPtr((s32)ctrl_style + 0x96, NULL)), 0);
        if (gStageMenu_BootConfig != 0) {
            IndexedContainer_Init(
                &gMenu_BriefingContainer,
                &gMenu_OpenPauseRoot_Block_2,
                0x1A4U,
                4,
                0x21U,
                0xB4U,
                0x4FU,
                0xBU,
                1U,
                Menu_DrawControlDiagramRow,
                Menu_FreeRowPair
            );
        }
        Menu_OpenControllerLayout();
        if (gStageMenu_BootConfig != 0) {
            IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, (s16)gMenu_UpdateMissionSelect_Buffer[0]);
            IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
        }
    }
}

void Menu_RenderCharacterPreview(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageCameraSlot *cam_slot = StageMenu_GetPrimaryCameraSlot();
    StageIndexedContainerView *container_view = StageMenu_GetOptionContainerView();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    StageMpCharacterEntry *char_table = StageMenu_GetMpCharacterTable();
    StageWeaponPreviewEntry *weapon_table = StageMenu_GetWeaponPreviewTable();
    StageMenuListRow *selected_row;
    s32 model_id = -1;
    s16 anim_id = -1;
    StageMenuActor *actor;

    if ((gMenuPreview_InitCamera_Buffer[0] == 0U) || (cam_slot == NULL)) {
        return;
    }

    selected_row = StageMenu_GetRowFromEntry(IndexedContainer_GetEntry(container_view, container_view->selected_index));
    if (selected_row != NULL) {
        if ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State == STAGE_MP_LIST_WEAPON_SET) {
            model_id = (s32)weapon_table[selected_row->item_id].character_id;
            anim_id = 1;
        } else {
            u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];
            if (players[slot_idx] == NULL) {
                return;
            }
            model_id = (s32)char_table[selected_row->item_id].preview_model;
            anim_id = char_table[selected_row->item_id].preview_anim;
        }
    }

    actor = StageMenu_GetPreviewActor();
    if (actor == NULL) {
        gAnim_InitSystem_Flag = 1;
        actor = Actor_AllocAndInsertHead(0, 0, 0);
        StageMenu_SetPreviewActor(actor);
        if (actor == NULL) {
            return;
        }
        Anim_InitActorRig(actor, Anim_FindDefaultCharacterIndex(), 2, 0);
        if (StageMenu_GetPreviewActor() == NULL) {
            return;
        }
    }

    if ((model_id < 0) || (anim_id < 0)) {
        ListNode_Unlink(actor);
        return;
    }

    if ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State == STAGE_MP_LIST_CHARACTER) {
        ModelAsset_AttachToActor(actor, model_id, (s32)anim_id);
        actor->pos.x = 0.14f;
        actor->pos.y = -0.0315f;
        actor->rot.x = 170.66667f;
        actor->rot.y = -113.77778f;
        actor->rot.z = -1877.3334f;
        actor->flags &= ~0x400U;
        actor->pos.z = 0.5f;
        actor->scale = (f32)((f64)((1.0f / actor->preview_model_scale) * 0.09f) * kConstFloat_Level_2A98);
    } else {
        gAnim_InitSystem_Flag = 1;
        actor->flags |= 0x400U;
        Anim_InitActorRig(actor, model_id, 2, 0);
        TwineSessionRecord_ResetAndUpdate(actor);
        Anim_AdvanceActorPose(actor);
        actor->pos.x = weapon_table[selected_row->item_id].preview_pos_x;
        actor->pos.y = weapon_table[selected_row->item_id].preview_pos_y;
        actor->pos.z = 0.022f;
        actor->rot.x = 2048.0f;
        actor->scale = weapon_table[selected_row->item_id].preview_scale;
        actor->rot.z = 0.0f;
        actor->rot.y = (weapon_table[selected_row->item_id].preview_yaw_deg * 11.377778f) - 1024.0f;
    }

    actor->tint_a = 0xFFU;
    actor->state_timer = 1U;
    actor->type_id = 0x1FU;
    actor->flags |= 0x1100U;
    ListNode_Unlink(actor);
    ListNode_InsertIntoRoomList(actor, &cam_slot->room_list);
    menu_ctx->text_alpha = 0xFFU;
}

void Menu_UpdateHiResToggle(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id = 0x16U;

        if ((Video_SetExpansionPakHiRes(gStage_LiveGameFlags[0]) & 0xFF) != 0) {
            if (gStage_LiveGameFlags[0] == 1U) {
                text_id = 0x17U;
            }
        }
        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_UpdateAudioVolumeSliders(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        StageMenuWidget *active = menu_ctx->active_widget;
        StageTableOverlayNode *slider_bar = active[1].overlay;

        if (slider_bar != NULL) {
            slider_bar->width = (s16)(((*StageMenu_WidgetGetDataAsU8Ptr(active)) * active[1].param) + 2);
        }
        Audio_SetSfxVolume((s32)gSaveData_BackupConfigBlock_Buffer_1[0]);
        if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
            Audio_SetMusicVolume((s32)gSaveData_BackupConfigBlock_Buffer_2[0]);
            return;
        }
        Audio_SetMasterAudioVolume((s32)gSaveData_BackupConfigBlock_Buffer_2[0]);
    }
}

void Menu_CloseControllerLayout(void) {
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    u8 player_idx = gMenu_UpdateMissionSelect_Buffer[0];

    IndexedContainer_Destroy(&gMenu_BriefingContainer);
    Mission_SetLevelConfig(player_idx, player_slots[player_idx].control_style);
    gMenu_UpdateMissionSelect_Buffer[0] = 0U;
    TwineOverlayElement_ClearPair();
    OverlayText_FreeSlot();
}

void Menu_SelectControllerPreset(void) {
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

void Menu_OpenControllerLayout(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StageMenuBootConfig *boot_cfg = StageMenu_GetBootConfig();
    StageTableOverlayNode **layer_overlays = StageMenu_GetOverlayLayerTable();
    StageMenuWidget *layout_widgets = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);

    if (layout_widgets != NULL) {
        u8 player_idx = gMenu_UpdateMissionSelect_Buffer[0];
        u16 desc_id = (u16)(player_slots[player_idx].control_style + 0x185U);
        char *desc_str;
        u16 width_val;
        s32 i;

        layout_widgets[1].text_id = desc_id;
        if (layout_widgets[1].overlay != NULL) {
            layout_widgets[1].overlay->text_ptr = Text_GetStringPtr((s32)desc_id, NULL);
            layout_widgets[1].overlay->text_len = (s16)strlen(layout_widgets[1].overlay->text_ptr);
        }

        desc_str = Text_GetStringPtr((s32)layout_widgets[1].text_id, NULL);
        if (desc_str != NULL) {
            while (*desc_str != '\0') {
                s8 ch = *desc_str;
                desc_str += 1;
                if (ch == 1) {
                    s8 icon_ch = 0x58;

                    if ((boot_cfg->multiplayer_active == 0) && (boot_cfg->pal_flag != 0U)) {
                        icon_ch = 0x35;
                    }
                    *desc_str = icon_ch;
                    desc_str += 1;
                }
            }
        }

        desc_id = (u16)(player_slots[player_idx].control_style + 0x18DU);
        layout_widgets[2].text_id = desc_id;
        if (layout_widgets[2].overlay != NULL) {
            layout_widgets[2].overlay->text_ptr = Text_GetStringPtr((s32)desc_id, NULL);
            layout_widgets[2].overlay->text_len = (s16)strlen(layout_widgets[2].overlay->text_ptr);
        }

        width_val = (gGame_MainLoopTick_Buffer_3[0] != 0U) ? 0x37U : 0x33U;
        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x19U, 0x30U, width_val, 0x50U);

        if ((gGame_MainLoopTick_Buffer_3[0] == 0U) || (boot_cfg->multiplayer_active != 0)) {
            gStage_LiveSessionState[0] = (u8)SaveData_FindSlotByType(0xA3);
            if (boot_cfg->multiplayer_active != 0) {
                gStage_LiveSessionState[0] = (u8)gGame_MainLoopTick_State_5;
            }
            if (gStage_LiveSessionState[0] == 0U) {
                gStage_LiveSessionState[0] = 1U;
            }
            for (i = 0; i < (s32)gStage_LiveSessionState[0]; i++) {
                layer_overlays[i] = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                if (layer_overlays[i] != NULL) {
                    char *label_buf = Text_GetStringPtr((i + 0x4008) & 0xFFFF, NULL);
                    void *prefix_str;
                    s32 slot_num;

                    if ((u32)i < 4U) {
                        prefix_str = Text_GetStringPtr(0xAD, NULL);
                        slot_num = i + 1;
                    } else {
                        prefix_str = Text_GetStringPtr(0x158, NULL);
                        slot_num = i - 3;
                    }
                    sprintf(label_buf, kStr_s_d_2AA4, prefix_str, slot_num);
                    OverlayElement_SetTextPtr(layer_overlays[i], (s32)(uintptr_t)(label_buf), 0x40);
                }
                IndexedContainer_AddEntry(&gMenu_BriefingContainer, layer_overlays[i], (s8)(i & 0xFF), 1);
            }
            OverlayText_InitSlot((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
        }
        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    }
}

void Menu_PollControllerLayoutSelection(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);
    if ((StageMenu_PopulateOptionList(&gMenu_BriefingContainer, 0, 0) & 0xFFFFU) != 0U) {
        StageMenuListRow *selected_row = StageMenu_GetSelectedRow(&gMenu_BriefingContainer);
        u8 next_player = 0U;

        if (selected_row != NULL) {
            next_player = selected_row->item_id;
        }
        menu_ctx->current_page->on_close();
        gMenu_UpdateMissionSelect_Buffer[0] = next_player;
        menu_ctx->current_page->on_open();
    }
}

void Menu_UpdateControllerLayout(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u8 ctrl_style = player_slots[gMenu_UpdateMissionSelect_Buffer[0]].control_style;

        if (ctrl_style >= 8U) {
            ctrl_style = 7U;
        }
        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)ctrl_style + 0x96, NULL)),
            0
        );
        IndexedContainer_Destroy(&gMenu_BriefingContainer);
        Menu_OpenControllerLayout();
        IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
        IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, (s16)gMenu_UpdateMissionSelect_Buffer[0]);
        IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);
    }
}

void Menu_ApplyMultiplayerPlayerSettings(void) {
    StagePlayerProfile *profiles = StageMenu_GetPlayerProfiles();
    u8 player_idx = gMenu_OpenPauseRoot_Buffer_1[0];

    IndexedContainer_Destroy(&gMenu_BriefingContainer);
    profiles[player_idx].auto_aim = gMenu_OpenPauseRoot_Buffer_6[0];
    profiles[player_idx].look_invert = gMenu_OpenPauseRoot_Buffer_9[0];
    profiles[player_idx].look_ahead = gMenu_OpenPauseRoot_Buffer_8[0];
    profiles[player_idx].radar_visible = gMenu_OpenPauseRoot_Buffer_3[0];
    profiles[player_idx].aim_mode = gMenu_OpenPauseRoot_Buffer_2[0];
    profiles[player_idx].crouch_toggle = gMenu_OpenPauseRoot_Buffer_7[0];
    profiles[player_idx].weapon_switch = gMenu_OpenPauseRoot_Buffer_5[0];
    profiles[player_idx].sight_visible = gMenu_OpenPauseRoot_Buffer_4[0];
    gMenu_UpdateMissionSelect_Buffer[0] = 0U;
    TwineOverlayElement_ClearPair();
    OverlayText_FreeSlot();
}

void Menu_UpdateAutoAimOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id = (gMenu_OpenPauseRoot_Buffer_6[0] != 0U) ? 0xFU : 0x10U;

        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_UpdateLookAheadOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id = (gMenu_OpenPauseRoot_Buffer_8[0] == 0U) ? 0x11U : 0x12U;

        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_UpdateWidescreenOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id = (gWidescreenEnabledFlag[0] == 0U) ? 0x1AU : 0x1BU;

        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
        Camera_SetAllFieldOfView(60.0f);
    }
}

void Menu_UpdateLookInvertOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id = (gHud_QueueTextMessage_Buffer[0] != 0U) ? 0x68U : 0x67U;

        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_UpdateAudioOutputOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id;

        if (gSaveData_BackupConfigBlock_Buffer_3[0] == 1U) {
            text_id = 0x26U;
        } else if (gSaveData_BackupConfigBlock_Buffer_3[0] == 2U) {
            text_id = 0x27U;
        } else if (gSaveData_BackupConfigBlock_Buffer_3[0] == 0U) {
            text_id = 0x25U;
        } else {
            return;
        }
        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_UpdateSightOption(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    StageMenu_HandleNavigationInput();
    if (menu_ctx->dirty_flag != 0U) {
        u16 text_id;

        gRender_DrawFrameScene_Flag_1 = (u16)(gMenu_OpenOptionsAudio_Buffer_2[0] == 0U);
        text_id = (gMenu_OpenOptionsAudio_Buffer_2[0] != 0U) ? 0x1DU : 0x1B3U;
        StageMenu_FormatEntryText(
            &menu_ctx->active_widget[1],
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)text_id, NULL)),
            0
        );
    }
}

void Menu_DrawArenaRow(void *row_data, void *unused_ptr) {
    StageMenuListRow *row = row_data;
    s32 visible_flag = StageMenu_GetHighlightFromPtr(unused_ptr);
    StageMenuOverlayPair *pair = StageMenu_GetPairFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();

    if (pair != NULL) {
        StageTableOverlayNode *right = pair->right;
        StageTableOverlayNode *left = pair->left;

        if (right != NULL) {
            u32 blend_bits;

            switch ((StageArenaRowType)row->item_id) {
                case STAGE_ARENA_ROW_SPACER:
                    right->coord_y = row->pos_y;
                    right->coord_x = (u16)(row->pos_x + 0xD0U);
                    break;
                case STAGE_ARENA_ROW_HEADER:
                    right->coord_y = row->pos_y;
                    right->coord_x = row->pos_x;
                    break;
                default:
                    right->coord_y = (u16)(row->pos_y + (u16)(Font_GetOverlayElementTextWidth(left) * 0xB));
                    right->coord_x = row->pos_x;
                    break;
            }

            if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
                blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0U;
            } else {
                blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0x08U;
            }
            StageMenu_OverlaySetBlendBits(right, blend_bits);

            if ((menu_ctx != NULL) && (menu_ctx->cursor_overlay != NULL)) {
                u8 cursor_alpha = (u8)(menu_ctx->cursor_overlay->color_rgba & 0xFF);
                StageMenu_OverlaySetColorWithAlpha(right, gMenu_SetupTwoColumnRow_State, cursor_alpha);
            }
        }

        if (left != NULL) {
            u32 blend_bits;

            left->coord_x = (row->item_id == (u8)STAGE_ARENA_ROW_HEADER) ? 0xA0U : row->pos_x;
            left->coord_y = row->pos_y;

            if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
                blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0U;
            } else {
                blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0x08U;
            }
            StageMenu_OverlaySetBlendBits(left, blend_bits);

            if (row->item_id == (u8)STAGE_ARENA_ROW_LOCKED_A) {
                u8 cursor_alpha = (u8)(menu_ctx->cursor_overlay->color_rgba & 0xFF);
                StageMenu_OverlaySetColorWithAlpha(left, gMenu_SetupTwoColumnRow_State, cursor_alpha);
            } else if (row->item_id == (u8)STAGE_ARENA_ROW_LOCKED_B) {
                u8 cursor_alpha = (u8)(menu_ctx->cursor_overlay->color_rgba & 0xFF);
                StageMenu_OverlaySetColorWithAlpha(left, gMenuPageGroup_Init_State, cursor_alpha);
            } else {
                StageMenu_OverlaySetColorWithAlpha(left, gMenu_SetupTwoColumnRow_State, menu_ctx->text_alpha);
            }
        }

        OverlayElement_SetPairBlendMode((gGame_MainLoopTick_Buffer_3[0] != 0U) ? 0 : 2);
    }
}

void Menu_FreeArenaRow(void **row_ptr) {
    StageMenuOverlayPair *pair = StageMenu_GetPairFromPtrSlot(row_ptr);

    if (pair->left != NULL) {
        TwineListNode_UnlinkAndNotify(pair->left);
    }
    if (pair->right != NULL) {
        TwineListNode_UnlinkAndNotify(pair->right);
    }
    *row_ptr = NULL;
    TwineOverlayElement_ClearPair();
}

void Menu_UpdateOptionNavigation(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    void *title_widget;

    if (((StageMenu_IsAnyInputHeld(0x20) & 0xFF) != 0) ||
        ((StageMenu_IsAnyInputHeld(0x21) & 0xFF) != 0) ||
        ((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) != 0) ||
        ((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) != 0) ||
        ((StageMenu_IsAnyInputHeld(0x24) & 0xFF) != 0)) {
        menu_ctx->confirm_flag = 0U;
    }

    title_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    if (title_widget != NULL) {
        StageMenu_FormatEntryText(
            title_widget,
            StageMenu_StrArg(kStr_s_2AA0),
            (s32)(uintptr_t)(Text_GetStringPtr((s32)menu_ctx->active_widget->text_id, NULL)),
            0
        );
    }

    StageMenu_HandleNavigationInput();
    if ((StageMenu_IsAnyInputPressed(0x2A) & 0xFF) != 0) {
        Sfx_PlayUiSound(0xEA);
        menu_ctx->confirm_flag = 1U;
    }
}

void Menu_TickSelectionList(void) {
    StageSelectTextEntry *entry = StageMenu_GetSelectTextEntry();
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    s32 i;

    if (entry == NULL) {
        return;
    }

    entry->cursor_overlay->color_rgba = 0;
    StageMenu_PollDirectionalInput(&menu_ctx->nav_button, &menu_ctx->repeat_delay, &menu_ctx->repeat_dir);
    for (i = 0; i < 3; i++) {
        StageMenuWidget *widget = &entry->widgets_base[i];

        if (((widget->flags & 0x80U) != 0U) && ((StageMenu_IsAnyInputPressed(StageMenu_WidgetGetDataAsS32(widget)) & 0xFF) != 0)) {
            entry->edit_active = (u8)widget->param;
            entry->submit_flag = 1U;
            Sfx_PlayUiSound(0xE8);
            break;
        }
    }
}

void Menu_DrawControlDiagramRow(void *row_data, s32 visible_flag, s32 selected_flag) {
    StageMenuListRow *row = row_data;
    StageTableOverlayNode *overlay = StageMenu_GetNodeFromRow(row);
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    s32 base_color;
    u32 blend_bits;

    if (overlay != NULL) {
        overlay->coord_x = row->pos_x;
        overlay->coord_y = row->pos_y;
        OverlayText_SetColorIndex(menu_ctx->text_alpha);

        if ((selected_flag & 0xFF) != 0) {
            OverlayText_SetPositionAndAlign(
                (s16)((row->pos_x - 2U) & 0xFFFFU),
                (s32)((StageMenu_GetRowLowY(row) - 4U) & 0xFFU),
                (s8)((Font_GetOverlayElementTextWidth(overlay) * 0xC) & 0xFC)
            );
            base_color = gStageMenu_ResetGlobalState_State;
        } else {
            base_color = gMenu_SetupTwoColumnRow_State;
        }
        StageMenu_OverlaySetColorWithAlpha(overlay, base_color, menu_ctx->text_alpha);

        if (gGame_MainLoopTick_Buffer_3[0] != 0U) {
            OverlayText_SetBlendMode(0);
            OverlayElement_SetPairBlendMode(0);
            blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0U;
        } else {
            OverlayText_SetBlendMode(3);
            OverlayElement_SetPairBlendMode(3);
            blend_bits = ((visible_flag & 0xFF) == 0) ? 0x1CU : 0x0CU;
        }
        StageMenu_OverlaySetBlendBits(overlay, blend_bits);
    }
}

void Menu_OpenBriefingFromMenu(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *pause_actor = StageMenu_GetPauseActor();

    StageMenu_HandleNavigationInput();
    if ((menu_ctx->confirm_flag != 0U) && (menu_ctx->locked_flag == 0U)) {
        gPak_MapPfsError_State = (u16)menu_ctx->active_widget->param;
        TwineStageActor_SetStateCodeWithBackup(pause_actor, 0x18U);
    }
}

void Menu_DrawToggleRow(void *row_data, s32 highlight_flag) {
    StageMenuListRow *row = row_data;
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StageMenuOverlayPair *pair;
    StageTableOverlayNode *left;
    StageTableOverlayNode *right;
    u32 blend_bits;
    s32 color_val;

    if (row == NULL) {
        return;
    }
    pair = StageMenu_GetPairFromRow(row);
    if (pair == NULL) {
        return;
    }

    blend_bits = ((highlight_flag & 0xFF) == 0) ? 0x1CU : 0x04U;
    left = pair->left;
    if (left != NULL) {
        StageMenu_OverlaySetBlendBits(left, blend_bits);
        left->coord_x = row->pos_x;
        left->coord_y = row->pos_y;
        if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
            switch ((StageToggleRowMode)row->item_id) {
                case STAGE_TOGGLE_TEAM_ALPHA:
                    color_val = gMenu_DrawToggleRow_State_2;
                    break;
                case STAGE_TOGGLE_TEAM_BETA:
                    color_val = gMenu_DrawToggleRow_State_1;
                    break;
                case STAGE_TOGGLE_SUMMARY_HEADER:
                    color_val = gMenu_OpenMainFrontend_State_1;
                    break;
                default:
                    color_val = (player_slots[row->item_id - 1U].team_index == 0U) ? gMenu_DrawToggleRow_State_2 : gMenu_DrawToggleRow_State_1;
                    break;
            }
        } else {
            color_val = gMenu_SetupTwoColumnRow_State;
        }
        StageMenu_OverlaySetColorWithAlpha(left, color_val, menu_ctx->text_alpha);
    }

    right = pair->right;
    if (right != NULL) {
        StageMenu_OverlaySetBlendBits(right, blend_bits);
        if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
            switch ((StageToggleRowMode)row->item_id) {
                case STAGE_TOGGLE_TEAM_ALPHA:
                    color_val = gMenu_DrawToggleRow_State_2;
                    break;
                case STAGE_TOGGLE_TEAM_BETA:
                    color_val = gMenu_DrawToggleRow_State_1;
                    break;
                case STAGE_TOGGLE_SUMMARY_HEADER:
                    color_val = gMenu_OpenMainFrontend_State_1;
                    break;
                default:
                    color_val = (player_slots[row->item_id - 1U].team_index == 0U) ? gMenu_DrawToggleRow_State_2 : gMenu_DrawToggleRow_State_1;
                    break;
            }
        } else {
            color_val = gMenu_SetupTwoColumnRow_State;
        }
        StageMenu_OverlaySetColorWithAlpha(right, color_val, menu_ctx->text_alpha);
        right->coord_x = (row->item_id == (u8)STAGE_TOGGLE_SUMMARY_HEADER) ? 0xA0U : (u16)(row->pos_x + 0x90U);
        right->coord_y = row->pos_y;
    }

    OverlayElement_SetPairBlendMode(1);
}

void Menu_FreeToggleRow(void **row_ptr) {
    if (row_ptr != NULL) {
        StageMenuOverlayPair *pair = StageMenu_GetPairFromPtrSlot(row_ptr);

        if (pair != NULL) {
            TwineListNode_UnlinkAndNotify(pair->left);
            pair->left = NULL;
            TwineListNode_UnlinkAndNotify(pair->right);
            pair->right = NULL;
            TwineOverlayElement_ClearPair();
        }
    }
}

void Menu_OpenMissionBriefing(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    TwineTimeCounter *extra_times = StageMenu_GetExtraModeTimeTable();
    s16 *player_scores = StageMenu_GetMpPlayerScores();
    s16 *team_scores = StageMenu_GetMpTeamScores();
    StageMenuBriefingTriple *triples = StageMenu_GetBriefingTriples();
    StageMenuOverlayPair *summary_pair = StageMenu_GetBriefingSummaryPair();
    StageMenuWidget *w_53 = StageLookup_FindEntry(&gStage_PauseMpPageTable, 0x53);
    StageMenuWidget *w_0b = StageLookup_FindEntry(&gStage_PauseMpPageTable, 0xB);
    StageMenuWidget *w_0e = StageLookup_FindEntry(&gStage_PauseMpPageTable, 0xE);
    StageMenuWidget *w_4021 = StageLookup_FindEntry(&gStage_PauseMpPageTable, 0x4021);
    u8 selected_idx;
    s32 i;

    if (w_0e == NULL) {
        w_0e = StageLookup_FindEntry(&gStage_PauseMpPageTable, 0);
    }

    gMenu_ResetExitFlags_Buffer_1[0] = 0U;
    gMenu_ResetExitFlags_Buffer_2[0] = 0U;
    if ((w_0b != NULL) && (w_53 != NULL) && (w_0e != NULL) && (w_4021 != NULL)) {
        if (gGame_MainLoopTick_Buffer_1[0] == 1U) {
            selected_idx = (u8)StageLookup_HasEntry(&gStage_PauseMpPageTable, 0xB);
            w_0e->text_id = 0U;
            w_53->nav_left = w_0e->nav_left;
            w_0b->nav_right = w_0e->nav_right;
        } else {
            w_0e->text_id = 0xEU;
            selected_idx = (u8)StageLookup_HasEntry(&gStage_PauseMpPageTable, 0xE);
            w_53->nav_left = (s8)StageLookup_HasEntry(&gStage_PauseMpPageTable, 0xE);
            w_0b->nav_right = (s8)StageLookup_HasEntry(&gStage_PauseMpPageTable, 0xE);
        }

        gMenu_OpenMissionBriefing_State_1 = selected_idx;
        StageMenu_CopyWidgetNavToBackup(&menu_ctx->current_page->widgets[selected_idx]);
        StageMenu_FormatEntryText(w_4021, &gMenu_OpenMissionBriefing_Block_1, (s32)(uintptr_t)(menu_ctx->current_page->widgets), 0);

        memset(team_scores, 0, 4U);
        memset(player_scores, 0, 0x16U);
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            StagePlayerBodySlot *player = players[i];
            u16 remapped = (u16)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

            if ((player != NULL) && (player->player_ext != NULL)) {
                StagePlayerStats *stats = player->player_ext->stats;
                player_scores[remapped] = (s16)(stats->kills - stats->deaths);
            }
            team_scores[player_slots[remapped].team_index] = (s16)(team_scores[player_slots[remapped].team_index] + player_scores[remapped]);
        }

        if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
            for (i = 0; i < 2; i++) {
                if (gStage_ProfileDifficultyState[0] == 6U) {
                    team_scores[i] = (s16)(team_scores[i] + (TwineTimeCounter_ToTotalTicks(&extra_times[i]) / 10));
                }
            }
        }

        IndexedContainer_Init(
            &gMenu_OpenMissionBriefing_Block_2,
            &gMenu_OpenMissionBriefing_Block_3,
            0xA8U,
            7,
            0x4EU,
            0x64U,
            0x6EU,
            0xBU,
            0U,
            Menu_DrawToggleRow,
            Menu_FreeToggleRow
        );
        OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x4CU, 0x69U, 0x98U, 0x5AU);

        if (gGame_MainLoopTick_Buffer_1[0] != 0U) {
            StageTableOverlayNode *winner_label;

            summary_pair->left = NULL;
            winner_label = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            StageMenu_SetBriefingSummaryLabel(winner_label);
            gMenu_OpenMissionBriefing_State_2 = 0;
            if (winner_label != NULL) {
                OverlayElement_SetTextPtr(winner_label, (s32)(uintptr_t)(Menu_BuildCreditsTextBuffer()), 0x41);
                IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, summary_pair, (s8)STAGE_TOGGLE_SUMMARY_HEADER, 1);
            }
        }

        if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
            s32 row_slot = 1;
            char *team_score_buf;

            triples[0].left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            triples[0].right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
            team_score_buf = Text_GetStringPtr(0x4001, NULL);
            sprintf(team_score_buf, kStr_d_2AB0, (s32)team_scores[0]);
            OverlayElement_SetTextPtr(triples[0].left, (s32)(uintptr_t)(Text_GetStringPtr(0x6E, NULL)), 0x40);
            OverlayElement_SetTextPtr(triples[0].right, (s32)(uintptr_t)(team_score_buf), 0x240);
            IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, &triples[0], (s8)STAGE_TOGGLE_TEAM_ALPHA, 1);

            for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                u16 remapped = (u16)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

                if (player_slots[remapped].team_index == 0U) {
                    s32 cur_slot = row_slot & 0xFFFF;
                    StageTableOverlayNode *left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                    StageTableOverlayNode *right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

                    triples[cur_slot].left = left;
                    triples[cur_slot].right = right;
                    if ((left != NULL) && (right != NULL)) {
                        char *score_buf = Text_GetStringPtr((row_slot + 0x4003) & 0xFFFF, NULL);

                        row_slot += 1;
                        sprintf(score_buf, kStr_d_2AB0, (s32)player_scores[remapped]);
                        OverlayElement_SetTextPtr(left, (s32)(uintptr_t)(player_slots[remapped].player_name), 0x40);
                        OverlayElement_SetTextPtr(right, (s32)(uintptr_t)(score_buf), 0x240);
                        IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, &triples[cur_slot], (s8)STAGE_TOGGLE_TEAM_ALPHA, 1);
                    } else {
                        TwineListNode_UnlinkAndNotify(left);
                        TwineListNode_UnlinkAndNotify(right);
                    }
                }
            }

            {
                s32 beta_hdr_slot = row_slot & 0xFFFF;

                row_slot += 1;
                triples[beta_hdr_slot].left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                triples[beta_hdr_slot].right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                team_score_buf = Text_GetStringPtr(0x4002, NULL);
                sprintf(team_score_buf, kStr_d_2AB0, (s32)team_scores[1]);
                OverlayElement_SetTextPtr(triples[beta_hdr_slot].left, (s32)(uintptr_t)(Text_GetStringPtr(0x6F, NULL)), 0x40);
                OverlayElement_SetTextPtr(triples[beta_hdr_slot].right, (s32)(uintptr_t)(team_score_buf), 0x240);
                IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, &triples[beta_hdr_slot], (s8)STAGE_TOGGLE_TEAM_BETA, 1);
            }

            for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                u16 remapped = (u16)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

                if (player_slots[remapped].team_index == 1U) {
                    s32 cur_slot = row_slot & 0xFFFF;
                    StageTableOverlayNode *left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                    StageTableOverlayNode *right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

                    triples[cur_slot].left = left;
                    triples[cur_slot].right = right;
                    if ((left != NULL) && (right != NULL)) {
                        char *score_buf = Text_GetStringPtr((row_slot + 0x400B) & 0xFFFF, NULL);

                        row_slot += 1;
                        sprintf(score_buf, kStr_d_2AB0, (s32)player_scores[remapped]);
                        OverlayElement_SetTextPtr(left, (s32)(uintptr_t)(player_slots[remapped].player_name), 0x40);
                        OverlayElement_SetTextPtr(right, (s32)(uintptr_t)(score_buf), 0x240);
                        IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, &triples[cur_slot], (s8)STAGE_TOGGLE_TEAM_BETA, 1);
                    } else {
                        TwineListNode_UnlinkAndNotify(left);
                        TwineListNode_UnlinkAndNotify(right);
                    }
                }
            }
        } else {
            for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                u16 remapped = (u16)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);
                StageTableOverlayNode *left = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);
                StageTableOverlayNode *right = OverlayElement_AllocAndInsert((s32)gMenu_OpenMainFrontend_Buffer_1[0]);

                triples[i].left = left;
                triples[i].right = right;
                if ((left != NULL) && (right != NULL)) {
                    char *score_buf = Text_GetStringPtr((i + 0x4003) & 0xFFFF, NULL);

                    sprintf(score_buf, kStr_d_2AB0, (s32)player_scores[remapped]);
                    OverlayElement_SetTextPtr(left, (s32)(uintptr_t)(player_slots[remapped].player_name), 0x40);
                    OverlayElement_SetTextPtr(right, (s32)(uintptr_t)(score_buf), 0x240);
                    IndexedContainer_AddEntry(&gMenu_OpenMissionBriefing_Block_2, &triples[i], (s8)((i + 1) & 0xFF), 1);
                } else {
                    TwineListNode_UnlinkAndNotify(left);
                    TwineListNode_UnlinkAndNotify(right);
                }
            }
        }

        TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
        IndexedContainer_SetSelectedIndex(&gMenu_OpenMissionBriefing_Block_2, 0);
        IndexedContainer_SetScrollOffset(&gMenu_OpenMissionBriefing_Block_2, 1);
    }
}
