/* Modular unit ai/player_gadgets_ext: Player_UpdateWeaponsAndGadgets, Player_CheckDoorCrushDamage, Player_CheckHazardDamage and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"


void Player_UpdateWeaponsAndGadgets(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    s32 player_idx = player_data->player_index;
    AiRoomNode *room = actor->room;
    f32 incoming_damage = 0.0f;
    f32 rumble_scale = 0.0f;
    s32 out_ground = 0;
    void *out_room = NULL;
    void *out_hit_actor = NULL;
    s32 out_surface_flags = 0;
    void *out_hit_tri = NULL;

    if (gStageMenu_BootConfig != 0 &&
        gMenu_EnterBriefingScreen_Buffer[0] != 0U &&
        gMenu_OpenPauseScreen_Buffer_2[0] == 0U) {
        AiActor *attacker = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Ovl01_Multiplayer_FindPlayerIndex(player_data->killer_id)));
        if (attacker != NULL &&
            attacker != Ai_AsActor(player_data) &&
            player_data->team_info->team_id == Ai_AsPlayerData(attacker)->team_info->team_id) {
            actor->flags &= ~0x62U;
        }
    }

    if (gStage_LiveProfileFlags == 0 && actor->lifecycle_state == AI_LIFECYCLE_ACTIVE) {
        if (player_data->damage_flash_ticks > 0) {
            player_data->damage_flash_ticks -= 1;
        }
        if ((actor->flags & 0x20U) != 0U) {
            player_data->damage_flash_ticks = 0;
        }
        if ((actor->flags & 0x4U) != 0U) {
            Sfx_PlayShellCasing();
            actor->flags &= ~0x4U;
        }

        if ((actor->flags & 0x42000022U) != 0U) {
            u32 hit_zone;
            u32 hit_chance = 1U;
            u32 mat_scale;
            f32 base_dmg;
            s32 jitter_range;
            s32 dmg_jitter;

            if ((actor->flags & 0x40000020U) != 0U) {
                Ai_SetPlayerHitZone(player_data, 7U);
                incoming_damage = player_data->pending_damage;
                player_data->pending_damage = 0.0f;
            }
            if ((actor->flags & 0x2U) != 0U) {
                if (gStageMenu_BootConfig != 0) {
                    AiActor *killer_actor = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Ovl01_Multiplayer_FindPlayerIndex((s32)(uintptr_t)(player_data->attacker_actor))));
                    if (killer_actor != NULL && killer_actor->data != NULL) {
                        AiPlayerData *killer_pd = Ai_AsPlayerData(killer_actor->data);
                        if (killer_pd->player_index >= gGame_MainLoopTick_State_5) {
                            u32 preset_flags = (u32)Ai_GetCharPresetFlags(killer_pd->player_index);
                            u32 tier = (preset_flags >> 5U) & 7U;
                            switch (tier) {
                            case AI_HURT_TIER_1:
                                hit_chance = 1U;
                                break;
                            case AI_HURT_TIER_2:
                                hit_chance = 5U;
                                break;
                            case AI_HURT_TIER_3:
                                hit_chance = 10U;
                                break;
                            case AI_HURT_TIER_4:
                                hit_chance = 25U;
                                break;
                            case AI_HURT_TIER_5:
                                hit_chance = 50U;
                                break;
                            default:
                                hit_chance = 1U;
                                break;
                            }
                        }
                    }
                    if (Ai_GetPlayerHitZone(player_data) == 14U && TwineRandom_Range(100U) > hit_chance) {
                        Ai_SetPlayerHitZone(player_data, 7U);
                    }
                }

                if (gStageMenu_BootConfig != 0 ||
                    Ai_GetPlayerHitZone(player_data) != 0U) {
                    hit_zone = Ai_GetPlayerHitZone(player_data);
                    mat_scale = Ai_GetSurfaceDamageTable()[hit_zone];
                    base_dmg = player_data->pending_damage * (f32)mat_scale;
                    jitter_range = (s32)(base_dmg * 0.1f);
                    dmg_jitter = (s16)((s32)TwineRandom_Range((u32)jitter_range) - (s32)(base_dmg * 0.05f));
                    incoming_damage = base_dmg + (f32)dmg_jitter;
                    player_data->pending_damage = 0.0f;
                    if (incoming_damage <= 0.0f) {
                        incoming_damage = 1.0f;
                    }
                } else {
                    f32 diff_mult = 0.9f;
                    switch ((AiDifficultyLevel)gOvl_Difficulty[0]) {
                    case AI_DIFFICULTY_SECRET_AGENT:
                        diff_mult = 1.35f;
                        break;
                    case AI_DIFFICULTY_00_AGENT:
                        diff_mult = 1.8f;
                        break;
                    default:
                        diff_mult = 0.9f;
                        break;
                    }
                    incoming_damage = player_data->pending_damage * diff_mult;
                    player_data->pending_damage = 0.0f;
                }
            }

            if ((actor->flags & 0x40000000U) == 0U &&
                player_data->armor_points > 0.0f &&
                player_data->damage_flash_ticks == 0 &&
                Ai_GetPlayerHitZone(player_data) != 14U) {
                player_data->armor_points -= incoming_damage;
                if (player_data->armor_points < 0.0f) {
                    incoming_damage = -player_data->armor_points;
                    player_data->armor_points = 0.0f;
                    Inventory_SetItemFlag((s32)(uintptr_t)(player_data), 0x1A, 1);
                } else {
                    incoming_damage = 0.0f;
                }
            }

            if ((actor->flags & 0x02000000U) == 0U && actor->type == AI_ACTOR_KIND_PLAYER) {
                u32 zone = Ai_GetPlayerHitZone(player_data);
                s32 mat_val = (s32)Ai_GetSurfaceDamageTable()[zone];
                s32 strength = Ai_ClampS32(((mat_val * 70) / 100) + 30, 1, 100);
                Rumble_StartPulse(player_idx, 8, strength);
            }

            if ((actor->flags & 0x02000000U) != 0U) {
                if (gAi_ExecuteWeaponShot_Buffer[0] == 0U) {
                    if (TwineRandom_Range(30U) == 0U) {
                        f32 breath_dmg = 1.1f;
                        player_data->damage_flash_ticks = 0;
                        switch ((AiDifficultyLevel)gOvl_Difficulty[0]) {
                        case AI_DIFFICULTY_SECRET_AGENT:
                            breath_dmg = 1.15f;
                            break;
                        case AI_DIFFICULTY_00_AGENT:
                            breath_dmg = 1.2f;
                            break;
                        default:
                            breath_dmg = 1.1f;
                            break;
                        }
                        incoming_damage = breath_dmg;
                        if ((TwineRandom_Next() & 1U) != 0U) {
                            Sfx_PlayUiSound(0x1AB);
                        } else {
                            Sfx_PlayUiSound(0x1AC);
                        }
                    }
                } else {
                    u32 rnd_max = (actor->action_mode == AI_ACTION_SKIING) ? 16U : 8U;
                    if (TwineRandom_Range(rnd_max) == 0U) {
                        player_data->damage_flash_ticks = 0;
                        switch ((AiDifficultyLevel)gOvl_Difficulty[0]) {
                        case AI_DIFFICULTY_SECRET_AGENT:
                        case AI_DIFFICULTY_00_AGENT:
                            incoming_damage = 2.0f;
                            break;
                        default:
                            incoming_damage = 1.0f;
                            break;
                        }
                        if (((s32)actor->health & 3) == 0) {
                            Sfx_PlayMeleeImpact((s32)(uintptr_t)(actor));
                        }
                    }
                }

                player_data->hit_origin = actor->pos;
                if (incoming_damage > 0.0f && actor->type == AI_ACTOR_KIND_PLAYER) {
                    s32 pulse = Ai_ClampS32((s32)(incoming_damage * 40.0f), 1, 100);
                    Rumble_StartPulse(player_idx, 8, pulse);
                }
            }

            if (incoming_damage > 0.0f) {
                if (player_data->damage_flash_ticks == 0) {
                    player_data->damage_flash_ticks = 5;
                    actor->health -= incoming_damage;
                    if (player_data->hit_dir_elem == NULL) {
                        player_data->hit_dir_elem = Ai_AsOverlay(OverlayPool_PopFreeNode());
                        if (player_data->hit_dir_elem != NULL) {
                            AiOverlayElem *elem = player_data->hit_dir_elem;
                            f32 hit_angle = Math_Atan2Fast(actor->pos.x - player_data->hit_origin.x,
                                                           actor->pos.z - player_data->hit_origin.z);
                            s32 diff = Angle_Diff12Bit((s32)(hit_angle * 651.8986f), (s32)(actor->rot.x + 256.0f));
                            u32 dir_idx = (u32)(diff >> 9) & 7U;
                            AiHitOverlaySlot *slot = &Ai_GetHitDirectionOverlayEntries()[dir_idx];
                            s32 quad_w = 0x140;
                            s32 quad_h = 0xF0;

                            elem->rgba_bottom = (elem->rgba_bottom & ~0xFCU) | 0x10U;
                            TwineAnimObject_ApplyBankEntry(elem, slot->tex_id, 0x1B);
                            ListNode_InsertBefore(player_data->hit_dir_elem, Ai_GetCamera(player_idx));
                            if (gStageMenu_BootConfig != 0) {
                                switch ((AiSplitScreenCount)gHud_QueueTextMessage_State_2) {
                                case AI_SPLIT_2P:
                                    if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                                        quad_w = 0xA0;
                                    }
                                    quad_h = 0x78;
                                    break;
                                case AI_SPLIT_3P:
                                case AI_SPLIT_4P:
                                    quad_w = 0xA0;
                                    quad_h = 0x78;
                                    break;
                                default:
                                    break;
                                }
                            }
                            elem->pos_x = 0;
                            elem->pos_y = 0;
                            elem->scale_x = (s16)quad_w;
                            elem->scale_y = (u8)quad_h;
                            elem->draw_flags = (u16)(slot->draw_flags | 0x4402U);
                        }
                    }
                    Player_UpdateDamageFlash(actor);
                }
                if ((actor->flags & 0x02000000U) == 0U || gAi_ExecuteWeaponShot_Buffer[0] != 0U) {
                    s32 hurt_mode = (actor->health > 0.0f) ? 1 : 0;
                    Sfx_PlayPlayerHurtLine(actor, 1, hurt_mode);
                }
            }

            if ((actor->flags & 0x40U) != 0U) {
                s32 reload_flag = (actor->health > 0.0f) ? 1 : 0;
                Sfx_PlayWeaponReload(Ai_Vec3AsU16Pos(&actor->pos), reload_flag);
            } else if ((actor->flags & 0x2U) != 0U) {
                s32 dry_flag = (actor->health > 0.0f) ? 1 : 0;
                Sfx_PlayWeaponDryFire(Ai_Vec3AsU16Pos(&actor->pos), dry_flag);
            }

            if ((Player_HandleWeaponHit(actor, 2) & 0xFF) != 0) {
                return;
            }

            if ((actor->flags & 0x40000022U) != 0U) {
                Vec3f push_vec;
                f32 speed_norm;
                f32 push_step = 0.075f;

                Vec3_Sub(&player_data->hit_origin, &actor->pos, &push_vec);
                Vec3_Normalize(&push_vec, &push_vec);
                Vec3_Scale(&push_vec, push_step, &push_vec);
                Vec3_Add(&push_vec, &player_data->move_delta, &player_data->move_delta);
                speed_norm = Vec3_Length(&player_data->move_delta);
                if (speed_norm > push_step) {
                    speed_norm = push_step;
                }
                Vec3_Scale(&player_data->move_delta, speed_norm, &player_data->move_delta);
            }
        }
    }

    if (room != NULL) {
        Ai_ApplyCollisionStep(room, actor, (s32)gPlayer_UpdatePhysicsAndCamera_State_5, &out_ground, &out_room, &out_hit_actor, &out_surface_flags, &out_hit_tri);
    }

    if (player_data->hit_dir_elem != NULL) {
        AiOverlayElem *elem = player_data->hit_dir_elem;
        u32 alpha = elem->rgba_top & 0xFFU;
        u32 decayed = alpha - (alpha >> 2U);
        if (decayed < 4U) {
            TwineListNode_UnlinkAndNotify(elem);
            player_data->hit_dir_elem = NULL;
        } else {
            elem->rgba_top = (elem->rgba_top & ~0xFFU) | decayed;
        }
    }

    if (actor->lifecycle_state == AI_LIFECYCLE_DYING || actor->lifecycle_state == AI_LIFECYCLE_DEAD) {
        actor->flags &= 0xBDFFFF9DU;
        Ai_GetCamera(player_idx)->gadget_mode = (s32)player_data->gadget_overlay_id;
        actor->model_flags |= 0x1U;
        Player_UpdateViewmodelEffects(actor);
        player_data->attacker_actor = NULL;
        return;
    }

    if ((s8)gPlayer_GlobalFlagE19F4 == 0 &&
        gAi_ApplyCollisionStep_State == 0xB &&
        out_hit_actor != NULL &&
        (u8)gPlayer_UpdateWeaponsAndGadgets_Flag != 0U) {
        AiActor *hit_actor = Ai_AsActor(out_hit_actor);
        if (hit_actor->rig != NULL && (hit_actor->rig->rig_flags & 0xFFFF0U) == 0x610U) {
            gPlayer_GlobalFlagE19F4 = 1U;
            hit_actor->flags |= 0x1U;
            Projectile_DetonateAllRemote();
            Cutscene_PlayOutro();
        }
    }

    if (out_room != NULL &&
        (out_ground & 1) != 0 &&
        actor->action_mode != AI_ACTION_LADDER &&
        actor->action_mode != AI_ACTION_SWIMMING &&
        player_data->hazard_cooldown == 0U) {
        AiLadderVolume *ladder = Ai_AsLadderVolume(out_room);
        s32 ang_diff = Angle_Diff12Bit((s32)actor->rot.x, (s32)(ladder->facing_yaw_rad * 651.8986f));
        if ((f32)ang_diff < 0.0f) {
            player_data->ladder_top_y = (ladder->center_y + ladder->half_height) - 1.1f;
            player_data->ladder_bottom_y = (ladder->center_y - ladder->half_height) + 0.9f;
            {
                f32 climb_yaw = (ladder->facing_yaw_rad * 651.8986f) + 1024.0f;
                f32 step_back = 0.43f;
                Vec3f snap_pos;
                f32 diff_top;
                f32 diff_bot;

                snap_pos.x = ladder->pos.x - (Math_CosBinaryAngle(climb_yaw) * step_back);
                snap_pos.y = actor->pos.y;
                snap_pos.z = ladder->pos.z - (Math_SinBinaryAngle(climb_yaw) * step_back);
                if (snap_pos.y <= player_data->ladder_top_y && snap_pos.y >= player_data->ladder_bottom_y) {
                    actor->pos = snap_pos;
                    actor->rot.y = 0.0f;
                    actor->rot.z = 0.0f;
                    actor->rot.x = climb_yaw;
                    player_data->ladder_yaw = climb_yaw;
                    diff_bot = Math_Fabsf(actor->pos.y - player_data->ladder_bottom_y);
                    diff_top = Math_Fabsf(actor->pos.y - player_data->ladder_top_y);
                    if (diff_bot < 0.15f) {
                        Anim_StartActorClip(actor, 0x296);
                        actor->anim_state->motion_flags |= 0x40U;
                    } else if (diff_top < 0.15f) {
                        Anim_StartActorClip(actor, 0x297);
                        actor->anim_state->motion_flags |= 0x40U;
                    } else {
                        Anim_StartActorClip(actor, 0x295);
                    }
                    Sfx_PlayUiSound(0x1B);
                    actor->anim_state->clip_frame_timer = 0;
                    actor->anim_state->clip_speed = 0.0f;
                    TwineVisualComponent_ResetMotionMetrics(actor);
                    Player_SetWeaponState(actor, 1);
                    player_data->ladder_substate = AI_LADDER_CLIMBING;
                    player_data->lean_state = 2;
                }
            }
        }
    }

    switch ((AiGrappleState)gPlayer_Respawn_State_2) {
    case AI_GRAPPLE_IDLE:
        if (player_data->grapple_input_ready != 0) {
            AiActor *hook = player_data->grapple_hook;
            f32 rope_len;

            hook->pos = player_data->grapple_start_pos;
            hook->rot.x = -1024.0f;
            hook->rot.y = 0.0f;
            hook->rot.z = 0.0f;
            hook->anim_time = 0.0f;
            ModelAsset_AttachToActor(hook, 0xC, 0x1B);
            rope_len = (player_data->grapple_start_pos.y - player_data->grapple_end_pos.y) - 0.4f;
            if (rope_len < 0.4f) {
                rope_len = 0.4f;
            }
            gPlayer_Respawn_State_2 = AI_GRAPPLE_EXTENDING;
            gPlayer_UpdateWeaponsAndGadgets_State = (u32)Ai_F32ToS32(rope_len);
            gPlayer_UpdateViewmodelBob_Value = 0.0f;
            gPlayer_UpdateViewmodelBob_State_1 = 0;
            gPlayer_UpdateViewmodelBob_State_2 = 0;
            if (actor->action_mode == AI_ACTION_SWIMMING) {
                player_data->vertical_velocity = 0.0f;
                player_data->weapon_lock_timer = 0x14;
                Player_SetWeaponState(actor, 0);
            }
        }
        break;

    case AI_GRAPPLE_EXTENDING:
        rumble_scale = Random_Float(0.1f) + 0.1f;
        Player_UpdateViewmodelBob(actor, rumble_scale);
        player_data->grapple_hook->anim_time += Ai_S32ToF32((s32)gPlayer_UpdateWeaponsAndGadgets_State) * 0.016666668f;
        if (player_data->grapple_hook->anim_time >= Ai_S32ToF32((s32)gPlayer_UpdateWeaponsAndGadgets_State)) {
            player_data->grapple_hook->anim_time = Ai_S32ToF32((s32)gPlayer_UpdateWeaponsAndGadgets_State);
            gPlayer_Respawn_State_2 = AI_GRAPPLE_PULLING;
        }
        break;

    case AI_GRAPPLE_PULLING:
        Player_UpdateViewmodelBob(actor, 0.01f);
        if (actor->action_mode != AI_ACTION_SWIMMING &&
            actor->action_mode != AI_ACTION_LADDER &&
            player_data->weapon_lock_timer == 0) {
            Vec3f closest;
            f32 dist_sq;
            Vec3_PointToSegmentDistanceSq(&closest, &player_data->grapple_start_pos, &player_data->grapple_end_pos, &actor->pos);
            dist_sq = Vec3_Distance(&closest, &actor->pos);
            if (dist_sq < 0.8f) {
                f32 yaw_to_line = Math_Atan2Fast(actor->pos.x - closest.x, actor->pos.z - closest.z) * 651.8986f;
                s32 yaw_err = (s32)((s16)(((s32)actor->rot.x - (s32)yaw_to_line) << 4) >> 4);
                gPlayer_UpdatePhysicsAndCamera_State_2 = (u32)Ai_F32ToS32(yaw_to_line);
                if ((f32)yaw_err > 1800.0f || (f32)yaw_err < -1800.0f) {
                    f32 new_yaw = yaw_to_line + 2048.0f;
                    f32 attach_off = 0.225f;
                    Vec3f new_pos;

                    actor->rot.x = new_yaw;
                    new_pos.x = player_data->grapple_start_pos.x + (Math_CosBinaryAngle(new_yaw) * attach_off);
                    new_pos.y = yaw_to_line + 1024.0f;
                    new_pos.z = player_data->grapple_start_pos.z + (Math_SinBinaryAngle(Ai_S32ToF32((s32)gPlayer_UpdatePhysicsAndCamera_State_2)) * attach_off);
                    actor->pos = new_pos;
                    TwineVisualComponent_ResetMotionMetrics(actor);
                    Player_SetWeaponState(actor, 3);
                    Anim_StartActorClip(actor, 0x159);
                    player_data->lean_state = 2;
                    player_data->ladder_substate = 1;
                    actor->anim_state->clip_speed = 0.0f;
                }
            }
        }
        break;

    default:
        break;
    }

    actor->anim_state->motion_flags &= ~0x4U;
    if (out_hit_tri != NULL && (out_surface_flags & 2) != 0) {
        actor->anim_state->motion_flags |= 0x4U;
    }
    actor->flags &= 0xBDFFFF9DU;
    Ai_GetCamera(player_idx)->gadget_mode = (s32)player_data->gadget_overlay_id;
    actor->model_flags |= 0x1U;
    Player_UpdateViewmodelEffects(actor);
    player_data->killer_id = 0;
}

void Player_CheckDoorCrushDamage(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiActor *door = Ai_GetCrushDoorActor();

    if ((u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U &&
        door != NULL &&
        Ai_AsDoorData(door->data)->door_behavior == 0x13U &&
        actor->pos.z < door->pos.z) {
        Ai_TriggerInstantKill(actor);
    }
}

void Player_CheckHazardDamage(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiActor *grapple = Ai_GetGrappleTargetActor();

    if ((u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U &&
        grapple != NULL &&
        grapple->type == 0x2A &&
        grapple->lifecycle_state == AI_LIFECYCLE_ACTIVE) {
        Ai_TriggerInstantKill(actor);
    }
}

void Ai_ApplyCollisionStep(void *room, AiActor *actor, s32 step_flags, s32 *out_a, void **out_b, void **out_c, s32 *out_surface_flags, void **out_hit_tri) {
    AiPlayerData *player_data;
    AiActorAnimState *anim_state;
    Vec3f target_pos;
    Vec3f out_pos;
    Vec3f ray_start;
    Vec3f ray_end;
    Vec3f ray_hit_normal;
    Vec3f los_hit_pos;
    Vec3f ray_extra_a;
    Vec3f ray_extra_b;
    AiPlaneWord ray_filter_plane[4];
    Vec3f ray_dir_scratch_a;
    Vec3f ray_dir_scratch_b;
    Vec3f ray_diff;
    AiActor *mount_target = NULL;
    f32 body_radius;
    f32 eye_offset_y;
    f32 step_height_val;
    f32 ray_len;

    if (gAi_ApplyCollisionStep_State == 0xB) {
        Player_CheckDoorCrushDamage(actor);
    }

    switch ((AiPlayerActionMode)actor->action_mode) {
    case AI_ACTION_FREEFALL_OR_SLIDE:
    case AI_ACTION_HIT_IMPULSE_ALT:
    case AI_ACTION_DEAD:
        Player_ComputeHitImpulse(room, actor, step_flags, (s32)(uintptr_t)(out_a));
        return;
    case AI_ACTION_KNOCKBACK:
        Player_ApplyKnockback(room, actor, (OpaquePtr)(uintptr_t)(u32)(step_flags), (s32)(uintptr_t)(out_a));
        return;
    default:
        break;
    }

    if ((actor->action_mode > 0 && actor->action_mode < 5) || actor->action_mode == AI_ACTION_DEAD) {
        out_pos = actor->pos;
    } else {
        anim_state = actor->anim_state;
        player_data = Ai_AsPlayerData(actor->data);
        anim_state->motion_flags &= ~0x30U;
        body_radius = (Ai_AsModelBounds(anim_state->locators)->body_min_y + Ai_AsModelBounds(anim_state->locators)->body_max_y) * 0.5f;
        eye_offset_y = Ai_AsModelBounds(anim_state->muzzle_locs)->aim_target_pos.y - actor->pos.y;
        player_data->vertical_velocity *= 0.033333335f;
        actor->pos.y += player_data->vertical_velocity;
        anim_state->motion_flags |= 0x80U;
        target_pos = actor->pos;
        if (Collision_MoveActorWithCollision(actor, room, &actor->prev_pos, &target_pos.x, &out_pos,
                                             0.55f, actor->pos.y - body_radius, eye_offset_y,
                                             step_flags, &ray_filter_plane[0].i, out_b, out_c) != 0) {
            anim_state->motion_flags |= 0x10U;
            actor->pos.x = out_pos.x;
            actor->pos.z = out_pos.z;
            if (out_pos.y + 0.05f < actor->pos.y) {
                anim_state->motion_flags |= 0x20U;
                if ((u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U && Ai_GetGrappleTargetActor() != NULL) {
                    AiActor *grapple = Ai_GetGrappleTargetActor();
                    Vec3_Sub(&actor->pos, &actor->prev_pos, &ray_dir_scratch_a);
                    Vec3_Sub(&grapple->pos, &grapple->prev_pos, &ray_dir_scratch_b);
                    Vec3_Sub(&ray_dir_scratch_a, &ray_dir_scratch_b, &ray_diff);
                    if (Vec3_Length(&ray_diff) > 2.0f) {
                        Ai_TriggerInstantKill(actor);
                    }
                }
                actor->pos.y = out_pos.y;
            }
        }

        Player_CheckHazardDamage(actor);

        if ((s8)gGame_MainLoopTick_Buffer_5[0] != 0 &&
            actor->action_mode != AI_ACTION_MOUNTED_TURRET &&
            (u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U) {
            AiActor *hazard = Ai_GetRemoteHazardActor();
            if (hazard != NULL) {
                f32 dist_to_hazard;
                Vec3_Sub(&actor->pos, &actor->prev_pos, &ray_dir_scratch_a);
                Vec3_Sub(&hazard->pos, &hazard->prev_pos, &ray_dir_scratch_b);
                Vec3_Sub(&ray_dir_scratch_a, &ray_dir_scratch_b, &ray_diff);
                dist_to_hazard = Vec3_Length(&ray_diff);
                if ((hazard->rig->rig_flags & ~0xFU) == 0x2200A90U) {
                    dist_to_hazard = 2.5f;
                }
                if (dist_to_hazard > 2.0f) {
                    Ai_TriggerInstantKill(actor);
                }
            }
        }
    }

    switch ((AiPlayerActionMode)actor->action_mode) {
    case AI_ACTION_LADDER:
    case AI_ACTION_SWIMMING:
    case AI_ACTION_FREEFALL_OR_SLIDE:
    case AI_ACTION_HIT_IMPULSE_ALT:
    case AI_ACTION_DEAD:
        return;
    default:
        break;
    }

    anim_state = actor->anim_state;
    player_data = Ai_AsPlayerData(actor->data);
    step_height_val = anim_state->step_height;
    if (Collision_LineOfSightTest(room, &actor->pos.x, &los_hit_pos, 2.0f) != 0) {
        mount_target = Ai_GetGrappleTargetActor();
    } else {
        los_hit_pos = actor->pos;
        los_hit_pos.y += 2.0f;
    }

    player_data->ground_snap_y = actor->pos.y - 1.097105f;
    ray_filter_plane[0].f = 0.0f;
    ray_filter_plane[1].f = 1.0f;
    ray_filter_plane[2].f = 0.0f;
    ray_filter_plane[3].f = 0.0f;
    player_data->vertical_velocity = (player_data->vertical_velocity - 0.32666668f) * 0.033333335f;
    actor->pos.y += player_data->vertical_velocity;
    gVfx_SpawnDustCloud_Ptr = 0;
    anim_state->motion_flags &= ~0x88U;

    ray_start = actor->pos;
    if (actor->action_mode == AI_ACTION_SKIING) {
        ray_start.y += 1.0f;
        ray_len = 52.0f;
    } else {
        ray_len = 251.0f;
    }

    if ((Collision_RaycastWorldAndActors(room, &ray_start.x, &ray_end, &ray_hit_normal,
                                         step_height_val + ray_len, &ray_extra_a, &ray_extra_b, ray_filter_plane) & 0xFF) == 0) {
        ray_end.x = actor->pos.x;
        ray_end.y = actor->anim_state->ground_y;
        ray_end.z = actor->pos.z;
    }

    if (Ai_GetGrappleTargetActor() != NULL) {
        actor->anim_state->motion_flags |= 0x100U;
    }
    if (Ai_GetHitTri() != NULL) {
        actor->anim_state->motion_flags &= ~0x100U;
    }

    if (player_data->mount_actor != NULL) {
        AiSkiMount *ski_mount = Ai_AsSkiMount(player_data->mount_actor);
        ski_mount->ground_plane[0] = ray_filter_plane[0].f;
        ski_mount->ground_plane[1] = ray_filter_plane[1].f;
        ski_mount->ground_plane[2] = ray_filter_plane[2].f;
        ski_mount->ground_plane[3] = ray_filter_plane[3].f;
    }

    actor->anim_state->ground_y = ray_end.y;
    if (Ai_GetGrappleTargetActor() != NULL &&
        (f64)actor->pos.y <= (f64)(ray_end.y + step_height_val) + 0.25) {
        Ai_GetGrappleTargetActor()->flags |= 0x200U;
    }

    if (actor->pos.y <= ray_end.y + step_height_val) {
        if (actor->action_mode == AI_ACTION_SKIING) {
            player_data->vertical_velocity = (f32)(((f64)(((ray_end.y + step_height_val) - actor->pos.y) * 30.0f - player_data->vertical_velocity)) * 0.1 + (f64)player_data->vertical_velocity);
        } else {
            if (player_data->vertical_velocity < -12.0f) {
                player_data->vertical_velocity = -12.0f;
            }
            if ((u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U &&
                player_data->vertical_velocity - (ray_extra_a.y * 29.999998f) < -10.0f) {
                s32 fall_dmg = (s32)(player_data->vertical_velocity * 10.0f);
                if (fall_dmg < -99) {
                    fall_dmg = -1000;
                }
                actor->health += (f32)fall_dmg;
                player_data->attacker_actor = NULL;
                player_data->door_crush_timer = 0;
                Sfx_PlayPlayerHurtLine(actor, 1, (actor->health > 0.0f) ? 1 : 0);
                Player_UpdateDamageFlash(actor);
                Player_HandleWeaponHit(actor, 2);
            }
            player_data->vertical_velocity = ray_extra_a.y * 14.999999f;
        }
        actor->pos.y = ray_end.y + step_height_val;
        actor->pos.x += ray_extra_a.x;
        actor->pos.z += ray_extra_a.z;
        actor->rot.x += ray_extra_b.y;
        actor->anim_state->motion_flags |= 0x8U;
        if (Ai_GetHitTri() != NULL) {
            AiCollisionTri *hit_tri = Ai_GetHitTri();
            actor->anim_state->footstep_surface = hit_tri->room_meta->surface_sound_id;
            *out_hit_tri = hit_tri;
            *out_surface_flags = (s32)((hit_tri->tri_flags >> 17U) & 0x3FU);
        }
        player_data->ground_snap_y = ray_end.y;
    } else {
        actor->anim_state->motion_flags &= ~0x8U;
    }

    if (los_hit_pos.y - 1.0f < actor->pos.y) {
        actor->anim_state->motion_flags |= 0x20U;
        actor->pos.y = los_hit_pos.y - 1.0f;
        if (actor->pos.y < actor->anim_state->ground_y + (actor->anim_state->step_height * 0.5f)) {
            actor->pos = actor->prev_pos;
        }
    }

    player_data->ladder_yaw = actor->pos.x;
    player_data->crouch_eye_offset = actor->pos.z;
    if (gVfx_SpawnDustCloud_Ptr != 0 &&
        actor->anim_state->ground_y < ray_hit_normal.y &&
        TwineRandom_Range(4U) == 0U) {
        Sfx_PlayGuardGunshot(Ai_Vec3AsU16Pos(&ray_hit_normal));
        Vfx_SpawnBillboard(actor->room, &ray_hit_normal.x, NULL, NULL, 0.5f, 1.05f, 0x1C, 0x1B, 0x2C, 0x40008080U, 0x80808008U);
        actor->anim_state->footstep_surface = 5U;
    }

    if ((u32)(actor->type - AI_ACTOR_KIND_PLAYER) < 2U) {
        if ((actor->anim_state->motion_flags & 0x8U) != 0U) {
            u32 lethal_surface = 0U;
            if (Ai_GetHitTri() != NULL) {
                lethal_surface = (u32)(Ai_GetHitTri()->surface_material >> 7U);
            }
            if (Ai_GetGrappleTargetActor() != NULL && (((u32)Ai_GetGrappleTargetActor()->scale_fixed & 0x800000U) != 0U)) {
                lethal_surface = 1U;
            }
            if ((lethal_surface & 0xFFU) != 0U) {
                actor->health = 0.0f;
                Player_HandleWeaponHit(actor, 2);
            }
        }
        if ((actor->anim_state->motion_flags & 0x8U) != 0U &&
            mount_target != NULL &&
            mount_target->type == AI_ACTOR_KIND_DOOR_OR_OBJECT &&
            los_hit_pos.y - actor->pos.y < 1.0f &&
            mount_target->pos.y < mount_target->prev_pos.y) {
            if (mount_target->rig != NULL && (mount_target->rig->rig_flags & ~0xFU) == 0x100EA0U) {
                actor->flags |= 0x40000000U;
                Ai_SetPlayerHitZone(player_data, 7U);
                player_data->hit_origin = actor->pos;
                player_data->pending_damage = 5.0f;
                player_data->door_crush_timer = 0;
                actor->pos.x += 0.01f;
            } else if (mount_target->rig == NULL || (mount_target->rig->rig_flags & ~0xFU) != 0x1A000F0U) {
                actor->health = 0.0f;
                Player_HandleWeaponHit(actor, 2);
            }
        }
    }
    (void)out_a;
    (void)out_c;
}

void Player_ApplyDamage(void *player, void *attacker, f32 *hit_dir, f32 damage, s32 hit_type, s32 armor_flags, s32 limb_id, s32 sound_flags) {
    Ai_ApplyCollisionStep(player, Ai_AsActor(attacker), (s32)(uintptr_t)(hit_dir), Ai_F32ToS32Ptr(damage),
                          Ai_S32ToVoidPtrPtr(hit_type), Ai_S32ToVoidPtrPtr(armor_flags),
                          (OpaquePtr)(uintptr_t)(u32)(limb_id), Ai_S32ToVoidPtrPtr(sound_flags));
}

f32 Player_ComputeDamageMultiplier(s32 hit_zone, void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    f32 scale_out = 0.0f;

    if (Ai_GetMissionHudBlock(player_data->player_index)->show_crosshair != 0U) {
        Vec3f probe_pos;
        Vec3f hit_pos;
        AiRoomNode *step_room;
        AiRoomNode *search_room;

        probe_pos.x = actor->pos.x + (Math_CosBinaryAngle(actor->rot.x) * 1.5f);
        probe_pos.y = actor->pos.y + 0.5f;
        probe_pos.z = actor->pos.z + (Math_SinBinaryAngle(actor->rot.x) * 1.5f);
        step_room = Ai_AsRoomNode(Collision_StepRoomAndMesh((OpaquePtr)(uintptr_t)(u32)(hit_zone), &actor->pos, &probe_pos, NULL));
        search_room = (step_room != NULL) ? step_room->portal_next : Ai_AsRoomNode((OpaquePtr)(uintptr_t)(u32)(hit_zone));
        if ((Collision_RaycastActors(search_room, &probe_pos.x, &hit_pos, 4.0f, NULL, NULL, 0, 0xE) & 0xFF) != 0) {
            f32 angle = Math_Atan2Fast(hit_pos.y - player_data->ground_snap_y, 1.5f);
            scale_out = angle * 0.47746482f;
        }
    }
    return scale_out;
}

void Player_ComputeHitImpulse(void *unused_arg, void *player, s32 hit_flags, s32 damage_val) {
    AiActor *actor = Ai_AsActor(player);
    Vec3f slide_pos;
    Vec3f origin_pos;
    Vec3f push_accum;
    Vec3f hit_normal;

    (void)unused_arg;
    push_accum.x = 0.0f;
    push_accum.y = 0.0f;
    push_accum.z = 0.0f;
    origin_pos = actor->pos;
    slide_pos = actor->pos;
    if ((Collision_ResolveSphereSlide(actor->room, &slide_pos.x, &hit_normal, 0.75f, 0x10,
                                      (OpaquePtr)(uintptr_t)(u32)(hit_flags), Ai_S32ToVoidPtrPtr(damage_val), 0) & 0xFF) != 0) {
        push_accum.x += slide_pos.x - origin_pos.x;
        push_accum.y += slide_pos.y - origin_pos.y;
        push_accum.z += slide_pos.z - origin_pos.z;
    }
    actor->pos.x += push_accum.x;
    actor->pos.y += push_accum.y;
    actor->pos.z += push_accum.z;
}

void Player_ApplyKnockback(void *unused_arg, void *player, void *hit_dir, s32 force) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    Vec3f ray_start;
    Vec3f ray_end;
    Vec3f ray_normal;
    Vec3f hit_a;
    Vec3f hit_b;
    Vec3f push_accum;
    s32 joint_idx;
    f32 step_height;

    player_data->vertical_velocity -= 0.32666668f;
    actor->pos.y += player_data->vertical_velocity * 0.033333335f;
    actor->anim_state->motion_flags &= ~0x88U;

    ray_start = actor->pos;
    ray_start.y += 1.0f;
    if ((Collision_RaycastWorldAndActors(unused_arg, &ray_start.x, &ray_end, &ray_normal, 250.0f, &hit_a, &hit_b, NULL) & 0xFF) == 0) {
        ray_end.x = actor->pos.x;
        ray_end.y = actor->anim_state->ground_y;
        ray_end.z = actor->pos.z;
    }
    actor->anim_state->ground_y = ray_end.y;
    step_height = ray_end.y + actor->anim_state->step_height;
    if (actor->pos.y <= step_height) {
        actor->pos.y = step_height;
        player_data->vertical_velocity = 0.0f;
    }

    push_accum.x = 0.0f;
    push_accum.y = 0.0f;
    push_accum.z = 0.0f;
    for (joint_idx = 0; joint_idx < actor->anim_state->collider_count; joint_idx++) {
        if (joint_idx >= 15) {
            continue;
        }
        switch ((AiActorJointId)joint_idx) {
        case AI_JOINT_HEAD:
        case AI_JOINT_TORSO: {
            Vec3f joint_pos;
            Vec3f orig_pos;
            Vec3f slide_normal;
            AiModelLocator *loc = &actor->anim_state->locators[joint_idx];

            orig_pos.x = loc->pos.x + push_accum.x;
            orig_pos.y = loc->pos.y + push_accum.y;
            orig_pos.z = loc->pos.z + push_accum.z;
            joint_pos = orig_pos;
            if ((Collision_ResolveSphereSlide(unused_arg, &joint_pos.x, &slide_normal, 0.2f, 0x10,
                                              hit_dir, Ai_S32ToVoidPtrPtr(force), 0) & 0xFF) != 0) {
                push_accum.x += joint_pos.x - orig_pos.x;
                push_accum.y += joint_pos.y - orig_pos.y;
                push_accum.z += joint_pos.z - orig_pos.z;
            }
            break;
        }
        default:
            break;
        }
    }

    actor->pos.x += push_accum.x;
    actor->pos.y += push_accum.y;
    actor->pos.z += push_accum.z;
}

void Player_SyncBodySpeed(void *player_state) {
    AiCameraState *cam = Ai_AsCamera(player_state);
    AiActor *owner = cam->owner_player;

    if (owner != NULL) {
        cam->autoaim_best_dist = Ai_GetWeaponDef(owner->anim_state->current_weapon)->move_speed_scale * Ai_GetAutoAimMaxRange();
        if (gAi_ApplyCollisionStep_State == 0x19) {
            cam->autoaim_best_dist = Ai_GetCameraFovScale();
        }
    }
}

void Player_CheckActorCollision(void *player_state, void *other_actor) {
    AiCameraState *cam = Ai_AsCamera(player_state);
    AiActor *other = Ai_AsActor(other_actor);

    if ((other->model_flags & 0x400U) != 0U && (other->model_flags & 0x1000U) == 0U) {
        AiActor *owner = cam->owner_player;
        if (owner != NULL) {
            AiPlayerData *owner_data = Ai_AsPlayerData(owner->data);
            AiGuardAiData *guard_data = NULL;
            f32 half_w_div = 2.0f;
            f32 half_h_div = 1.0f;
            f32 bias_x = 0.0f;
            f32 bias_y = 0.0f;
            u16 other_type;

            if (gAi_ApplyCollisionStep_State == 0x19) {
                bias_y = cam->aim_bias_y * owner_data->pitch_rad;
                half_h_div = 8.0f;
                half_w_div = 8.0f;
                bias_x = cam->aim_bias_x * -owner_data->turret_aim_x;
            } else if ((owner->anim_state->motion_flags & 1U) != 0U) {
                return;
            }

            other_type = other->type;
            if (other_type == 1 || other_type == 0x4C) {
                guard_data = Ai_AsGuardAiData(other->data);
                if (Stats_GetCounterB(owner_data->player_index, 0xE) == 0 && other->type == 0x4C) {
                    other->health = -30.0f;
                }
                if (other->health > -30.0f && other->lifecycle_state != 0x75) {
                    /* active target */
                } else {
                    return;
                }
            } else if (other_type == 0x4D || other_type == 0x61) {
                return;
            }

            if (guard_data == NULL ||
                ((guard_data->behavior_flags >> 21U) & 0xFU) == 1U ||
                ((guard_data->behavior_flags >> 21U) & 0xFU) == 4U) {
                if (gStageMenu_BootConfig != 0) {
                    if ((u32)(other->type - AI_ACTOR_KIND_PLAYER) < 2U &&
                        owner_data->team_info->team_id != 2U &&
                        owner_data->team_info->team_id == Ai_AsPlayerData(other->data)->team_info->team_id) {
                        return;
                    }
                } else {
                    u8 preset_id = other->anim_state->char_preset_id;
                    u8 disallowed = (preset_id < 0x3C) ? (preset_id < 0x3A ? 6U : 0U) : 0x61U;
                    if (preset_id >= 0x3A && preset_id < 0x3C) {
                        /* valid */
                    } else if (preset_id == disallowed) {
                        return;
                    }
                }

                {
                    AiActorModelBounds *bounds = Ai_AsModelBounds(other->anim_state->locators);
                    AiActorModelBounds *muzzle_bounds = Ai_AsModelBounds(other->anim_state->muzzle_locs);
                    Vec3f world_target;
                    Vec3f cam_space;
                    Vec3f light_hit;

                    world_target.x = other->pos.x;
                    world_target.y = (bounds->aim_min_y + bounds->aim_target_pos.y) * 0.5f;
                    world_target.z = other->pos.z;
                    Math_Matrix3x3TransformVec3(cam->view_mat, &world_target, &cam_space);
                    cam_space.x += cam->view_trans.x;
                    cam_space.y += cam->view_trans.y;
                    cam_space.z += cam->view_trans.z;
                    if (cam_space.z > 0.0f && cam_space.z < cam->autoaim_best_dist) {
                        Vec2_Scale(&cam_space, cam->aspect_x / cam_space.z, cam->aspect_y / cam_space.z);
                        if (Math_Fabsf(cam_space.x - bias_x) < (cam->aim_half_w / half_w_div) &&
                            Math_Fabsf(cam_space.y - bias_y) < (cam->aim_half_h / half_h_div) &&
                            (Light_CollectAffectingLights(&cam->world_pos, &muzzle_bounds->aim_target_pos, cam->room,
                                                          &light_hit, NULL, 0, 0, 1, 0) & 0xFF) != 0) {
                            cam->autoaim_best_dist = cam_space.z;
                            cam->autoaim_world_pos = world_target;
                            cam->autoaim_screen_y = cam_space.y;
                            if (gAi_ApplyCollisionStep_State != 0x19 && cam_space.z >= Ai_GetAutoAimMinDist()) {
                                cam->autoaim_screen_x = 0.0f;
                                return;
                            }
                            cam->autoaim_screen_x = cam_space.x;
                        }
                    }
                }
            }
        }
    }
}

void Player_ReleaseWeaponSlots(void *player_state) {
    AiPlayerData *player_data = Ai_AsPlayerData(player_state);
    u32 idx;

    for (idx = 0; idx < 4U; idx++) {
        if (player_data->hud_text_slots[idx] != NULL) {
            TwineListNode_UnlinkAndNotify(player_data->hud_text_slots[idx]);
            player_data->hud_text_slots[idx] = NULL;
        }
    }
    for (idx = 0; idx < 6U; idx++) {
        if (player_data->scope_quad_slots[idx] != NULL) {
            TwineListNode_UnlinkAndNotify(player_data->scope_quad_slots[idx]);
            player_data->scope_quad_slots[idx] = NULL;
        }
    }
}
