/* Modular unit mission/guard_ai_impl. */

#include "game_api.h"
#include "mission/mission_and_effects.h"


s32 GuardAI_StepMainState(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;
    MissionActor *player = Mission_GetPlayerActor();

    switch ((GuardMainState)guard->main_state) {
        case GUARD_STATE_STAND_WATCH:
        case GUARD_STATE_PATROL:
            return GuardAI_StepWatchOrPatrol(guard, room, advance_flag_out);

        case GUARD_STATE_DEAD:
        case GUARD_STATE_STATE_173:
            if (((guard->rig->flags & 0x10) == 0) ||
                (ai->behavior_mode == GUARD_MODE_HEAVY_28) ||
                (ai->behavior_mode == GUARD_MODE_PATROL_14)) {
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_SetState(guard, GUARD_STATE_PATROL);
            return GuardAI_StepWatchOrPatrol(guard, room, advance_flag_out);

        case GUARD_STATE_STAND_READY:
        case GUARD_STATE_STATE_129:
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            }
            return GuardAI_StepWatchOrPatrol(guard, room, advance_flag_out);

        case GUARD_STATE_LOOK_AROUND:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((gPlayer_GlobalSwitchRenderFlag[0] != 0) && ((ai->ai_flags & 0x02000000U) != 0)) {
                if ((GuardAI_MoveToAlarmSwitch(guard) & 0xFF) != 0) {
                    *advance_flag_out = 1;
                    return 2;
                }
            }
            ai->dest_pos = ai->target->pos;
            if ((GuardAI_SteerAlongPath(guard, &ai->dest_pos.x, 6, 11) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_UpdateEvasiveMove(guard);
            GuardAI_SetState(guard, GUARD_STATE_CHASE_VEHICLE);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_INVESTIGATE_WALK:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->target_dist > 0.0f) {
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->target_dist, AIM_STEP_SINGLE);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_UpdateAwareness(guard) & 0xFF) == 0) {
                GuardAI_StartAlertPursuit(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_COMBAT_ENGAGE: {
            s32 yaw_out;
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            ai->dest_pos = ai->target->pos;
            if ((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &yaw_out) & 0xFF) != 0) {
                Anim_StartActorClip(guard, 0x124);
                guard->alert_type = GUARD_ALERT_PATROL;
                ai->anim_substate = GUARD_ALERT_PATROL;
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            } else {
                GuardAI_TurnTowardYaw(guard, yaw_out, 0.100000001f);
            }
            GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_COMBAT_HOLD:
        case GUARD_STATE_COMBAT_AIM_WAIT:
        case GUARD_STATE_ALLY_FOLLOW:
        case GUARD_STATE_ALLY_WAIT:
            return GuardAI_StepCombatAimHold(guard, advance_flag_out);

        case GUARD_STATE_MOVE_TO_COVER: {
            s32 yaw_out;
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &yaw_out) & 0xFF) != 0) ||
                (Vec3_DistanceXZ(&guard->pos, &ai->dest_pos) < 1.0f)) {
                if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) == 0) {
                    GuardAI_StartAlertPursuit(guard);
                }
            } else {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_TurnTowardYaw(guard, yaw_out, 0.200000003f);
            }
            GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_HOLD_COVER:
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_PEEK_FIRE);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_PEEK_FIRE:
            return GuardAI_StepPeekFire(guard, advance_flag_out);

        case GUARD_STATE_RELOAD:
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_StartAlertPursuit(guard);
            }
            GuardAI_UpdateTargetTracking(guard, 0);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_RUN_TO_ALARM:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_PRESS_ALARM);
            }
            GuardAI_UpdateAwareness(guard);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_PRESS_ALARM:
            return GuardAI_StepPressAlarm(guard, advance_flag_out);

        case GUARD_STATE_GUARD_HOSTAGE:
            return GuardAI_StepGuardHostage(guard, room, advance_flag_out);

        case GUARD_STATE_SURRENDER:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((Vec3_DistanceXZApprox(&ai->target->pos, &guard->pos) < ai->step_dist) &&
                ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0)) {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->step_dist > 0.0f) {
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->step_dist, AIM_STEP_SINGLE);
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_SetState(guard, GUARD_STATE_HOSTAGE_HOLD);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_HOSTAGE_HOLD: {
            MissionActor *door;
            GuardAI_TurnTowardPoint(guard, &ai->waypoint_pos, 0.200000003f);
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            door = ai->linked_door;
            if ((door != NULL) && (door->main_state != GUARD_STATE_STAND_READY)) {
                guard->alert_type = GUARD_ALERT_PATROL;
                ai->anim_substate = GUARD_ALERT_NONE;
                Anim_StartActorClip(guard, 0x14D);
                if (door->room == guard->room) {
                    door->runtime_flags |= 8U;
                } else {
                    door->runtime_flags &= ~8U;
                }
                door->runtime_flags |= 0x00100800U;
                *advance_flag_out = 1;
                return 2;
            }
            {
                f32 dist = Vec3_DistanceXZApprox(&guard->pos, &ai->waypoint_pos);
                ai->target_dist = dist;
                ai->step_dist = dist;
                GuardAI_SetState(guard, GUARD_STATE_FLEE);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_FLEE:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((ai->linked_door != NULL) && (ai->linked_door->main_state != GUARD_STATE_STAND_READY)) {
                GuardAI_SetState(guard, GUARD_STATE_HOSTAGE_HOLD);
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->target_dist > 0.0f) {
                GuardAI_AimAtTarget(guard, &ai->waypoint_pos, &ai->target_dist, AIM_STEP_SINGLE);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) == 0) {
                ai->dest_pos = ai->target->pos;
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_DEAD_ALT_22:
            GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_24);
            /* fall through */
        case GUARD_STATE_DEAD_ALT_24:
            if ((guard->rig->flags & 0x10) != 0) {
                if (guard->rig->weapon_slot != 0) {
                    Weapon_SpawnDroppedFromActor(guard, 0, guard->rig->weapon_slot);
                    Anim_SetActorAnimProfile(guard, 0);
                }
                GuardAI_StopVoiceSound(guard);
                if (ai->behavior_mode == GUARD_MODE_GUARD_26) {
                    GuardAI_SetState(guard, GUARD_STATE_STATE_170);
                } else {
                    guard->is_active = 0x10;
                    guard->spawn_flags &= ~0x400U;
                    GuardAI_SetState(guard, GUARD_STATE_STATE_169);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STAND_TALK:
            if (guard->rig->weapon_slot != 0) {
                Mission_DropActorWeaponAt(guard, &ai->dest_pos, guard->rig->weapon_slot);
                Anim_SetActorAnimProfile(guard, 0);
            }
            /* fall through */
        case GUARD_STATE_PATROL_STOP: {
            MissionActorRig *rig = guard->rig;
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((rig->flags & 0x10) != 0) {
                if (rig->weapon_slot != 0) {
                    Weapon_SpawnDroppedFromActor(guard, 0, rig->weapon_slot);
                    Anim_SetActorAnimProfile(guard, 0);
                }
                GuardAI_ResetToIdleState(guard);
            } else {
                Vec3f *root_pos = &rig->model_inst->muzzle_offset;
                ai->dest_pos = *root_pos;
                if ((rig->weapon_slot != 0) && (TwineRandom_Range(4) == 0)) {
                    GuardAI_SetState(guard, GUARD_STATE_STAND_TALK);
                }
                GuardAI_UpdatePhysicsStep(guard);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_CROUCH_IDLE: {
            Vec3f muzzle_a = guard->rig->profile->muzzle_offset;
            Vec3f muzzle_b = guard->rig->model_inst->muzzle_offset;
            Vec3f muzzle_pt;
            muzzle_pt.x = ((muzzle_b.x - muzzle_a.x) * 2.0f) + muzzle_a.x;
            muzzle_pt.y = ((muzzle_b.y - muzzle_a.y) * 2.0f) + muzzle_a.y;
            muzzle_pt.z = ((muzzle_b.z - muzzle_a.z) * 2.0f) + muzzle_a.z;
            if ((GuardAI_UpdateWeaponBurst(guard, &muzzle_pt) & 0xFF) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_PATROL_ROUTE);
            }
            /* fall through into GUARD_STATE_PATROL_STOP tail */
            {
                MissionActorRig *rig = guard->rig;
                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                if ((rig->flags & 0x10) != 0) {
                    if (rig->weapon_slot != 0) {
                        Weapon_SpawnDroppedFromActor(guard, 0, rig->weapon_slot);
                        Anim_SetActorAnimProfile(guard, 0);
                    }
                    GuardAI_ResetToIdleState(guard);
                } else {
                    Vec3f *root_pos = &rig->model_inst->muzzle_offset;
                    ai->dest_pos = *root_pos;
                    if ((rig->weapon_slot != 0) && (TwineRandom_Range(4) == 0)) {
                        GuardAI_SetState(guard, GUARD_STATE_STAND_TALK);
                    }
                    GuardAI_UpdatePhysicsStep(guard);
                }
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_FLINCH_REACT:
            GuardAI_CheckRoomClearance(0x4C, guard);
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            guard->is_active = 0x10;
            guard->spawn_flags &= ~0x400U;
            GuardAI_SetState(guard, GUARD_STATE_KNOCKBACK);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_KNOCKBACK:
        case GUARD_STATE_STATE_169:
            if (guard->sub_flags != 0) {
                guard->sub_flags -= 1;
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->behavior_mode == GUARD_MODE_LOOKOUT_4) {
                gGuardAI_StepMainState_Counter_1 -= 1;
            }
            guard->runtime_flags |= 1U;
            return 1;

        case GUARD_STATE_FALLING_DEAD:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_WAIT_TIMER:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if ((guard->rig->flags & 0x40) != 0) {
                if ((GuardAI_UpdateWeaponBurst(guard, &ai->target->pos) & 0xFF) == 0) {
                    GuardAI_SetState(guard, GUARD_STATE_KNEEL_AIM);
                }
            }
            /* fall through */
        case GUARD_STATE_RETREAT:
        case GUARD_STATE_KNEEL_AIM:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (0.0f < ai->step_dist) {
                s32 aim_step = (((u32)guard->main_state - 0x1FU) < 2U) ? 1 : 0;
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->step_dist, aim_step);
                if (((guard->main_state == GUARD_STATE_RETREAT) || (guard->main_state == GUARD_STATE_KNEEL_AIM)) &&
                    (TwineRandom_Range(0xF) == 0)) {
                    MissionActor *target = GuardAI_SelectCombatTarget(guard);
                    ai->target = target;
                    if ((GuardAI_HasLineOfSightToActor(guard, target) & 0xFF) != 0) {
                        Mission_NotifyRoomRadius(room, 2, 0x20000, &guard->pos, 0.0f, 1);
                        GuardAI_SetState(guard, GUARD_STATE_WAIT_TIMER);
                    }
                }
                if ((guard->runtime_flags & 0x01000000U) == 0) {
                    if (ai->target == NULL) {
                        *advance_flag_out = 1;
                        return 2;
                    }
                    if (!(Vec3_DistanceXZApprox(&guard->pos, &ai->target->pos) < ai->step_dist)) {
                        *advance_flag_out = 1;
                        return 2;
                    }
                }
                GuardAI_StopVoiceSound(guard);
                if (ai->target != NULL) {
                    GuardAI_UpdateEvasiveMove(guard);
                    GuardAI_SetState(guard, GUARD_STATE_CHASE_VEHICLE);
                    *advance_flag_out = 1;
                    return 2;
                }
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_StopVoiceSound(guard);
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) == 0) {
                GuardAI_StartAlertPursuit(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_CHASE_VEHICLE:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            {
                s32 yaw_out;
                GuardAI_IsWithinLookCone(guard, &ai->target->pos, &yaw_out, 113.0f);
                GuardAI_TurnTowardYaw(guard, yaw_out, 0.100000001f);
            }
            if ((guard->rig->flags & 0x10) == 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (ai->target != NULL) {
                Vec3f eye_pos = guard->pos;
                s32 light_flags = ((ai->ai_flags & 0x01E00000U) == 0x00400000U || (ai->ai_flags & 0x01E00000U) == 0x00600000U) ? 0x5E000 : 0x20000;
                eye_pos.y = guard->rig->model_inst->eye_pos.y;
                if ((Mission_CollectLightsWithActor(&eye_pos, &ai->target->rig->model_inst->eye_pos, guard->room, &ai->dest_pos, 0, 0, light_flags, 1, guard) & 0xFF) == 0) {
                    GuardAI_StartAlertPursuit(guard);
                    *advance_flag_out = 1;
                    return 2;
                }
                GuardAI_SetState(guard, GUARD_STATE_STRAFE_LEFT);
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_StartAlertPursuit(guard);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STRAFE_LEFT:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            {
                s32 yaw_out;
                GuardAI_IsWithinLookCone(guard, &ai->target->pos, &yaw_out, 113.0f);
                if ((ai->behavior_mode != GUARD_MODE_LOOKOUT_10) && (ai->behavior_mode != GUARD_MODE_LOOKOUT_11)) {
                    GuardAI_TurnTowardYaw(guard, yaw_out, 0.200000003f);
                }
            }
            if (((GuardAI_IsTargetInViewAngle(guard, ai->target, NULL) & 0xFF) == 0) &&
                (ai->behavior_mode != GUARD_MODE_LOOKOUT_10) &&
                (ai->behavior_mode != GUARD_MODE_LOOKOUT_11) &&
                ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) == 0)) {
                GuardAI_StartAlertPursuit(guard);
            }
            if ((GuardAI_UpdateWeaponBurst(guard, &ai->target->pos) & 0xFF) != 0) {
                MissionActorRig *rig = guard->rig;
                if ((rig->flags & 0x10) == 0) {
                    *advance_flag_out = 1;
                    return 2;
                }
                if (guard->alert_type == GUARD_ALERT_SEARCH) {
                    Anim_StartActorClip(guard, 0x10B);
                } else if ((guard->alert_type >= 0) && (guard->alert_type < 3)) {
                    Anim_StartActorClip(guard, ((rig->weapon_slot >= 0x14) && (rig->weapon_slot < 0x16)) ? 0x1B4 : 0x14D);
                }
                *advance_flag_out = 1;
                return 2;
            }
            if (TwineRandom_Range(8) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_STRAFE_RIGHT);
                *advance_flag_out = 1;
                return 2;
            }
            if (TwineRandom_Range(0xF) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_ALERT_TURN);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STRAFE_RIGHT:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (TwineRandom_Range(5) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_STRAFE_LEFT);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_ALERT_TURN:
            if ((guard->rig->flags & 0x10) != 0) {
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
                GuardAI_SetState(guard, GUARD_STATE_SEEK_COVER);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_SEEK_COVER:
            if ((guard->rig->flags & 0x10) != 0) {
                if ((GuardAI_UpdateTargetTracking(guard, 0) & 0xFF) == 0) {
                    GuardAI_StartAlertPursuit(guard);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_IDLE_GESTURE:
            if ((guard->rig->flags & 0x10) != 0) {
                Mission_ForceActorClip(guard, 0x14F);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_INIT_SPAWN:
            return GuardAI_StepInitSpawn(guard, room, advance_flag_out);

        case GUARD_STATE_APPROACH_TARGET: {
            s32 yaw_out;
            GuardAI_IsFacingPoint(guard, &ai->dest_pos, &yaw_out);
            GuardAI_TurnTowardYaw(guard, yaw_out, 0.100000001f);
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_AIM_STATIONARY:
            return GuardAI_StepCoverSelect(guard, room, advance_flag_out);

        case GUARD_STATE_WALK_AIM:
            if (0.0f < ai->step_dist) {
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->step_dist, AIM_STEP_SINGLE);
            } else {
                GuardAI_SetState(guard, GUARD_STATE_RUN_AIM);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_RUN_AIM:
            if (0.0f < ai->target_dist) {
                GuardAI_AimAtTarget(guard, &ai->waypoint_pos, &ai->target_dist, AIM_STEP_SNIPER);
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_StartAlertPursuit(guard);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_COMBAT_STRIDE:
            ai->step_dist = Random_Float(60.0f) + 60.0f;
            GuardAI_SetState(guard, GUARD_STATE_SIDESTEP);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_SIDESTEP:
            ai->step_dist -= 1.0f;
            if (ai->step_dist < 0.0f) {
                GuardAI_StartAlertPursuit(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_RUSH_TARGET:
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            GuardAI_TurnTowardPoint(guard, &ai->target->pos, 0.200000003f);
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_THROW_GRENADE:
            Ovl12_Mission_UpdateChaseVehicle(guard);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_ROLL_DODGE:
            Ovl12_Mission_TickFallingDebris(guard);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_SNIPER_WATCH:
            GuardAI_PlayStationaryAnim(guard);
            GuardAI_SetState(guard, GUARD_STATE_SNIPER_AIM);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_SNIPER_AIM: {
            MissionActorRig *rig = guard->rig;
            if ((rig->flags & 0x10) != 0) {
                guard->yaw += 2048.0f;
                Anim_StartActorClip(guard, 0x1FE);
                ai->behavior_mode = GUARD_MODE_LOOKOUT_12;
                GuardAI_SetState(guard, GUARD_STATE_SNIPER_FIRE);
            } else if ((rig->aim_pitch >= 0x1E) && (rig->weapon_slot != 0)) {
                Weapon_SpawnDroppedFromActor(guard, 0, rig->weapon_slot);
                Anim_SetActorAnimProfile(guard, 0);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_SNIPER_FIRE: {
            s32 yaw_out;
            if ((GuardAI_IsWithinLookCone(guard, &player->pos, &yaw_out, 56.8888893f) & 0xFF) != 0) {
                Anim_StartActorClip(guard, 0x1FE);
                GuardAI_SetState(guard, GUARD_STATE_SNIPER_FIRE);
                *advance_flag_out = 1;
                return 2;
            }
            {
                f32 speed = 0.0478533432f;
                guard->pos.x += Math_CosBinaryAngle(guard->yaw) * speed;
                guard->pos.z += Math_SinBinaryAngle(guard->yaw) * speed;
                guard->rig->torso_yaw = speed;
                GuardAI_TurnTowardYaw(guard, yaw_out, 0.100000001f);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_COVER_FIRE: {
            s32 yaw_out;
            ai->dest_pos = player->pos;
            if ((GuardAI_IsWithinLookCone(guard, &player->pos, &yaw_out, 512.0f) & 0xFF) == 0) {
                Anim_StartActorClip(guard, 0x1FF);
                GuardAI_SetState(guard, GUARD_STATE_COVER_RELOAD);
            }
            if (((GuardAI_IsWithinCylinderRange(guard, &player->pos, 4.0f) & 0xFF) == 0) ||
                ((guard->runtime_flags & 4U) != 0)) {
                Anim_StartActorClip(guard, 0x11F);
                GuardAI_SetState(guard, GUARD_STATE_COVER_RELOAD);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_COVER_RELOAD:
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_EmitSightAlert(guard);
                Anim_SetActorAnimProfile(guard, 4);
                ai->behavior_mode = GUARD_MODE_DEFAULT;
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_VEHICLE_MOUNT:
            if ((guard->state_flags & 4U) != 0) {
                GuardAI_EmitSightAlert(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_DEAD_ALT_64:
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_SCRIPTED_WALK:
            GuardAI_SetState(guard, GUARD_STATE_ALLY_WAIT);
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_GUARD_POST:
            if (ai->target == NULL) {
                ai->target = GuardAI_SelectCombatTarget(guard);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            {
                MissionActor *buddy = ai->buddy_actor;
                Vec3f *buddy_target = &buddy->ai->home_pos; /* wait: lw $s1, 0x6C($s0) -> buddy's ai->home_pos! */
                *buddy_target = ai->target->pos;
                Anim_StartActorClip(guard, 0x20D);
                guard->pos.x = buddy->pos.x - (Math_CosBinaryAngle(buddy->yaw) * 1.5f);
                guard->pos.z = buddy->pos.z - (Math_SinBinaryAngle(buddy->yaw) * 1.5f);
                guard->yaw = buddy->yaw;
                if ((buddy->main_state == GUARD_STATE_PATROL) && ((guard->runtime_flags & 0x3000U) != 0)) {
                    s32 yaw_out;
                    if (((GuardAI_IsFacingPoint(guard, buddy_target, &yaw_out) & 0xFF) != 0) &&
                        ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0)) {
                        buddy->main_state = GUARD_STATE_DEAD;
                    }
                }
                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                if (((guard->runtime_flags & 2U) != 0) ||
                    (Vec3_DistanceXZApprox(&guard->pos, buddy_target) < 8.0f)) {
                    buddy->main_state = GUARD_STATE_LOOK_AROUND;
                    Anim_SetActorAnimProfile(guard, 4);
                    ai->buddy_actor = NULL;
                    GuardAI_EmitSightAlert(guard);
                    GuardAI_StartAlertPursuit(guard);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_133:
            if ((ai->ai_flags & 0x01E00000U) == 0x00200000U) {
                gGuardAI_StepMainState_Counter_2 += 1;
            }
            /* fall through */
        case GUARD_STATE_STATE_162:
            GuardAI_SetState(guard, GUARD_STATE_STATE_162);
            if (guard->rig->weapon_slot != 0) {
                Weapon_SpawnDroppedFromActor(guard, 0, guard->rig->weapon_slot);
                Anim_SetActorAnimProfile(guard, 0);
            }
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_ResetToIdleState(guard);
            } else {
                GuardAI_UpdatePhysicsStep(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_134:
            if (Math_Fabsf(GuardAI_TurnTowardYawStep(guard, (s32)ai->state_timer, 0.100000001f)) < 5.0f) {
                GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_135:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if (0.0f < ai->step_dist) {
                GuardAI_AimAtTarget(guard, &ai->dest_pos, &ai->step_dist, AIM_STEP_SINGLE);
                *advance_flag_out = 1;
                return 2;
            }
            if ((GuardAI_ActivateNearbyAlarm(guard) & 0xFF) == 0) {
                if ((GuardAI_UpdateAwareness(guard) & 0xFF) == 0) {
                    GuardAI_StartAlertPursuit(guard);
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_163:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((ai->ai_flags & 0x01E00000U) != 0x00600000U) {
                guard->runtime_flags &= ~0x00020000U;
                if ((GuardAI_UpdateAwareness(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x223);
                    GuardAI_SetState(guard, GUARD_STATE_STATE_129);
                    *advance_flag_out = 1;
                    return 2;
                }
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_164:
            if ((guard->rig->flags & 0x10) != 0) {
                GuardAI_StartAlertPursuit(guard);
            }
            *advance_flag_out = 1;
            return 2;

        case GUARD_STATE_STATE_166: {
            s32 yaw_out;
            if ((GuardAI_VerifyAndPursueTarget(guard, 1) & 0xFF) != 0) {
                *advance_flag_out = 1;
                return 2;
            }
            if (((GuardAI_IsFacingPoint(guard, &ai->dest_pos, &yaw_out) & 0xFF) != 0) ||
                (Vec3_DistanceXZ(&guard->pos, &ai->dest_pos) < 1.0f)) {
                if ((GuardAI_UpdateTargetTracking(guard, 1) & 0xFF) == 0) {
                    GuardAI_StartAlertPursuit(guard);
                }
                GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            } else {
                Anim_StartActorClip(guard, 0x14D);
                GuardAI_TurnTowardYaw(guard, yaw_out, 0.200000003f);
                GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_STATE_171: {
            SplineControlPoint *pts = ai->patrol_points;
            s32 target_yaw = (s32)(pts[(s8)ai->damage_zone_count].rot.y * 0.00277777785f);
            Anim_StartActorClip(guard, 0x15F);
            if (Math_Fabsf(GuardAI_TurnTowardYawStep(guard, target_yaw, 0.100000001f)) < 56.8888893f) {
                ai->patrol_points = NULL;
                GuardAI_StartAlertPursuit(guard);
            }
            *advance_flag_out = 1;
            return 2;
        }

        case GUARD_STATE_ALARM_CHECK:
        case GUARD_STATE_PATROL_ALT_71:
        case GUARD_STATE_PATROL_ALT_72:
        case GUARD_STATE_PATROL_ALT_73:
        case GUARD_STATE_PATROL_ALT_74:
        case GUARD_STATE_PATROL_ALT_75:
        case GUARD_STATE_STATE_113:
        case GUARD_STATE_STATE_114:
        case GUARD_STATE_STATE_115:
        case GUARD_STATE_STATE_116:
        case GUARD_STATE_STATE_117:
        case GUARD_STATE_STATE_118:
        case GUARD_STATE_STATE_119:
        case GUARD_STATE_STATE_128:
        case GUARD_STATE_STATE_131:
        case GUARD_STATE_STATE_136:
        case GUARD_STATE_STATE_168:
            return GuardAI_StepTurretOrReaction(guard, advance_flag_out);

        default:
            *advance_flag_out = 1;
            return 2;
    }
}
