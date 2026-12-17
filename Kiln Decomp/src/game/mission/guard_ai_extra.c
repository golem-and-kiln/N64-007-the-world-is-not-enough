/* Modular unit mission/guard_ai_extra. */

#include "game_api.h"
#include "mission/mission_and_effects.h"


s32 GuardAI_StepTurretOrReaction(MissionActor *guard, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    MissionActor *player = Mission_GetPlayerActor();

    switch ((GuardMainState)guard->main_state) {
        case GUARD_STATE_ALARM_CHECK:
            ai->dest_pos = player->pos;
            Turret_TrackPlayer(guard);
            GuardAI_IsTargetInViewAngle(guard, player, NULL);
            if (ai->stance_type != GUARD_STANCE_NONE) {
                Mission_ShowGuardObjectiveStatus(guard, ai->stance_type);
                Anim_StartActorClip(guard, 0x2F0);
                ai->stance_type = GUARD_STANCE_NONE;
                *advance_flag_out = 1;
                return 2;
            }
            if ((guard->runtime_flags & 0x10000000U) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->patrol_points == NULL) {
                ai->behavior_mode = GUARD_MODE_SCRIPTED_20;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;
            }
            ai->waypoint_pos = ai->patrol_points[(s8)ai->weapon_override].pos;
            ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->waypoint_pos);
            if ((Light_CollectAffectingLights(&guard->pos, &ai->waypoint_pos, guard->room, &ai->dest_pos, 0, 0, 0, 1, 0) & 0xFF) == 0) {
                ai->patrol_points = NULL;
                ai->behavior_mode = GUARD_MODE_SCRIPTED_20;
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_EmitSightAlert(guard);
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_PATROL_ALT_71:
            ai->ai_flags |= 0x40000000U;
            ai->next_fire_time = 0.0f;
            ai->step_dist = (f32)(u32)TwineRandom_Range(3);
            GuardAI_SnapToFloor(guard);
            GuardAI_SetState(guard, GUARD_STATE_STATE_128);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_PATROL_ALT_74:
            if ((GuardAI_UpdateWeaponBurst(guard, &player->pos) & 0xFF) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_STATE_128);
            }
            /* fall through */
        case GUARD_STATE_PATROL_ALT_72:
        case GUARD_STATE_PATROL_ALT_73:
        case GUARD_STATE_STATE_128:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            GuardAI_TurnTowardPoint(guard, &player->pos, 0.100000001f);
            if (guard->main_state == GUARD_STATE_PATROL_ALT_73) {
                ai->next_fire_time *= 0.5f;
                if (TwineRandom_Range(0xF) == 0) {
                    GuardAI_SetState(guard, GUARD_STATE_PATROL_ALT_72);
                }
            } else if (guard->main_state == GUARD_STATE_STATE_128) {
                if ((TwineRandom_Range(0x3C) == 0) || (guard->pos.y < (player->pos.y + ai->step_dist))) {
                    ai->next_fire_time *= 0.5f;
                } else if ((guard->rig->ground_y + 1.0f) < guard->pos.y) {
                    if (-3.0f < ai->next_fire_time) {
                        ai->next_fire_time -= 0.653333366f;
                    }
                } else {
                    ai->next_fire_time *= 0.25f;
                }
            }
            guard->pos.y += ai->next_fire_time * 0.0333333351f;
            if ((TwineRandom_Range(0x1E) == 0) &&
                (Math_Fabsf(guard->pos.y - (player->pos.y + ai->step_dist)) < 2.0f) &&
                ((GuardAI_HasLineOfSightToActor(guard, player) & 0xFF) != 0)) {
                GuardAI_SetState(guard, GUARD_STATE_PATROL_ALT_74);
            }
            if ((f64)guard->pos.y < ((f64)guard->rig->ground_y + (f64)guard->rig->torso_roll + 0.25)) {
                ai->behavior_mode = GUARD_MODE_DEFAULT;
                Anim_StartActorClip(guard, 0x211);
                guard->alert_type = GUARD_ALERT_HOSTAGE;
                ai->anim_substate = GUARD_ALERT_HOSTAGE;
                GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
                *advance_flag_out = 1;
                return 2;
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_PATROL_ALT_75:
            ai->next_fire_time -= 0.326666683f;
            guard->pos.y += ai->next_fire_time * 0.0333333351f;
            guard->yaw += (f32)(u32)TwineRandom_Range(0x40);
            if (guard->pos.y < (guard->rig->ground_y + guard->rig->torso_roll)) {
                guard->pos.y = guard->rig->ground_y;
                Anim_StartActorClip(guard, 0x210);
                GuardAI_SetState(guard, GUARD_STATE_PATROL_ROUTE);
                *advance_flag_out = 1;
                return 2;
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_113:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((guard->rig->flags & 0x10) != 0) {
                if ((guard->rig->weapon_slot != WEAPON_CLASS_HEAVY) || ((s32)ai->ai_flags >= 0)) {
                    ai->ai_flags |= 0x80000000U;
                    if (guard->rig->weapon_slot != 0) {
                        Weapon_SpawnDroppedFromActor(guard, 0, guard->rig->weapon_slot);
                        Anim_SetActorAnimProfile(guard, 0);
                    }
                }
                Anim_StartActorClip(guard, 0x205);
                guard->alert_type = GUARD_ALERT_DEAD + 1;
                ai->anim_substate = GUARD_ALERT_DEAD + 1;
                GuardAI_SetState(guard, GUARD_STATE_STATE_114);
            }
            if ((guard->runtime_flags & 0x80U) == 0) {
                ai->target_dist += 1.0f;
                if (7.0f < ai->target_dist) {
                    if ((guard->rig->flags & 0x10) != 0) {
                        GuardAI_PlayFallOrDeathAnim(guard);
                        GuardAI_SetState(guard, GUARD_STATE_STATE_116);
                    }
                    *advance_flag_out = 1;
                    return 2;
                }
                *advance_flag_out = 1;
                return 2;
            }
            /* fall through */
        case GUARD_STATE_STATE_114:
            if (guard->main_state == GUARD_STATE_STATE_114) {
                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                if ((guard->runtime_flags & 0x80U) == 0) {
                    ai->target_dist += 1.0f;
                    if (7.0f < ai->target_dist) {
                        Anim_StartActorClip(guard, 0x207);
                        GuardAI_SetState(guard, GUARD_STATE_STATE_115);
                        *advance_flag_out = 1;
                        return 2;
                    }
                    *advance_flag_out = 1;
                    return 2;
                }
            }
            {
                s16 dr = (s16)(-(s32)TwineRandom_Range(0x20));
                s16 dg;
                s16 db;
                Actor_AdjustTintColor(guard, dr, dr, dr);
                dg = (s16)TwineRandom_Range(0x40);
                db = (s16)TwineRandom_Range(0x40);
                Actor_AdjustTintColor(guard, 0, dg, db);
                ai->target_dist = 0.0f;
                *advance_flag_out = 1;
                return 2;
            }

        case GUARD_STATE_STATE_115:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_PlayFallOrDeathAnim(guard);
                GuardAI_SetState(guard, GUARD_STATE_STATE_116);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_116:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_EmitSightAlert(guard);
                guard->alert_type = GUARD_ALERT_NONE;
                ai->anim_substate = GUARD_ALERT_NONE;
                GuardAI_EnterAlertState(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_117:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            ai->burst_remaining -= 1;
            if (ai->burst_remaining <= 0) {
                guard->alert_type = GUARD_ALERT_STUNNED;
                ai->anim_substate = GUARD_ALERT_STUNNED;
                Anim_StartActorClip(guard, 0x2D8);
                GuardAI_SetState(guard, GUARD_STATE_STATE_118);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_118:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((guard->rig->flags & 0x10) != 0) {
                guard->alert_type = GUARD_ALERT_NONE;
                ai->anim_substate = GUARD_ALERT_NONE;
                guard->spawn_flags |= 0x200U;
                if ((guard->rig->weapon_slot == 0) && ((ai->ai_flags & 0x01E00000U) != 0x00600000U)) {
                    Anim_SetActorAnimProfile(guard, 4);
                }
                Anim_StartActorClip(guard, 0x14D);
                if ((gGuardAI_SpawnGuard_Flag == 0) &&
                    ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) == 0)) {
                    GuardAI_TriggerVoiceAlert(guard);
                }
                if (ai->behavior_mode == GUARD_MODE_RIVAL_30) {
                    ai->burst_remaining = (s16)gGuardAI_ResetGlobalState_Value;
                    GuardAI_EmitSightAlert(guard);
                    ai->ai_flags |= 0x08000000U;
                }
                GuardAI_EnterAlertState(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_119:
            if (((guard->state_flags & 4U) != 0) && (TwineRandom_Range(0x96) == 0)) {
                Sfx_PlayGuardPanicLine(&guard->pos, guard);
            }
            {
                MissionActor *target = GuardAI_SelectCombatTarget(guard);
                ai->target = target;
                if (target != NULL) {
                    GuardAI_IsTargetInViewAngle(guard, target, NULL);
                } else {
                    SplineControlPoint *pts = ai->patrol_points;
                    gGuardAI_SpawnGuard_Counter_2 -= 1;
                    gHud_QueueTextMessage_Counter += 1;
                    Hud_QueueTextMessage(0, Mission_GetCameraSlot(0), Mission_GetTextBytes(0xF1), -1, -1, 1, 0, 0, 3, 0, 0);
                    if (pts != NULL) {
                        ai->dest_pos = pts[(s8)ai->weapon_override].pos;
                        ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                        ai->behavior_mode = GUARD_MODE_PATROL_16;
                        GuardAI_SetState(guard, GUARD_STATE_COMBAT_AIM_WAIT);
                    } else {
                        ai->behavior_mode = GUARD_MODE_PATROL_16;
                        Anim_StartActorClip(guard, 0x14D);
                        GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
                    }
                }
            }
            if ((guard->runtime_flags & 2U) != 0) {
                guard->alert_timer = 0.0f;
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_131:
            Turret_TrackPlayer(guard);
            if ((guard->runtime_flags & 0x10000000U) == 0) {
                Anim_StartActorClip(guard, (guard->alert_type == GUARD_ALERT_PATROL) ? 0x124 : 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_136:
            if ((guard->runtime_flags & 0x3000U) != 0) {
                s32 yaw_out;
                if (((GuardAI_IsWithinLookCone(player, &guard->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(guard, &player->pos, 15.0f) & 0xFF) != 0)) {
                    Turret_TrackPlayer(guard);
                    *advance_flag_out = 1;
                    return 2;
                }
                GuardAI_SetState(guard, GUARD_STATE_STATE_136);
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_168:
            if (((guard->state_flags & 4U) != 0) && (TwineRandom_Range(0x96) == 0)) {
                const u16 *spot_clips = Mission_GetGuardSpotClips();
                Anim_StartActorClip(guard, spot_clips[TwineRandom_Range(2)]);
                Sfx_PlayGuardSpotPlayerLine(&guard->pos, guard);
            }
            if ((guard->runtime_flags & 0x3000U) != 0) {
                s32 yaw_out;
                if (((GuardAI_IsWithinLookCone(player, &guard->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(guard, &player->pos, 15.0f) & 0xFF) != 0)) {
                    Turret_TrackPlayer(guard);
                    *advance_flag_out = 1;
                    return 2;
                }
                GuardAI_SetState(guard, GUARD_STATE_STATE_136);
                GuardAI_StartAlertPursuit(guard);
                *advance_flag_out = 1;
                return 2;
            }
            *advance_flag_out = 1;
            return 2;

        default:
            *advance_flag_out = 1;
            return 2;
    }
}
