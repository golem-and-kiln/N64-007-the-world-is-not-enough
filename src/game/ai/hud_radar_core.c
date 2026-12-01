/* Modular unit ai/hud_radar_core: Hud_InitOverlaySlot, Hud_UpdatePlayerDisplay, Hud_QueueTextMessage and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Hud_InitOverlaySlot(void *overlay, u8 *state_out, s16 pos_x, s16 pos_y, s32 flags, s32 texture_id) {
    AiOverlayElem *elem = Ai_AsOverlay(overlay);

    elem->pos_x = pos_x;
    elem->pos_y = pos_y;
    Ai_SetOverlayLayerMode(elem, 0x10U);
    elem->rgba_top = (u32)texture_id;
    elem->draw_flags = (u16)(elem->draw_flags | (u16)flags);
    *state_out = 0U;
    elem->text_ptr = Ai_AsCharPtr(state_out);
    elem->text_len = (s16)Ai_Strlen(state_out);
}

void Hud_UpdatePlayerDisplay(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiWeaponDef *weapon_def = Ai_GetWeaponDef(actor->anim_state->current_weapon);
    u32 auto_icon_id = weapon_def->is_auto_mode;
    f32 half_w = 160.0f;
    f32 half_h = 120.0f;
    s16 fade_alpha;
    s8 player_idx = player_data->player_index;
    AiPlayerMissionHudBlock *hud_block = Ai_GetMissionHudBlock(player_idx);

    if (gStageMenu_BootConfig != 0) {
        switch ((AiSplitScreenCount)gHud_QueueTextMessage_State_2) {
        case AI_SPLIT_2P:
            if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                half_w = 80.0f;
            } else {
                half_h = 60.0f;
            }
            break;
        case AI_SPLIT_3P:
        case AI_SPLIT_4P:
            half_w = 80.0f;
            half_h = 60.0f;
            break;
        default:
            break;
        }
    } else {
        AiCrosshairSlotDesc *xhair_slots = Ai_GetCrosshairSlots();
        u32 slot_idx;

        for (slot_idx = 0U; slot_idx < 4U; slot_idx++) {
            if (player_data->hud_label_slots[slot_idx] == NULL) {
                AiOverlayElem *elem = Ai_AsOverlay(OverlayElement_AllocAndInsert(player_idx));
                if (elem != NULL) {
                    s16 px = (s16)(s32)((half_w * 2.0f) + (f32)xhair_slots[slot_idx].offset_x);
                    s16 py = (s16)(s32)((half_h * 2.0f) + (f32)xhair_slots[slot_idx].offset_y);
                    player_data->hud_label_slots[slot_idx] = elem;
                    Hud_InitOverlaySlot(elem, Ai_AsU8Ptr(player_data->hud_text_buffers[slot_idx]),
                                        px, py, (s32)xhair_slots[slot_idx].draw_flags, (s32)xhair_slots[slot_idx].color_rgba);
                }
            }
        }

        if (player_data->hud_label_slots[4] == NULL) {
            AiOverlayElem *elem = Ai_AsOverlay(OverlayElement_AllocAndInsert(player_idx));
            if (elem != NULL) {
                player_data->hud_label_slots[4] = elem;
                Ai_SetOverlayLayerMode(elem, 0x10U);
                elem->pos_x = (s16)(s32)(((half_w * 2.0f) - 66.0f) - 8.0f);
                elem->pos_y = (s16)(s32)((half_h * 2.0f) - 48.0f);
                elem->rgba_top = 0xFFFFFFA0U;
                elem->rgba_bottom = 0x20202000U;
                elem->draw_flags = 0U;
                TwineAnimObject_ApplyBankEntry(elem, 0x19, 0x1B);
            }
        }

        fade_alpha = (s16)(player_data->hud_label_slots[0]->rgba_top & 0xFFU);
        {
            s8 cur_wpn = actor->anim_state->current_weapon;
            if (cur_wpn < 1 || cur_wpn >= AI_WEAPON_FIRST_NON_GUN) {
                if (fade_alpha >= 4) {
                    fade_alpha -= 4;
                }
                player_data->hud_alpha_dirty = 0x80U;
            } else {
                AiOverlayElem *wpn_icon_elem = player_data->hud_label_slots[4];
                switch ((AiCrosshairColorTier)auto_icon_id) {
                case AI_XHAIR_DEFAULT:
                    wpn_icon_elem->draw_flags |= 2U;
                    wpn_icon_elem->rgba_top = 0xFFFFFFFFU;
                    break;
                case AI_XHAIR_TARGET_GREEN:
                    wpn_icon_elem->draw_flags |= 2U;
                    wpn_icon_elem->rgba_top = 0x00FFFFFFU;
                    break;
                case AI_XHAIR_TARGET_YELLOW:
                    wpn_icon_elem->draw_flags |= 2U;
                    wpn_icon_elem->rgba_top = 0x00FF00FFU;
                    break;
                case AI_XHAIR_TARGET_RED:
                    wpn_icon_elem->draw_flags |= 2U;
                    wpn_icon_elem->rgba_top = 0xFF0000FFU;
                    break;
                default:
                    wpn_icon_elem->draw_flags &= ~2U;
                    wpn_icon_elem->rgba_top = 0xFFFFFFA0U;
                    break;
                }

                TwineAnimObject_ApplyBankEntry(wpn_icon_elem, (s32)Ai_GetWeaponDisplayIconIds()[auto_icon_id], 0x1B);
                wpn_icon_elem->pos_y = (s16)(s32)(((half_h * 2.0f) - 16.0f) - (f32)wpn_icon_elem->height_or_stride);
                if (fade_alpha < 0x80) {
                    fade_alpha += 4;
                }

                if ((weapon_def->behavior_flags & 0x10000U) != 0U) {
                    const char *blank = Ai_GetHudBlankSpaceStr();
                    player_data->hud_label_slots[0]->text_ptr[0] = blank[0];
                    player_data->hud_label_slots[0]->text_ptr[1] = blank[1];
                    player_data->hud_label_slots[1]->text_ptr[0] = blank[0];
                    player_data->hud_label_slots[1]->text_ptr[1] = blank[1];
                } else {
                    s16 base_wpn = (s16)Weapon_ResolveBaseId(cur_wpn);
                    Ai_FormatInt(player_data->hud_label_slots[0]->text_ptr, (s32)player_data->ammo_counts[auto_icon_id]);
                    Ai_FormatInt(player_data->hud_label_slots[1]->text_ptr, (s32)Ai_GetWeaponSlot(player_data, base_wpn)->ammo_count);
                }

                {
                    u8 fire_mode = Ai_GetWeaponSlot(player_data, cur_wpn)->fire_mode;
                    Ai_FormatStr(player_data->hud_label_slots[2]->text_ptr,
                                 Text_GetStringPtr((s32)weapon_def->mode_label_ids[fire_mode], NULL));
                }
                player_data->hud_alpha_dirty = 0x80U;
            }
        }

        if (actor->health != player_data->hud_health_display && player_data->hud_bars_dirty != 1U) {
            player_data->hud_health_display = actor->health;
            player_data->hud_bars_dirty = 0x80U;
        }
        if (player_data->armor_points != player_data->hud_armor_display && player_data->hud_bars_dirty != 1U) {
            player_data->hud_armor_display = player_data->armor_points;
            player_data->hud_bars_dirty = 0x80U;
        }

        player_data->health_bar_elem->scale_x = (s16)(s32)(actor->health * 0.48f);
        player_data->armor_bar_elem->scale_x = (s16)(s32)(player_data->armor_points * 0.48f);
        if (player_data->armor_points > 0.0f) {
            Ai_SetOverlayLayerMode(player_data->armor_bg_elem, 0x10U);
            Ai_SetOverlayLayerMode(player_data->armor_bar_elem, 0x10U);
        } else {
            Ai_SetOverlayLayerMode(player_data->armor_bg_elem, 0x1CU);
            Ai_SetOverlayLayerMode(player_data->armor_bar_elem, 0x1CU);
        }

        if (actor->health > 0.0f && player_data->health_bar_elem->scale_x == 0) {
            player_data->health_bar_elem->scale_x = 1;
        }
        if (actor->health < 30.0f) {
            player_data->health_bar_elem->rgba_top = 0xAA0000FFU;
        }

        {
            u32 alpha_word = (u32)(s32)fade_alpha;
            u32 slot_color = alpha_word | 0x00FF0000U;
            for (slot_idx = 0U; slot_idx < 5U; slot_idx++) {
                if (slot_idx == 3U) {
                    continue;
                }
                if (hud_block->show_health_bars == 0U) {
                    player_data->hud_label_slots[slot_idx]->rgba_top = 0U;
                } else if (slot_idx == 4U) {
                    player_data->hud_label_slots[4]->rgba_top =
                        (player_data->hud_label_slots[4]->rgba_top & ~0xFFU) | alpha_word;
                } else {
                    player_data->hud_label_slots[slot_idx]->rgba_top = slot_color;
                }
            }
        }

        for (slot_idx = 0U; slot_idx < 4U; slot_idx++) {
            AiOverlayElem *elem = player_data->hud_label_slots[slot_idx];
            if (elem != NULL) {
                elem->text_len = (s16)Ai_Strlen(elem->text_ptr);
            }
        }

        if (player_data->hud_weapon_actor == NULL) {
            AiActor *hud_actor = Ai_AsActor(Actor_AllocAndInsertHead(0, 0, 0));
            if (hud_actor != NULL) {
                player_data->hud_weapon_actor = hud_actor;
                hud_actor->owner = actor;
                hud_actor->type = AI_ACTOR_KIND_HUD_ICON;
                hud_actor->rot.y = 0.0f;
                hud_actor->pos.x = 0.276f;
                hud_actor->pos.y = 0.17f;
                hud_actor->pos.z = 0.5f;
                hud_actor->rot.x = -20.48f;
                hud_actor->rot.z = -2048.0f;
                VisualComponent_SetDepthLayer(hud_actor, player_idx);
            }
        } else {
            AiActor *hud_actor = player_data->hud_weapon_actor;
            ModelAsset_AttachToActor(hud_actor, (s32)weapon_def->hud_model_id, (s32)weapon_def->hud_anim_id);
            hud_actor->anim_time = (0.0625f / hud_actor->anim_rate) * 0.0134375f;
            hud_actor->model_flags |= 0x1000U;
            hud_actor->rot.y += 68.26667f;
        }
    }

    if (player_data->weapon_name_elem == NULL) {
        if (gStageMenu_BootConfig == 0 || gHud_UpdatePlayerDisplay_Buffer[0] != 0U) {
            player_data->weapon_name_elem = Ai_AsOverlay(OverlayElement_AllocAndInsert(player_idx));
        }
    } else if (player_data->viewmodel != NULL) {
        AiOverlayElem *name_elem = player_data->weapon_name_elem;
        switch ((AiViewmodelState)player_data->viewmodel->lifecycle_state) {
        case AI_VM_STATE_IDLE:
        case AI_VM_STATE_RELOAD:
        case AI_VM_STATE_FIRE_LOOP:
        case AI_VM_STATE_ALT_HOLD: {
            u32 cur_alpha = name_elem->rgba_top & 0xFFU;
            if (cur_alpha < 9U) {
                name_elem->text_ptr = NULL;
                name_elem->text_len = 0;
            } else {
                name_elem->rgba_top -= 8U;
            }
            break;
        }
        default: {
            s8 pend_wpn = actor->anim_state->pending_weapon;
            if (pend_wpn < AI_WEAPON_MAX_SELECTABLE) {
                name_elem->pos_x = 0x20;
                name_elem->pos_y = (s16)(s32)((half_h * 2.0f) - 44.0f);
                Ai_FormatStr(player_data->weapon_name_buf, Text_GetStringPtr(0x6000 | (s32)(u8)pend_wpn, NULL));
                name_elem->text_ptr = player_data->weapon_name_buf;
                name_elem->text_len = (s16)Ai_Strlen(name_elem->text_ptr);
                if (gStageMenu_BootConfig != 0) {
                    name_elem->pos_x = 0x16;
                    name_elem->pos_y = (s16)(s32)((half_h * 2.0f) - 34.0f);
                    name_elem->draw_flags |= 0x840U;
                    Ai_Strupr(player_data->weapon_name_buf);
                } else {
                    name_elem->draw_flags |= 0x20U;
                }
                name_elem->rgba_top |= 0xFFU;
            }
            break;
        }
        }
    }

    switch ((AiScannerOverlayState)player_data->scanner_state) {
    case AI_SCANNER_INIT: {
        AiOverlayElem *scanner = player_data->scanner_elem;
        u32 idx;
        if (scanner == NULL) {
            scanner = Ai_AsOverlay(OverlayPool_PopFreeNode());
            player_data->scanner_elem = scanner;
            if (scanner != NULL) {
                ListNode_RemoveFromPair(scanner);
                ListNode_InsertBefore(scanner, Ai_GetCamera(player_idx));
                scanner->asset_id = 0U;
                scanner->render_mode = (u8)((scanner->render_mode & ~0xFCU) | 0x1CU);
                /* Clear bottom 2 bits of byte +0x28 via height_or_stride & ~3 if needed; handled cleanly below */
                scanner->height_or_stride = (u8)(((scanner->height_or_stride & ~0xFCU) | 0x1CU) & ~0x3U);
                player_data->scanner_tex_buf = Ai_AsU8Ptr((OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x1000, 0x1A)));
                scanner->data_buf = player_data->scanner_tex_buf;
                scanner->width = 0x40;
                scanner->height_or_stride = 0x80U;
                scanner->pos_x = 0;
                scanner->pos_y = 0;
                scanner->scale_x = (s16)(s32)(half_w * 2.0f);
                scanner->scale_y = (u8)(s32)(half_h * 2.0f);
                scanner->draw_flags = 0x402U;
                scanner->rgba_top = 0x3F000080U;
                scanner->rgba_bottom = 0x20000080U;
            }
        }
        for (idx = 0U; idx < 0x40U; idx++) {
            player_data->scanner_heights[idx] = 2U;
        }
        Ai_Memset(player_data->scanner_tex_buf, 0, 0x1000U);
        player_data->scanner_state = AI_SCANNER_ACTIVE_WAIT;
        player_data->scanner_sweep_pos = 0.0f;
        player_data->scanner_phase = 0.0f;
        if (gStageMenu_BootConfig != 0 && player_data->scanner_elem != NULL) {
            player_data->scanner_elem->rgba_top = 0x3F0000FFU;
            player_data->scanner_elem->rgba_bottom = 0x200000FFU;
        }
        break;
    }

    case AI_SCANNER_DRAW_WAVEFORM: {
        f32 phase_a = player_data->scanner_phase;
        f32 phase_b = 160.0f;
        f32 sweep_pos = player_data->scanner_sweep_pos;
        s16 sweep_x = (s16)(s32)sweep_pos;
        f64 sweep_x_f = (f64)sweep_x;
        f32 sweep_step;
        u32 col;
        AiOverlayElem *scanner = player_data->scanner_elem;

        if (gStageMenu_BootConfig != 0) {
            scanner->height_or_stride = (u8)((scanner->height_or_stride & ~0xFCU) | 0x4U);
            sweep_step = 2.45f;
        } else {
            scanner->height_or_stride = (u8)(scanner->height_or_stride & ~0xFCU);
            sweep_step = 0.8f;
        }
        player_data->scanner_sweep_pos += sweep_step;
        if (player_data->scanner_sweep_pos > 175.0f) {
            player_data->scanner_state = AI_SCANNER_FADE_IN;
        }

        for (col = 0U; col < 0x40U; col++) {
            f64 wave = (f64)(sinf(phase_a) + sinf((f32)(((f64)phase_a + 0.1012) * 3.0))) +
                       ((f64)cosf(phase_b) * 0.03125 * sweep_x_f);
            s32 h_val = (s32)(sweep_x_f + (wave * 4.0));
            s16 h_s16 = (s16)h_val;
            s32 mask = (~(s32)h_s16) >> 31;
            player_data->scanner_heights[col] = (u16)(h_val & mask);
            phase_a += 0.21f;
            phase_b += 0.133f;
        }
        player_data->scanner_phase += -0.05f;

        for (col = 0U; col < 0x40U; col++) {
            u32 byte_col = col >> 1U;
            u32 odd_nibble = col & 1U;
            s32 row = 0;

            for (;;) {
                s32 delta = (s32)player_data->scanner_heights[col] - row;
                u32 shade = (row < 0x10) ? (u32)row : 0xFU;
                if (delta < 0) {
                    break;
                }
                if (delta < 0x7F) {
                    u32 tex_off = (u32)(delta << 5) + byte_col;
                    if (odd_nibble == 0U) {
                        u8 b = (u8)(player_data->scanner_tex_buf[tex_off] & 0x0FU);
                        player_data->scanner_tex_buf[tex_off] = (u8)(b | (shade << 4U));
                    } else {
                        u8 b = (u8)(player_data->scanner_tex_buf[tex_off] & 0xF0U);
                        player_data->scanner_tex_buf[tex_off] = (u8)(b | shade);
                    }
                }
                row += 1;
            }
        }

        player_data->lean_pitch += (0.66f - player_data->lean_pitch) * 0.015625f;
        if (gStageMenu_BootConfig != 0) {
            u32 rgb = player_data->scanner_elem->rgba_top;
            if ((rgb & 0xFFU) < 0xC8U) {
                player_data->scanner_elem->rgba_top = rgb + 1U;
            }
        }
        break;
    }

    case AI_SCANNER_FADE_IN:
        if (gStageMenu_BootConfig != 0) {
            AiOverlayElem *scanner = player_data->scanner_elem;
            u32 cur = scanner->rgba_top;
            u32 alpha_lo = (cur & 0xFFU) + 4U;
            s32 alpha_hi = (s32)(cur >> 24U) - 4;
            if (alpha_hi < 0) {
                alpha_hi = 0;
            }
            if (alpha_lo >= 0x100U) {
                alpha_lo = 0xFFU;
            }
            scanner->rgba_top = alpha_lo | ((u32)alpha_hi << 24U);
        }
        break;

    case AI_SCANNER_FADE_OUT: {
        AiOverlayElem *scanner = player_data->scanner_elem;
        u32 cur = scanner->rgba_top;
        s16 next_alpha = (s16)((cur & 0xFFU) - 0x10U);
        if (next_alpha <= 0) {
            player_data->scanner_state = AI_SCANNER_INIT;
            scanner->height_or_stride = (u8)((scanner->height_or_stride & ~0xFCU) | 0x1CU);
        } else {
            scanner->rgba_top = (cur & ~0xFFU) | (u32)next_alpha;
        }
        break;
    }

    case AI_SCANNER_ACTIVE_WAIT:
    default:
        break;
    }
}

void Hud_QueueTextMessage(s32 channel, void *player, u8 *text, s32 param_a, s32 param_b, s32 flags, s32 pos_x, s32 pos_y, s32 duration, s32 color, s32 style) {
    Vec3f *world_pos = (Vec3f *)(OpaquePtr)(uintptr_t)(u32)(channel);
    AiCameraState *cam = Ai_AsCamera(player);
    AiCameraState *orig_cam = cam;
    u8 *src_text = (text != NULL) ? text : Ai_GetSubtitleFallbackText();
    s16 anim_id = (s16)param_a;
    s16 model_bank = (s16)param_b;
    u8 is_blocking = (u8)flags;
    u8 align_flag = (u8)pos_y;
    u8 color_slot = (u8)duration;
    s32 style_param = color;
    s32 override_duration = style;
    AiActor *msg_actor;
    AiHudMessageData *msg_data;
    AiOverlayElem *elem;
    char text_buf[0x104];
    s16 text_len;
    s16 elem_x = 0;
    s16 elem_y = 0;
    s16 draw_flags = 0;
    s32 duration_ticks = 0;

    if (gStageMenu_BootConfig != 0) {
        if (cam->viewport_slot >= gHud_QueueTextMessage_State_2 && (u16)(cam->viewport_slot - 4) >= 2U) {
            return;
        }
    } else if (cam == Ai_GetCamera(0)) {
        cam = Ai_GetCamera(5);
    }

    msg_actor = Ai_AsActor(Actor_AllocAndInsertHead(0x138, 0, 0));
    Ai_Strcpy(text_buf, src_text);
    if (msg_actor == NULL) {
        return;
    }

    msg_data = Ai_AsHudMessageData(msg_actor->data);
    text_len = (s16)Ai_Strlen(text_buf);
    msg_data->room_ptr = gHud_QueueTextMessage_Counter;
    msg_data->visibility_flag = 1U;
    msg_data->block_input_flag = 0U;
    msg_data->player_idx = (u8)cam->viewport_slot;
    msg_actor->action_mode = 0;
    msg_data->channel = color_slot;

    switch ((AiHudTextChannel)color_slot) {
    case AI_HUD_CH_OBJECTIVE_POPUP:
        elem_x = 0x24;
        elem_y = (is_blocking != 0U) ? 0x88 : 0x7C;
        draw_flags = 0x21;
        break;

    case AI_HUD_CH_SUBTITLE_BOTTOM:
    case AI_HUD_CH_RADIO_POPUP:
        if (color_slot == AI_HUD_CH_RADIO_POPUP) {
            msg_data->visibility_flag = 0U;
            if (gHud_QueueTextMessage_State_1 == 0x3FA) {
                elem_x = 0xA0;
                elem_y = 0x30;
                draw_flags = 0x21;
            } else {
                elem_x = 0x20;
                elem_y = 0x8A;
                draw_flags = 0x20;
            }
            color_slot = AI_HUD_CH_SUBTITLE_BOTTOM;
        } else {
            elem_x = 0xA0;
            elem_y = 0x9C;
            draw_flags = 0x21;
        }
        if (is_blocking != 0U) {
            elem_y += 0xC;
        }
        break;

    case AI_HUD_CH_OBJECTIVE_BANNER:
        if (Ai_GetRadarTeamColor(msg_data->player_idx, 3U) != Ai_GetHudTeamColor(msg_data->player_idx, 3U)) {
            msg_actor->flags |= 1U;
            return;
        }
        color_slot = AI_HUD_CH_BRIEFING_CENTER;
        /* fall through */
    case AI_HUD_CH_BRIEFING_CENTER:
        msg_data->visibility_flag = 0U;
        if (is_blocking == 0U) {
            duration_ticks = 0x96;
            msg_data->block_input_flag = 1U;
            elem_y = 0x24;
        } else {
            elem_y = 0x30;
        }
        elem_x = 0xA0;
        draw_flags = 0x21;
        break;

    case AI_HUD_CH_PROMPT_BOTTOM:
        color_slot = AI_HUD_CH_TOP_ALERT;
        elem_x = 0xA0;
        if (gHud_QueueTextMessage_State_2 == 1) {
            elem_y = 0x3A;
        } else if (gHud_QueueTextMessage_State_2 == 2) {
            if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                elem_y = 0x3A;
            } else {
                elem_y = 0x74;
                msg_data->visibility_flag = 0U;
            }
        } else {
            elem_y = 0x3A;
            msg_data->visibility_flag = 0U;
        }
        draw_flags = 0x21;
        break;

    default: {
        s16 vp_w = 0xA0;
        s16 vp_h = 0x78;
        duration_ticks = 0x1E;
        msg_data->visibility_flag = 0U;
        if (gStageMenu_BootConfig != 0) {
            if (gHud_QueueTextMessage_State_2 == 2) {
                if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                    vp_w = 0x50;
                }
                vp_h = 0x3C;
            } else if (gHud_QueueTextMessage_State_2 > 2 && gHud_QueueTextMessage_State_2 < 5) {
                vp_w = 0x50;
                vp_h = 0x3C;
            }
            elem_x = 0x16;
            elem_y = (s16)((vp_h * 2) - 0x18);
            draw_flags = 0x840;
            Ai_Strupr(text_buf);
        } else if (anim_id == -1) {
            elem_x = 0x20;
            elem_y = (s16)((vp_h * 2) - 0x20);
            draw_flags = 0x20;
        } else {
            elem_x = vp_w;
            elem_y = (s16)(vp_h - 0x20);
            draw_flags = 0x21;
        }
        break;
    }
    }

    if (override_duration > 0) {
        duration_ticks = override_duration;
    }

    if (world_pos != NULL) {
        f32 dist;
        msg_data->world_pos = *world_pos;
        dist = Vec3_DistanceXZ(&msg_data->world_pos, &Ai_GetMainPlayerActor()->pos);
        msg_data->min_dist = (dist < 4.0f) ? 4.0f : dist;
    } else {
        msg_data->world_pos.y = 65536.0f;
    }

    msg_data->render_flags = 0U;
    msg_data->priority = pos_x;
    msg_data->alignment_flag = align_flag;
    msg_data->color_slot = color_slot;
    msg_data->style_param = style_param;
    Ai_Strcpy(msg_data->text, text_buf);

    elem = Ai_AsOverlay(OverlayPool_PopFreeNode());
    if (elem == NULL) {
        msg_actor->flags |= 1U;
    } else {
        elem->text_ptr = msg_data->text;
        elem->text_len = text_len;
        elem->pos_x = elem_x;
        elem->pos_y = elem_y;
        elem->rgba_top = 0U;
        elem->rgba_bottom = 0U;
        elem->draw_flags = (u16)draw_flags;
        ListNode_InsertBefore(elem, cam);
        msg_actor->type = AI_ACTOR_KIND_SUBTITLE;
        msg_data->overlay = elem;
        msg_data->duration_ticks = (s16)duration_ticks;
        msg_data->fade_step = 4096.0f / (f32)(u32)duration_ticks;
    }

    if (anim_id != -1) {
        msg_data->model_entry = (s32)(uintptr_t)(orig_cam->owner_player);
        ModelAsset_AttachToActor(msg_actor, (s32)anim_id, (s32)model_bank);
        msg_actor->pos.x = 0.0f;
        msg_actor->pos.y = 0.0f;
        msg_actor->pos.z = 0.5f;
        msg_actor->rot.x = 0.0f;
        msg_actor->rot.y = 0.0f;
        msg_actor->rot.z = -2048.0f;
        msg_actor->lifecycle_state = 0;
        msg_actor->room = NULL;
        msg_actor->model_flags |= 0x1000U;
        msg_actor->anim_time = (f32)(((f64)(0.0625f / msg_actor->anim_rate)) * 0.015625);
    } else {
        msg_data->model_entry = 0;
    }

    msg_data->color_rgba = Ai_GetHudTeamColor(msg_data->player_idx, msg_data->color_slot);
    if (is_blocking != 0U) {
        msg_data->render_flags |= 1U;
        Ai_IncrementMissionHudCounter(msg_data->player_idx, (s32)msg_data->color_slot);
    }
}

s32 Hud_MeasureTextWidth(s8 *text) {
    const u8 *char_tbl = Ai_GetStringCharTypeTable();
    s32 space_len = 0;
    s32 total_len = 0;
    s8 *cursor;

    if (*text == 0) {
        return 0;
    }
    cursor = text;
    if ((char_tbl[(u8)*cursor] & 1U) != 0U) {
        do {
            if (*cursor == 0xA) {
                *cursor = 0x20;
            }
            cursor += 1;
            total_len += 1;
            space_len += 1;
        } while ((char_tbl[(u8)*cursor] & 1U) != 0U);
        cursor = text + space_len;
    }
    if (*cursor != 0 && (char_tbl[(u8)*cursor] & 1U) == 0U) {
        cursor = text + space_len + 1;
        for (;;) {
            s8 ch = *cursor;
            total_len += 1;
            if (ch == 0) {
                break;
            }
            cursor += 1;
            if ((char_tbl[(u8)ch] & 1U) != 0U) {
                break;
            }
        }
    }
    return total_len;
}

void *Hud_FormatTimeString(s8 *buffer, s32 seconds) {
    s32 line_len = 0;
    s32 line_start = 0;

    for (;;) {
        s8 *word_ptr = buffer + line_start + line_len;
        s32 word_len = Hud_MeasureTextWidth(word_ptr);
        s32 next_len = line_len + word_len;
        if (word_len == 0) {
            break;
        }
        if (next_len >= seconds) {
            *word_ptr = 0xA;
            line_start += line_len + 1;
            line_len = 0;
        } else {
            line_len = next_len;
        }
    }
    return buffer;
}

void Hud_SubmitSubtitleText(void *player, u8 *text, s32 align_x, s32 align_y, f32 duration, s32 color_slot) {
    char sentence_buf[0x200];
    char combined_buf[0x200];
    u8 *src = text;
    char *line_cursor;
    AiActor **active_slots = Ai_GetActiveGuardsSlotBase();
    s32 slot_idx;

    combined_buf[0] = '\0';
    while (*src != 0U) {
        s32 char_count = 0;
        s32 saw_punct = 0;
        s32 dst_pos = 0;

        while (*src != 0U) {
            s32 is_punct = (*src == '.' || *src == '!' || *src == '?') ? 1 : 0;
            if (saw_punct != 0) {
                src += 1;
                if (is_punct != 0) {
                    sentence_buf[dst_pos++] = (char)*src;
                    /* match original consumption pattern */
                } else {
                    break;
                }
            } else {
                if (is_punct != 0 && char_count >= (align_x / 2)) {
                    saw_punct = 1;
                }
                sentence_buf[dst_pos++] = (char)*src++;
                char_count += 1;
            }
        }
        sentence_buf[dst_pos] = '\0';
        Hud_FormatTimeString(Ai_AsS8Ptr(sentence_buf), align_x);
        if (combined_buf[0] != '\0') {
            Ai_Strcat(combined_buf, Ai_GetSubtitleJoinStr());
        }
        Ai_Strcat(combined_buf, sentence_buf);
    }

    gHud_SubmitSubtitleText_Counter = 0U;
    line_cursor = combined_buf;
    if (combined_buf[0] != '\0') {
        s32 line_count = 0;
        while (*line_cursor != '\0') {
            char *line_start = line_cursor;
            if (*line_cursor != '\n') {
                for (;;) {
                    line_cursor += 1;
                    if (*line_cursor == '\0' || *line_cursor == '\n') {
                        if (line_cursor != line_start) {
                            line_count += 1;
                            if (*line_cursor == '\0' || line_count >= align_y) {
                                s32 chunk_len = (s32)(line_cursor - line_start);
                                s32 prev_head = Actor_GetListHead();
                                AiActor *new_head;

                                Ai_Memcpy(sentence_buf, line_start, (size_t)chunk_len);
                                sentence_buf[chunk_len] = '\0';
                                gHud_QueueTextMessage_Counter += 1;
                                Hud_QueueTextMessage(0, player, Ai_AsU8Ptr(sentence_buf), -1, -1, 1, 0, 0, color_slot & 0xFF, 0, 0x1E);
                                new_head = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead()));
                                active_slots[gHud_SubmitSubtitleText_Counter] = (new_head != Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(prev_head))) ? new_head : NULL;
                                gHud_SubmitSubtitleText_Counter += 1U;
                                break;
                            }
                        } else {
                            break;
                        }
                    }
                }
            }
            if (*line_cursor != '\0') {
                line_cursor += 1;
            }
            line_count = 0;
        }
    }

    if ((s16)gHud_SubmitSubtitleText_Counter != 0) {
        f32 per_line_ticks = ((duration / (f32)(s16)gHud_SubmitSubtitleText_Counter) * 30.0f) - 15.0f;
        if (per_line_ticks < 1.0f) {
            per_line_ticks = 1.0f;
        }
        for (slot_idx = 0; slot_idx < (s16)gHud_SubmitSubtitleText_Counter; slot_idx++) {
            AiActor *msg_actor = active_slots[slot_idx];
            if (msg_actor != NULL) {
                AiHudMessageData *msg_data = Ai_AsHudMessageData(msg_actor->data);
                msg_data->duration_ticks = (s16)(s32)per_line_ticks;
                msg_data->fade_step = 4096.0f / per_line_ticks;
            }
        }
    }
}

void Hud_ShowObjectiveTimer(s32 timer_id) {
    u8 text_buf[0x400];
    f32 duration_sec;

    Music_PlayAmbientStream(timer_id, 0);
    duration_sec = Audio_GetTrackDurationSec(timer_id);
    Mission_FormatObjectiveText(Ai_AsS32Ptr(text_buf), timer_id);
    Hud_SubmitSubtitleText(Ai_GetMainHudCam(), text_buf, 0x20, 2, duration_sec, 4);
}

void Hud_ShowRemainingSeconds(s32 timer_id, s32 ticks) {
    u8 text_buf[0x400];

    Mission_FormatObjectiveText(Ai_AsS32Ptr(text_buf), timer_id);
    Hud_SubmitSubtitleText(Ai_GetMainHudCam(), text_buf, 0x20, 2, (f32)ticks * 0.033333335f, 4);
}

void Hud_ShowObjectiveStatus(void *actor, void *objective_def, s8 status_code) {
    AiActor *obj_actor = Ai_AsActor(actor);
    AiObjectiveItemDef *defs = Ai_AsObjectiveDef(objective_def);
    AiObjectiveRecord *records = Ai_GetObjectiveRecords();
    AiActor **active_slots = Ai_GetActiveGuardsSlotBase();
    s32 seen = 0;
    s32 rec_idx;
    s32 def_idx;

    if (obj_actor != NULL) {
        obj_actor->flags |= 0x10000000U;
    }

    for (rec_idx = 0; rec_idx < (s32)gPool_ClearEntitySlots_Buffer[0]; rec_idx++) {
        if (records[rec_idx].objective_def == objective_def) {
            seen = 1;
        }
    }
    if (seen == 0) {
        s32 next_idx = (s32)gPool_ClearEntitySlots_Buffer[0];
        records[next_idx].status_code = status_code;
        records[next_idx].objective_def = objective_def;
        gPool_ClearEntitySlots_Buffer[0] = (u8)(next_idx + 1);
    }

    gHud_QueueTextMessage_Counter += 1;
    for (def_idx = 0; def_idx < (s32)status_code; def_idx++) {
        AiObjectiveItemDef *cur_def = &defs[def_idx];
        f32 display_sec = 5.0f;
        s32 slot_idx;

        if (cur_def->string_id == 0x237U) {
            display_sec = 0.0f;
        }
        if (cur_def->voice_or_flags < 0) {
            display_sec = Audio_GetTrackDurationSec(cur_def->voice_or_flags & 0xFFFFFF);
        }
        Hud_SubmitSubtitleText(Ai_GetCamera(0), Ai_AsU8Ptr(Text_GetStringPtr((s32)cur_def->string_id, NULL)),
                               0x20, 2, display_sec + 0.5f, gHud_ShowObjectiveStatus_State);
        if ((s16)gHud_SubmitSubtitleText_Counter != 0) {
            for (slot_idx = 0; slot_idx < (s16)gHud_SubmitSubtitleText_Counter; slot_idx++) {
                AiActor *msg_actor = active_slots[slot_idx];
                AiActor *target_msg;

                if (msg_actor != NULL) {
                    AiHudMessageData *msg_data = Ai_AsHudMessageData(msg_actor->data);
                    if (obj_actor != NULL) {
                        f32 dist;
                        msg_data->style_param = (s32)(uintptr_t)(obj_actor);
                        msg_data->world_pos = obj_actor->pos;
                        dist = Vec3_DistanceApprox(&msg_data->world_pos, &Ai_GetMainPlayerActor()->pos);
                        msg_data->min_dist = (dist < 4.0f) ? 4.0f : dist;
                    }
                }
                if (cur_def->voice_or_flags < 0) {
                    target_msg = active_slots[0];
                } else {
                    target_msg = active_slots[(s16)gHud_SubmitSubtitleText_Counter - 1];
                }
                Ai_AsHudMessageData(target_msg->data)->priority = cur_def->voice_or_flags;
                Ai_AsHudMessageData(active_slots[(s16)gHud_SubmitSubtitleText_Counter - 1]->data)->alignment_flag = (u8)cur_def->alignment_flag;
            }
        }
    }
}

void Hud_CreatePauseBanner(void) {
    if (gHud_CreatePauseBanner_Buffer[0] == 0) {
        AiActor *banner_actor;
        gHud_CreatePauseBanner_Buffer[0] = 1;
        banner_actor = Ai_AsActor(Actor_AllocAndInsertHead(0x138, 0, 0));
        if (banner_actor != NULL) {
            AiPauseBannerData *banner_data = Ai_AsPauseBannerData(banner_actor->data);
            AiOverlayElem *elem = Ai_AsOverlay(OverlayPool_PopFreeNode());
            if (elem != NULL) {
                char *str = Ai_AsCharPtr(Text_GetStringPtr(0xF8, NULL));
                elem->text_ptr = str;
                elem->text_len = (s16)Ai_Strlen(str);
                elem->pos_x = 0xA0;
                elem->pos_y = 0x78;
                elem->rgba_top = 0xFFFFFF00U;
                elem->rgba_bottom = 0U;
                elem->draw_flags = 1U;
                ListNode_InsertBefore(elem, Ai_GetCamera(0));
                banner_data->overlay = elem;
            }
            banner_actor->lifecycle_state = AI_BANNER_FADE_IN;
            banner_actor->type = 0x69U;
        }
    }
}

void Hud_UpdatePauseBanner(void *banner_entity) {
    AiActor *banner = Ai_AsActor(banner_entity);
    AiOverlayElem *elem = Ai_AsPauseBannerData(banner->data)->overlay;
    u8 cur_alpha = (u8)(elem->rgba_top & 0xFFU);
    s32 next_alpha = (s32)cur_alpha;

    switch ((AiPauseBannerState)banner->lifecycle_state) {
    case AI_BANNER_FADE_IN:
        next_alpha += 8;
        if (next_alpha >= 0x100) {
            banner->lifecycle_state = AI_BANNER_HOLD;
            next_alpha = 0xFF;
        }
        break;
    case AI_BANNER_HOLD:
        next_alpha -= 8;
        if (next_alpha < 0) {
            u16 next_str_id = (elem->text_ptr == Ai_AsCharPtr(Text_GetStringPtr(0xF8, banner))) ? 0x2ABU : 0xF8U;
            banner->lifecycle_state = AI_BANNER_FADE_IN;
            next_alpha = 0;
            elem->text_ptr = Ai_AsCharPtr(Text_GetStringPtr((s32)next_str_id, NULL));
            elem->text_len = (s16)Ai_Strlen(elem->text_ptr);
        }
        break;
    default:
        break;
    }

    {
        u32 a = (u32)(s16)next_alpha;
        elem->rgba_top = (a << 16U) | (a << 8U) | 0xFF000000U | a;
    }
}

void *Hud_SpawnMissionPrompt(f32 *pos, void *unused_arg, void *prompt_def) {
    AiMissionPromptDef *def = Ai_AsMissionPromptDef(prompt_def);
    AiActor *prompt_actor = NULL;

    (void)unused_arg;
    if ((s8)gOvl_Difficulty[0] == 0 ||
        (s8)gOvl_Difficulty[0] >= 3 ||
        def->prompt_id == 9U ||
        def->prompt_id == 0xDU) {
        prompt_actor = Ai_AsActor(Actor_AllocAndInsertHead(0, (s32)(uintptr_t)(pos), 0));
        if (prompt_actor != NULL) {
            u16 pid = def->prompt_id;
            prompt_actor->type = 0x6AU;
            prompt_actor->action_mode = (s16)pid;
            Ai_GetMissionPrompts()[pid].triggered_flag = 0U;
        }
    }
    return prompt_actor;
}

void Hud_UpdateMissionPrompt(void *prompt_entity) {
    AiActor *prompt_actor = Ai_AsActor(prompt_entity);
    AiActor *main_player;
    AiPlayerData *player_data;
    AiMissionPromptEntry *entry;
    s32 skip_dist = 0;
    s32 obj_slot = 0;

    if ((s8)gMath_DemoMode[0] != 0) {
        return;
    }
    main_player = Ai_GetMainPlayerActor();
    if (main_player == NULL) {
        return;
    }

    player_data = Ai_AsPlayerData(main_player->data);
    entry = &Ai_GetMissionPrompts()[prompt_actor->action_mode];

    switch ((AiMissionPromptCheck)entry->check_type) {
    case AI_PROMPT_REQUIRE_KEYCARD_FLAG:
        if ((Inventory_HasItem((s32)(uintptr_t)(player_data), 2, 1) & 0xFF) == 0 || gHud_UpdateMissionPrompt_Flag == 0) {
            return;
        }
        skip_dist = 1;
        break;
    case AI_PROMPT_REQUIRE_OBJ_NOT_COMPLETE:
        if (MissionState_GetObjectiveState(2, 0) == 3) {
            return;
        }
        break;
    case AI_PROMPT_REQUIRE_PLAYER_FLAG:
        if (Ai_GetWeaponSlot(player_data, 8)->unlocked == 0U) {
            return;
        }
        skip_dist = 1;
        break;
    case AI_PROMPT_REQUIRE_SCANNER_EQUIPPED:
        if (main_player->anim_state->current_weapon != AI_WEAPON_KEYCARD_SCANNER) {
            return;
        }
        skip_dist = 1;
        break;
    default:
        break;
    }

    if (skip_dist == 0 && Vec3_Distance(&prompt_actor->pos, &main_player->pos) >= 3.0f) {
        return;
    }

    switch ((AiPromptModeSelector)Ai_GetMissionHudBlock(player_data->player_index)->prompt_mode) {
    case AI_PROMPT_MODE_1:
    case AI_PROMPT_MODE_3:
    case AI_PROMPT_MODE_5:
    case AI_PROMPT_MODE_7:
        obj_slot = 1;
        break;
    default:
        obj_slot = 0;
        break;
    }

    if (entry->triggered_flag == 0U) {
        entry->triggered_flag = 1U;
        if (*entry->objective_ids[obj_slot] >= 0) {
            gHud_ShowObjectiveStatus_State = 1;
        }
        Hud_ShowObjectiveStatus(NULL, entry->objective_ids[obj_slot], 1);
        gHud_ShowObjectiveStatus_State = 2;
    }
    prompt_actor->flags |= 1U;
}

void Hud_SetLetterboxOverlay(s16 pos_x, s16 pos_y, s16 width, s8 alpha) {
    AiOverlayElem *elem = Ai_AsOverlay(OverlayElement_AllocAndInsert(4));

    if (elem != NULL) {
        TwineAnimObject_ApplyBankEntry(elem, 3, 0x2A);
        elem->rgba_top = 0xFFU;
        elem->pos_x = pos_x;
        elem->pos_y = pos_y;
        elem->scale_x = width;
        elem->rgba_bottom = 0U;
        Ai_SetOverlayLayerMode(elem, 0x14U);
        elem->scale_y = (u8)alpha;
    }
}
