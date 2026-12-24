/* Modular unit mission/guard_ai_part7: GuardAI_Update and helpers. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

static void GuardAI_RunPostUpdate(MissionActor *guard, MissionRoomNode *room, s32 advance_flag);

static void GuardAI_RunPostUpdate(MissionActor *guard, MissionRoomNode *room, s32 advance_flag) {
    GuardAiState *ai = guard->ai;
    s32 hit_entity;
    s32 hit_room;

    if (Mission_AdvanceActorPose(guard) != 0) {
        gGuardAI_RunPostUpdate_Counter_2 += 1;
    }

    switch ((GuardMainState)guard->main_state) {
        case GUARD_STATE_FLINCH_REACT:
        case GUARD_STATE_KNOCKBACK:
        case GUARD_STATE_FALLING_DEAD:
            if ((guard->rig->flags & 8) == 0) {
                guard->runtime_flags |= 0x01000000U;
            }
            /* fall through */
        case GUARD_STATE_STAND_WATCH:
        case GUARD_STATE_PATROL:
        case GUARD_STATE_STAND_READY:
        case GUARD_STATE_LOOK_AROUND:
        case GUARD_STATE_COMBAT_ENGAGE:
        case GUARD_STATE_PATROL_WAIT:
        case GUARD_STATE_MOVE_TO_COVER:
        case GUARD_STATE_RUN_TO_ALARM:
        case GUARD_STATE_GUARD_HOSTAGE:
        case GUARD_STATE_RUSH_TARGET:
        case GUARD_STATE_WALK_AIM:
        case GUARD_STATE_RUN_AIM:
        case GUARD_STATE_COMBAT_STRIDE:
        case GUARD_STATE_SIDESTEP:
        case GUARD_STATE_WAIT_ANIM_51:
        case GUARD_STATE_WAIT_ANIM_52:
        case GUARD_STATE_THROW_GRENADE:
        case GUARD_STATE_GUARD_POST:
            if ((guard->runtime_flags & 0x01000000U) != 0) {
                Mission_TraceShotInRoom(room, guard, &hit_entity, &hit_room, 0x00100010);
                Mission_FireInRoom(room, guard);
            } else if ((guard->rig->flags & 8) != 0) {
                guard->pos.y = guard->rig->ground_y + guard->rig->torso_roll;
            }
            break;

        case GUARD_STATE_STATE_79:
        case GUARD_STATE_STATE_80:
        case GUARD_STATE_STATE_88:
        case GUARD_STATE_STATE_89:
        case GUARD_STATE_STATE_90:
        case GUARD_STATE_STATE_102:
        case GUARD_STATE_STATE_119:
        case GUARD_STATE_STATE_129:
        case GUARD_STATE_STATE_138:
        case GUARD_STATE_STATE_139:
        case GUARD_STATE_STATE_148:
        case GUARD_STATE_STATE_149:
        case GUARD_STATE_STATE_150:
            if ((guard->runtime_flags & 0x01000000U) != 0) {
                Mission_TraceShotInRoom(room, guard, &hit_entity, &hit_room, 0x00100010);
                Mission_FireInRoom(room, guard);
            } else if ((guard->rig->flags & 8) != 0) {
                guard->pos.y = guard->rig->ground_y + guard->rig->torso_roll;
            }
            break;

        case GUARD_STATE_APPROACH_TARGET:
        case GUARD_STATE_AIM_STATIONARY:
        case GUARD_STATE_ROLL_DODGE:
        case GUARD_STATE_SNIPER_WATCH:
        case GUARD_STATE_SNIPER_AIM:
        case GUARD_STATE_SNIPER_FIRE:
        case GUARD_STATE_COVER_FIRE:
        case GUARD_STATE_COVER_RELOAD:
        case GUARD_STATE_ALLY_FOLLOW:
        case GUARD_STATE_ALLY_WAIT:
        case GUARD_STATE_VEHICLE_MOUNT:
            if ((guard->runtime_flags & 0x01000000U) != 0) {
                Mission_TraceShotInRoom(room, guard, &hit_entity, &hit_room, 0x00100010);
                Mission_FireInRoom(room, guard);
            } else if ((guard->rig->flags & 8) != 0) {
                guard->pos.y = guard->rig->ground_y + guard->rig->torso_roll;
            }
            break;

        case GUARD_STATE_PATROL_ROUTE:
        case GUARD_STATE_PATROL_STOP:
        case GUARD_STATE_STAND_TALK:
        case GUARD_STATE_CROUCH_IDLE:
        case GUARD_STATE_STATE_133:
        case GUARD_STATE_STATE_162:
            if (gAi_ApplyCollisionStep_State == 0x1D) {
                Mission_CheckRoomLineBlocked(room, guard, &hit_entity, &hit_room, 0);
            } else {
                Mission_TraceShotInRoom(room, guard, &hit_entity, &hit_room, 0);
            }
            Mission_FireInRoom(room, guard);
            break;

        case GUARD_STATE_DEAD:
        case GUARD_STATE_DEAD_ALT_22:
        case GUARD_STATE_DEAD_ALT_24:
        case GUARD_STATE_INIT_SPAWN:
        case GUARD_STATE_WAIT_ALARM:
        case GUARD_STATE_PATROL_ALT_71:
        case GUARD_STATE_PATROL_ALT_72:
        case GUARD_STATE_PATROL_ALT_73:
        case GUARD_STATE_PATROL_ALT_74:
        case GUARD_STATE_PATROL_ALT_75:
        case GUARD_STATE_STATE_128:
        case GUARD_STATE_STATE_137:
        case GUARD_STATE_STATE_163:
        case GUARD_STATE_STATE_169:
        case GUARD_STATE_STATE_170:
        case GUARD_STATE_STATE_173:
            break;

        case GUARD_STATE_SCRIPTED_41: {
            MissionActor *player = Mission_GetPlayerActor();
            f32 ang;
            s32 diff;
            ai->target = player;
            guard->yaw += 2048.0f;
            GuardAI_IsTargetInViewAngle(guard, player, NULL);
            guard->yaw -= 2048.0f;
            ang = Math_Atan2Fast(ai->target->pos.x - guard->pos.x, ai->target->pos.z - guard->pos.z) * 651.898621f;
            diff = Angle_Diff12Bit((s32)ang, (s32)(guard->yaw + 2048.0f));
            if (Math_Fabsf((f32)diff) < 56.8888893f) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_42);
            }
            advance_flag = 0;
            break;
        }

        case GUARD_STATE_SCRIPTED_42: {
            MissionActor *player = Mission_GetPlayerActor();
            f32 ang;
            s32 diff;
            if ((GuardAI_UpdateWeaponBurst(guard, &ai->target->pos) & 0xFF) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_41);
            }
            ai->target = player;
            guard->yaw += 2048.0f;
            GuardAI_IsTargetInViewAngle(guard, player, NULL);
            guard->yaw -= 2048.0f;
            ang = Math_Atan2Fast(ai->target->pos.x - guard->pos.x, ai->target->pos.z - guard->pos.z) * 651.898621f;
            diff = Angle_Diff12Bit((s32)ang, (s32)(guard->yaw + 2048.0f));
            if (Math_Fabsf((f32)diff) < 56.8888893f) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_42);
            }
            advance_flag = 0;
            break;
        }

        case GUARD_STATE_SCRIPTED_43:
            ai->target = Mission_GetPlayerActor();
            GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            if ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_44);
            }
            advance_flag = 0;
            break;

        case GUARD_STATE_SCRIPTED_44:
            if ((GuardAI_UpdateWeaponBurst(guard, &ai->target->pos) & 0xFF) == 0) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_43);
            }
            ai->target = Mission_GetPlayerActor();
            GuardAI_IsTargetInViewAngle(guard, ai->target, NULL);
            if ((GuardAI_HasLineOfSightToActor(guard, ai->target) & 0xFF) != 0) {
                GuardAI_SetState(guard, GUARD_STATE_SCRIPTED_44);
            }
            advance_flag = 0;
            break;

        default:
            Mission_TraceShotInRoom(room, guard, &hit_entity, &hit_room, 0x00100010);
            Mission_FireInRoom(room, guard);
            break;
    }

    Mission_SetCurrentUpdatingActor(guard);

    if ((ai->ai_flags & 0x40000000U) != 0) {
        if ((guard->kind == ACTOR_KIND_GUARD) &&
            (((guard->alert_type >= 0) && (guard->alert_type < 4)) || (guard->alert_type == GUARD_ALERT_PRONE))) {
            MissionActor *target = ai->target;
            if ((target != NULL) && ((target->kind == ACTOR_KIND_GUARD) || (target->kind == ACTOR_KIND_PLAYER))) {
                GuardAI_IsTargetInViewAngle(guard, target, NULL);
            }
        }
    }

    if (advance_flag != 0) {
        if ((guard->pos.x != guard->prev_pos.x) ||
            (guard->pos.y != guard->prev_pos.y) ||
            (guard->pos.z != guard->prev_pos.z)) {
            guard->state_flags |= 1U;
        }
        if ((guard->state_flags & 1U) != 0) {
            gGuardAI_RunPostUpdate_Counter_1 += 1;
        }
    }

    if (gGuardAI_Update_Flag != 0) {
        guard->runtime_flags &= 0x00030005U;
    } else {
        guard->runtime_flags &= 1U;
    }
}

void GuardAI_Update(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    MissionRoomNode *room = guard->room;
    s32 advance_flag = 0;
    s32 cull_status;
    s32 step_status;

    cull_status = GuardAI_CheckActiveOrCull(guard, &advance_flag);
    if (cull_status == 0) {
        return;
    }
    if (cull_status == 2) {
        GuardAI_RunPostUpdate(guard, room, advance_flag);
        return;
    }

    if (GuardAI_ProcessPreStateDamageAndAlerts(guard, room, &advance_flag) != 0) {
        GuardAI_RunPostUpdate(guard, room, advance_flag);
        return;
    }

    step_status = GuardAI_StepMainState(guard, room, &advance_flag);
    if (step_status == 0) {
        return;
    }
    if (step_status == 1) {
        if (gGuardAI_Update_Flag != 0) {
            guard->runtime_flags &= 0x00030005U;
        } else {
            guard->runtime_flags &= 1U;
        }
        return;
    }

    GuardAI_RunPostUpdate(guard, room, advance_flag);
}
