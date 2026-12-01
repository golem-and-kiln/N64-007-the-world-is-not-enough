/* Modular unit mission/guard_ai_ops: GuardAI_UpdateAwareness, GuardAI_StopVoiceSound, GuardAI_FireWeaponAtTarget and helpers. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

s32 GuardAI_UpdateAwareness(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *target;
    s32 unused_yaw;
    const f32 *sight_ranges = Mission_GetDifficultySightRanges();
    s32 check_room_sight = 0;

    if (gGuardAI_Update_Flag != 0) {
        return 1;
    }

    if ((ai->behavior_mode >= GUARD_MODE_SCRIPTED_19) && (ai->behavior_mode < GUARD_MODE_HOSTAGE_21) && (ai->stance_type != 0)) {
        MissionActor *player = Mission_GetPlayerActor();
        if (player->room == guard->room) {
            if ((GuardAI_IsWithinCylinderRange(guard, &player->pos, 4.0f) & 0xFF) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_ALARM_CHECK);
            }
            return 1;
        }
        return 1;
    }

    target = GuardAI_SelectCombatTarget(guard);
    ai->target = target;
    if (target == NULL) {
        return 0;
    }

    if ((ai->behavior_mode >= 0x10) && (ai->behavior_mode < 0x12)) {
        if (((guard->runtime_flags & 0x1000U) != 0) && (ai->patrol_points == NULL)) {
            ai->dest_pos = target->pos;
            if ((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) {
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x124);
                    GuardAI_SetState(guard, GUARD_STATE_COMBAT_ENGAGE);
                }
            }
        }
        return 0;
    }

    if (ai->behavior_mode == GUARD_MODE_SPECIAL_44) {
        return 0;
    }

    if ((ai->behavior_mode == GUARD_MODE_LOOKOUT_9) ||
        (ai->behavior_mode == GUARD_MODE_LOOKOUT_10) ||
        (ai->behavior_mode == GUARD_MODE_LOOKOUT_11) ||
        (ai->behavior_mode == GUARD_MODE_RIVAL_30) ||
        (ai->behavior_mode == GUARD_MODE_CHASE_35)) {
        if ((ai->ai_flags & 0x08000000U) != 0) {
            if (((guard->runtime_flags & 0xF000U) != 0) || ((guard->state_flags & 4U) != 0)) {
                if ((GuardAI_IsFacingPoint(guard, &ai->target->pos, &unused_yaw) & 0xFF) == 0) {
                    GuardAI_TurnTowardPoint(guard, &ai->target->pos, 0.2f);
                    return 0;
                }
                if ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0) {
                    GuardAI_UpdateEvasiveMove(guard);
                    GuardAI_SetState(guard, GUARD_STATE_CHASE_VEHICLE);
                    return 1;
                }
                ai->ai_flags &= ~0x08000000U;
                return 0;
            }
            return 0;
        }
        if (((guard->runtime_flags & 0xF000U) != 0) || ((guard->state_flags & 4U) != 0)) {
            if ((TwineRandom_Range(15) == 0) && ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
                ai->ai_flags |= 0x48000000U;
                return 1;
            }
            if ((guard->runtime_flags & 0x10000U) != 0) {
                ai->dest_pos = ai->target->pos;
                GuardAI_SetState(guard, GUARD_STATE_STATE_166);
                return 1;
            }
            return (GuardAI_CheckAndBroadcastAlert(guard) & 0xFF) != 0 ? 1 : 0;
        }
        return 0;
    }

    if ((u32)(ai->behavior_mode - GUARD_MODE_LOOKOUT_10) < 2U) {
        if ((guard->runtime_flags & 0x7000U) == 0) {
            return 0;
        }
        GuardAI_EmitSightAlert(guard);
        if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0) {
            return 1;
        }
        ai->dest_pos = ai->target->pos;
        if ((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) {
            if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                return 1;
            }
        }
        return 0;
    }

    if ((guard->runtime_flags & 0x800000U) != 0) {
        Vec3f unused_light;
        if (((GuardAI_CheckSightConeAndDist(guard, &ai->alert_pos, &unused_yaw, sight_ranges[gAi_ApplyCollisionStep_State] * 0.95f) & 0xFF) != 0) &&
            ((Light_CollectAffectingLights(&guard->rig->profile->light_offset, &ai->alert_pos, guard->room, &unused_light, 0, 0, 0, 1, 0) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            ai->dest_pos = ai->alert_pos;
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) &&
                ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                return 1;
            }
        }
    }

    if ((ai->ai_flags & 0x40000000U) != 0) {
        u32 rt_flags = guard->runtime_flags;
        if ((rt_flags & 0x1000U) != 0) {
            ai->dest_pos = ai->target->pos;
            if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) != 0) {
                return 1;
            }
            ai->dest_pos = ai->target->pos;
            GuardAI_SetState(guard, GUARD_STATE_LOOK_AROUND);
        } else if ((rt_flags & 0x6000U) != 0) {
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) == 0) {
                if ((ai->dodge_flag == 0) && (ai->behavior_mode != GUARD_MODE_DEFAULT + 1)) {
                    GuardAI_SetState(guard, GUARD_STATE_GUARD_HOSTAGE);
                }
            }
            return 1;
        } else if (((rt_flags & 0x8000U) != 0) && ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0)) {
            return 1;
        }

        if ((guard->state_flags & 4U) != 0) {
            ai->dest_pos = ai->target->pos;
            if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) != 0) {
                return 1;
            }
        }
    }

    if ((ai->ai_flags & 0x20000000U) != 0) {
        if ((guard->runtime_flags & 0xF004U) != 0) {
            if ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0) {
                GuardAI_EmitSightAlert(guard);
                return 1;
            }
            if ((GuardAI_CheckSightConeAndDist(guard, &ai->target->pos, &unused_yaw, sight_ranges[gGuardAI_UpdateAwareness_State] * 0.75f) & 0xFF) != 0) {
                if ((ai->ai_flags & 0x40000000U) == 0) {
                    GuardAI_StartCombatStance(guard);
                }
                GuardAI_TriggerVoiceAlert(guard);
                if ((Vec3_DistanceXZ(&guard->pos, &ai->home_pos) < 0.75f) && (ai->patrol_points == NULL)) {
                    GuardAI_SetState(guard, GUARD_STATE_STATE_134);
                }
            } else {
                ai->dest_pos = ai->target->pos;
                if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) &&
                    ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                    return 1;
                }
            }
            if ((GuardAI_CheckAndBroadcastAlert(guard) & 0xFF) != 0) {
                return 1;
            }
        }
        if ((TwineRandom_Range(15) == 0) && ((guard->state_flags & 4U) != 0)) {
            ai->dest_pos = ai->target->pos;
            if ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0) {
                GuardAI_EmitSightAlert(guard);
                return 1;
            }
        }
    }

    if ((guard->runtime_flags & 0x1000U) != 0) {
        if ((TwineRandom_Range(15) == 0) && ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            return 1;
        }
        if (((guard->runtime_flags & 0x10000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 6.0f) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            ai->dest_pos = ai->target->pos;
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) &&
                ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                return 1;
            }
        }
        if (((guard->runtime_flags & 0x20000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 3.0f) & 0xFF) != 0)) {
            GuardAI_EmitSoundAlert(guard);
            ai->dest_pos = ai->alert_pos;
            GuardAI_SetState(guard, GUARD_STATE_PEEK_FIRE);
            return 1;
        }
        if ((GuardAI_CheckAndBroadcastAlert(guard) & 0xFF) != 0) {
            return 1;
        }
    }

    if ((guard->runtime_flags & 0x2000U) != 0) {
        if ((TwineRandom_Range(15) == 0) && ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            return 1;
        }
        if (((guard->runtime_flags & 0x10000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 6.0f) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            ai->dest_pos = ai->target->pos;
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) &&
                ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                return 1;
            }
        }
        if (((guard->runtime_flags & 0x20000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 3.0f) & 0xFF) != 0)) {
            GuardAI_EmitSoundAlert(guard);
            ai->dest_pos = ai->alert_pos;
            GuardAI_SetState(guard, GUARD_STATE_PEEK_FIRE);
            return 1;
        }
    }

    if ((guard->runtime_flags & 0xC004U) != 0) {
        if ((TwineRandom_Range(30) == 0) && ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(guard);
            return 1;
        }
        if (((guard->runtime_flags & 0x10000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 6.0f) & 0xFF) != 0)) {
            GuardAI_EmitSoundAlert(guard);
            ai->dest_pos = ai->target->pos;
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &unused_yaw) & 0xFF) == 0) &&
                ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                return 1;
            }
        }
        if (((guard->runtime_flags & 0x20000U) != 0) && ((GuardAI_CanDetectFootsteps(guard, &ai->alert_pos, 3.0f) & 0xFF) != 0)) {
            GuardAI_EmitSoundAlert(guard);
            ai->dest_pos = ai->alert_pos;
            GuardAI_SetState(guard, GUARD_STATE_PEEK_FIRE);
            return 1;
        }
        check_room_sight = 1;
    } else {
        check_room_sight = 1;
    }

    if (check_room_sight && (TwineRandom_Range(30) == 0) && ((guard->state_flags & 4U) != 0) &&
        ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
        GuardAI_EmitSightAlert(guard);
        return 1;
    }

    return 0;
}

void GuardAI_StopVoiceSound(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;

    if (ai->voice_handle != -1) {
        Sfx_StopVoiceAndUnregister(ai->voice_handle);
        ai->voice_handle = -1;
    }
}

void GuardAI_FireWeaponAtTarget(s32 weapon_slot, void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    const Vec3f *zero_vec = Mission_GetZeroVec3f();
    Vec3f hit_pos;
    Vec3f hit_normal;
    Vec3f slide_delta = *zero_vec;
    Vec3f push_delta = *zero_vec;
    Vec3f ray_origin;
    f32 plane_normal[4];
    f32 floor_offset = guard->rig->torso_roll;
    f32 ray_dist;
    f32 vel_y;
    GroundPlaneState *ground_data;
    PlayerActor *active_player;

    plane_normal[0] = 0.0f;
    plane_normal[1] = 1.0f;
    plane_normal[2] = 0.0f;
    plane_normal[3] = 0.0f;
    gGuardAI_FireWeaponAtTarget_Counter += 1;

    ray_origin = guard->pos;
    if ((guard->main_state >= GUARD_STATE_THROW_GRENADE) && (guard->main_state < GUARD_STATE_SNIPER_WATCH)) {
        ray_dist = 42.0f;
        ray_origin.y += 1.0f;
    } else {
        ray_dist = 41.0f;
    }

    vel_y = ai->next_fire_time - 0.32666668f;
    ai->next_fire_time = vel_y;
    guard->pos.y += vel_y * 0.033333335f;

    if ((Collision_RaycastWorldFiltered(Mission_RoomHandleFromS32(weapon_slot), &ray_origin.x, &hit_pos, &hit_normal, floor_offset + ray_dist,
            &slide_delta, &push_delta, plane_normal) & 0xFF) == 0) {
        guard->rig->flags &= 0xFF77;
        hit_pos.x = guard->pos.x;
        hit_pos.y = guard->rig->ground_y;
        hit_pos.z = guard->pos.z;
    }

    ground_data = ai->ground_data;
    if (ground_data != NULL) {
        ground_data->normal[0] = plane_normal[0];
        ground_data->normal[1] = plane_normal[1];
        ground_data->normal[2] = plane_normal[2];
        ground_data->normal[3] = plane_normal[3];
    }

    guard->rig->ground_y = hit_pos.y;
    guard->pos.y += slide_delta.y;
    guard->rig->flags |= 0x80;

    if (guard->pos.y <= (hit_pos.y + floor_offset)) {
        if ((gAi_ApplyCollisionStep_State != 0x19) && (ai->next_fire_time < -12.0f)) {
            guard->alert_timer = -1.0f;
        }
        if ((guard->main_state >= GUARD_STATE_THROW_GRENADE) && (guard->main_state < GUARD_STATE_SNIPER_WATCH)) {
            f32 cur_vel = ai->next_fire_time;
            ai->next_fire_time = (f32)((f64)cur_vel + ((f64)((((hit_pos.y + floor_offset) - guard->pos.y) * 30.0f) - cur_vel) * 0.25));
        } else {
            ai->next_fire_time = 0.0f;
        }
        guard->pos.y = hit_pos.y + floor_offset;
        guard->pos.x += slide_delta.x;
        guard->pos.z += slide_delta.z;
        guard->yaw += push_delta.y;
        guard->rig->flags |= 8;
        active_player = Mission_GetActivePlayerView();
        if (active_player != NULL) {
            guard->rig->anim_bank_id = active_player->bounds->anim_bank_id;
        }
    } else {
        guard->rig->flags &= 0xFFF7;
    }

    if ((gVfx_SpawnDustCloud_Ptr != 0) && (guard->rig->ground_y < hit_normal.y) && (TwineRandom_Range(4) == 0)) {
        Mission_PlayGuardGunshotSfx(&hit_normal);
        Vfx_SpawnBillboard(guard->room, &hit_normal.x, 0, 0, 0.5f, 1.05f, 0x1C, 0x1B, 0x2C, 0x8080, 0x80808008);
        guard->rig->anim_bank_id = 5;
    }

    ai->ai_flags &= ~0x04000000U;
    if (gAi_GrappleTargetActor != 0) {
        ai->ai_flags |= 0x04000000U;
    }
    active_player = Mission_GetActivePlayerView();
    if ((active_player != NULL) && (((active_player->player_flags >> 17) & 2U) != 0)) {
        ai->ai_flags |= 0x04000000U;
    }
}

s32 GuardAI_TraceShotToTarget(s32 flags, void *guard_ptr, s32 *hit_entity, s32 *hit_room, s32 target_pos) {
    MissionActor *guard = guard_ptr;
    MissionActorRig *rig = guard->rig;
    ActorCollisionProfile *profile = rig->profile;
    MissionActor *level_target;
    Vec3f new_pos = guard->pos;
    Vec3f hit_normal;
    f32 guard_y = guard->pos.y;
    void *hit_result_ptr = NULL;
    void *hit_room_ptr = NULL;

    *hit_entity = 0;
    *hit_room = 0;
    rig->flags &= 0xFFCF;

    if ((Collision_SlideActorAgainstWorld(guard, Mission_RoomHandleFromS32(flags), &guard->prev_pos, &new_pos.x, &hit_normal, 0.55f,
            guard_y - ((profile->min_y + profile->max_y) * 0.5f),
            rig->model_inst->eye_pos.y - guard_y, target_pos, hit_entity, &hit_result_ptr, &hit_room_ptr) & 0xFF) != 0) {
        *hit_room = Mission_S32FromPtr(hit_room_ptr);
        guard->rig->flags |= 0x10;
        guard->pos.x = new_pos.x;
        if (new_pos.y < guard->pos.y) {
            guard->pos.y = new_pos.y;
        }
        guard->pos.z = new_pos.z;
    } else {
        *hit_room = Mission_S32FromPtr(hit_room_ptr);
    }

    level_target = Mission_GetLevelTargetActor();
    if (level_target != NULL) {
        Vec3f my_delta;
        Vec3f target_delta;
        Vec3f diff;

        Vec3_Sub(&guard->pos, &guard->prev_pos, &my_delta);
        Vec3_Sub(&level_target->pos, &level_target->prev_pos, &target_delta);
        Vec3_Sub(&my_delta, &target_delta, &diff);
        if (Vec3_Length(&diff) > 2.0f) {
            guard->alert_timer = -1.0f;
        }
    }
    return Mission_S32FromPtr(hit_result_ptr);
}

s32 GuardAI_CheckLineBlocked(s32 flags, void *guard_ptr, s32 *hit_entity, s32 *hit_room, s32 target_pos) {
    MissionActor *guard = guard_ptr;
    MissionActorRig *rig = guard->rig;
    ActorCollisionProfile *profile = rig->profile;
    Vec3f new_pos = guard->pos;
    Vec3f hit_normal;
    f32 guard_y = guard->pos.y;
    void *hit_result_ptr = NULL;
    void *hit_room_ptr = NULL;

    *hit_entity = 0;
    *hit_room = 0;
    rig->flags &= 0xFFCF;

    if ((Collision_MoveActorWithCollision(guard, Mission_RoomHandleFromS32(flags), &guard->prev_pos, &new_pos.x, &hit_normal, 0.55f,
            guard_y - ((profile->min_y + profile->max_y) * 0.5f),
            rig->model_inst->eye_pos.y - guard_y, target_pos, hit_entity, &hit_result_ptr, &hit_room_ptr) & 0xFF) != 0) {
        guard->rig->flags |= 0x10;
        guard->pos = new_pos;
    }
    *hit_room = Mission_S32FromPtr(hit_room_ptr);
    return Mission_S32FromPtr(hit_result_ptr);
}

void GuardAI_PlayStationaryAnim(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    WeaponBehaviorClass weapon_class = (WeaponBehaviorClass)Mission_GetWeaponConfig(guard->rig->weapon_slot)->behavior_class;

    if (weapon_class == WEAPON_CLASS_RIFLE) {
        Anim_StartActorClip(guard, ((ai->ai_flags & 0x40000000U) != 0) ? 0x1FC : 0x1FB);
        ai->anim_substate = GUARD_ALERT_NONE;
    } else if ((weapon_class < WEAPON_CLASS_SNIPER) || (weapon_class == WEAPON_CLASS_SNIPER)) {
        Anim_StartActorClip(guard, 0x1FC);
        ai->anim_substate = GUARD_ALERT_NONE;
    } else {
        ai->anim_substate = GUARD_ALERT_NONE;
    }
}

void *GuardAI_SpawnGuard(f32 *pos, void *rot, void *patrol_path, s32 room, s32 spawn_flags, s32 model_id, s32 head_id, s32 body_id, s32 weapon_id, s32 preset_slot, s32 accuracy_pct, s32 speed_pct, s32 hearing_pct, s32 health, s32 reaction_flags, s32 preset_id) {
    MissionActor *guard;
    GuardAiState *ai;
    Vec3f *rot_vec = rot;
    s32 idle_clip;
    s32 add_floor_snap = 1;
    u32 team_mask = 0x01E00000U;

    if ((Pickup_ResolveMultiplayerItem(model_id, head_id, body_id) & 0xFF) == 0) {
        return NULL;
    }

    guard = Mission_AllocActorTail(0x8C, NULL, NULL);
    if (guard == NULL) {
        return NULL;
    }

    ai = guard->ai;
    if ((preset_id & 0xFF) != 0) {
        ai->ai_flags |= 0x10000000U;
    } else {
        ai->ai_flags &= ~0x10000000U;
    }

    ai->reaction_timer = 0.0f;
    ai->alert_counter = (u8)reaction_flags;
    ai->ai_flags &= ~0xE2000000U;
    guard->kind = ACTOR_KIND_GUARD;
    ai->patrol_loop_flag = (u8)health;
    ai->squad_role = 1;
    ai->damage_zone_count = (s8)(room - 1);
    ai->dodge_flag = (u8)spawn_flags;
    ai->stance_type = (u8)preset_slot;

    ai->buddy_actor = NULL;
    ai->target = NULL;
    ai->patrol_points = patrol_path;
    ai->next_fire_time = 0.0f;
    ai->voice_handle = -1;
    ai->burst_delay = 0;
    ai->burst_remaining = 0;
    ai->hearing_pct = 0;

    {
        s32 mirror_flag = (gAnim_InitActorRig_Buffer[0] == 0) ? -1 : 0;
        Anim_InitActorRig(guard, accuracy_pct, 1, mirror_flag);
    }

    if (guard->rig == NULL) {
        guard->runtime_flags |= 1U;
        return NULL;
    }

    Anim_SetActorAnimProfile(guard, speed_pct);
    Mission_SetActorPlaybackCallback(guard, GuardAI_UpdatePatrolAlert);
    guard->alert_timer = (f32)(Mission_QueryWeaponPrimaryDamage(accuracy_pct) & 0xFFFF);
    guard->state_flags |= 0x2400U;
    ai->behavior_mode = (u8)hearing_pct;
    ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00200000U;
    ai->squad_role = Mission_GetStageAlertFlag(ai->patrol_loop_flag);
    ai->accuracy_pct = 0;
    ai->speed_pct = 0;
    if (gAi_ApplyCollisionStep_State == 0x19) {
        gGuardAI_SpawnGuard_Flag = 1;
    }

    idle_clip = (gGuardAI_SpawnGuard_Flag != 0) ? 0x14D : 0x129;

    switch ((GuardSpawnPreset)weapon_id) {
        case GUARD_PRESET_00:
            if ((ai->patrol_points != NULL) && (ai->damage_zone_count >= 3)) {
                SplineControlPoint *pts = patrol_path;
                s32 rand_wp = TwineRandom_Range(ai->damage_zone_count - 1);
                ai->squad_role = (u8)(rand_wp + 1);
                pos[0] = pts[rand_wp].pos.x;
                pos[1] = pts[rand_wp].pos.y;
                pos[2] = pts[rand_wp].pos.z;
                *rot_vec = pts[rand_wp].rot;
            }
            break;

        case GUARD_PRESET_01:
            ai->ai_flags |= 0x40000000U;
            break;

        case GUARD_PRESET_02:
            ai->squad_role = 0;
            Mission_GetRandomSpawnPos(patrol_path, room & 0xFF, pos, rot);
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_03:
            ai->squad_role = 0;
            ai->ai_flags |= 0x40000000U;
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_04:
            ai->behavior_mode = GUARD_MODE_LOOKOUT_9;
            ai->squad_role = 0;
            Mission_GetRandomSpawnPos(patrol_path, room & 0xFF, pos, rot);
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_05:
            ai->behavior_mode = GUARD_MODE_LOOKOUT_9;
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_06:
            ai->behavior_mode = GUARD_MODE_LOOKOUT_10;
            break;

        case GUARD_PRESET_07:
            ai->behavior_mode = GUARD_MODE_LOOKOUT_5;
            break;

        case GUARD_PRESET_08:
            ai->behavior_mode = GUARD_MODE_LOOKOUT_11;
            break;

        case GUARD_PRESET_09:
            ai->behavior_mode = GUARD_MODE_PATROL_13;
            break;

        case GUARD_PRESET_10:
            ai->behavior_mode = GUARD_MODE_PATROL_15;
            break;

        case GUARD_PRESET_11:
            ai->behavior_mode = 1;
            break;

        case GUARD_PRESET_12:
            ai->behavior_mode = GUARD_MODE_PATROL_16;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_13:
            ai->behavior_mode = GUARD_MODE_HOSTAGE_21;
            break;

        case GUARD_PRESET_14:
            if (ai->stance_type == GUARD_STANCE_COVER_7) {
                ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            } else {
                ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00400000U;
                gGuardAI_SpawnGuard_Counter_1 += 1;
            }
            ai->behavior_mode = GUARD_MODE_HOSTAGE_21;
            break;

        case GUARD_PRESET_15:
            ai->behavior_mode = GUARD_MODE_CIVILIAN_22;
            break;

        case GUARD_PRESET_16:
            gGuardAI_SpawnGuard_Flag = 1;
            ai->behavior_mode = GUARD_MODE_SCRIPTED_19;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00400000U;
            gGuardAI_SpawnGuard_Counter_1 += 1;
            break;

        case GUARD_PRESET_17:
            gGuardAI_SpawnGuard_Flag = 1;
            ai->behavior_mode = GUARD_MODE_SCRIPTED_20;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00400000U;
            gGuardAI_SpawnGuard_Counter_1 += 1;
            break;

        case GUARD_PRESET_18:
            ai->behavior_mode = GUARD_MODE_SCIENTIST_23;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_19:
            ai->behavior_mode = GUARD_MODE_VIP_24;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_20:
            ai->behavior_mode = GUARD_MODE_TECH_25;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_21:
            ai->behavior_mode = GUARD_MODE_GUARD_26;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_22:
            ai->behavior_mode = GUARD_MODE_SNIPER_27;
            break;

        case GUARD_PRESET_23:
            break;

        case GUARD_PRESET_24:
            ai->behavior_mode = GUARD_MODE_PATROL_14;
            break;

        case GUARD_PRESET_25:
            ai->behavior_mode = GUARD_MODE_PATROL_16;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            Mission_GetRandomSpawnPos(patrol_path, room & 0xFF, pos, rot);
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_26:
            ai->behavior_mode = GUARD_MODE_HEAVY_28;
            break;

        case GUARD_PRESET_27:
            idle_clip = 0x14D;
            ai->behavior_mode = GUARD_MODE_RIVAL_30;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00800000U;
            break;

        case GUARD_PRESET_28:
            ai->squad_role = 0;
            if (MissionState_GetObjectiveState(1, 0) == 1) {
                guard->runtime_flags |= 1U;
            }
            ai->behavior_mode = GUARD_MODE_HOSTAGE_21;
            break;

        case GUARD_PRESET_29:
            ai->squad_role = 0;
            if (MissionState_GetObjectiveState(2, 0) == 1) {
                guard->runtime_flags |= 1U;
            }
            ai->behavior_mode = GUARD_MODE_CIVILIAN_22;
            break;

        case GUARD_PRESET_30:
            ai->squad_role = 0;
            if (MissionState_GetObjectiveState(2, 0) == 1) {
                guard->runtime_flags |= 1U;
            }
            ai->behavior_mode = GUARD_MODE_HOSTAGE_21;
            break;

        case GUARD_PRESET_31:
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            gGuardAI_SpawnGuard_Counter_2 += 1;
            ai->behavior_mode = GUARD_MODE_FRIENDLY_31;
            break;

        case GUARD_PRESET_32:
            ai->behavior_mode = GUARD_MODE_ESCAPE_32;
            idle_clip = 0x14D;
            break;

        case GUARD_PRESET_33:
            ai->behavior_mode = GUARD_MODE_ESCORT_33;
            idle_clip = 0x14D;
            break;

        case GUARD_PRESET_34:
            ai->behavior_mode = GUARD_MODE_CHASE_35;
            break;

        case GUARD_PRESET_35:
            ai->behavior_mode = GUARD_MODE_TURRET_36;
            break;

        case GUARD_PRESET_36:
            ai->behavior_mode = GUARD_MODE_COMMANDO_37;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_37:
            ai->behavior_mode = GUARD_MODE_AMBUSH_38;
            break;

        case GUARD_PRESET_38:
            ai->behavior_mode = GUARD_MODE_SPECIAL_39;
            if ((ai->patrol_points != NULL) && (ai->damage_zone_count >= 3)) {
                SplineControlPoint *pts = patrol_path;
                s32 rand_wp = TwineRandom_Range(ai->damage_zone_count - 1);
                ai->squad_role = (u8)(rand_wp + 1);
                pos[0] = pts[rand_wp].pos.x;
                pos[1] = pts[rand_wp].pos.y;
                pos[2] = pts[rand_wp].pos.z;
                *rot_vec = pts[rand_wp].rot;
            }
            break;

        case GUARD_PRESET_39:
            ai->behavior_mode = GUARD_MODE_SPECIAL_40;
            break;

        case GUARD_PRESET_40:
            ai->behavior_mode = GUARD_MODE_SPECIAL_41;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            Mission_GetRandomSpawnPos(patrol_path, room & 0xFF, pos, rot);
            ai->patrol_points = NULL;
            break;

        case GUARD_PRESET_41:
            ai->behavior_mode = GUARD_MODE_VEHICLE_42;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_42:
            ai->behavior_mode = GUARD_MODE_SPECIAL_43;
            break;

        case GUARD_PRESET_43:
            ai->behavior_mode = GUARD_MODE_SPECIAL_45;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_44:
            ai->behavior_mode = GUARD_MODE_SPECIAL_44;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_45:
            ai->behavior_mode = GUARD_MODE_SPECIAL_46;
            break;

        case GUARD_PRESET_46:
            ai->behavior_mode = GUARD_MODE_SPECIAL_47;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_47:
            ai->behavior_mode = GUARD_MODE_SPECIAL_48;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_48:
            ai->behavior_mode = GUARD_MODE_SPECIAL_49;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_49:
            ai->behavior_mode = GUARD_MODE_SPECIAL_50;
            ai->ai_flags = (ai->ai_flags & ~team_mask) | 0x00600000U;
            break;

        case GUARD_PRESET_50:
            ai->squad_role = 0;
            ai->behavior_mode = GUARD_MODE_CIVILIAN_22;
            break;
    }

    guard->pos.x = pos[0];
    guard->pos.y = pos[1];
    guard->pos.z = pos[2];
    guard->prev_pos = guard->pos;

    guard->move_speed = rot_vec->x;
    guard->yaw = rot_vec->y;
    guard->pitch = rot_vec->z;
    guard->scale_z = guard->move_speed;
    guard->health = guard->yaw;
    guard->max_health = guard->pitch;

    ai->home_pos = guard->pos;
    ai->home_yaw = guard->move_speed;
    ai->state_timer = guard->yaw;
    Mission_SetAiPatrolIndexFromFloat(ai, guard->pitch);

    {
        u32 team = ai->ai_flags & team_mask;
        if ((team == 0x00400000U) || (team == 0x00600000U)) {
            guard->spawn_flags |= 0x0005E600U;
        } else {
            guard->spawn_flags |= 0x00020600U;
        }
    }

    ai->ground_data = NULL;
    if (idle_clip == 0x129) {
        guard->alert_type = GUARD_ALERT_PATROL;
        ai->anim_substate = GUARD_ALERT_PATROL;
        Anim_StartActorClip(guard, 0x129);
    } else if (idle_clip == 0x14D) {
        guard->alert_type = GUARD_ALERT_NONE;
        ai->anim_substate = GUARD_ALERT_NONE;
        if (ai->behavior_mode == GUARD_MODE_RIVAL_30) {
            ai->ai_flags &= ~0x40000000U;
        }
        Anim_StartActorClip(guard, idle_clip);
    } else {
        Anim_StartActorClip(guard, idle_clip);
    }

    guard->main_state = GUARD_STATE_IDLE;
    GuardAI_SetState(guard, GUARD_STATE_IDLE);
    ai->hit_count = 0;
    guard->tint_r = 0x80;
    guard->tint_g = 0x80;
    guard->tint_b = 0x80;
    guard->sub_flags = 0xFF;
    guard->is_active = 1;
    ai->target_dist = 0.0f;
    ai->move_timer = 0.0f;
    ai->voice_handle = -1;
    ai->step_dist = 0.0f;
    ai->target_dist = 0.0f;
    ai->move_timer = 0.0f;
    ai->linked_door = NULL;

    if (ai->patrol_loop_flag != 0) {
        GuardAI_SetState(guard, GUARD_STATE_INIT_SPAWN);
        return guard;
    }

    WorldRoom_AssignActorToRoom(Mission_GetDefaultSpawnRoom(), guard, 1);
    GuardAI_SetState(guard, GUARD_STATE_IDLE_GESTURE);

    switch ((GuardBehaviorMode)ai->behavior_mode) {
        case GUARD_MODE_PATROL_15:
            GuardAI_SetState(guard, GUARD_STATE_GUARD_POST);
            break;

        case GUARD_MODE_LOOKOUT_6:
        case GUARD_MODE_LOOKOUT_8:
            Anim_StartActorClip(guard, 0x2C4);
            GuardAI_SetState(guard, GUARD_STATE_WAIT_ALARM);
            add_floor_snap = 0;
            guard->state_flags |= 0x00080000U;
            break;

        case GUARD_MODE_LOOKOUT_7:
            Anim_StartActorClip(guard, 0x2C5);
            GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_41);
            add_floor_snap = 0;
            guard->state_flags |= 0x00080000U;
            break;

        case GUARD_MODE_ALLY_18:
            Anim_StartActorClip(guard, 0x215);
            GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_43);
            add_floor_snap = 0;
            guard->state_flags |= 0x00080000U;
            break;

        case GUARD_MODE_HOSTAGE_21:
            add_floor_snap = 0;
            if (ai->patrol_loop_flag == 0) {
                GuardAI_UpdateAlertTimers(guard);
            }
            break;

        case GUARD_MODE_CIVILIAN_22:
            Anim_StartActorClip(guard, 0x20E);
            GuardAI_SetState(guard, GUARD_STATE_PATROL_ALT_71);
            add_floor_snap = 0;
            break;

        case GUARD_MODE_SCIENTIST_23:
            GuardAI_SetState(guard, GUARD_STATE_STATE_88);
            break;

        case GUARD_MODE_VIP_24:
            GuardAI_SetState(guard, GUARD_STATE_STATE_76);
            break;

        case GUARD_MODE_TECH_25:
            GuardAI_SetState(guard, GUARD_STATE_STATE_89);
            break;

        case GUARD_MODE_GUARD_26:
            GuardAI_SetState(guard, GUARD_STATE_STATE_101);
            break;

        case GUARD_MODE_SNIPER_27:
        case GUARD_MODE_SPECIAL_43:
            GuardAI_EmitSightAlert(guard);
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
            break;

        case GUARD_MODE_HEAVY_28:
            if (MissionState_GetObjectiveState(1, 0) == 2) {
                guard->runtime_flags |= 1U;
            }
            GuardAI_EmitSightAlert(guard);
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
            break;

        case GUARD_MODE_FRIENDLY_31:
            Anim_StartActorClip(guard, 0x1FE);
            GuardAI_SetState(guard, GUARD_STATE_STATE_119);
            break;

        case GUARD_MODE_BOSS_34:
            guard->alert_type = GUARD_ALERT_PRONE;
            ai->anim_substate = GUARD_ALERT_PRONE;
            GuardAI_SetState(guard, GUARD_STATE_DEAD);
            break;

        case GUARD_MODE_COMMANDO_37:
            GuardAI_SetState(guard, GUARD_STATE_STATE_126);
            break;

        case GUARD_MODE_SPECIAL_41:
            GuardAI_SetState(guard, GUARD_STATE_STATE_102);
            break;

        case GUARD_MODE_VEHICLE_42:
            add_floor_snap = 0;
            Anim_StartActorClip(guard, 0x330);
            GuardAI_SetState(guard, GUARD_STATE_STATE_137);
            break;

        default:
            GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            break;
    }

    if (guard->room == NULL) {
        guard->runtime_flags |= 1U;
        return NULL;
    }

    guard->rig->flags &= 0xFFF7;
    if ((add_floor_snap != 0) && (ai->dodge_flag == 0)) {
        GuardAI_SnapToFloor(guard);
    } else {
        guard->rig->ground_y = guard->room->bounds->min_y;
    }
    return guard;
}

s32 GuardAI_CheckSightConeAndDist(void *guard_ptr, void *target_pos_ptr, s32 *yaw_out, f32 max_dist) {
    MissionActor *guard = guard_ptr;
    const Vec3f *target_pos = target_pos_ptr;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_xz;
    s32 angle_diff;
    f32 cone_limit;

    if (max_dist < Vec3_DistanceApprox(&guard->pos, Mission_UnconstVec3f(target_pos))) {
        return 0;
    }

    dx = target_pos->x - guard->pos.x;
    dy = target_pos->y - guard->pos.y;
    dz = target_pos->z - guard->pos.z;
    dist_xz = Vec2_LengthApprox(dx, dz);

    if (gStageMenu_BootConfig == 0) {
        s32 elev_angle = (s32)(Math_Atan2Fast(dy, dist_xz) * 651.8986f);
        if (Math_Fabsf((f32)elev_angle) > 512.0f) {
            return 0;
        }
    }

    *yaw_out = (s32)(Math_Atan2Fast(dx, dz) * 651.8986f);
    angle_diff = Angle_Diff12Bit(*yaw_out, guard->rig->yaw);
    cone_limit = (gStageMenu_BootConfig == 0) ? 910.0f : 682.0f;
    return (Math_Fabsf((f32)angle_diff) <= cone_limit) ? 1 : 0;
}

void GuardAI_ComputeYawToPoint(f32 *origin_actor, void *target_pos_ptr, s32 *yaw_out) {
    MissionActor *origin = Mission_ActorFromFloatPtr(origin_actor);
    const Vec3f *target_pos = target_pos_ptr;
    f32 dx = target_pos->x - origin->pos.x;
    f32 dz = target_pos->z - origin->pos.z;

    *yaw_out = (s32)(Math_Atan2Fast(dx, dz) * 651.8986f);
}

s32 GuardAI_IsWithinLookCone(void *guard_ptr, void *target_pos_ptr, s32 *yaw_out, f32 max_angle) {
    MissionActor *guard = guard_ptr;
    s32 angle_diff;

    GuardAI_ComputeYawToPoint(&guard->move_speed, target_pos_ptr, yaw_out);
    angle_diff = Angle_Diff12Bit(*yaw_out, guard->rig->yaw);
    return (Math_Fabsf((f32)angle_diff) < max_angle) ? 1 : 0;
}

s32 GuardAI_IsFacingPoint(void *guard_ptr, void *target_pos_ptr, s32 *yaw_out) {
    MissionActor *guard = guard_ptr;
    s32 angle_diff;

    GuardAI_ComputeYawToPoint(&guard->move_speed, target_pos_ptr, yaw_out);
    angle_diff = Angle_Diff12Bit(*yaw_out, (s32)guard->yaw);
    return (Math_Fabsf((f32)angle_diff) < 113.0f) ? 1 : 0;
}
