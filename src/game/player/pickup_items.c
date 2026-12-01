/* Modular unit player/pickup_items: Pickup_GrantWeaponItem, Pickup_CheckPlayerTouch, Pickup_SpawnWorldItem and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Pickup_GrantWeaponItem(void *player, u16 weapon_id, s32 ammo_amount) {
    PropActor *player_actor = player;
    PlayerState *state = player_actor->extra_state;
    const GadgetItemDef *def = Player_GetGadgetItemDef(weapon_id);
    s16 param_a = -1;
    s16 param_b = -1;

    Player_AddWeaponItem(state, (s32)(weapon_id & 0xFFU), ammo_amount & 0xFF);
    if (def->on_equip != NULL) {
        def->on_equip(player_actor);
    }
    gHud_QueueTextMessage_Counter += 1;
    if (!((weapon_id == 0x1AU) && ((ammo_amount & 0xFFFF) == 1))) {
        param_a = def->icon_a;
        param_b = def->icon_b;
    }
    Hud_QueueTextMessage(0, Player_GetCameraSlot(state->player_index), Text_GetStringPtr((s32)((weapon_id | 0x7000U) & 0xFFFFU), NULL), (s32)param_a, (s32)param_b, 1, 0, 0, 0, 0, 0);
    if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
        Player_PlaySfxAtVec3((s32)def->sfx_id, &player_actor->pos);
    } else {
        Sfx_PlayUiSound((s32)def->sfx_id);
    }
}

s32 Pickup_CheckPlayerTouch(void *pickup_entity) {
    PropActor *pickup = pickup_entity;
    PickupState *state = pickup->extra_state;
    u16 flag_idx = state->stage_flag_id;
    u32 idx;

    if ((flag_idx != 0U) && (Player_GetStageFlag(flag_idx) == 0U)) {
        return 0;
    }
    for (idx = 0U; idx < 4U; idx++) {
        PropActor *player = Player_GetSlotActor((s32)idx);

        if (player == NULL) {
            continue;
        }
        if ((player->actor_type == PLAYER_ACTOR_TYPE_MP_PLAYER) || (player->actor_type == PLAYER_ACTOR_TYPE_CUTSCENE_PLAYER)) {
            continue;
        }
        if ((player->actor_type == PLAYER_ACTOR_TYPE_PLAYER) && (player->sub_state == 0)) {
            continue;
        }
        if (player->room != pickup->room) {
            continue;
        }
        if ((f64)Vec3_DistanceApprox(&player->pos, &pickup->pos) < kConstFloat_Player_4190) {
            if (state->pickup_cooldown == 0U) {
                return Pickup_ApplyToPlayer(player, pickup);
            }
        } else if (state->pickup_cooldown != 0U) {
            state->pickup_cooldown -= 1U;
        }
    }
    return 0;
}

void *Pickup_SpawnWorldItem(f32 *pos, void *rot, u16 model_id, s32 anim_id, u16 item_category, u16 item_id, u16 ammo_count, u16 diff_a, u16 diff_b, u16 diff_c, s32 spawn_flags, u16 stage_flag_id, s32 link_id, u8 link_flag) {
    PropActor *actor = Pickup_SpawnItemEx(pos, rot, model_id, anim_id, item_category, item_id, ammo_count, diff_a, diff_b, diff_c, spawn_flags, stage_flag_id, link_id, link_flag);

    if (actor != NULL) {
        PickupState *state = actor->extra_state;

        state->world_flag = 0U;
    }
    return actor;
}

void *Pickup_SpawnItemEx(f32 *pos, void *rot, u16 model_id, s32 anim_id, u16 item_category, u16 item_id, u16 ammo_count, u16 diff_a, u16 diff_b, u16 diff_c, s32 spawn_flags, u16 stage_flag_id, s32 link_id, u8 link_flag) {
    PropActor *actor = NULL;
    Vec3f *spawn_pos = (Vec3f *)pos;

    Pickup_GetRandomSpawnPos(link_id, (s32)link_flag, pos, rot);
    if ((Pickup_ResolveMultiplayerItem(diff_a, diff_b, diff_c) & 0xFF) != 0) {
        actor = Actor_AllocAndInsertHead(0x34, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
        if (actor != NULL) {
            PickupState *state = actor->extra_state;
            u16 attach_model = model_id;
            s16 attach_bank = (s16)(anim_id & 0xFFFF);

            actor->actor_type = PLAYER_ACTOR_TYPE_PICKUP;
            actor->sub_state = 0;
            state->spawn_pos = *spawn_pos;
            state->vel.x = 0.0f;
            state->vel.y = 0.0f;
            state->vel.z = 0.0f;
            state->stage_flag_id = stage_flag_id;
            state->world_flag = 1U;
            state->respawn_flag = ((spawn_flags & 2) != 0) ? 1U : 0U;
            if ((spawn_flags & 1) != 0) {
                switch ((PickupCategoryId)item_category) {
                case PICKUP_CAT_WEAPON:
                {
                    const PlayerWeaponConfig *wpn_cfg = Player_GetWeaponConfig(item_id);

                    attach_model = (u16)wpn_cfg->model_id;
                    attach_bank = wpn_cfg->bank_id;
                    ModelAsset_AttachToActor(actor, (s32)attach_model, (s32)attach_bank);
                    break;
                }
                case PICKUP_CAT_GADGET:
                {
                    const GadgetItemDef *gadget_def = Player_GetGadgetItemDef(item_id);

                    attach_model = (u16)gadget_def->icon_a;
                    attach_bank = gadget_def->icon_b;
                    ModelAsset_AttachToActor(actor, (s32)attach_model, (s32)attach_bank);
                    break;
                }
                case PICKUP_CAT_AMMO:
                    ModelAsset_AttachToActor(actor, (s32)attach_model, (s32)attach_bank);
                    break;
                default:
                    break;
                }
            } else {
                ModelAsset_AttachToActor(actor, (s32)attach_model, (s32)attach_bank);
            }
            state->item_category = item_category;
            state->item_id = item_id;
            state->ammo_or_obj = ammo_count;
            state->pickup_cooldown = 0U;
            WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
            actor->flags_5C |= 0x400U;
            actor->scale = 0.015625f;
            state->floor_y = actor->pos.y - 1.0f;
            state->dropped_flag = (((u32)(item_id - 0x18U) < 2U) || (item_id == MP_ITEM_FLAG_BLUE)) ? 1U : 0U;
            actor->sub_state = 2;
        }
    }
    return actor;
}

void Pickup_UpdatePhysics(void *pickup_entity) {
    PropActor *pickup = pickup_entity;
    PropModelDef *prop_def = pickup->prop_def;
    PickupState *state = pickup->extra_state;
    PlayerRoom *room = pickup->room;

    if ((prop_def != NULL) && (prop_def->has_collision != 0)) {
        Vec3f probe_pos = pickup->pos;
        Vec3f slide_vel;
        Vec3f hit_pos;
        Vec3f hit_normal;
        Vec3s hit_flags;
        f32 min_y;
        f32 floor_offset;
        u8 mat_id;
        PropActor *target_actor;
        PropActor *view_actor;

        if ((Collision_ResolveSphereSlide(pickup->room, &probe_pos.x, &slide_vel, pickup->radius * pickup->scale, 0, NULL, NULL, (s32)(uintptr_t)(pickup)) & 0xFF) != 0) {
            pickup->pos.x = probe_pos.x;
            pickup->pos.z = probe_pos.z;
            if (probe_pos.y < pickup->pos.y) {
                pickup->pos.y = probe_pos.y;
            }
        }
        probe_pos = pickup->pos;
        min_y = room->bounds->min_y;
        if (probe_pos.y < min_y) {
            probe_pos.y = min_y;
        }
        probe_pos.y += 0.2f;
        if ((Collision_RaycastWorldFiltered(pickup->room, &probe_pos.x, &slide_vel, &hit_pos, 250.0f, &hit_normal, &hit_flags, NULL) & 0xFF) == 0) {
            hit_normal.x = 0.0f;
            hit_normal.y = 0.0f;
            hit_normal.z = 0.0f;
        } else {
            state->floor_y = slide_vel.y;
        }
        mat_id = 1U;
        view_actor = Player_GetActiveViewActor();
        if (view_actor != NULL) {
            mat_id = view_actor->rot.x == 0.0f ? view_actor->prop_def->surface_material : view_actor->prop_def->surface_material;
        }
        target_actor = Player_GetInteractionTarget();
        if (target_actor != NULL) {
            mat_id = target_actor->prop_def->surface_material;
        }
        floor_offset = -pickup->prop_def->bottom_y * pickup->scale;
        if (pickup->pos.y <= (state->floor_y + floor_offset)) {
            pickup->pos.x += hit_normal.x;
            pickup->pos.y = state->floor_y + floor_offset;
            pickup->pos.z += hit_normal.z;
            if (pickup->sub_state < 2) {
                f32 jitter_x;
                f32 jitter_z;

                Player_PlayPickupSfxByTypeAtVec3(&pickup->pos, mat_id);
                jitter_x = Random_Float(state->vel.y);
                state->vel.x = (f32)((f64)state->vel.x + ((f64)(jitter_x - Random_Float(state->vel.y)) * kConstFloat_Player_4198));
                jitter_z = Random_Float(state->vel.y);
                state->vel.z = (f32)((f64)state->vel.z + ((f64)(jitter_z - Random_Float(state->vel.z)) * kConstFloat_Player_4198));
                state->vel.y = (f32)((f64)state->vel.y * kConstFloat_Player_41A0);
                pickup->sub_state += 1;
            } else {
                state->vel.y = 0.0f;
            }
        }
        pickup->render_flags |= 1U;
    }
}

void Pickup_Update(void *pickup_entity) {
    PropActor *pickup = pickup_entity;
    PickupState *state = pickup->extra_state;

    if (state->dropped_flag != 0U) {
        pickup->rot.x -= (f32)Angle_Diff12Bit(0x400, (s32)pickup->rot.x) * 0.1f;
        pickup->rot.y -= (f32)Angle_Diff12Bit(0, (s32)pickup->rot.y) * 0.1f;
        if ((pickup->state_flags & 2U) != 0U) {
            pickup->state_flags &= ~2U;
            Vec3_AddRandomJitter(&pickup->rot, 512.0f, 256.0f);
            Vec3_AddRandomJitter(&state->vel, 0.4f, 0.2f);
            state->vel.y = 2.0f;
            Player_PlayPickupCollectAtVec3(&pickup->pos);
            pickup->sub_state = 0;
        }
    }
    if (pickup->sub_state >= 0) {
        if (pickup->sub_state < 2) {
            state->vel.y -= 0.32666668f;
            pickup->pos.y += state->vel.y * 0.033333335f;
            pickup->pos.x += state->vel.x;
            pickup->pos.z += state->vel.z;
            state->vel.x *= 0.75f;
            state->vel.z *= 0.75f;
            Pickup_UpdatePhysics(pickup);
        } else if ((pickup->sub_state == 2) && (state->world_flag == 0U) && ((pickup->state_flags & 0x01000000U) != 0U)) {
            pickup->state_flags &= ~0x01000000U;
            state->vel.y -= 0.32666668f;
            pickup->pos.y += state->vel.y * 0.033333335f;
            Pickup_UpdatePhysics(pickup);
        }
    }
    if ((Pickup_CheckPlayerTouch(pickup) & 0xFF) != 0) {
        if (state->respawn_flag != 0U) {
            state->pickup_cooldown = 0U;
        } else {
            pickup->state_flags |= 1U;
        }
    }
    if ((state->dropped_flag != 0U) && ((state->item_category == PICKUP_CAT_WEAPON) || (gStageMenu_BootConfig != 0))) {
        if (state->despawn_timer > 0) {
            state->despawn_timer -= 1;
            if (state->despawn_timer == 0) {
                pickup->anim_frame = 0x10U;
                pickup->color_a = 0xFFU;
            }
        } else if (pickup->color_a != 0U) {
            pickup->color_a -= 1U;
        } else {
            if (gStage_ProfileDifficultyState[0] == 8U) {
                switch ((MultiplayerFlagItemId)state->item_id) {
                case MP_ITEM_FLAG_GOLD:
                    gPickup_Update_Buffer[0] &= (u8)~4U;
                    break;
                case MP_ITEM_FLAG_RED:
                    gPickup_Update_Buffer[0] &= (u8)~2U;
                    break;
                case MP_ITEM_FLAG_BLUE:
                    gPickup_Update_Buffer[0] &= (u8)~1U;
                    break;
                default:
                    break;
                }
            }
            pickup->state_flags |= 1U;
        }
    }
}

s32 Pickup_ApplyToPlayer(void *player, void *pickup_entity) {
    PropActor *player_actor = player;
    PropActor *pickup = pickup_entity;
    PickupState *pickup_state = pickup->extra_state;
    PlayerState *player_state = player_actor->extra_state;
    char msg_buf[128];

    switch ((PickupCategoryId)pickup_state->item_category) {
    case PICKUP_CAT_AMMO:
    {
        u16 ammo_type = pickup_state->item_id;
        const AmmoLimitEntry *limit = Player_GetAmmoLimit((s32)ammo_type);

        if ((s16)player_state->ammo_counts[ammo_type] < limit->max_ammo) {
            if ((Ammo_HasMatchingWeapon(player_actor, ammo_type) & 0xFF) != 0) {
                void *name_str = Text_GetStringPtr((s32)(ammo_type | 0x9000U), NULL);
                s32 suffix_id = (gStageMenu_BootConfig != 0) ? 0xA2 : 0x16A;
                s16 new_ammo;

                sprintf(msg_buf, Player_GetFmtStr41A8(), name_str, Text_GetStringPtr(suffix_id, NULL));
                gHud_QueueTextMessage_Counter += 1;
                Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 0, 0, 0);
                new_ammo = (s16)((s16)player_state->ammo_counts[ammo_type] + limit->pickup_amount);
                if (limit->max_ammo < new_ammo) {
                    new_ammo = limit->max_ammo;
                }
                player_state->ammo_counts[ammo_type] = (u16)new_ammo;
                if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                    Player_PlaySfxAtVec3(0xD8, &player_actor->pos);
                } else {
                    Sfx_PlayUiSound(0xD8);
                }
                MissionState_CompleteObjective((u32)pickup_state->ammo_or_obj);
                return 1;
            }
        }
        return 0;
    }
    case PICKUP_CAT_WEAPON:
    {
        u16 weapon_id = pickup_state->item_id;
        const PlayerWeaponConfig *wpn_cfg = Player_GetWeaponConfig((s32)weapon_id);
        u8 ammo_type = wpn_cfg->ammo_type;
        const AmmoLimitEntry *limit = Player_GetAmmoLimit((s32)ammo_type);
        s32 newly_acquired = 0;

        if (player_state->weapons[weapon_id].owned_count < wpn_cfg->max_carry_count) {
            gHud_QueueTextMessage_Counter += 1;
            Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Text_GetStringPtr((s32)(weapon_id | 0x6000U), NULL), -1, -1, 1, 0, 0, 0, 0, 0);
            player_state->weapons[weapon_id].owned_count += 1U;
            newly_acquired = 1;
            if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                Player_PlaySfxAtVec3(0xD9, &player_actor->pos);
            } else {
                Sfx_PlayUiSound(0xD9);
            }
        } else if ((s16)player_state->ammo_counts[ammo_type] < limit->max_ammo) {
            void *name_str = Text_GetStringPtr((s32)(ammo_type | 0x9000U), NULL);
            s32 suffix_id = (gStageMenu_BootConfig != 0) ? 0x16A : 0xA2;

            sprintf(msg_buf, Player_GetFmtStr41A8(), name_str, Text_GetStringPtr(suffix_id, NULL));
            gHud_QueueTextMessage_Counter += 1;
            Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 0, 0, 0);
            if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                Player_PlaySfxAtVec3(0xD8, &player_actor->pos);
            } else {
                Sfx_PlayUiSound(0xD8);
            }
        } else {
            return 1;
        }

        {
            f32 rand_t = Random_Float(0.5f);

            if (newly_acquired != 0) {
                s32 base_id = Weapon_ResolveBaseId((s16)weapon_id);

                player_state->weapons[base_id].clip_ammo = (s8)wpn_cfg->clip_size;
            } else {
                s32 add_amt = (s32)((rand_t * (f32)wpn_cfg->clip_size) + 1.0f);

                player_state->ammo_counts[ammo_type] = (u16)((s16)player_state->ammo_counts[ammo_type] + add_amt);
            }
            if (limit->max_ammo < (s16)player_state->ammo_counts[ammo_type]) {
                player_state->ammo_counts[ammo_type] = (u16)limit->max_ammo;
                return 0;
            }
        }

        if (wpn_cfg->dual_offset != 0) {
            s16 alt_weapon_id = (s16)((s32)weapon_id + (s32)wpn_cfg->dual_offset);
            const PlayerWeaponConfig *alt_cfg = Player_GetWeaponConfig((s32)alt_weapon_id);
            u8 alt_ammo_type = alt_cfg->ammo_type;

            if (alt_ammo_type != ammo_type) {
                const AmmoLimitEntry *alt_limit = Player_GetAmmoLimit((s32)alt_ammo_type);
                s32 add_alt = (s32)(((Random_Float(0.5f) + 0.5f) * (f32)alt_cfg->clip_size) + 1.0f);

                if (newly_acquired != 0) {
                    s32 alt_base = Weapon_ResolveBaseId(alt_weapon_id);

                    player_state->weapons[alt_base].clip_ammo = (s8)add_alt;
                } else {
                    player_state->ammo_counts[alt_ammo_type] = (u16)((s16)player_state->ammo_counts[alt_ammo_type] + add_alt);
                }
                if (alt_limit->max_ammo < (s16)player_state->ammo_counts[alt_ammo_type]) {
                    player_state->ammo_counts[alt_ammo_type] = (u16)alt_limit->max_ammo;
                }
            }
        }
        MissionState_CompleteObjective((u32)pickup_state->ammo_or_obj);
        return 1;
    }
    case PICKUP_CAT_GADGET:
        Pickup_GrantWeaponItem(player_actor, pickup_state->item_id, 1);
        if ((gStageMenu_BootConfig != 0) && (gStage_ProfileDifficultyState[0] == 8U)) {
            s32 banner_id = 0;

            switch ((MultiplayerFlagItemId)pickup_state->item_id) {
            case MP_ITEM_FLAG_BLUE:
                banner_id = 1;
                break;
            case MP_ITEM_FLAG_RED:
                banner_id = 2;
                break;
            case MP_ITEM_FLAG_GOLD:
                banner_id = 4;
                break;
            default:
                break;
            }
            if (banner_id != 0) {
                Ovl01_Multiplayer_ShowStatusBanner(player_state, banner_id);
                if (player_state->mp_info->flag_state == 7U) {
                    Ovl01_Multiplayer_HandleFlagReturn(player_state);
                }
            }
        }
        pickup->state_flags |= 1U;
        MissionState_CompleteObjective((u32)pickup_state->ammo_or_obj);
        return 1;
    default:
        MissionState_CompleteObjective((u32)pickup_state->ammo_or_obj);
        return 1;
    }
}

s32 Pickup_CheckAllPlayers(void *pickup_entity) {
    PropActor *pickup = pickup_entity;
    s32 idx;

    for (idx = 0; idx < gHud_DrawRadarAndMarkers_State; idx++) {
        PropActor *player = Player_GetSlotActor(idx);

        if ((player != NULL) && (player->actor_type != PLAYER_ACTOR_TYPE_MP_PLAYER) && (player->actor_type != PLAYER_ACTOR_TYPE_CUTSCENE_PLAYER)) {
            if ((f64)Vec3_DistanceApprox(&player->pos, &pickup->pos) < kConstFloat_Player_41D8) {
                return Pickup_CollectForPlayer(player, pickup);
            }
        }
    }
    return 0;
}

s32 Pickup_CollectForPlayer(void *player, void *pickup_entity) {
    PropActor *player_actor = player;
    PropActor *pickup = pickup_entity;
    PlayerState *player_state = player_actor->extra_state;
    MineState *mine_state = pickup->extra_state;
    char msg_buf[160];

    if (gStage_ProfileDifficultyState[0] == 8U) {
        u32 rand_slot = TwineRandom_Range(0x1EU) / 10U;
        u32 flag_mask = 0U;
        s32 any_banner = 0;
        u32 idx;

        for (idx = 0U; idx < 4U; idx++) {
            PropActor *slot_actor = Player_GetSlotActor((s32)idx);

            if (slot_actor != NULL) {
                PlayerState *slot_state = slot_actor->extra_state;

                if (slot_state->mp_info != NULL) {
                    flag_mask |= slot_state->mp_info->flag_state;
                }
            }
        }
        if (((flag_mask & 1U) == 0U) && (rand_slot == 0U)) {
            Ovl01_Multiplayer_ShowStatusBanner(player_state, 1);
            any_banner = 1;
        }
        if (((flag_mask & 2U) == 0U) && (rand_slot == 1U)) {
            Ovl01_Multiplayer_ShowStatusBanner(player_state, 2);
            any_banner = 1;
        }
        if (((flag_mask & 4U) == 0U) && (rand_slot == 2U)) {
            Ovl01_Multiplayer_ShowStatusBanner(player_state, 4);
            any_banner = 1;
        }
        if (any_banner != 0) {
            if (player_state->mp_info->flag_state == 7U) {
                Ovl01_Multiplayer_HandleFlagReturn(player_state);
            }
            return 1;
        }
    }

    switch ((PickupCategoryId)mine_state->detonate_mode) {
    case PICKUP_CAT_WEAPON:
    {
        u16 weapon_id = mine_state->owner_slot;
        const PlayerWeaponConfig *wpn_cfg = Player_GetWeaponConfig((s32)weapon_id);
        u8 ammo_type = wpn_cfg->ammo_type;
        const AmmoLimitEntry *limit = Player_GetAmmoLimit((s32)ammo_type);

        if (player_state->weapons[weapon_id].owned_count < wpn_cfg->max_carry_count) {
            gHud_QueueTextMessage_Counter += 1;
            Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Text_GetStringPtr((s32)(weapon_id | 0x6000U), NULL), -1, -1, 1, 0, 0, 0, 0, 0);
            player_state->weapons[weapon_id].owned_count += 1U;
            if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                Player_PlaySfxAtVec3(0xD9, &player_actor->pos);
            } else {
                Sfx_PlayUiSound(0xD9);
            }
        } else if ((s16)player_state->ammo_counts[ammo_type] < limit->max_ammo) {
            void *name_str = Text_GetStringPtr((s32)(ammo_type | 0x9000U), NULL);

            sprintf(msg_buf, Player_GetFmtStr41E0(), name_str, Text_GetStringPtr(0x16A, NULL));
            gHud_QueueTextMessage_Counter += 1;
            Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 0, 0, 0);
            if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                Player_PlaySfxAtVec3(0xD8, &player_actor->pos);
            } else {
                Sfx_PlayUiSound(0xD8);
            }
        } else {
            return 0;
        }

        {
            s32 base_id = Weapon_ResolveBaseId((s16)weapon_id);

            if (player_state->weapons[base_id].clip_ammo == 0) {
                player_state->weapons[base_id].clip_ammo = (s8)wpn_cfg->clip_size;
                player_state->ammo_counts[ammo_type] = (u16)((s16)player_state->ammo_counts[ammo_type] + (s16)wpn_cfg->clip_size);
            } else {
                player_state->ammo_counts[ammo_type] = (u16)((s16)player_state->ammo_counts[ammo_type] + ((s16)wpn_cfg->clip_size * 2));
            }
            if (limit->max_ammo < (s16)player_state->ammo_counts[ammo_type]) {
                player_state->ammo_counts[ammo_type] = (u16)limit->max_ammo;
            }
        }

        if (wpn_cfg->dual_offset != 0) {
            s16 alt_weapon_id = (s16)((s32)weapon_id + (s32)wpn_cfg->dual_offset);
            const PlayerWeaponConfig *alt_cfg = Player_GetWeaponConfig((s32)alt_weapon_id);
            u8 alt_ammo_type = alt_cfg->ammo_type;

            if (alt_ammo_type != ammo_type) {
                const AmmoLimitEntry *alt_limit = Player_GetAmmoLimit((s32)alt_ammo_type);
                s32 alt_base = Weapon_ResolveBaseId(alt_weapon_id);

                if (player_state->weapons[alt_base].clip_ammo == 0) {
                    player_state->weapons[alt_base].clip_ammo = 2;
                } else {
                    player_state->ammo_counts[alt_ammo_type] = (u16)((s16)player_state->ammo_counts[alt_ammo_type] + 2);
                }
                if (alt_limit->max_ammo < (s16)player_state->ammo_counts[alt_ammo_type]) {
                    player_state->ammo_counts[alt_ammo_type] = (u16)alt_limit->max_ammo;
                }
            }
        }
        return 1;
    }
    case PICKUP_CAT_GADGET:
    {
        u16 item_id = mine_state->owner_slot;
        const GadgetItemDef *def = Player_GetGadgetItemDef((s32)item_id);

        if (def->on_equip != NULL) {
            def->on_equip(player_actor);
        }
        Player_AddWeaponItem(player_state, (s32)(item_id & 0xFFU), (s32)(mine_state->detonate_mode & 0xFFU));
        gHud_QueueTextMessage_Counter += 1;
        Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Text_GetStringPtr((s32)(item_id | 0x7000U), NULL), -1, -1, 1, 0, 0, 0, 0, 0);
        if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
            Player_PlaySfxAtVec3((s32)def->sfx_id, &player_actor->pos);
        } else {
            Sfx_PlayUiSound((s32)def->sfx_id);
        }
        return 1;
    }
    case PICKUP_CAT_AMMO:
    {
        u16 ammo_type = mine_state->owner_slot;
        const AmmoLimitEntry *limit = Player_GetAmmoLimit((s32)ammo_type);

        if ((s16)player_state->ammo_counts[ammo_type] < limit->max_ammo) {
            void *name_str = Text_GetStringPtr((s32)(ammo_type | 0x9000U), NULL);
            s32 grant_amt = 0;
            s16 new_ammo;

            sprintf(msg_buf, Player_GetFmtStr41E0(), name_str, Text_GetStringPtr(0x16A, NULL));
            gHud_QueueTextMessage_Counter += 1;
            Hud_QueueTextMessage(0, Player_GetCameraSlot(player_state->player_index), Player_CharToU8Ptr(msg_buf), -1, -1, 1, 0, 0, 0, 0, 0);
            switch ((PickupAmmoGrantId)mine_state->owner_slot) {
            case PICKUP_AMMO_9MM_A:
            case PICKUP_AMMO_9MM_B:
            case PICKUP_AMMO_9MM_C:
                grant_amt = 0x5A;
                break;
            case PICKUP_AMMO_RIFLE_A:
                grant_amt = 0x18;
                break;
            case PICKUP_AMMO_SHOTGUN:
                grant_amt = 0x64;
                break;
            case PICKUP_AMMO_MAGNUM:
                grant_amt = 0x3C;
                break;
            case PICKUP_AMMO_GRENADE:
                grant_amt = 0x20;
                break;
            case PICKUP_AMMO_ROCKET:
                grant_amt = 6;
                break;
            case PICKUP_AMMO_MINE_A:
                grant_amt = 8;
                break;
            case PICKUP_AMMO_MINE_B:
            case PICKUP_AMMO_MINE_C:
                grant_amt = 0x14;
                break;
            case PICKUP_AMMO_SMG:
            case PICKUP_AMMO_DART:
            default:
                grant_amt = 0;
                break;
            }
            new_ammo = (s16)((s16)player_state->ammo_counts[ammo_type] + grant_amt);
            if (limit->max_ammo < new_ammo) {
                new_ammo = limit->max_ammo;
            }
            player_state->ammo_counts[ammo_type] = (u16)new_ammo;
            if (player_actor->actor_type == PLAYER_ACTOR_TYPE_ALLY) {
                Player_PlaySfxAtVec3(0xD8, &player_actor->pos);
            } else {
                Sfx_PlayUiSound(0xD8);
            }
            return 1;
        }
        return 0;
    }
    default:
        return 1;
    }
}
