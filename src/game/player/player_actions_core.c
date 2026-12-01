/* Modular unit player/player_actions_core: Player_ResetWeaponState, Player_SetActionState, Player_SetWeaponState and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Player_ResetWeaponState(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;

    state->weapon_fire_flag = 0U;
    state->bob_scale = 256.0f;
    state->recoil_state_a = 0;
    state->recoil_state_b = 0;
    state->recoil_state_c = 0;
}

void Player_SetActionState(void *player, s16 action_state) {
    PropActor *player_actor = player;

    player_actor->sub_state = action_state;
}

void Player_SetWeaponState(void *player, s16 weapon_state) {
    PropActor *player_actor = player;

    player_actor->weapon_state = weapon_state;
    if (weapon_state == 0) {
        Player_ResetWeaponState(player_actor);
    }
}

void Player_UpdateViewmodelBob(void *player, f32 delta_time) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    f32 phase;
    f32 sin_swing;
    f32 cos_swing;
    f32 eye_span;
    f32 scale_factor;
    f32 pitch_rad;
    f32 roll_val;

    phase = gPlayer_UpdateViewmodelBob_Value + delta_time;
    gPlayer_UpdateViewmodelBob_Value = phase;
    sin_swing = Math_CosRadians(phase * 3.0f) * Math_SinRadians(phase);
    cos_swing = Math_SinRadians(phase * 3.0f) * Math_CosRadians(phase);
    eye_span = state->stand_eye_height - state->crouch_eye_height;
    if (player_actor->weapon_state != 3) {
        scale_factor = 1.0f;
    } else {
        gPlayer_UpdateViewmodelBob_State_1 = 0;
        gPlayer_UpdateViewmodelBob_State_2 = 0;
        scale_factor = 1.0f - ((state->stand_eye_height - player_actor->pos.y) / eye_span);
    }
    pitch_rad = Math_Asinf(((sin_swing * 0.05f) / eye_span) * scale_factor);
    roll_val = Math_Asinf(((cos_swing * 0.05f) / eye_span) * scale_factor) * 651.8986f;
    state->viewmodel_shadow->rot.x = (pitch_rad + (-1.5707964f)) * 651.8986f;
    state->viewmodel_shadow->rot.z = roll_val;
}

f32 Player_ComputeAngleStep(f32 current_angle, f32 target_angle, f32 rate) {
    s32 diff = (((s32)target_angle - (s32)current_angle) << 20) >> 20;
    f32 step = 0.0f;

    if (diff != 0) {
        s32 rounded = (diff < 0) ? (diff - 1) : (diff + 1);
        f32 neg_rate = -rate;

        step = (f32)(rounded >> 1);
        if (step < neg_rate) {
            step = neg_rate;
        } else if (rate < step) {
            step = rate;
        }
    }
    return step;
}

void Player_UpdateCrosshairRecoil(void *player_state) {
    PlayerState *state = player_state;

    if (state->hud_slots_3E4[2] != NULL) {
        s16 pos_y = (s16)(s32)((120.0f - (state->look_pitch * 23.0f)) - 8.0f);

        state->hud_slots_3E4[2]->pos_y = pos_y;
        state->hud_slots_3E4[3]->pos_y = pos_y;
    }
    if (state->hud_slots_3E4[5] != NULL) {
        state->hud_slots_3E4[5]->pos_y += 1;
        if ((u16)state->hud_slots_3E4[5]->pos_y >= 0xF1U) {
            state->hud_slots_3E4[5]->pos_y = 0;
        }
    }
    if (state->hud_3FC != NULL) {
        u16 width_val = (u16)(s32)(((f32)state->radar_or_zoom_520 * 0.0005561735f) * 42.0f);

        state->hud_3FC->width_26 = (width_val == 0U) ? 1U : width_val;
    }
}

s32 Player_HandleWeaponHit(void *player, s32 target_type) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    PlayerRig *rig;

    if ((player_actor->health > 0.0f) || (player_actor->actor_type != (u16)target_type)) {
        return 0;
    }
    TwineVisualComponent_ResetMotionMetrics(player_actor);
    if ((state->mount_or_turret != NULL) && (state->mount_or_turret->actor_type == PLAYER_ACTOR_TYPE_MOUNT_TURRET)) {
        state->mount_or_turret->sub_state = 5;
        state->mount_or_turret = NULL;
    }
    player_actor->health = 0.0f;
    Sfx_PlayWeaponHitStub();
    Weapon_SpawnDroppedFromActor(player_actor, 0, (u16)player_actor->rig->primary_weapon);
    GuardAI_EvaluateHitReaction(player_actor);
    rig = player_actor->rig;
    rig->equipped_weapon = 0;
    rig->primary_weapon = 0;
    rig->secondary_weapon = 0;
    Player_CancelReloadForActor(player_actor);
    state->viewmodel_gun->sub_state = 0;
    Anim_ResetActorAnimProfile(player_actor);
    state->state_5A8 = 2U;
    if (state->crosshair_elem != NULL) {
        state->crosshair_elem->anim_bits = (u8)((state->crosshair_elem->anim_bits & ~0xFCU) | 0x1CU);
    }
    Player_SetActionState(player_actor, 2);
    Player_SetWeaponState(player_actor, ((player_actor->rig->rig_flags & 0x200U) == 0U) ? 8 : 0xA);
    if (gStageMenu_BootConfig == 0) {
        Audio_DuckMenuVolume();
        Sfx_PlayUiSound(0x101);
    } else {
        if (state->mp_info->status_overlay == NULL) {
            PlayerState *killer_state = Player_FindPlayerStateById(state->last_attacker_id);
            s16 banner_id;
            void *banner_buf;
            void *left_str;
            void *right_str;
            const char *fmt;

            Ovl01_Multiplayer_HandleFlagPickup(player_actor);
            banner_id = (s16)(state->player_index + 0x4013);
            Player_SetMpBannerIds((s16)state->player_index, banner_id);
            banner_buf = Text_GetStringPtr((u16)banner_id, NULL);
            if ((killer_state != NULL) && (killer_state != state)) {
                fmt = Player_GetFmtStr42E0();
                left_str = Text_GetStringPtr(0x1B1, NULL);
                right_str = Player_GetMpColorEntry(TwineStageLookup_RemapIndex((u16)(u8)killer_state->player_index));
            } else {
                fmt = Player_GetFmtStr42E8();
                left_str = Player_GetMpColorEntry(TwineStageLookup_RemapIndex((u16)(u8)state->player_index));
                right_str = Text_GetStringPtr(0x1B2, NULL);
            }
            sprintf(banner_buf, fmt, left_str, right_str);
            Ovl01_Multiplayer_GetSplitscreenCenter(Player_GetMpBannerXPtr(), Player_GetMpBannerYPtr());
            state->mp_info->status_overlay = OverlayElement_CreateFromDesc(Player_GetMpBannerDesc());
        }
        player_actor->flags_5C &= ~0x200U;
    }
    if (state->loop_voice_a != -1) {
        Sfx_StopVoiceAndUnregister(state->loop_voice_a);
        state->loop_voice_a = -1;
    }
    return 1;
}

void Player_ApplyMultiplayerSpawn(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    PlayerCameraState *cam;
    Vec3f *spawn_pos;
    Vec3f *spawn_rot;
    s32 bone_idx;

    ListNode_Unlink(player_actor);
    cam = Player_GetCameraSlot(state->player_index);
    spawn_pos = Player_GetSpawnPointPos(gPlayer_ApplyMultiplayerSpawn_Counter);
    player_actor->pos = *spawn_pos;
    player_actor->prev_pos = player_actor->pos;
    cam->pos = player_actor->prev_pos;
    cam->prev_pos = cam->pos;
    for (bone_idx = 0; bone_idx < player_actor->rig->bone_count; bone_idx++) {
        Vec3f *bones_a = (Vec3f *)(uintptr_t)player_actor->rig->bones_a;
        Vec3f *bones_b = (Vec3f *)(uintptr_t)player_actor->rig->bones_b;

        bones_a[bone_idx] = player_actor->pos;
        bones_b[bone_idx] = player_actor->pos;
    }
    spawn_rot = Player_GetSpawnPointRot(gPlayer_ApplyMultiplayerSpawn_Counter);
    player_actor->rot = *spawn_rot;
    player_actor->vel = player_actor->rot;
    WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), player_actor, 0U);
    gPlayer_ApplyMultiplayerSpawn_Counter += 1;
    if ((u32)gPlayer_ApplyMultiplayerSpawn_Counter == gSecurityCam_Update_State) {
        gPlayer_ApplyMultiplayerSpawn_Counter = 0;
    }
    Player_GetCameraSlot(state->player_index)->tracked_room = player_actor->room;
    Player_SetActionState(player_actor, 0);
}

void Player_SelectSpawnPoint(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    s32 team_mode = ((u32)(gStage_ProfileDifficultyState[0] - 2U) < 2U) ? 1 : 0;
    s16 chosen_idx = 0;

    if (team_mode == 0) {
        s32 retries_done = 0;

        while (retries_done == 0) {
            s16 candidate = (s16)TwineRandom_Range(gSecurityCam_Update_State);
            s16 slot_idx;

            retries_done = 1;
            for (slot_idx = 0; slot_idx < gHud_DrawRadarAndMarkers_State; slot_idx++) {
                if (slot_idx != state->player_index) {
                    PropActor *other = Player_GetSlotActor((s32)slot_idx);

                    if (Vec3_DistanceApprox(Player_GetSpawnPointPos((s32)(u16)candidate), &other->pos) < 3.0f) {
                        retries_done = 0;
                        break;
                    }
                }
            }
            chosen_idx = candidate;
        }
    } else {
        f32 best_min_dist = -1.0f;
        u16 candidate;

        for (candidate = 0U; candidate < (u16)gSecurityCam_Update_State; candidate++) {
            if (*Player_GetSpawnPointTeamPtr((s32)candidate) == state->mp_info->team_id) {
                f32 min_dist = 4194304.0f;
                s16 slot_idx;

                for (slot_idx = 0; slot_idx < gHud_DrawRadarAndMarkers_State; slot_idx++) {
                    if (slot_idx != state->player_index) {
                        PropActor *other = Player_GetSlotActor((s32)slot_idx);
                        f32 dist = Vec3_DistanceApprox(Player_GetSpawnPointPos((s32)candidate), &other->pos);

                        if (dist < min_dist) {
                            min_dist = dist;
                        }
                    }
                }
                if (best_min_dist < min_dist) {
                    best_min_dist = min_dist;
                    chosen_idx = (s16)candidate;
                }
            }
        }
    }
    gPlayer_ApplyMultiplayerSpawn_Counter = (s32)chosen_idx;
    Player_ApplyMultiplayerSpawn(player_actor);
}

void Player_ResetSpawnPoints(void) {
    gSecurityCam_Update_State = 0U;
    gPlayer_ApplyMultiplayerSpawn_Counter = 0;
}

void Player_RegisterSpawnPoint(void *pos, void *rot, s8 team_id) {
    Vec3f *spawn_pos = pos;
    Vec3f *spawn_rot = rot;

    *Player_GetSpawnPointPos((s32)gSecurityCam_Update_State) = *spawn_pos;
    *Player_GetSpawnPointRot((s32)gSecurityCam_Update_State) = *spawn_rot;
    *Player_GetSpawnPointTeamPtr((s32)gSecurityCam_Update_State) = (u8)team_id;
    gSecurityCam_Update_State += 1U;
}

void Player_PlayViewmodelEquipAnim(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    PropActor *arm = state->viewmodel_arm;
    PropActor *hand = state->viewmodel_hand;

    ModelAsset_AttachToActor(arm, 9, 0x1B);
    arm->anim_frame = 8U;
    ModelAsset_AttachToActor(hand, 6, 0x1B);
}

void *Player_SpawnViewmodelPart(s32 model_id, s16 layer_id) {
    PropActor *part = Actor_AllocAndInsertHead(0, 0, 0);

    if (part != NULL) {
        part->actor_type = PLAYER_ACTOR_TYPE_VIEWMODEL;
        part->owner_actor = (OpaquePtr)(uintptr_t)(model_id);
        part->color_a = 0xC0U;
        part->render_flags |= 0x8000U;
        part->scale = 1.0f;
        VisualComponent_SetDepthLayer(part, layer_id);
    }
    return part;
}

void *Player_SpawnViewmodelShadow(s32 model_id) {
    PropActor *shadow = Actor_AllocAndInsertHead(0, 0, 0);

    if (shadow != NULL) {
        shadow->actor_type = PLAYER_ACTOR_TYPE_VIEWMODEL;
        shadow->owner_actor = (OpaquePtr)(uintptr_t)(model_id);
        shadow->render_flags |= 0x8000U;
        shadow->scale = 1.0f;
    }
    return shadow;
}

void *Player_SpawnViewmodelOverlay(s32 model_id, s16 layer_id) {
    PropActor *overlay = Actor_AllocAndInsertHead(0, 0, 0);

    if (overlay != NULL) {
        overlay->actor_type = PLAYER_ACTOR_TYPE_VIEWMODEL;
        overlay->owner_actor = (OpaquePtr)(uintptr_t)(model_id);
        overlay->color_r = 0x80U;
        overlay->color_g = 0U;
        overlay->color_b = 0U;
        VisualComponent_SetDepthLayer(overlay, layer_id);
    }
    return overlay;
}

void Player_InitDefaultWeapons(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    u32 idx;

    for (idx = 0U; idx < 0x20U; idx++) {
        if (gPlayer_InitDefaultWeapons_Buffer[0] == 0U) {
            state->ammo_counts[idx] = 0U;
        } else {
            state->ammo_counts[idx] = (u16)Player_GetAmmoLimit((s32)idx)->max_ammo;
        }
    }
    for (idx = 0U; idx < 0x3BU; idx++) {
        const PlayerWeaponConfig *cfg = Player_GetWeaponConfig((s32)idx);

        if (gPlayer_InitDefaultWeapons_Buffer[0] == 0U) {
            state->weapons[idx].owned_count = 0U;
            state->weapons[idx].clip_ammo = 0;
        } else {
            state->weapons[idx].owned_count = cfg->max_carry_count;
            state->weapons[idx].clip_ammo = (s8)cfg->clip_size;
        }
        if ((Player_GetWeaponConfig((s32)idx + 1)->flags & 0x8000U) == 0U) {
            state->weapons[idx].owned_count = 0U;
        }
        state->weapons[idx].alt_mode = 0U;
        state->weapons[idx].dual_variant = 0U;
        state->weapons[idx].zoom_scale = (f32)(Weapon_GetDefaultClipSize(idx) & 0xFF);
    }
    state->weapons[0].owned_count = 1U;
    state->weapons[0x26].owned_count = 0U;
    state->weapons[0x25].owned_count = 0U;
    if (gPlayer_InitDefaultWeapons_Buffer[0] != 0U) {
        state->weapons[0].owned_count = 1U;
    }
}

void Player_ClearInventory(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    PlayerRig *rig;
    u32 idx;

    for (idx = 0U; idx < 0x20U; idx++) {
        state->ammo_counts[idx] = 0U;
    }
    for (idx = 0U; idx < 0x21U; idx++) {
        state->weapons[idx].owned_count = 0U;
        state->weapons[idx].clip_ammo = 0;
        state->weapons[idx].alt_mode = 0U;
        state->weapons[idx].dual_variant = 0U;
        state->weapons[idx].zoom_scale = (f32)(Weapon_GetDefaultClipSize(idx) & 0xFF);
    }
    state->weapons[0].owned_count = 1U;
    state->weapons[0x26].owned_count = 0U;
    state->weapons[0x25].owned_count = 0U;
    rig = player_actor->rig;
    rig->primary_weapon = 0;
    rig->secondary_weapon = 0;
    rig->equipped_weapon = 0;
    Player_CancelReloadForActor(player_actor);
    state->viewmodel_gun->sub_state = 0;
    Player_UpdateViewmodelIdleSway(player_actor);
    Anim_AdvanceActorPose(state->viewmodel_gun);
}

s32 Player_ConsumeAmmo(void *player, s32 amount, s32 slot) {
    PropActor *player_actor = player;
    s8 weapon_id = player_actor->rig->primary_weapon;
    PlayerState *state = player_actor->extra_state;

    if (Player_GetWeaponConfig((s32)weapon_id)->ammo_type != 0U) {
        s32 base_id = Weapon_ResolveBaseId((s16)weapon_id);
        s8 cur_clip = state->weapons[base_id].clip_ammo;

        if (cur_clip < (s8)(amount & 0xFF)) {
            return 0;
        }
        state->weapons[base_id].clip_ammo = (s8)(cur_clip - slot);
    }
    return 1;
}

s32 Player_ReloadWeapon(void *player, s32 flags) {
    PropActor *player_actor = player;
    s8 weapon_id = player_actor->rig->primary_weapon;
    PlayerState *state = player_actor->extra_state;
    const PlayerWeaponConfig *cfg = Player_GetWeaponConfig((s32)weapon_id);
    u8 ammo_type = cfg->ammo_type;
    s32 base_id = Weapon_ResolveBaseId((s16)weapon_id);
    s16 reserve = (s16)state->ammo_counts[ammo_type];

    if (reserve > 0) {
        s16 to_load = (s16)((s32)cfg->clip_size - (s32)state->weapons[base_id].clip_ammo);

        if ((s32)cfg->reload_step < (s32)to_load) {
            to_load = (s16)cfg->reload_step;
        }
        if (reserve < to_load) {
            to_load = reserve;
        }
        if (to_load != 0) {
            if ((flags & 0xFF) != 0) {
                return 1;
            }
            state->weapons[base_id].clip_ammo = (s8)((u8)state->weapons[base_id].clip_ammo + to_load);
            state->ammo_counts[ammo_type] = (u16)(reserve - to_load);
            return 1;
        }
    }
    return 0;
}

void Player_ClearWeaponCooldowns(void *player) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    u32 idx;

    for (idx = 0U; idx < 8U; idx++) {
        state->cooldowns[idx] = 0;
    }
    state->state_48C = 0;
    state->state_490 = 0;
    state->state_514 = 0;
    state->state_5A8 = 0U;
}

void Player_Init(void *player, void *spawn_pos, void *spawn_rot, s32 player_index) {
    s16 player_slot = Player_PtrToSlotIndex(player);
    Vec3f *pos_vec = spawn_pos;
    Vec3f *rot_vec = spawn_rot;
    PlayerSpawnDef *spawn_def = Player_S32ToSpawnDef(player_index);
    PropActor *actor;
    f32 speed_cap_a;
    f32 speed_cap_b;

    if ((gStageMenu_BootConfig == 0) && ((u32)spawn_def->difficulty_mode != (u32)gOvl_Difficulty[0])) {
        return;
    }

    actor = Actor_AllocAndInsertTail(0x5AC, (s32)(uintptr_t)(spawn_pos), 0);
    Player_ClearGlobalFlagE19F4();
    Player_SetSlotActor((s32)player_slot, actor);

    if (actor != NULL) {
        PlayerState *state = actor->extra_state;
        PlayerCameraState *cam;
        PlayerRig *rig;
        s16 base_x;
        s16 base_y;
        s16 y_step;
        s32 i;

        GuardAI_SnapToFloor(actor);
        state->state_1B0 = 0;
        state->player_index = (s8)player_slot;
        state->pickup_count = (u8)Mission_CountActivePickups((s32)(u8)player_slot);
        Player_SetSlotState((s32)player_slot, state);

        for (i = 0; i < 6; i++) {
            state->zero_init_104[i] = 0U;
        }
        state->state_C0 = 0;
        gGame_MainLoopTick_Buffer_5[0] = 1;
        state->state_198 = 0U;
        state->state_197 = 0U;
        state->aim_stick_x = 0.0f;
        state->aim_stick_y = 0.0f;
        state->move_stick_x = 0.0f;
        state->move_stick_y = 0.0f;
        state->turn_pi = 3.1415927f;

        if (gStageMenu_BootConfig != 0) {
            Ovl01_Multiplayer_InitPlayerState(state, (s32)(u8)player_slot);
        } else {
            state->mp_info = NULL;
        }

        state->state_CC = 0;
        state->last_attacker_id = 0;
        state->viewmodel_gun = Player_SpawnHudWeaponModel((s32)(uintptr_t)(actor), player_slot);

        for (i = 0; i < 4; i++) {
            state->stats_6C[i] = 0U;
        }
        state->loop_voice_b = -1;
        state->loop_voice_a = -1;
        state->state_176 = 0;
        state->state_178 = 0;
        state->state_17A = 0;
        state->state_19A = 0U;

        state->viewmodel_arm = Player_SpawnViewmodelPart((s32)(uintptr_t)(actor), player_slot);
        state->viewmodel_hand = Player_SpawnViewmodelOverlay((s32)(uintptr_t)(actor), player_slot);
        state->viewmodel_arm->owner_actor = actor;
        state->viewmodel_hand->owner_actor = actor;
        state->viewmodel_shadow = Player_SpawnViewmodelShadow((s32)(uintptr_t)(actor));

        state->mount_or_turret = NULL;
        actor->actor_type = PLAYER_ACTOR_TYPE_PLAYER;
        actor->rot.x = 0.0f;
        actor->rot.y = rot_vec->y;
        actor->rot.z = 0.0f;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 0U);

        state->team_color_a = 0U;
        state->crosshair_color_idx = 0U;
        state->crosshair_elem = NULL;
        state->hud_414 = NULL;
        for (i = 0; i < 4; i++) {
            state->hud_slots_3D4[i] = NULL;
        }
        for (i = 0; i < 6; i++) {
            state->hud_slots_3E4[i] = NULL;
        }
        state->hud_3FC = NULL;
        state->hud_400 = NULL;
        state->radar_or_zoom_520 = 0x706;

        Player_SetHudSlotDescIndex(state->player_index);
        state->hud_404 = Player_CreateHudFromDescOffset(-0x20);
        state->hud_408 = Player_CreateHudFromDescOffset(4);
        state->hud_478 = Player_CreateHudFromDescOffset(-0x20);
        state->hud_47C = state->hud_478;

        if (gStageMenu_BootConfig != 0) {
            state->hud_480 = Player_CreateHudFromDescOffset(4);
            state->hud_478->width_26 >>= 1;
            state->hud_478->height_29 >>= 1;
            state->hud_480->width_26 = 0x1AU;
            state->hud_47C->width_26 >>= 1;
            state->hud_47C->height_29 >>= 1;
            state->hud_404->width_26 >>= 1;
            state->hud_404->height_29 >>= 1;
            state->hud_408->width_26 >>= 1;
            state->hud_408->height_29 >>= 1;
            state->hud_480->pos_x = 0x18;
            state->hud_480->pos_y = 0x12;
            base_x = 0x18;
            base_y = 0x12;
            y_step = 3;
        } else {
            PlayerHudElem *hud_elem = OverlayElement_AllocAndInsert((s32)state->player_index);
            TwineAnimObject_ApplyBankEntry(hud_elem, 0x2B, 0x1B);
            hud_elem->pos_x = 0x14;
            hud_elem->pos_y = 0x13;
            hud_elem->flags_1E |= 2U;
            hud_elem->color_rgba = 0xFF0000C8U;
            hud_elem->anim_bits = (u8)((hud_elem->anim_bits & ~0xFCU) | 0x10U);
            state->hud_484 = hud_elem;

            hud_elem = OverlayElement_AllocAndInsert((s32)state->player_index);
            TwineAnimObject_ApplyBankEntry(hud_elem, 0x2C, 0x1B);
            hud_elem->pos_x = 0x55;
            hud_elem->pos_y = 0x13;
            hud_elem->flags_1E |= 2U;
            hud_elem->color_rgba = 0x0000FFC8U;
            hud_elem->anim_bits = (u8)((hud_elem->anim_bits & ~0xFCU) | 0x1CU);
            state->hud_488 = hud_elem;

            hud_elem = OverlayElement_AllocAndInsert((s32)state->player_index);
            state->hud_480 = hud_elem;
            TwineAnimObject_ApplyBankEntry(hud_elem, 0xC, 0x2A);
            state->hud_480->flags_1E |= 2U;
            state->hud_480->pos_x = 0x16;
            state->hud_480->pos_y = 0x13;
            base_x = 0x24;
            base_y = 0x15;
            y_step = 6;
        }

        state->hud_478->pos_x = (s16)(base_x + 1);
        state->hud_478->pos_y = (s16)(base_y + 1);
        state->hud_47C->pos_x = (s16)(base_x + 1);
        state->hud_47C->pos_y = (s16)(base_y + 1 + y_step);
        state->hud_404->pos_x = (s16)(0x114 - base_x + 1);
        state->hud_404->pos_y = (s16)(base_y + 1);
        state->hud_408->pos_x = (s16)(0x114 - base_x);
        state->hud_408->pos_y = base_y;

        state->hud_40C = OverlayElement_AllocAndInsert((s32)state->player_index);
        TwineAnimObject_ApplyBankEntry(state->hud_40C, 0x30, 0x1B);
        state->hud_40C->flags_1E |= 2U;
        state->hud_40C->pos_x = 0xE0;
        state->hud_40C->pos_y = 0x11;
        state->hud_40C->anim_bits = (u8)((state->hud_40C->anim_bits & ~0xFCU) | 0x1CU);
        state->hud_40C->color_rgba = 0x00FFFF00U;

        state->hud_478->anim_bits = (u8)((state->hud_478->anim_bits & ~0xFCU) | 0x10U);
        state->hud_480->anim_bits = (u8)((state->hud_480->anim_bits & ~0xFCU) | 0x10U);
        state->hud_47C->anim_bits = (u8)((state->hud_47C->anim_bits & ~0xFCU) | 0x10U);
        state->hud_478->color_rgba = 0x00AA00FFU;
        state->hud_480->color_rgba = 0x000000C8U;
        state->hud_47C->color_rgba = 0x0000AAFFU;
        state->hud_404->color_rgba = 0x00AAAA00U;
        state->hud_408->color_rgba = 0U;

        Inventory_ClearItems(state);
        Player_ClearWeaponCooldowns(actor);

        cam = Player_GetCameraSlot((s32)player_slot);
        cam->zoom_scale = 1.0f;
        cam->pos = *pos_vec;
        cam->prev_pos = *pos_vec;
        cam->fov_y = rot_vec->y;
        cam->tracked_room = NULL;
        cam->owner_actor = actor;
        cam->state_130 = 0;

        Anim_SelectInterpolatorMode(0);
        if (gStageMenu_BootConfig != 0) {
            u32 slot_remap = TwineStageLookup_RemapIndex((u16)player_slot) & 0xFFFFU;
            s32 char_id = (s32)WeaponRegistry_GetIdBySlot(Player_GetMpTeamPresetId(slot_remap));
            u32 flag_remap = TwineStageLookup_RemapIndex((u16)player_slot) & 0xFFFFU;
            Anim_InitActorRig(actor, char_id, 1, (s32)Player_GetMpCharacterPresetFlag(flag_remap));
        } else {
            s32 char_preset;

            switch ((PlayerStagePresetId)gAi_ApplyCollisionStep_State) {
            case PLAYER_STAGE_01:
            case PLAYER_STAGE_38:
                char_preset = 0xC;
                break;
            case PLAYER_STAGE_11:
                char_preset = 0xE;
                break;
            case PLAYER_STAGE_18:
            case PLAYER_STAGE_28:
            case PLAYER_STAGE_29:
            case PLAYER_STAGE_33:
                char_preset = 0xB;
                break;
            case PLAYER_STAGE_25:
                char_preset = 0x10;
                break;
            default:
                char_preset = 0x11;
                break;
            }
            Anim_InitActorRig(actor, char_preset, 1, 0);
        }

        Anim_StartActorClip(actor, 0x159);
        state->state_18F = 0U;
        Player_InitDefaultWeapons(actor);
        Anim_SetActorAnimProfile(actor, 0);
        Player_PlayViewmodelEquipAnim(actor);
        if (actor->rig->clip_or_action_id != 0) {
            TwineSessionRecord_ResetAndUpdate(actor);
        }
        Player_StartWeaponReloadAnim(actor);

        rig = actor->rig;
        rig->equipped_weapon = rig->primary_weapon;
        rig->secondary_weapon = rig->primary_weapon;

        if (gStageMenu_BootConfig == 0) {
            s16 w_a = (s16)spawn_def->weapon_a;
            s16 w_b = (s16)spawn_def->weapon_b;
            const PlayerWeaponConfig *cfg_a = Player_GetWeaponConfig(w_a);
            const PlayerWeaponConfig *cfg_b = Player_GetWeaponConfig(w_b);

            state->weapons[w_a].owned_count = 1U;
            state->ammo_counts[cfg_a->ammo_type] = spawn_def->ammo_a;
            state->weapons[Weapon_ResolveBaseId(w_a)].clip_ammo = (s8)cfg_a->clip_size;

            state->weapons[w_b].owned_count = 1U;
            state->ammo_counts[cfg_b->ammo_type] = spawn_def->ammo_b;
            state->weapons[Weapon_ResolveBaseId(w_b)].clip_ammo = (s8)cfg_b->clip_size;

            if ((gAi_ApplyCollisionStep_State == 1) || (gAi_ApplyCollisionStep_State == 0x26)) {
                state->weapons[4].dual_variant = 1U;
            }
            if (gAi_ApplyCollisionStep_State != 0x19) {
                state->weapons[0x21].owned_count = 1U;
                state->weapons[0x22].owned_count = 1U;
                state->weapons[0x23].owned_count = 1U;
                state->weapons[0x24].owned_count = 1U;
                state->weapons[0x21].clip_ammo = 0x64;
                state->weapons[0x23].clip_ammo = 0x64;
                state->weapons[0x22].clip_ammo = ((gAi_ApplyCollisionStep_State == 2) || (gAi_ApplyCollisionStep_State == 0x26)) ? 0xC : 0;
            }

            Player_AddWeaponItem(state, (s32)spawn_def->start_item_0, 1);
            Player_AddWeaponItem(state, (s32)spawn_def->start_item_1, 1);
            Player_AddWeaponItem(state, (s32)spawn_def->start_item_2, 1);
            Player_AddWeaponItem(state, (s32)spawn_def->start_item_3, 1);
            Player_AddWeaponItem(state, (s32)spawn_def->start_item_4, 1);

            if (gPlayer_Init_Flag != 0) {
                u32 item_idx;
                for (item_idx = 0U; item_idx < 0x1EU; item_idx++) {
                    Player_AddWeaponItem(state, (s32)(item_idx & 0xFFU), 0);
                }
            }
        }

        switch ((PlayerSlotIndex)player_slot) {
        case PLAYER_SLOT_0:
            actor->flags_5C = 0x2000U;
            state->team_mask = 0x7D000U;
            break;
        case PLAYER_SLOT_1:
            actor->flags_5C = 0x4000U;
            state->team_mask = 0x7B000U;
            break;
        case PLAYER_SLOT_2:
            actor->flags_5C = 0x8000U;
            state->team_mask = 0x77000U;
            break;
        case PLAYER_SLOT_3:
            actor->flags_5C = 0x10000U;
            state->team_mask = 0x6F000U;
            break;
        default:
            break;
        }

        actor->render_flags |= 0x2400U;
        actor->flags_5C |= 0x600U;
        cam->cam_flags = (cam->cam_flags & ~7U) | 1U;
        actor->color_r = 0xFFU;
        actor->color_g = 0xFFU;
        actor->color_b = 0xFFU;
        actor->color_a = 0xFFU;
        actor->anim_frame = 1U;
        state->armor = 0.0f;
        state->max_armor = 0.0f;

        if (gStageMenu_BootConfig != 0) {
            u32 slot_remap = TwineStageLookup_RemapIndex((u16)player_slot) & 0xFFFFU;
            if ((s32)player_slot < gGame_MainLoopTick_State_5) {
                actor->health = (f32)Player_GetMpCharacterHealth(slot_remap);
            } else {
                s32 char_id = Player_GetMpTeamPresetId(slot_remap);
                actor->health = (f32)(Player_GetCharacterArmorPreset(char_id) * 5);
            }
        } else {
            actor->health = 100.0f;
        }

        state->state_199 = 0U;
        state->state_18C = 0U;
        state->state_18D = 0x80U;
        state->health_copy = actor->health;
        if (gStageMenu_BootConfig != 0) {
            Ovl01_Multiplayer_AwardCapturePoints(actor, state);
        }
        state->stop_bob_flag = 3U;
        actor->rig->ground_y = actor->pos.y - 2.0f;
    }

    if (gStageMenu_BootConfig != 0) {
        speed_cap_a = 10.0f;
        speed_cap_b = 16.0f;
    } else if (gOvl_Difficulty[0] == 1U) {
        speed_cap_a = 8.0f;
        speed_cap_b = 14.0f;
    } else if (gOvl_Difficulty[0] == 2U) {
        speed_cap_a = 0.0f;
        speed_cap_b = 0.0f;
    } else {
        speed_cap_a = 12.0f;
        speed_cap_b = 18.0f;
    }
    Player_SetDefaultSpeedCaps(speed_cap_a, speed_cap_b);
}

void Player_ResetMovementDelta(void *player) {
    PropActor *actor = player;
    PlayerState *state = actor->extra_state;

    state->look_delta_x = 0.0f;
    state->look_delta_y = 0.0f;
}

void Player_Respawn(void *player, void *pos, void *rot) {
    PropActor *actor = player;
    Vec3f *pos_vec = pos;
    Vec3f *rot_vec = rot;
    PlayerState *state = actor->extra_state;
    PlayerRig *rig;
    PlayerCameraState *cam;

    actor->pos = *pos_vec;
    actor->prev_pos = actor->pos;
    state->spawn_pos_copy = actor->prev_pos;
    actor->rot = *rot_vec;
    actor->vel = actor->rot;

    Player_SetActionState(actor, 1);
    Player_SetWeaponState(actor, 0);
    TwineVisualComponent_ResetMotionMetrics(actor);
    Player_ResetMovementDelta(actor);
    TwineSessionRecord_ResetAndUpdate(actor);

    state->state_186 = 0U;
    state->state_187 = 0U;
    state->state_188 = 0U;
    state->active_17F = 1U;
    state->state_19C = 0;
    gPlayer_Respawn_State_2 = 0;
    gPlayer_UpdatePhysicsAndCamera_Flag = 0;
    state->state_190 = 0U;
    state->state_7C = 0;
    state->state_17C = 0;
    state->state_194 = 0U;
    state->state_191 = 0U;

    rig = actor->rig;
    gPlayer_UpdateFootstepTimers_State = 0x546;
    gAi_ExecuteWeaponShot_Buffer[0] = 1U;
    rig->rig_flags &= (u16)~0x200U;
    state->move_speed_scale = 1.0f;
    state->state_196 = 0U;
    gPlayer_Respawn_State_1 = 0;
    state->state_180 = 0U;

    Player_EquipWeaponBySlot(0, state);
    Player_EquipSecondaryBySlot(0, state);
    state->crouch_speed_scale = 0.55f;

    ListNode_Unlink(actor);
    WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 0U);
    cam = Player_GetCameraSlot((s32)state->player_index);
    cam->tracked_room = actor->room;
    Camera_SnapToPlayerEye(actor, cam);
    cam->prev_pos = cam->pos;
}

s32 Player_IsControllable(void *player) {
    PropActor *actor = player;

    if ((actor->sub_state >= 2) && (actor->sub_state < 5)) {
        return 0;
    }

    switch ((PlayerWeaponStateId)actor->weapon_state) {
    case PLAYER_WPN_STATE_LOCKED_1:
    case PLAYER_WPN_STATE_LOCKED_3:
    case PLAYER_WPN_STATE_LOCKED_4:
    case PLAYER_WPN_STATE_LOCKED_5:
    case PLAYER_WPN_STATE_LOCKED_7:
    case PLAYER_WPN_STATE_LOCKED_8:
    case PLAYER_WPN_STATE_LOCKED_10:
        return 0;
    case PLAYER_WPN_STATE_FREE_2:
    case PLAYER_WPN_STATE_FREE_6:
    case PLAYER_WPN_STATE_FREE_9:
    default:
        return 1;
    }
}

void Player_UpdateMovementSpeed(void *player) {
    PropActor *actor = player;
    PlayerState *state = actor->extra_state;
    s8 player_idx = state->player_index;
    PlayerInputConfigEntry *input_cfg = Player_GetInputConfig((s32)player_idx);
    f32 target_fov = Player_GetWeaponConfig(actor->rig->primary_weapon)->move_speed_mult * kConstFloat_Player_7C9C;
    f32 delta_x;
    f32 delta_y;

    if (gAi_ApplyCollisionStep_State == 0x19) {
        target_fov = Player_GetAltSpeedCap();
    }

    if (input_cfg->invert_y != 0U) {
        PlayerCameraState *cam = Player_GetCameraSlot((s32)player_idx);
        if (cam->speed_gate != target_fov) {
            f32 norm_x = cam->stick_x / cam->viewport_w;
            f32 norm_y = -cam->stick_y / cam->viewport_h;
            f32 blend = 0.5f;

            if (norm_x < -1.0f) {
                norm_x = -1.0f;
            } else if (norm_x > 1.0f) {
                norm_x = 1.0f;
            }

            if (norm_y < -1.0f) {
                norm_y = -1.0f;
            } else if (norm_y > 1.0f) {
                norm_y = 1.0f;
            }

            if (gAi_ApplyCollisionStep_State == 0x19) {
                blend = 1.01f;
            }

            state->move_stick_x += (norm_x - state->move_stick_x) * blend;
            state->move_stick_y += (norm_y - state->move_stick_y) * blend;
            return;
        }
    }

    if ((actor->rig->rig_flags & 1U) != 0U) {
        delta_x = (state->aim_stick_x - state->move_stick_x) * 0.5f;
        delta_y = ((state->aim_stick_y - 0.05f) - state->move_stick_y) * 0.5f;
        state->move_stick_x += delta_x;
        state->move_stick_y += delta_y;
    } else if (gAi_ApplyCollisionStep_State == 0x19) {
        delta_x = (state->aim_stick_x - state->move_stick_x) * 0.5f;
        delta_y = (state->aim_stick_y - state->move_stick_y) * 0.5f;
        state->move_stick_x += delta_x;
        state->move_stick_y += delta_y;
    } else {
        state->move_stick_x += -state->move_stick_x * 0.5f;
        state->move_stick_y += (-0.05f - state->move_stick_y) * 0.5f;
    }
}

void Player_StopWeaponLoopSound(void *player) {
    PropActor *actor = player;
    PlayerState *state = actor->extra_state;

    state->stop_bob_flag = 1U;
    state->target_zoom_scale = 1.0f;
    Player_ResetWeaponState(actor);
    if (state->loop_voice_b != -1) {
        Sfx_StopVoiceAndUnregister(state->loop_voice_b);
        state->loop_voice_b = -1;
    }
}

void Player_UpdateWeaponScale(void *player) {
    PropActor *actor = player;
    PlayerRig *rig = actor->rig;
    PlayerState *state = actor->extra_state;
    s8 weapon_id = rig->primary_weapon;
    s8 pending_weapon = rig->equipped_weapon;
    PlayerInputConfigEntry *input_cfg = Player_GetInputConfig((s32)state->player_index);
    f32 zoom_fov;

    if (weapon_id != pending_weapon) {
        weapon_id = pending_weapon;
    }

    state->target_zoom_scale = 1.0f;
    if ((input_cfg->zoom_memory != 0U) && ((rig->rig_flags & 1U) != 0U)) {
        state->target_zoom_scale = state->weapons[weapon_id].zoom_scale;
    }

    zoom_fov = Player_GetWeaponConfig(weapon_id)->zoom_fov;
    state->max_zoom_scale = zoom_fov;
    if (zoom_fov < state->target_zoom_scale) {
        state->target_zoom_scale = zoom_fov;
    }
}

void Player_ResetWeaponScale(void *player) {
    PropActor *actor = player;
    PlayerState *state = actor->extra_state;

    state->target_zoom_scale = 1.0f;
}

void Player_ClearAllRenderFlags(void) {
    s32 i;

    for (i = 0; i < gGame_MainLoopTick_State_5; i++) {
        PropActor *actor = Player_GetSlotActor(i);
        if (actor != NULL) {
            PlayerState *state = actor->extra_state;
            PlayerInputConfigEntry *input_cfg = Player_GetInputConfig(i);

            if (actor->weapon_state == 5) {
                input_cfg->aim_mode = 1U;
            }
            if (actor->weapon_state == 7) {
                TwineVisualComponent_ClearRenderFlags(state->viewmodel_gun);
                state->saved_weapon = (s16)actor->rig->primary_weapon;
                actor->rig->equipped_weapon = 0;
                gRender_DrawFrameScene_Buffer_1[0] &= 0xDEU;
            }
        }
    }
}
