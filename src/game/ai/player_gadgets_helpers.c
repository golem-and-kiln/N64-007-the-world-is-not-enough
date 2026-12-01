/* Modular unit ai/player_gadgets_helpers: Player_LoadWeaponModel, Player_CycleWeaponForward, Player_EquipWeaponBySlot and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Player_LoadWeaponModel(void *player_state, s32 weapon_slot, void *model_out) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);
    AiScreenQuadTable quads;
    s32 player_idx = player_data->player_index;
    AiCameraState *cam = Ai_GetCamera(player_idx);
    s16 quad_w = 0xA0;
    s16 quad_h = 0x78;
    u32 slot_idx;

    (void)model_out;
    Ai_CopyScreenQuads(&quads);
    if (gStageMenu_BootConfig != 0) {
        switch ((AiSplitScreenCount)gHud_QueueTextMessage_State_2) {
        case AI_SPLIT_2P:
            if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                quad_w = 0x50;
            }
            quad_h = 0x3C;
            break;
        case AI_SPLIT_3P:
        case AI_SPLIT_4P:
            quad_w = 0x50;
            quad_h = 0x3C;
            break;
        default:
            break;
        }
    }

    quads.x[1] = quad_w;
    quads.x[3] = quad_w;
    quads.y[2] = quad_h;
    quads.y[3] = quad_h;

    for (slot_idx = 0; slot_idx < 4U; slot_idx++) {
        if (player_data->hud_text_slots[slot_idx] == NULL) {
            player_data->hud_text_slots[slot_idx] = Ai_AsOverlay(OverlayPool_PopFreeNode());
        }
        if (player_data->hud_text_slots[slot_idx] != NULL) {
            AiOverlayElem *elem = player_data->hud_text_slots[slot_idx];
            TwineAnimObject_ApplyBankEntry(elem, weapon_slot, 0x2A);
            elem->rgba_top = 0xFFU;
            elem->rgba_bottom = (elem->rgba_bottom & ~0xFCU) | 0x10U;
            elem->pos_x = quads.x[slot_idx];
            elem->scale_x = quad_w;
            elem->scale_y = (u8)quad_h;
            elem->pos_y = quads.y[slot_idx];
            ListNode_InsertBefore(elem, cam);
            elem->draw_flags = Ai_GetHudTextSlotFlags()[slot_idx];
        }
    }

    if (gStageMenu_BootConfig == 0) {
        if ((AiGadgetOverlayBank)weapon_slot == AI_GADGET_BANK_CAMERA) {
            for (slot_idx = 0; slot_idx < 6U; slot_idx++) {
                AiOverlayElem *elem;
                if (player_data->scope_quad_slots[slot_idx] == NULL) {
                    player_data->scope_quad_slots[slot_idx] = Ai_AsOverlay(OverlayPool_PopFreeNode());
                }
                elem = player_data->scope_quad_slots[slot_idx];
                elem->rgba_top = 0xFF008FU;
                elem->rgba_bottom = (elem->rgba_bottom & ~0xFCU) | 0x10U;
                ListNode_InsertBefore(elem, cam);
                elem->draw_flags = 2U;

                switch ((AiGadgetHudQuadSlot)slot_idx) {
                case AI_GADGET_QUAD_0:
                case AI_GADGET_QUAD_1:
                    TwineAnimObject_ApplyBankEntry(elem, 0xF, 0x2A);
                    if (slot_idx == 0U) {
                        elem->pos_x = 0x50;
                    } else {
                        elem->pos_x = 0xE0;
                        elem->draw_flags |= 0x80U;
                    }
                    elem->pos_y = 0x58;
                    break;
                case AI_GADGET_QUAD_2:
                case AI_GADGET_QUAD_3:
                    TwineAnimObject_ApplyBankEntry(elem, 0x10, 0x2A);
                    if (slot_idx == 2U) {
                        elem->pos_x = 0x58;
                    } else {
                        elem->pos_x = 0xD8;
                        elem->draw_flags |= 0x80U;
                    }
                    elem->pos_y = 0x78;
                    break;
                case AI_GADGET_QUAD_4:
                    TwineAnimObject_ApplyBankEntry(elem, 0x11, 0x2A);
                    elem->pos_x = 0x80;
                    elem->pos_y = 0x20;
                    break;
                case AI_GADGET_QUAD_5:
                    TwineAnimObject_ApplyBankEntry(elem, 3, 0x2A);
                    elem->pos_x = 0;
                    elem->pos_y = 0x78;
                    elem->scale_y = 8U;
                    elem->scale_x = 0x140;
                    elem->rgba_top = 0xFF001FU;
                    break;
                default:
                    break;
                }
            }
        } else if (weapon_slot == 8) {
            u16 y_high = (u16)((quad_h * 2) - 0x57);
            u16 x_high = (u16)((quad_w * 2) - 0x70);

            for (slot_idx = 0; slot_idx < 4U; slot_idx++) {
                AiOverlayElem *elem;
                s16 pos_x = 0x50;
                s16 pos_y = 0x37;
                u16 flip_flags = 0U;

                if (player_data->scope_quad_slots[slot_idx] == NULL) {
                    player_data->scope_quad_slots[slot_idx] = Ai_AsOverlay(OverlayPool_PopFreeNode());
                }
                elem = player_data->scope_quad_slots[slot_idx];
                elem->rgba_top = 0xFF7FU;
                elem->rgba_bottom = (elem->rgba_bottom & ~0xFCU) | 0x10U;
                ListNode_InsertBefore(elem, cam);
                if (slot_idx >= 2U) {
                    pos_x = (s16)x_high;
                    flip_flags = 0x80U;
                }
                if (slot_idx != 0U && slot_idx != 2U) {
                    pos_y = (s16)y_high;
                    flip_flags |= 0x100U;
                }
                elem->pos_x = pos_x;
                elem->pos_y = pos_y;
                elem->draw_flags = (u16)(flip_flags | 2U);
                TwineAnimObject_ApplyBankEntry(elem, 0x12, 0x2A);
            }
        }
    }
}

void Player_CycleWeaponForward(void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);
    u8 next_zoom = (u8)((player_data->zoom_active + 1U) % 3U);

    player_data->zoom_active = next_zoom;
    if (next_zoom != 1U) {
        ModelAsset_UnloadUnusedBanks(0);
        Sfx_PlayUiSound(0x58);
        Player_EquipWeaponBySlot(0, player_state);
    } else {
        ModelAsset_UnloadUnusedBanks(0);
        Sfx_PlayUiSound(0x57);
        Player_EquipWeaponBySlot(1, player_state);
    }
}

void Player_EquipWeaponBySlot(s32 keep_state, void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);

    if (player_data != NULL) {
        s8 player_idx = player_data->player_index;
        AiCameraState *cam = Ai_GetCamera(player_idx);

        if ((keep_state & 0xFFFF) == 0) {
            player_data->zoom_active = 0U;
            cam->cam_flags = (cam->cam_flags & ~7U) | 1U;
            Player_ReleaseWeaponSlots(player_data);
            TwineListNode_UnlinkAndNotify(player_data->weapon_icon_main);
            player_data->weapon_icon_main = NULL;
            TwineListNode_UnlinkAndNotify(player_data->weapon_icon_alt);
            player_data->weapon_icon_alt = NULL;
            return;
        }

        player_data->zoom_active = 1U;
        cam->cam_flags = (cam->cam_flags & ~7U) | 2U;
        {
            AiHudWeaponIconDesc *descs = Ai_GetHudWeaponIconDescs();
            f32 center_x_adj;

            descs[0].model_id = (s16)player_idx;
            if (player_data->weapon_icon_main == NULL) {
                player_data->weapon_icon_main = Ai_AsOverlay(OverlayElement_CreateFromDesc(&descs[0]));
            }
            center_x_adj = (cam->center_x - 32.0f) + 12.0f;
            player_data->weapon_icon_main->pos_x = (s16)(s32)center_x_adj;
            player_data->weapon_icon_main->pos_y = 0x25;
            player_data->weapon_icon_main->scale_y = 7U;
            player_data->weapon_icon_main->rgba_top = 0xFF0055U;
            descs[1].model_id = (s16)player_idx;
            *Ai_GetHudWeaponIconVariantByte() = 0xA6U;
            if (player_data->weapon_icon_alt == NULL) {
                player_data->weapon_icon_alt = Ai_AsOverlay(OverlayElement_CreateFromDesc(&descs[1]));
            }
            descs[2].model_id = (s16)player_idx;
            descs[3].model_id = (s16)player_idx;
        }
        Player_LoadWeaponModel(player_data, 5, NULL);
        Player_UpdateCrosshairRecoil(player_data);
    }
}

void Player_CycleWeaponBackward(void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);
    u8 next_zoom = (u8)((player_data->zoom_active + 1U) % 3U);

    player_data->zoom_active = next_zoom;
    if (next_zoom != 1U) {
        Sfx_PlayUiSound(0x58);
        Player_EquipSecondaryBySlot(0, player_state);
    } else {
        Sfx_PlayUiSound(0x57);
        Player_EquipSecondaryBySlot(1, player_state);
    }
}

void Player_EquipSecondaryBySlot(s32 keep_state, void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);

    if (player_data != NULL) {
        AiCameraState *cam = Ai_GetCamera(player_data->player_index);
        if ((keep_state & 0xFFFF) == 0) {
            player_data->zoom_active = 0U;
            cam->cam_flags = (cam->cam_flags & ~7U) | 1U;
            Player_ReleaseWeaponSlots(player_data);
            return;
        }
        player_data->zoom_active = 2U;
        cam->cam_flags = (cam->cam_flags & ~7U) | 4U;
        Player_LoadWeaponModel(player_data, 8, NULL);
    }
}

void Player_CancelReloadAndEquip(s32 player_state) {
    void *player = (OpaquePtr)(uintptr_t)(u32)(player_state);
    Player_StartWeaponReloadAnim(player);
    Player_PlayViewmodelEquipAnim(player);
}

void Player_ExecuteWeaponCommand(void *player, s32 command_id, s8 param) {
    AiActor *actor = Ai_AsActor(player);

    if (actor != NULL) {
        switch ((AiWeaponCommand)(command_id & 0xFFFF)) {
        case AI_WPN_CMD_SELECT_EXACT: {
            AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
            s8 cur_wpn = actor->anim_state->current_weapon;

            player_data->burst_timer = 0;
            if ((s32)cur_wpn != ((s32)param & 0xFFFF)) {
                if (cur_wpn < AI_WEAPON_FIRST_NON_GUN) {
                    player_data->saved_weapon_slot = (u16)cur_wpn;
                }
                actor->anim_state->pending_weapon = param;
            }
            break;
        }
        case AI_WPN_CMD_ADD_AND_SELECT: {
            AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
            player_data->burst_timer = 0;
            Inventory_SetItemFlag((s32)(uintptr_t)(player_data), (s32)(u8)param, command_id & 0xFF);
            Player_SwitchNextWeapon(actor, 1);
            break;
        }
        default:
            break;
        }
    }
}

void Player_SwitchNextWeapon(void *player, s32 wrap_around) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *viewmodel = player_data->viewmodel;
    s32 wrapped_once = 0;
    s32 skip_special = (s32)(s8)wrap_around;

    switch ((AiViewmodelState)viewmodel->lifecycle_state) {
    case AI_VM_STATE_EQUIP_IN:
    case AI_VM_STATE_EQUIP_DONE:
    case AI_VM_STATE_RELOAD:
    case AI_VM_STATE_FIRE_HOLD:
    case AI_VM_STATE_FIRE_LOOP:
    case AI_VM_STATE_ALT_HOLD:
    case AI_VM_STATE_DROP_PREP:
    case AI_VM_STATE_DROP_ACTIVE:
        return;
    default:
        break;
    }

    Ai_PlayWeaponSfx(actor, 0x118U);
    actor->anim_state->previous_weapon = actor->anim_state->current_weapon;
    actor->anim_state->pending_weapon = actor->anim_state->current_weapon;
    if (actor->anim_state->pending_weapon >= AI_WEAPON_FIRST_NON_GUN) {
        actor->anim_state->pending_weapon = (s8)player_data->saved_weapon_slot;
        return;
    }

    for (;;) {
        s8 cand = (s8)(actor->anim_state->pending_weapon + 1);
        AiWeaponDef *wpn_def;
        AiWeaponInventorySlot *slot;
        s8 base_cand;

        if (cand >= AI_WEAPON_FIRST_NON_GUN) {
            cand = 0;
        }
        actor->anim_state->pending_weapon = cand;
        wpn_def = Ai_GetWeaponDef(cand);
        if ((wpn_def->flags & 0x8000U) == 0U) {
            continue;
        }
        base_cand = cand;
        slot = Ai_GetWeaponSlot(player_data, cand);
        cand = (s8)(cand + (s8)slot->variant_offset);
        actor->anim_state->pending_weapon = cand;
        if (slot->unlocked == 0U) {
            continue;
        }
        if (skip_special != 0 && Ai_GetWeaponDef(cand)->category == 0x21U) {
            continue;
        }
        if (cand == AI_WEAPON_NONE) {
            if (wrapped_once != 0 || skip_special == 0) {
                return;
            }
            wrapped_once = 1;
            continue;
        }
        if ((Weapon_HasAmmoAvailable(player_data, cand) & 0xFF) != 0) {
            return;
        }
        if (slot->variant_offset != 0U && (Weapon_HasAmmoAvailable(player_data, base_cand) & 0xFF) != 0) {
            slot->variant_offset = 0U;
            actor->anim_state->pending_weapon = base_cand;
            return;
        }
    }
}

void Player_AutoSelectBestWeapon(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *viewmodel = player_data->viewmodel;
    s32 sfx_id = 0x118;
    s32 check_pass = 1;
    u32 idx;

    switch ((AiViewmodelState)viewmodel->lifecycle_state) {
    case AI_VM_STATE_EQUIP_IN:
    case AI_VM_STATE_EQUIP_DONE:
    case AI_VM_STATE_RELOAD:
    case AI_VM_STATE_FIRE_HOLD:
    case AI_VM_STATE_FIRE_LOOP:
    case AI_VM_STATE_ALT_HOLD:
    case AI_VM_STATE_DROP_PREP:
    case AI_VM_STATE_DROP_ACTIVE:
        break;
    default:
        actor->anim_state->previous_weapon = actor->anim_state->current_weapon;
        if (actor->anim_state->pending_weapon < 0x28) {
            player_data->saved_weapon_slot = (u16)actor->anim_state->current_weapon;
            actor->anim_state->pending_weapon = 0x27;
        }
        for (;;) {
            s8 cand = (s8)(actor->anim_state->pending_weapon + 1);
            actor->anim_state->pending_weapon = cand;
            if (cand >= AI_WEAPON_MAX_SELECTABLE) {
                actor->anim_state->pending_weapon = 0x28;
                if (check_pass == 0) {
                    actor->anim_state->pending_weapon = actor->anim_state->current_weapon;
                    Sfx_PlayUiSound(0xEC);
                    break;
                }
                check_pass = 0;
            }
            if (Ai_GetWeaponSlot(player_data, actor->anim_state->pending_weapon)->unlocked != 0U) {
                if (actor->type == AI_ACTOR_KIND_GUARD) {
                    Sfx_PlayAtPosById(0x118, Ai_Vec3AsU16Pos(&actor->pos));
                } else {
                    Sfx_PlayUiSound(sfx_id);
                }
                break;
            }
        }
        break;
    }

    Player_UpdateWeaponScale(actor);
    player_data->equipped_slot_index = 0U;
    for (idx = 0U; idx < 0x1EU; idx++) {
        if (actor->anim_state->pending_weapon == Ai_GetWeaponSlotTable()[idx].weapon_id) {
            player_data->equipped_slot_index = (u16)idx;
        }
    }
}

void Player_SwitchPreviousWeapon(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiActor *viewmodel = player_data->viewmodel;

    switch ((AiViewmodelState)viewmodel->lifecycle_state) {
    case AI_VM_STATE_LOWER_DONE:
    case AI_VM_STATE_RELOAD:
    case AI_VM_STATE_FIRE_HOLD:
    case AI_VM_STATE_FIRE_LOOP:
    case AI_VM_STATE_ALT_HOLD:
    case AI_VM_STATE_DROP_PREP:
    case AI_VM_STATE_DROP_ACTIVE:
        return;
    default:
        break;
    }

    Ai_PlayWeaponSfx(actor, 0x118U);
    actor->anim_state->previous_weapon = actor->anim_state->current_weapon;
    if (actor->anim_state->pending_weapon >= AI_WEAPON_FIRST_NON_GUN) {
        actor->anim_state->pending_weapon = (s8)player_data->saved_weapon_slot;
        return;
    }

    if ((Ai_GetWeaponDef(actor->anim_state->pending_weapon)->flags & 0x8000U) == 0U) {
        do {
            s8 cand = (s8)(actor->anim_state->pending_weapon - 1);
            if (cand < 0) {
                cand = 0x26;
            }
            actor->anim_state->pending_weapon = cand;
        } while ((Ai_GetWeaponDef(actor->anim_state->pending_weapon)->flags & 0x8000U) == 0U);
    }

    for (;;) {
        s8 cand = (s8)(actor->anim_state->pending_weapon - 1);
        s8 base_cand;
        AiWeaponInventorySlot *slot;

        if (cand < 0) {
            cand = 0x26;
        }
        actor->anim_state->pending_weapon = cand;
        if ((Ai_GetWeaponDef(cand)->flags & 0x8000U) == 0U) {
            continue;
        }
        base_cand = cand;
        slot = Ai_GetWeaponSlot(player_data, cand);
        cand = (s8)(cand + (s8)slot->variant_offset);
        actor->anim_state->pending_weapon = cand;
        if (slot->unlocked == 0U) {
            continue;
        }
        if (cand == AI_WEAPON_NONE || (Weapon_HasAmmoAvailable(player_data, cand) & 0xFF) != 0) {
            return;
        }
        if (slot->variant_offset != 0U && (Weapon_HasAmmoAvailable(player_data, base_cand) & 0xFF) != 0) {
            slot->variant_offset = 0U;
            actor->anim_state->pending_weapon = base_cand;
            return;
        }
    }
}

void Player_HandleDeath(void *player, u16 killer_flags) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);

    Player_CheckWaterSubmersion(actor);
    actor->action_mode = AI_ACTION_KNOCKBACK;
    if ((actor->anim_state->motion_flags & 0x200U) != 0U) {
        actor->action_mode = AI_ACTION_DEAD;
    }

    if (gStageMenu_BootConfig == 0) {
        if (actor->type == 0x4D) {
            AiCameraState *cam = Ai_GetCamera(player_data->player_index);
            f64 zoom_d = (f64)cam->death_zoom_dist;
            if (zoom_d > 0.1) {
                cam->death_zoom_dist = (f32)(zoom_d * 0.9);
            }
            GameMode_Set(0xA);
        }
    } else {
        if (player_data->submerged_flag == 0U) {
            Inventory_ClearItems(player_data);
            if (killer_flags != 3U) {
                Player_SetActionState(actor, 3);
            }
            player_data->submerged_flag = 1U;
        }
        if ((gStage_ProfileDifficultyState[0] != 7U || player_data->team_info->team_flag != 0U) &&
            (gStage_ProfileDifficultyState[0] != 8U || player_data->team_info->team_flag == 0U)) {
            s8 player_idx;
            u8 spawn_hp;

            TwineListNode_UnlinkAndNotify(player_data->team_info->flag_overlay);
            player_data->team_info->flag_overlay = NULL;
            Player_SetActionState(actor, 1);
            player_idx = player_data->player_index;
            player_data->armor_points = 0.0f;
            player_data->hud_armor_display = 0.0f;
            if ((s32)player_idx < gGame_MainLoopTick_State_5) {
                u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)player_idx);
                spawn_hp = Ai_GetPlayerSessionSlots()[remapped].max_health_byte;
            } else {
                spawn_hp = (u8)(Ai_GetCharHealthTier((s32)player_idx) * 5U);
            }
            actor->health = (f32)spawn_hp;
            player_data->hud_alpha_dirty = 0U;
            player_data->hud_bars_dirty = 0x80U;
            player_data->submerged_flag = 0U;
            player_data->hud_health_display = actor->health;
            Player_InitDefaultWeapons(actor);
            Ovl01_Multiplayer_AwardCapturePoints(actor, player_data);
            Player_SelectSpawnPoint(actor);
            if (killer_flags == 3U) {
                player_data->pitch_rad = 0.0f;
                player_data->turret_aim_x = 0.0f;
                player_data->lean_target_pitch = 0.0f;
                player_data->lean_pitch = 0.0f;
                player_data->view_yaw_offset = 1.0f;
                player_data->view_pitch_offset = 1.0f;
                Player_Respawn(actor, &actor->pos, &actor->rot);
                actor->action_mode = AI_ACTION_ON_FOOT;
            } else {
                Player_SetActionState(actor, 0);
            }
            actor->type = killer_flags;
            player_data->scanner_state = AI_SCANNER_FADE_OUT;
            actor->scale_fixed |= 0x200;
            Ovl01_Multiplayer_UpdateTeamKillTracker((s16)player_data->player_index);
        }
    }
}
