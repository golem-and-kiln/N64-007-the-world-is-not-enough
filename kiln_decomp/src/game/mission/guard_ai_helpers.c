/* Modular unit mission/guard_ai_helpers. */

#include "game_api.h"
#include "mission/mission_and_effects.h"


s32 GuardAI_ProcessPreStateDamageAndAlerts(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    u32 rt_flags;

    gGuardAI_IsTargetInViewAngle_Buffer[0] = 0;
    if ((guard->alert_type == GUARD_ALERT_NONE) && (ai->burst_remaining != -1)) {
        ai->burst_remaining -= 1;
    }

    if ((guard->alert_type == GUARD_ALERT_DEAD) && (ai->anim_substate == GUARD_ALERT_DEAD)) {
        guard->alert_timer -= 1.0f;
    }

    if ((ai->behavior_mode < GUARD_MODE_SNIPER_27) || (ai->behavior_mode >= GUARD_MODE_STEALTH_29)) {
        if (ai->alert_counter != 0) {
            Mission_HandleGuardScriptTrigger(guard, ai->alert_counter);
        }

        if ((room != NULL) && (guard->rig->profile->light_offset.y <= room->room_meta->floor_kill_y)) {
            guard->alert_timer -= 1.0f;
        }

        rt_flags = guard->runtime_flags;
        if ((rt_flags & 0x40U) != 0) {
            s32 trigger_death = 0;
            if ((guard->alert_type == GUARD_ALERT_FLEE) &&
                ((ai->stance_type == GUARD_STANCE_STAND_2) || (ai->stance_type == GUARD_STANCE_CROUCH_3))) {
                guard->alert_timer = -1.0f;
            }
            if (ai->behavior_mode == GUARD_MODE_LOOKOUT_12) {
                trigger_death = 1;
            }
            if (guard->alert_type == GUARD_ALERT_UNUSED_9) {
                GuardAI_BeginDeathSequence(guard);
            }
            if ((guard->alert_type == GUARD_ALERT_STUNNED) || (guard->alert_type == 0xD)) {
                trigger_death = 1;
            }
            Mission_PlayWeaponReloadSfx(&guard->pos, 0, (guard->alert_timer > 0.0f) ? 1 : 0);
            if (trigger_death != 0) {
                GuardAI_TriggerDeathAnim(guard);
            }
        } else if ((rt_flags & 0x80U) != 0) {
            s32 apply_hit = 1;
            if (guard->alert_type == GUARD_ALERT_FLEE) {
                switch ((GuardStanceType)ai->stance_type) {
                    case GUARD_STANCE_STAND_1:
                    case GUARD_STANCE_STAND_2:
                    case GUARD_STANCE_CROUCH_3:
                    case GUARD_STANCE_PRONE_5:
                    case GUARD_STANCE_PRONE_6:
                        apply_hit = 0;
                        break;
                    default:
                        break;
                }
            }
            if (GuardAI_IsBehaviorModeDamageImmune(ai->behavior_mode) != 0) {
                apply_hit = 0;
            }
            if ((apply_hit != 0) &&
                (guard->alert_type != GUARD_ALERT_DEAD) &&
                (guard->alert_type != GUARD_ALERT_UNUSED_9) &&
                (guard->alert_type != GUARD_ALERT_STUNNED)) {
                guard->alert_type = GUARD_ALERT_ALARM;
                if (ai->hit_count == 0) {
                    ai->hit_count = (u8)guard->main_state;
                }
                ai->anim_substate = GUARD_ALERT_ALARM;
                ai->dodge_flag = 0;
                if ((guard->main_state >= GUARD_STATE_PATROL_ALT_72) && (guard->main_state < 0x75)) {
                    Anim_StartActorClip(guard, 0x205);
                    GuardAI_SetState(guard, GUARD_STATE_STATE_114);
                } else {
                    ai->step_dist = 0.0f;
                    Anim_StartActorClip(guard, 0x206);
                    GuardAI_SetState(guard, GUARD_STATE_STATE_113);
                }
            }
        } else if ((rt_flags & 0x100U) != 0) {
            s32 apply_drop = 1;
            if (guard->alert_type == GUARD_ALERT_FLEE) {
                switch ((GuardStanceType)ai->stance_type) {
                    case GUARD_STANCE_STAND_1:
                    case GUARD_STANCE_STAND_2:
                    case GUARD_STANCE_CROUCH_3:
                    case GUARD_STANCE_PRONE_5:
                    case GUARD_STANCE_PRONE_6:
                        apply_drop = 0;
                        break;
                    default:
                        break;
                }
            }
            if (GuardAI_IsBehaviorModeDamageImmune(ai->behavior_mode) != 0) {
                apply_drop = 0;
            }
            if ((apply_drop != 0) && (guard->alert_type != GUARD_ALERT_DEAD)) {
                u16 half_dur = Mission_GetWeaponConfig(ai->hit_weapon_id)->sound_id >> 1;
                ai->burst_remaining = (s16)(TwineRandom_Range(half_dur) + half_dur);
                GuardAI_DropWeaponAndCollapse(guard);
            }
            guard->runtime_flags &= ~2U;
        } else if ((rt_flags & 0x04000000U) != 0) {
            s32 apply_drop = 1;
            if ((guard->alert_type == GUARD_ALERT_FLEE) &&
                ((ai->stance_type == GUARD_STANCE_STAND_2) || (ai->stance_type == GUARD_STANCE_CROUCH_3))) {
                guard->alert_timer = -1.0f;
            }
            if (GuardAI_IsBehaviorModeDamageImmune(ai->behavior_mode) != 0) {
                apply_drop = 0;
            }
            if ((apply_drop != 0) && (guard->alert_type != GUARD_ALERT_DEAD)) {
                u16 half_dur = Mission_GetWeaponConfig(ai->hit_weapon_id)->sound_id >> 1;
                ai->burst_remaining = (s16)(TwineRandom_Range(half_dur) + half_dur);
                GuardAI_DropWeaponAndCollapse(guard);
            }
            guard->runtime_flags &= ~2U;
        } else if (((rt_flags & 0x02000000U) == 0) && ((rt_flags & 2U) != 0)) {
            if ((guard->alert_type == GUARD_ALERT_FLEE) &&
                ((ai->stance_type == GUARD_STANCE_STAND_2) || (ai->stance_type == GUARD_STANCE_CROUCH_3))) {
                guard->alert_timer = -1.0f;
            }
            Mission_PlayWeaponDryFireSfx(&guard->pos, 0, (guard->alert_timer > 0.0f) ? 1 : 0);
        }

        if (!((guard->alert_type == GUARD_ALERT_DEAD) && (ai->anim_substate == GUARD_ALERT_DEAD))) {
            if (guard->alert_timer > 0.0f) {
                if ((guard->runtime_flags & 0x40000022U) != 0) {
                    u32 team;
                    f32 dmg;
                    if (ai->behavior_mode == GUARD_MODE_LOOKOUT_12) {
                        guard->alert_timer = -1.0f;
                    }
                    team = ai->ai_flags & 0x001E0000U;
                    if (((team == 0x00140000U) || (team == 0x00120000U)) &&
                        (guard->alert_type == GUARD_ALERT_PATROL) &&
                        (guard->rig->weapon_slot != 0)) {
                        Weapon_SpawnDroppedFromActor(guard, 0, guard->rig->weapon_slot);
                        Anim_SetActorAnimProfile(guard, 0);
                    }
                    if ((guard->runtime_flags & 0x40000020U) != 0) {
                        dmg = ai->reaction_timer;
                        ai->reaction_timer = 0.0f;
                    } else {
                        const u16 *zone_mults = Mission_GetDamageZoneMultipliers();
                        f32 mult = (f32)zone_mults[(ai->ai_flags & 0x1EU) >> 1];
                        u8 diff;
                        dmg = ai->reaction_timer * mult;
                        if (gMath_DemoMode[0] == 2) {
                            dmg = dmg + dmg;
                        }
                        ai->reaction_timer = 0.0f;
                        diff = gOvl_Difficulty[0];
                        if (diff == 1) {
                            dmg *= 0.879999995f;
                        } else if (diff == 2) {
                            dmg *= 0.75f;
                        }
                    }
                    guard->alert_timer -= dmg;
                    Mission_PlayPlayerHurtSfx(guard, 0, (guard->alert_timer > 0.0f) ? 1 : 0);
                } else if ((guard->runtime_flags & 4U) != 0) {
                    GuardAI_HandleHearAlert(guard);
                }
            }

            if (guard->alert_timer <= 0.0f) {
                s32 used_indexed_death = 0;
                u32 notify_flags;

                if ((guard->kind == ACTOR_KIND_GUARD) &&
                    ((ai->special_flags & 0x1000U) != 0) &&
                    ((ai->ai_flags & 0x01E00000U) == 0x00200000U) &&
                    ((guard->runtime_flags & 0x40U) == 0)) {
                    gSaveData_ResetPlayerProfile_Counter += 1;
                }

                guard->spawn_flags &= ~0x200U;
                notify_flags = ((ai->ai_flags & 0x001E0000U) == 0x001C0000U) ? 0x00800000U : 0x00020000U;
                Mission_NotifyRoomRadius(room, 2, (s32)notify_flags, &guard->pos, 0.0f, 1);
                GuardAI_StopVoiceSound(guard);
                guard->alert_timer = 0.0f;
                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;

                if ((ai->dodge_flag != 0) && (Vec3_DistanceXZ(&guard->pos, &ai->home_pos) < 0.5f)) {
                    if (Anim_StartIndexedClip(guard, ai->dodge_flag, &ai->home_yaw) != 0) {
                        guard->kind = ACTOR_KIND_DEAD_GUARD;
                        guard->alert_type = GUARD_ALERT_DEAD;
                        ai->anim_substate = GUARD_ALERT_DEAD;
                        guard->pos = ai->home_pos;
                        GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_22);
                        used_indexed_death = 1;
                    }
                }

                if (used_indexed_death == 0) {
                    if ((guard->runtime_flags & 0x40U) != 0) {
                        GuardAI_TriggerDeathAnim(guard);
                    } else {
                        GuardAI_EvaluateHitReaction(guard);
                    }
                }
            } else if ((guard->runtime_flags & 2U) != 0) {
                switch ((GuardBehaviorMode)ai->behavior_mode) {
                    case GUARD_MODE_LOOKOUT_4:
                    case GUARD_MODE_LOOKOUT_6:
                    case GUARD_MODE_LOOKOUT_7:
                    case GUARD_MODE_LOOKOUT_8:
                    case GUARD_MODE_ALLY_18:
                    case GUARD_MODE_CIVILIAN_22:
                    case GUARD_MODE_SPECIAL_43:
                        guard->alert_timer = -1.0f;
                        break;
                    default:
                        GuardAI_UpdateIdleReaction(guard);
                        break;
                }
            }
        }

        if ((ai->behavior_mode == GUARD_MODE_RIVAL_30) &&
            (ai->target != NULL) &&
            ((ai->ai_flags & 0x40000000U) != 0)) {
            if (gGuardAI_ResetGlobalState_Value <= (f32)ai->burst_remaining) {
                GuardAI_SelectCombatTarget(guard);
            } else {
                ai->burst_remaining += 1;
            }
        }

        if (guard->alert_type != GUARD_ALERT_DEAD) {
            MissionActor *player = Mission_GetPlayerActor();
            if (ai->behavior_mode == GUARD_MODE_LOOKOUT_10) {
                MissionRoomNode *g_room = guard->room;
                MissionRoomNode *p_room = player->room;
                if ((g_room != NULL) && (p_room != NULL) &&
                    (((g_room->bounds->room_id_packed >> 4) & 0xFFFFU) <
                     ((p_room->bounds->room_id_packed >> 4) & 0xFFFFU))) {
                    Ovl12_Mission_InitChaseVehicle(guard);
                }
            }
            if (ai->behavior_mode == GUARD_MODE_LOOKOUT_11) {
                MissionRoomNode *g_room = guard->room;
                MissionRoomNode *p_room = player->room;
                if ((g_room != NULL) && (p_room != NULL) &&
                    (((g_room->bounds->room_id_packed >> 4) & 0xFFFFU) <
                     ((p_room->bounds->room_id_packed >> 4) & 0xFFFFU))) {
                    Ovl12_Mission_DestroyChaseVehicle(guard);
                }
            }
        }
    }

    if ((ai->alert_counter != 0) && ((Mission_DispatchGuardLevelEvent(guard, ai->alert_counter) & 0xFF) != 0)) {
        *advance_flag_out = 1;
        return 1;
    }
    return 0;
}

s32 GuardAI_StepInitSpawn(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    SplineControlPoint *pts = ai->patrol_points;

    if (guard->room == NULL) {
        WorldRoom_AssignActorToRoom(Mission_GetDefaultSpawnRoom(), guard, 1);
        if (guard->room == NULL) {
            guard->runtime_flags |= 1U;
            return 1;
        }
    } else {
        s32 snap_floor = 1;
        if ((ai->behavior_mode == GUARD_MODE_HOSTAGE_21) ||
            (ai->behavior_mode == GUARD_MODE_CIVILIAN_22) ||
            (ai->behavior_mode == GUARD_MODE_BOSS_34)) {
            snap_floor = 0;
        }
        guard->rig->flags &= 0xFFF7;
        if ((snap_floor != 0) && (ai->dodge_flag == 0)) {
            GuardAI_SnapToFloor(guard);
        } else {
            guard->rig->ground_y = guard->room->bounds->min_y;
        }
        ai->home_pos = guard->pos;
        ai->home_yaw = guard->move_speed;
        ai->state_timer = guard->yaw;
        Mission_SetAiPatrolIndexFromFloat(ai, guard->pitch);
    }

    if (pts != NULL) {
        ai->dest_pos = pts[(s8)ai->weapon_override].pos;
        ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);

        switch ((GuardBehaviorMode)ai->behavior_mode) {
            case GUARD_MODE_PATROL_13:
            case GUARD_MODE_PATROL_14:
                GuardAI_EmitSightAlert(guard);
                Mission_NotifyRoomRadius(room, 2, 0x20000, &guard->pos, 0.0f, 1);
                GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_PATROL_16:
                ai->behavior_mode = GUARD_MODE_PATROL_17;
                GuardAI_SetState(guard, GUARD_STATE_COMBAT_AIM_WAIT);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_HOSTAGE_21:
                GuardAI_UpdateAlertTimers(guard);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SNIPER_27:
            case GUARD_MODE_SPECIAL_43:
                GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_64);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_HEAVY_28:
                if (MissionState_GetObjectiveState(1, 0) == 2) {
                    guard->runtime_flags |= 1U;
                }
                GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_64);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_FRIENDLY_31:
                GuardAI_SetState(guard, GUARD_STATE_STATE_119);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_BOSS_34:
                GuardAI_SetState(guard, GUARD_STATE_DEAD);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_AMBUSH_38:
                GuardAI_SetState(guard, GUARD_STATE_VEHICLE_MOUNT);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SPECIAL_45:
                GuardAI_SetState(guard, GUARD_STATE_STATE_138);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SPECIAL_49:
                GuardAI_SetState(guard, GUARD_STATE_STATE_151);
                *advance_flag_out = 1;
                return 2;

            default:
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
                *advance_flag_out = 1;
                return 2;
        }
    } else {
        switch ((GuardBehaviorMode)ai->behavior_mode) {
            case GUARD_MODE_HOSTAGE_21:
                GuardAI_UpdateAlertTimers(guard);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_CIVILIAN_22:
                Anim_StartActorClip(guard, 0x20E);
                GuardAI_SetState(guard, GUARD_STATE_PATROL_ALT_71);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_FRIENDLY_31:
                Anim_StartActorClip(guard, 0x1FE);
                GuardAI_SetState(guard, GUARD_STATE_STATE_119);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_ESCAPE_32:
                GuardAI_SetState(guard, GUARD_STATE_STATE_120);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_ESCORT_33:
                GuardAI_SetState(guard, GUARD_STATE_STATE_121);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_BOSS_34:
                GuardAI_SetState(guard, GUARD_STATE_DEAD);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_TURRET_36:
                GuardAI_SetState(guard, GUARD_STATE_STATE_124);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SPECIAL_50:
                GuardAI_SetState(guard, GUARD_STATE_STATE_155);
                *advance_flag_out = 1;
                return 2;

            default:
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
                *advance_flag_out = 1;
                return 2;
        }
    }
}

s32 GuardAI_StepWatchOrPatrol(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    s32 seen = 0;

    if ((ai->behavior_mode != GUARD_MODE_SENTRY_2) && (ai->behavior_mode != GUARD_MODE_PATROL_15)) {
        seen = GuardAI_UpdateAwareness(guard);
    }

    switch ((GuardBehaviorMode)ai->behavior_mode) {
        case GUARD_MODE_PATROL_13:
        case GUARD_MODE_PATROL_14:
        case GUARD_MODE_AMBUSH_38:
            if ((seen & 0xFF) != 0) {
                if (((ai->ai_flags & 0x40000000U) != 0) && (ai->patrol_points != NULL)) {
                    ai->dest_pos = ai->patrol_points[(s8)ai->weapon_override].pos;
                    ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                    GuardAI_EmitSightAlert(guard);
                    Mission_NotifyRoomRadius(room, 2, 0x20000, &guard->pos, 0.0f, 1);
                    GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
                }
                *advance_flag_out = 1;
                return 2;
            }
            break;

        case GUARD_MODE_SCRIPTED_19:
        case GUARD_MODE_SCRIPTED_20:
            if ((seen & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((guard->state_flags & 4U) != 0) {
                MissionActor *player = Mission_GetPlayerActor();
                if (guard->main_state == GUARD_STATE_STAND_WATCH) {
                    GuardAI_TryIdleGesture(guard);
                }
                if ((ai->target == NULL) && (guard->room == player->room)) {
                    GuardAI_IsTargetInViewAngle(guard, player, NULL);
                }
            }
            break;

        default:
            if ((seen & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->patrol_points == NULL) {
                if (((guard->state_flags & 4U) != 0) && (guard->main_state == GUARD_STATE_STAND_WATCH)) {
                    GuardAI_TryIdleGesture(guard);
                }
            } else {
                ai->dest_pos = ai->patrol_points[(s8)ai->weapon_override].pos;
                ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                GuardAI_SetState(guard, GUARD_STATE_PRESS_ALARM);
            }
            break;
    }

    {
        s16 cur_state = guard->main_state;
        if ((cur_state != GUARD_STATE_STAND_READY) && (cur_state != GUARD_STATE_STATE_129)) {
            if ((guard->state_flags & 4U) != 0) {
                if ((ai->patrol_points == NULL) ||
                    (ai->behavior_mode == GUARD_MODE_PATROL_13) ||
                    (ai->behavior_mode == GUARD_MODE_AMBUSH_38) ||
                    (ai->behavior_mode == GUARD_MODE_PATROL_14)) {
                    GuardAI_TryIdleGesture(guard);
                    cur_state = guard->main_state;
                }
            }
            if (cur_state == GUARD_STATE_STAND_WATCH) {
                if (guard->alert_type != GUARD_ALERT_PATROL) {
                    GuardAI_StartAlertPursuit(guard);
                } else {
                    GuardAI_StartCombatStance(guard);
                }
            }
        }
    }

    *advance_flag_out = 1;
    return 2;
}

s32 GuardAI_StepPeekFire(MissionActor *guard, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    MissionActor *target;
    s32 turn_yaw;
    s32 choice;

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_SEARCH:
        case GUARD_ALERT_SUSPICIOUS:
            ai->anim_substate = 0;
            Anim_StartActorClip(guard, 0x25);
            GuardAI_SetState(guard, GUARD_STATE_HOLD_COVER);
            *advance_flag_out = 1;
            return 2;

        case GUARD_ALERT_CROUCH:
        case GUARD_ALERT_PRONE:
            ai->anim_substate = 0;
            Anim_StartActorClip(guard, 0x66);
            GuardAI_SetState(guard, GUARD_STATE_HOLD_COVER);
            *advance_flag_out = 1;
            return 2;

        default:
            break;
    }

    GuardAI_IsTargetInViewAngle(guard, NULL, &ai->dest_pos);
    target = GuardAI_SelectCombatTarget(guard);
    ai->target = target;
    if (target != NULL) {
        ai->dest_pos = target->pos;
    }

    if ((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &turn_yaw) & 0xFF) == 0) {
        GuardAI_TurnTowardYaw(guard, turn_yaw, 0.200000003f);
        Anim_StartActorClip(guard, 0x15F);
        guard->alert_type = GUARD_ALERT_COMBAT;
        ai->anim_substate = GUARD_ALERT_COMBAT;
        guard->rig->torso_yaw = 0.0239266716f;
        guard->pos.x += guard->rig->torso_yaw * Math_CosBinaryAngle(guard->yaw);
        guard->pos.z += guard->rig->torso_yaw * Math_SinBinaryAngle(guard->yaw);
        *advance_flag_out = 1;
        return 2;
    }

    if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) != 0) {
        *advance_flag_out = 1;
        return 2;
    }

    choice = TwineRandom_Range(2);
    if (choice == 0) {
        s32 clip_id = -1;
        switch ((GuardAlertType)guard->alert_type) {
            case GUARD_ALERT_NONE:
            case GUARD_ALERT_COMBAT:
                clip_id = (guard->rig->weapon_slot != 0) ? 0x2ED : 0x2E9;
                break;

            case GUARD_ALERT_PATROL:
                clip_id = TwineRandom_Range(2) + 0x1DE;
                break;

            default:
                break;
        }
        if (clip_id == -1) {
            GuardAI_StartAlertPursuit(guard);
            *advance_flag_out = 1;
            return 2;
        }
        Anim_StartActorClip(guard, clip_id);
        GuardAI_SetState(guard, GUARD_STATE_RELOAD);
        *advance_flag_out = 1;
        return 2;
    } else if (choice == 1) {
        const WeaponConfig *wcfg = Mission_GetWeaponConfig(guard->rig->weapon_slot);
        switch ((GuardAlertType)guard->alert_type) {
            case GUARD_ALERT_NONE:
            case GUARD_ALERT_PATROL:
            case GUARD_ALERT_COMBAT:
                Anim_StartActorClip(guard, 0x110);
                Mission_PlaySfxAtPos(wcfg->draw_sfx_id, &guard->pos);
                break;

            case GUARD_ALERT_SEARCH:
                Anim_StartActorClip(guard, 0x115);
                Mission_PlaySfxAtPos(wcfg->draw_sfx_id, &guard->pos);
                break;

            case GUARD_ALERT_PRONE:
                Anim_StartActorClip(guard, 0x11A);
                Mission_PlaySfxAtPos(wcfg->draw_sfx_id, &guard->pos);
                break;

            default:
                break;
        }
        GuardAI_SetState(guard, GUARD_STATE_RELOAD);
        *advance_flag_out = 1;
        return 2;
    }

    *advance_flag_out = 1;
    return 2;
}

s32 GuardAI_StepPressAlarm(MissionActor *guard, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    SplineControlPoint *pts = ai->patrol_points;

    if (pts != NULL) {
        Mission_FindNearestActorInRoom(guard->room, 0x100800, &guard->pos, 1.5f);
        gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
        if (ai->target_dist > 0.0f) {
            if ((guard->runtime_flags & 0x01000000U) != 0) {
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                }
            } else {
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->target_dist, AIM_STEP_SNIPER);
            }
        } else {
            s32 load_wp = 1;
            ai->weapon_override = (s8)((u8)ai->weapon_override + 1);
            if (ai->damage_zone_count < ai->weapon_override) {
                if (ai->behavior_mode == GUARD_MODE_SPECIAL_46) {
                    ai->behavior_mode = GUARD_MODE_DEFAULT;
                    GuardAI_SetState(guard, GUARD_STATE_STATE_171);
                    load_wp = 0;
                } else if (ai->behavior_mode == GUARD_MODE_SPECIAL_40) {
                    ai->behavior_mode = GUARD_MODE_DEFAULT;
                    GuardAI_SetState(guard, GUARD_STATE_STATE_171);
                    load_wp = 0;
                } else if (ai->behavior_mode == GUARD_MODE_SPECIAL_47) {
                    ai->behavior_mode = GUARD_MODE_PATROL_16;
                    GuardAI_SetState(guard, GUARD_STATE_STATE_171);
                    load_wp = 0;
                } else {
                    ai->weapon_override = 0;
                }
            }
            if (load_wp != 0) {
                ai->dest_pos = pts[(s8)ai->weapon_override].pos;
                ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
            }
        }
    }

    if ((GuardAI_UpdateAwareness(guard) & 0xFF) == 0) {
        if (TwineRandom_Range(0x384) == 0) {
            guard->alert_type = GUARD_ALERT_PATROL;
            if ((GuardAI_PlayIdleGestureImpl(guard) & 0xFF) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_RUN_TO_ALARM);
            }
        }
        *advance_flag_out = 1;
        return 2;
    }

    if ((ai->ai_flags & 0x40000000U) != 0) {
        ai->patrol_points = NULL;
    }
    *advance_flag_out = 1;
    return 2;
}

s32 GuardAI_StepGuardHostage(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    RoomPortalNode *best_portal = NULL;
    RoomPortalNode *portal;
    MissionRoomNode *target_room;

    ai->linked_door = NULL;
    if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
        *advance_flag_out = 1;
        return 2;
    }

    target_room = ai->target->room;
    portal = (guard->room != NULL && guard->room->room_meta != NULL) ? guard->room->room_meta->portals_head : NULL;
    while (portal != NULL) {
        MissionRoomNode *portal_room = portal->target_room;
        if ((portal_room == target_room) && ((portal->portal_flags & 0x2000U) != 0) &&
            ((GuardAI_HasRoomAlertActive(portal) & 0xFF) != 0)) {
            MissionActor *door_actor = portal->door_actor;
            ActorRenderBounds *bounds = Mission_GetPropBounds(door_actor);
            if ((bounds->min_y < guard->pos.y) && (guard->pos.y < bounds->max_y) &&
                (Math_Fabsf(door_actor->pitch - guard->pos.y) < door_actor->scale_z)) {
                best_portal = portal;
                break;
            }
        } else if (((portal->portal_flags & 0x2000U) != 0) &&
                   ((GuardAI_HasRoomAlertActive(portal) & 0xFF) != 0)) {
            MissionActor *door_actor = portal->door_actor;
            ActorRenderBounds *bounds = Mission_GetPropBounds(door_actor);
            if ((bounds->min_y < guard->pos.y) && (guard->pos.y < bounds->max_y) &&
                (Math_Fabsf(door_actor->pitch - guard->pos.y) < door_actor->scale_z)) {
                RoomPortalNode *sub = portal_room->room_meta->portals_head;
                while (sub != NULL) {
                    if ((sub->target_room == target_room) &&
                        ((sub->portal_flags & 0x2000U) != 0) &&
                        ((GuardAI_HasRoomAlertActive(sub) & 0xFF) != 0)) {
                        MissionActor *sub_door = sub->door_actor;
                        ActorRenderBounds *sub_bounds = Mission_GetPropBounds(sub_door);
                        if ((sub_bounds->min_y < guard->pos.y) && (guard->pos.y < sub_bounds->max_y) &&
                            (Math_Fabsf(sub_door->pitch - guard->pos.y) < sub_door->scale_z)) {
                            best_portal = portal;
                        }
                    }
                    sub = sub->next;
                }
            }
        }
        portal = portal->next;
    }

    if (best_portal != NULL) {
        if ((u32)GuardAI_FindRoomObstacle(1, ai->target) < 4U) {
            MissionActor *door = best_portal->door_actor;
            Vec3f dir;
            f32 floor_dist;

            ai->waypoint_pos.x = door->yaw;
            ai->waypoint_pos.y = door->pitch;
            ai->waypoint_pos.z = door->roll;
            ai->dest_pos = ai->waypoint_pos;

            ai->dest_pos.x += best_portal->portal_normal.x * 1.375f;
            ai->dest_pos.y += best_portal->portal_normal.y * 1.375f;
            ai->dest_pos.z += best_portal->portal_normal.z * 1.375f;
            ai->waypoint_pos.x -= best_portal->portal_normal.x * 1.375f;
            ai->waypoint_pos.y -= best_portal->portal_normal.y * 1.375f;
            ai->waypoint_pos.z -= best_portal->portal_normal.z * 1.375f;

            dir.x = ai->waypoint_pos.x - guard->pos.x;
            dir.y = ai->waypoint_pos.y - guard->pos.y;
            dir.z = ai->waypoint_pos.z - guard->pos.z;
            floor_dist = Vec3_Normalize(&dir, &dir);

            if ((Collision_FindFloorBelowPoint(room, &guard->pos.x, &dir, floor_dist) & 0xFF) != 0) {
                if ((GuardAI_SteerAlongPath(guard, &ai->dest_pos.x, 6, 11) & 0xFF) != 0) {
                    *advance_flag_out = 1;
                    return 2;
                }
                ai->linked_door = best_portal->gate_actor;
                ai->step_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                GuardAI_SetState(guard, GUARD_STATE_SURRENDER);
                *advance_flag_out = 1;
                return 2;
            }

            ai->dest_pos = ai->waypoint_pos;
            ai->step_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->waypoint_pos);
            GuardAI_SetState(guard, GUARD_STATE_RETREAT);
            *advance_flag_out = 1;
            return 2;
        }
        GuardAI_UpdateEvasiveMove(guard);
        GuardAI_SetState(guard, GUARD_STATE_CHASE_VEHICLE);
        return 0;
    }

    if ((GuardAI_CanAcquireTarget(guard) & 0xFF) == 0) {
        *advance_flag_out = 1;
        return 2;
    }
    ai->dest_pos = ai->target->pos;
    Anim_StartActorClip(guard, 0x14D);
    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
    *advance_flag_out = 1;
    return 2;
}

s32 GuardAI_StepCoverSelect(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    MissionActor *best_prop = NULL;
    f32 best_dist = 65536.0f;
    MissionActor *cur;

    if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
        *advance_flag_out = 1;
        return 2;
    }

    cur = room->props_head;
    while (cur != NULL) {
        if (((cur->spawn_flags >> 17) & 2U) != 0) {
            ActorRenderBounds *bounds = Mission_GetPropBounds(cur);
            f32 half_z = bounds->max_z - bounds->min_z;
            Vec3f test_pos = cur->pos;
            f32 angle = cur->prev_pos.y;
            s32 eligible = 0;

            test_pos.y += half_z;
            test_pos.x -= half_z * Math_CosRadians(angle);
            test_pos.z -= half_z * Math_SinRadians(angle);

            if (guard->pos.y < ai->dest_pos.y) {
                if (cur->pos.y < guard->pos.y) {
                    eligible = 1;
                }
            } else {
                if ((f64)test_pos.y < ((f64)guard->pos.y + 1.0)) {
                    eligible = 1;
                }
            }

            if (eligible != 0) {
                f32 dist = Vec3_DistanceXZApprox(&guard->pos, &test_pos);
                if (dist < best_dist) {
                    best_dist = dist;
                    best_prop = cur;
                }
            }
        }
        cur = cur->room_prop_next;
    }

    if (best_prop == NULL) {
        ai->dest_pos = ai->target->pos;
        if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) != 0) {
            *advance_flag_out = 1;
            return 2;
        }
        ai->dest_pos = ai->target->pos;
        if ((GuardAI_CanAcquireTarget(guard) & 0xFF) == 0) {
            *advance_flag_out = 1;
            return 2;
        }
        Anim_StartActorClip(guard, 0x14D);
        GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
        *advance_flag_out = 1;
        return 2;
    }

    {
        ActorRenderBounds *bounds = Mission_GetPropBounds(best_prop);
        f32 half_z = bounds->max_z - bounds->min_z;
        Vec3f pt_a = best_prop->pos;
        Vec3f pt_b = best_prop->pos;
        f32 angle = best_prop->prev_pos.y;
        f32 c = Math_CosRadians(angle);
        f32 s = Math_SinRadians(angle);
        f32 dist_b;

        pt_b.y += half_z;
        pt_a.x += c * 0.5f;
        pt_a.z += s * 0.5f;
        dist_b = half_z + 0.5f;
        pt_b.x -= dist_b * Math_CosRadians(angle);
        pt_b.z -= dist_b * Math_SinRadians(angle);

        if (guard->pos.y < ai->dest_pos.y) {
            ai->dest_pos = pt_a;
            ai->waypoint_pos = pt_b;
        } else {
            ai->dest_pos = pt_b;
            ai->waypoint_pos = pt_a;
        }

        ai->step_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
        ai->target_dist = Vec3_DistanceXZApprox(&ai->dest_pos, &ai->waypoint_pos);
        if ((GuardAI_SteerAlongPath(guard, &ai->dest_pos.x, 6, 11) & 0xFF) == 0) {
            GuardAI_SetState(guard, GUARD_STATE_LOOK_AROUND + 0x2A); /* GUARD_STATE_WALK_AIM (47) */
        }
    }

    *advance_flag_out = 1;
    return 2;
}

s32 GuardAI_StepCombatAimHold(MissionActor *guard, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    s32 aim_step = AIM_STEP_HEAVY;

    if (guard->main_state == GUARD_STATE_ALLY_FOLLOW) {
        if ((GuardAI_VerifyAndPursueTarget(guard, 0) & 0xFF) != 0) {
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
        } else if ((GuardAI_UpdateWeaponBurst(guard, &ai->target->pos) & 0xFF) == 0) {
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
        }
    }

    Mission_FindNearestActorInRoom(guard->room, 0x100800, &guard->pos, 3.5f);
    if ((guard->main_state == GUARD_STATE_ALLY_WAIT) ||
        (guard->main_state >= GUARD_STATE_VEHICLE_MOUNT) ||
        ((guard->main_state != GUARD_STATE_COMBAT_HOLD) && (guard->main_state != GUARD_STATE_COMBAT_AIM_WAIT))) {
        if (TwineRandom_Range(0xF) == 0) {
            MissionActor *target = GuardAI_SelectCombatTarget(guard);
            ai->target = target;
            if ((GuardAI_HasLineOfSightToActor(guard, target) & 0xFF) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_ALLY_FOLLOW);
            }
        }
    } else if (guard->main_state == GUARD_STATE_COMBAT_AIM_WAIT) {
        aim_step = AIM_STEP_SPRAY;
        if (((guard->state_flags & 4U) != 0) && (TwineRandom_Range(0x96) == 0)) {
            Sfx_PlayGuardSpotPlayerLine(&guard->pos, guard);
        }
    }

    if ((ai->target != NULL) && (Vec3_DistanceXZApprox(&guard->pos, &ai->target->pos) < 4.0f)) {
        switch ((GuardBehaviorMode)ai->behavior_mode) {
            case GUARD_MODE_PATROL_14:
                ai->patrol_points = NULL;
                ai->behavior_mode = GUARD_MODE_LOOKOUT_9;
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
                break;

            case GUARD_MODE_PATROL_16:
            case GUARD_MODE_PATROL_17:
            case GUARD_MODE_SCRIPTED_19:
            case GUARD_MODE_SCRIPTED_20:
            case GUARD_MODE_SNIPER_27:
            case GUARD_MODE_HEAVY_28:
            case GUARD_MODE_SPECIAL_43:
                break;

            default:
                ai->patrol_points = NULL;
                ai->behavior_mode = GUARD_MODE_DEFAULT;
                ai->dest_pos = ai->target->pos;
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                }
                break;
        }
    }

    if (ai->patrol_points == NULL) {
        *advance_flag_out = 1;
        return 2;
    }

    if (ai->target_dist > 0.0f) {
        GuardAI_AimAtTarget(guard, &ai->waypoint_pos, &ai->target_dist, aim_step);
        *advance_flag_out = 1;
        return 2;
    }

    ai->weapon_override = (s8)((u8)ai->weapon_override + 1);
    if (ai->damage_zone_count < ai->weapon_override) {
        ai->patrol_points = NULL;
        switch ((GuardBehaviorMode)ai->behavior_mode) {
            case GUARD_MODE_PATROL_14:
                Entity_TriggerNearbyZones(guard);
                ai->behavior_mode = GUARD_MODE_LOOKOUT_9;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_PATROL_16:
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_PATROL_17:
                Anim_StartActorClip(guard, 0x2D9);
                GuardAI_SetState(guard, GUARD_STATE_PATROL_WAIT);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SCRIPTED_19:
                ai->behavior_mode = GUARD_MODE_SCRIPTED_20;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;

            case GUARD_MODE_SNIPER_27:
            case GUARD_MODE_HEAVY_28:
            case GUARD_MODE_SPECIAL_43:
                guard->runtime_flags |= 1U;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;

            default:
                Entity_TriggerNearbyZones(guard);
                ai->behavior_mode = GUARD_MODE_DEFAULT;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;
        }
    }

    ai->waypoint_pos = ai->patrol_points[(s8)ai->weapon_override].pos;
    ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->waypoint_pos);
    GuardAI_AimAtTarget(guard, &ai->waypoint_pos, &ai->target_dist, aim_step);
    *advance_flag_out = 1;
    return 2;
}
