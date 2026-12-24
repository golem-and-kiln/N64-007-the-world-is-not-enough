/* Modular unit mission/guard_ai_core: GuardAI_HandleHearAlert, GuardAI_EnterAlertState, GuardAI_UpdatePatrolAlert and helpers. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

void GuardAI_HandleHearAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    s32 clip_id;
    f32 dist;

    if ((guard->main_state != GUARD_STATE_STAND_READY) &&
        (guard->main_state != GUARD_STATE_STAND_WATCH) &&
        (guard->main_state != GUARD_STATE_STATE_129)) {
        return;
    }
    if ((ai->ai_flags & 0x40000000U) != 0) {
        return;
    }

    GuardAI_EmitSoundAlert(guard);
    clip_id = -1;
    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_COMBAT:
            if (guard->rig->weapon_slot == 0) {
                clip_id = 0x2E9 + TwineRandom_Range(2);
            } else {
                clip_id = 0x2ED + TwineRandom_Range(2);
            }
            break;

        case GUARD_ALERT_PATROL:
            dist = Vec3_Distance(&ai->alert_pos, &guard->pos);
            if (dist < 5.0f) {
                clip_id = 0x14D;
            } else if (dist < 15.0f) {
                clip_id = 0x1DE;
            } else {
                clip_id = 0x1DF;
            }
            break;

        default:
            break;
    }

    if (clip_id != -1) {
        Anim_StartActorClip(guard, clip_id);
        GuardAI_SetState(guard, GUARD_STATE_RELOAD);
    }
}

void GuardAI_EnterAlertState(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;

    switch ((GuardBehaviorMode)ai->behavior_mode) {
        case GUARD_MODE_PATROL_15:
        case GUARD_MODE_PATROL_17:
        case GUARD_MODE_SCIENTIST_23:
        case GUARD_MODE_VIP_24:
        case GUARD_MODE_TECH_25:
        case GUARD_MODE_GUARD_26:
        case GUARD_MODE_HEAVY_28:
        case GUARD_MODE_FRIENDLY_31:
        case GUARD_MODE_ESCAPE_32:
        case GUARD_MODE_ESCORT_33:
        case GUARD_MODE_BOSS_34:
        case GUARD_MODE_CHASE_35:
        case GUARD_MODE_TURRET_36:
        case GUARD_MODE_COMMANDO_37:
        case GUARD_MODE_SPECIAL_39:
        case GUARD_MODE_SPECIAL_40:
        case GUARD_MODE_SPECIAL_41:
        case GUARD_MODE_SPECIAL_45:
        case GUARD_MODE_SPECIAL_49:
        case GUARD_MODE_SPECIAL_50:
            GuardAI_SetState(guard, ai->hit_count);
            ai->hit_count = 0;
            break;

        default:
            GuardAI_StartAlertPursuit(guard);
            break;
    }
}

void GuardAI_UpdatePatrolAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    u8 substate = ai->anim_substate;
    u8 alt_substate = 0;

    if (substate == GUARD_ALERT_SUSPICIOUS) {
        alt_substate = GUARD_ALERT_SEARCH;
    } else if (substate == GUARD_ALERT_CROUCH) {
        alt_substate = GUARD_ALERT_PRONE;
    }

    switch ((GuardAlertType)substate) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_PATROL:
        case GUARD_ALERT_SEARCH:
        case GUARD_ALERT_COMBAT:
        case GUARD_ALERT_PRONE:
            guard->alert_type = substate;
            break;

        case GUARD_ALERT_HOSTAGE:
            GuardAI_EmitSightAlert(guard);
            if ((guard->rig->weapon_slot == 0) && ((ai->ai_flags & 0x01E00000U) == 0x00200000U)) {
                ai->anim_substate = alt_substate;
                guard->alert_type = alt_substate;
                Anim_StartActorClip(guard, 0x1FE);
                GuardAI_SetState(guard, GUARD_STATE_SENTRY_FIRE);
                break;
            }
            /* fallthrough */
        case GUARD_ALERT_SUSPICIOUS:
        case GUARD_ALERT_CROUCH:
            GuardAI_EmitSightAlert(guard);
            if (ai->behavior_mode == 0xC) {
                MissionActor *target = ai->target;

                ai->ai_flags |= 0x40000000U;
                ai->dest_pos = target->pos;
                Anim_SetActorAnimProfile(guard, 4);
                ai->behavior_mode = 0;
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, GUARD_STATE_MOVE_TO_COVER);
                }
            } else {
                if (ai->anim_substate == GUARD_ALERT_SUSPICIOUS) {
                    ai->anim_substate = GUARD_ALERT_SEARCH;
                    guard->alert_type = GUARD_ALERT_SEARCH;
                } else if (ai->anim_substate == GUARD_ALERT_CROUCH) {
                    ai->anim_substate = GUARD_ALERT_PRONE;
                    guard->alert_type = GUARD_ALERT_PRONE;
                } else {
                    ai->anim_substate = GUARD_ALERT_NONE;
                    guard->alert_type = GUARD_ALERT_NONE;
                }
                GuardAI_EnterAlertState(guard);
            }
            break;

        default:
            break;
    }
}

void GuardAI_UpdateIdleReaction(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    s32 started = 0;

    if ((guard->main_state != GUARD_STATE_APPROACH_TARGET) && (ai->hit_count == 0)) {
        ai->hit_count = (u8)guard->main_state;
    }

    if (ai->hit_weapon_id == 0x22) {
        guard->alert_type = GUARD_ALERT_DEAD;
        ai->anim_substate = GUARD_ALERT_DEAD;
        Mission_ForceActorClip(guard, 0x205);
        guard->alert_timer = 0.0f;
        GuardAI_SetState(guard, 0x71);
        return;
    }

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_COMBAT:
        case GUARD_ALERT_HOSTAGE:
        case GUARD_ALERT_ALARM:
            guard->alert_type = GUARD_ALERT_HOSTAGE;
            ai->anim_substate = GUARD_ALERT_HOSTAGE;
            started = 1;
            {
                u32 variant = (ai->ai_flags >> 17) & 0xF;
                u16 clip_a;
                u16 clip_b;

                if ((variant == 7) || (variant == 0) || (variant == 14)) {
                    const u16 *tbl_a = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_6);
                    const u16 *tbl_b = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_7);
                    s32 roll = TwineRandom_Range(5) & 0xFFFF;
                    clip_a = tbl_a[roll * 2];
                    clip_b = tbl_b[roll * 2];
                } else {
                    const u16 *tbl_a = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_8);
                    const u16 *tbl_b = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_9);
                    s32 idx = ((ai->ai_flags >> 15) & 0x3C) / 2;
                    clip_a = tbl_a[idx];
                    clip_b = tbl_b[idx];
                }
                Anim_StartClipWithQueue(guard, clip_a, clip_b);
            }
            break;

        case GUARD_ALERT_PATROL:
            guard->alert_type = GUARD_ALERT_HOSTAGE;
            ai->anim_substate = GUARD_ALERT_HOSTAGE;
            started = 1;
            {
                const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_5);
                s32 idx = (ai->ai_flags & 0x1E) >> 1;
                Anim_StartActorClip(guard, tbl[idx]);
            }
            return;

        case GUARD_ALERT_SEARCH:
        case GUARD_ALERT_SUSPICIOUS:
            guard->alert_type = GUARD_ALERT_SUSPICIOUS;
            ai->anim_substate = GUARD_ALERT_SUSPICIOUS;
            started = 1;
            {
                const u16 *tbl_a = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_1);
                const u16 *tbl_b = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_2);
                s32 idx = ((ai->ai_flags >> 15) & 0x3C) / 2;
                Anim_StartClipWithQueue(guard, tbl_a[idx], tbl_b[idx]);
            }
            break;

        case GUARD_ALERT_CROUCH:
        case GUARD_ALERT_PRONE:
            guard->alert_type = GUARD_ALERT_CROUCH;
            ai->anim_substate = GUARD_ALERT_CROUCH;
            started = 1;
            {
                const u16 *tbl_a = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_3);
                const u16 *tbl_b = Mission_GetAnimClipTable(&gGuardAI_UpdateIdleReaction_Block_4);
                s32 idx = ((ai->ai_flags >> 15) & 0x3C) / 2;
                Anim_ResetAndSetQueuedClip(guard, tbl_a[idx], tbl_b[idx]);
            }
            return;

        default:
            break;
    }

    if (started != 0) {
        ai->dest_pos = ai->alert_pos;
        GuardAI_StopVoiceSound(guard);
        GuardAI_SetState(guard, GUARD_STATE_APPROACH_TARGET);
    }
}

void GuardAI_EvaluateHitReaction(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = NULL;
    s16 saved_alert = 0;
    u8 saved_mode = 0;
    u32 variant = 0;
    f32 dx;
    f32 dz;
    s32 angle_diff;
    s32 hit_zone;
    s32 clip_id;
    const u16 *clip_tbl;

    if (guard->kind == ACTOR_KIND_GUARD) {
        ai = guard->ai;
        saved_alert = guard->alert_type;
        dx = ai->alert_pos.x - guard->pos.x;
        dz = ai->alert_pos.z - guard->pos.z;
        saved_mode = ai->behavior_mode;
        Vec3_Sub(&guard->pos, &guard->prev_pos, &ai->home_pos);
        ai->next_fire_time = 0.0f;
        guard->kind = ACTOR_KIND_DEAD_GUARD;
        guard->alert_type = GUARD_ALERT_DEAD;
        ai->anim_substate = GUARD_ALERT_DEAD;
        variant = (ai->ai_flags >> 17) & 0xF;
    } else if (guard->kind == ACTOR_KIND_PLAYER) {
        GuardAiState *p_ai = guard->ai;
        dx = p_ai->crouch_height - guard->pos.x;
        dz = p_ai->view_bob - guard->pos.z;
        p_ai->player_state_cc = 0;
        guard->kind = ACTOR_KIND_DEAD_PLAYER;
        variant = (p_ai->player_weapon_flags >> 12) & 0xF;
    } else if (guard->kind == GUARD_ALERT_COMBAT) {
        GuardAiState *p_ai = guard->ai;
        dx = p_ai->crouch_height - guard->pos.x;
        dz = p_ai->view_bob - guard->pos.z;
        p_ai->player_state_cc = 0;
        guard->kind = ACTOR_KIND_DEAD_PLAYER_ALT;
        variant = (p_ai->player_weapon_flags >> 12) & 0xF;
    } else {
        return;
    }

    {
        f32 shot_angle = Math_Atan2Fast(dx, dz) * 651.8986f;
        f32 facing = guard->yaw + 256.0f;

        angle_diff = Angle_Diff12Bit((s32)shot_angle, (s32)facing);
        guard->rig->render_flags |= 0x380U;
        hit_zone = (angle_diff >> 9) & 7;
    }

    switch ((GuardBehaviorMode)saved_mode) {
        case GUARD_MODE_LOOKOUT_4:
            Mission_PlayGuardHurtHeavySfx(&guard->pos);
            Anim_StartActorClip(guard, 0x2BC + TwineRandom_Range(4));
            break;

        case GUARD_MODE_LOOKOUT_6:
        case GUARD_MODE_LOOKOUT_8:
        case GUARD_MODE_ALLY_18:
            Mission_PlayGuardHurtLightSfx(&guard->pos);
            clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_3);
            Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(3)]);
            break;

        case GUARD_MODE_LOOKOUT_7:
            Mission_PlayGuardDeathSfx(&guard->pos);
            clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_2);
            Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(6)]);
            break;

        case GUARD_MODE_CIVILIAN_22:
            clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_1);
            Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(1)]);
            GuardAI_SetState(guard, GUARD_STATE_PATROL_ALT_75);
            return;

        case GUARD_MODE_CHASE_35:
        case GUARD_MODE_SPECIAL_40:
            Anim_StartActorClip(guard, 0x1F5);
            break;

        default: {
            s32 response_class = saved_alert;

            if (guard->kind == ACTOR_KIND_GUARD) {
                if ((ai->anim_substate != guard->alert_type) && (ai->anim_substate == GUARD_ALERT_NONE)) {
                    guard->alert_type = GUARD_ALERT_NONE;
                }
            }

            switch ((GuardHitResponseClass)response_class) {
                case HIT_RESPONSE_BODY_A:
                case HIT_RESPONSE_BODY_C: {
                    static const u32 *const zone_tables_primary[8] = {
                        &gGuardAI_EvaluateHitReaction_Block_4, &gGuardAI_EvaluateHitReaction_Block_5,
                        &gGuardAI_EvaluateHitReaction_Block_6, &gGuardAI_EvaluateHitReaction_Block_7,
                        &gGuardAI_EvaluateHitReaction_Block_8, &gGuardAI_EvaluateHitReaction_Block_9,
                        &gGuardAI_EvaluateHitReaction_Block_10, &gGuardAI_EvaluateHitReaction_Block_11
                    };
                    clip_tbl = Mission_GetAnimClipTable(zone_tables_primary[hit_zone]);
                    Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(5)]);
                    break;
                }

                case HIT_RESPONSE_ARMOR:
                case HIT_RESPONSE_REACTION_A: {
                    static const u32 *const zone_tables_armor[8] = {
                        &gGuardAI_EvaluateHitReaction_Block_12, &gGuardAI_EvaluateHitReaction_Block_13,
                        &gGuardAI_EvaluateHitReaction_Block_14, &gGuardAI_EvaluateHitReaction_Block_15,
                        &gGuardAI_EvaluateHitReaction_Block_16, &gGuardAI_EvaluateHitReaction_Block_17,
                        &gGuardAI_EvaluateHitReaction_Block_18, &gGuardAI_EvaluateHitReaction_Block_19
                    };
                    clip_tbl = Mission_GetAnimClipTable(zone_tables_armor[hit_zone]);
                    Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(5)]);
                    break;
                }

                case HIT_RESPONSE_LETHAL: {
                    s16 cur_clip = guard->rig->current_clip_id;
                    if (cur_clip == 0x2AC) {
                        Anim_StartActorClip(guard, 0x2AE);
                        GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_22);
                        return;
                    }
                    if (cur_clip == 0x2AD) {
                        Anim_StartActorClip(guard, 0x2AF);
                        GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_22);
                        return;
                    }
                    if (cur_clip == 0x217) {
                        clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_30);
                        Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(5)]);
                        GuardAI_SetState(guard, GUARD_STATE_DEAD_ALT_22);
                        return;
                    }
                    break;
                }

                case HIT_RESPONSE_CRITICAL:
                    break;

                case HIT_RESPONSE_SPECIAL:
                    Anim_IsActorClipPlaying(guard);
                    break;

                case HIT_RESPONSE_LIMB_B:
                case HIT_RESPONSE_STAGGER:
                case HIT_RESPONSE_FLINCH:
                default:
                    if (variant == 14) {
                        clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_20);
                        Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(4)]);
                    } else {
                        switch ((GuardHitZone)hit_zone) {
                            case HIT_ZONE_TORSO:
                                if (Mission_GetWeaponConfig(guard->rig->weapon_slot)->behavior_class == WEAPON_CLASS_RIFLE) {
                                    clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_22);
                                    clip_id = clip_tbl[TwineRandom_Range(11)];
                                } else {
                                    clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_21);
                                    clip_id = clip_tbl[TwineRandom_Range(9)];
                                }
                                Anim_StartActorClip(guard, clip_id);
                                break;
                            case HIT_ZONE_HEAD:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_23);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(3)]);
                                break;
                            case HIT_ZONE_CHEST:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_24);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(1)]);
                                break;
                            case HIT_ZONE_ABDOMEN:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_25);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(1)]);
                                break;
                            case HIT_ZONE_LEFT_ARM:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_26);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(2)]);
                                break;
                            case HIT_ZONE_RIGHT_ARM:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_27);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(1)]);
                                break;
                            case HIT_ZONE_LEFT_LEG:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_28);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(1)]);
                                break;
                            case HIT_ZONE_RIGHT_LEG:
                                clip_tbl = Mission_GetAnimClipTable(&gGuardAI_EvaluateHitReaction_Block_29);
                                Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(3)]);
                                break;
                        }
                    }
                    break;
            }
            break;
        }
    }

    if (guard->kind == ACTOR_KIND_DEAD_GUARD) {
        GuardAiState *dead_ai = guard->ai;
        MissionActor *buddy = dead_ai->buddy_actor;

        if (buddy != NULL) {
            if (buddy->kind == GUARD_STATE_ALLY_FOLLOW) {
                buddy->main_state = GUARD_STATE_LOOK_AROUND;
            }
            dead_ai->buddy_actor = NULL;
        }

        if ((guard->runtime_flags & 0x40U) != 0) {
            GuardAI_SetState(guard, GUARD_STATE_STATE_133);
            return;
        }

        {
            u32 roll_range = (((dead_ai->ai_flags & 0x001E0000U) == 0x001C0000U) || (guard->rig->weapon_slot == 0)) ? 0U : 15U;

            if (TwineRandom_Range((s32)roll_range) == 5) {
                dead_ai->burst_delay = 0;
                GuardAI_SetState(guard, GUARD_STATE_CROUCH_IDLE);
            } else {
                GuardAI_SetState(guard, GUARD_STATE_PATROL_ROUTE);
            }
        }
    }
}

void GuardAI_ResetGlobalState(void) {
    u16 saved_alert = gGuardAI_ResetGlobalState_State_2;
    u8 difficulty;

    gGuardAI_SpawnGuard_Counter_1 = 0;
    gGuardAI_ResetGlobalState_Counter = 0;
    gGuardAI_StepMainState_Counter_1 = 0;
    gGuardAI_ResetGlobalState_State_2 = 0;
    gGuardAI_SpawnGuard_Counter_2 = 0;
    gGuardAI_ResetGlobalState_State_1 = saved_alert;

    difficulty = gOvl_Difficulty[0];
    if ((difficulty != DIFFICULTY_SECRET_AGENT) && (difficulty != DIFFICULTY_00_AGENT)) {
        gGuardAI_ResetGlobalState_Value = 240.0f;
    } else {
        gGuardAI_ResetGlobalState_Value = 120.0f;
    }
}

void GuardAI_SetState(void *guard_ptr, s16 new_state) {
    MissionActor *guard = guard_ptr;

    if (guard->main_state != new_state) {
        if ((guard->kind == ACTOR_KIND_GUARD) || (guard->kind == ACTOR_KIND_DEAD_GUARD)) {
            GuardAI_StopVoiceSound(guard);
        }
        guard->main_state = new_state;
    }
}

void GuardAI_EmitSightAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    u32 ai_flags = ai->ai_flags;

    if (((ai_flags & 0x40000000U) == 0) && ((ai_flags & 0x01E00000U) == 0x00200000U) && (guard->alert_timer > 0.0f)) {
        Mission_NotifyRoomRadius(guard->room, 2, 0x10000, &guard->pos, 0.0f, 1);
        if (gGuardAI_EmitSightAlert_Flag == 0) {
            Sfx_PlayGuardAlertLine(guard);
            gGuardAI_EmitSightAlert_Flag = 0xF;
        }
        ai->ai_flags = (ai->ai_flags & ~0x20000000U) | 0x40000000U;
    }
}

void GuardAI_EmitSoundAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    u32 ai_flags = ai->ai_flags;

    if (((ai_flags & 0x20000000U) == 0) && ((ai_flags & 0x01E00000U) == 0x00200000U) && (guard->alert_timer > 0.0f)) {
        Mission_NotifyRoomRadius(guard->room, 2, 0x20000, &guard->pos, 0.0f, 1);
        if (gGuardAI_EmitSightAlert_Flag == 0) {
            Mission_PlayGuardInvestigateSfx(guard);
            gGuardAI_EmitSightAlert_Flag = 0xF;
        }
        ai->ai_flags |= 0x20000000U;
    }
}

void GuardAI_TriggerVoiceAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    u32 ai_flags = ai->ai_flags;

    if (((ai_flags & 0x60000000U) == 0x20000000U) && ((ai_flags & 0x01E00000U) == 0x00200000U) && (guard->alert_timer > 0.0f)) {
        if (gGuardAI_EmitSightAlert_Flag == 0) {
            Sfx_PlayGuardVoiceStub();
            gGuardAI_EmitSightAlert_Flag = 0xF;
        }
        ai->ai_flags &= ~0x60000000U;
    }
}

void GuardAI_SnapToFloor(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    Vec3f ray_origin;
    Vec3f hit_pos;
    Vec3f hit_normal;

    ray_origin = guard->pos;
    ray_origin.y += 1.0f;
    if ((Collision_RaycastWorldFiltered(guard->room, &ray_origin.x, &hit_pos, &hit_normal, 25.0f, NULL, NULL, NULL) & 0xFF) != 0) {
        guard->rig->flags |= 8;
        guard->pos.y = hit_pos.y + guard->rig->torso_roll;
        guard->rig->ground_y = hit_pos.y;
    }
}

s32 GuardAI_HasRoomAlertActive(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    MissionActor *attached = guard->attached_actor;
    DoorActorState *door;

    if (attached == NULL) {
        return 1;
    }
    if (attached->kind != ACTOR_KIND_DOOR) {
        return 1;
    }

    door = Mission_GetDoorState(attached);
    switch ((GuardAlertType)door->door_type) {
        case GUARD_ALERT_HOSTAGE:
        case GUARD_ALERT_SUSPICIOUS:
            if (door->lock_mask == 0) {
                return 1;
            }
            return (attached->main_state == GUARD_STATE_STAND_READY) ? 1 : 0;

        case GUARD_ALERT_DOOR_16:
        case GUARD_ALERT_DOOR_17:
            break;

        default:
            return 1;
    }

    if ((door->lock_mask == 0) || (attached->main_state == GUARD_STATE_IDLE)) {
        return 1;
    }
    return 0;
}

s32 GuardAI_FindRoomObstacle(s32 flags, void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    MissionRoomNode *room = guard->room;
    MissionActor *cur;
    s32 count = 0;

    if (room == NULL) {
        return 0;
    }

    cur = room->actors_head;
    while (cur != NULL) {
        if (cur->kind == flags) {
            count += 1;
        }
        cur = cur->next;
    }
    return count;
}

s32 GuardAI_CheckRoomClearance(s32 flags, void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    MissionRoomNode *room = guard->room;
    RoomPortalNode *portal;
    s32 total = 0;

    if (room == NULL) {
        return 0;
    }

    portal = room->room_meta->portals_head;
    while (room != NULL) {
        MissionActor *first_actor = room->actors_head;
        if (first_actor != NULL) {
            total += GuardAI_FindRoomObstacle(flags, first_actor);
        }
        room = NULL;
        if (portal != NULL) {
            room = portal->target_room;
            portal = portal->next;
        }
    }
    return total;
}

s32 GuardAI_CanAcquireTarget(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    s32 clip_id;

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_PATROL:
        case GUARD_ALERT_COMBAT:
        case GUARD_ALERT_HOSTAGE:
            ai->anim_substate = GUARD_ALERT_NONE;
            guard->alert_type = GUARD_ALERT_NONE;
            return 1;

        case GUARD_ALERT_SEARCH:
        case GUARD_ALERT_SUSPICIOUS:
            clip_id = 0x25;
            break;

        case GUARD_ALERT_CROUCH:
        case GUARD_ALERT_PRONE:
            clip_id = 0x66;
            break;

        default:
            return 0;
    }

    ai->anim_substate = GUARD_ALERT_NONE;
    Anim_StartActorClip(guard, clip_id);
    GuardAI_SetState(guard, GUARD_STATE_RUSH_TARGET);
    return 0;
}

void GuardAI_StartAlertPursuit(void *guard_ptr) {
    MissionActor *guard = guard_ptr;

    if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
        Anim_StartActorClip(guard, 0x14D);
        GuardAI_SetState(guard, GUARD_STATE_STAND_WATCH);
    }
}

void GuardAI_StartCombatStance(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    s32 clip_id;

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_COMBAT:
        case GUARD_ALERT_HOSTAGE:
            guard->alert_type = GUARD_ALERT_PATROL;
            ai->anim_substate = GUARD_ALERT_PATROL;
            clip_id = (gGuardAI_SpawnGuard_Flag != 0) ? 0x14D : 0x129;
            break;

        case GUARD_ALERT_PATROL:
            guard->alert_type = GUARD_ALERT_PATROL;
            ai->anim_substate = GUARD_ALERT_PATROL;
            Anim_StartActorClip(guard, 0x124);
            return;

        case GUARD_ALERT_SEARCH:
        case GUARD_ALERT_SUSPICIOUS:
            clip_id = 0x25;
            ai->anim_substate = GUARD_ALERT_NONE;
            break;

        case GUARD_ALERT_CROUCH:
        case GUARD_ALERT_PRONE:
            clip_id = 0x66;
            ai->anim_substate = GUARD_ALERT_NONE;
            break;

        default:
            return;
    }

    Anim_StartActorClip(guard, clip_id);
    GuardAI_SetState(guard, GUARD_STATE_RUSH_TARGET);
}

void GuardAI_BeginDeathSequence(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;

    ai->dodge_flag = 0;
    ai->home_pos.x = 0.0f;
    ai->home_pos.y = 0.0f;
    ai->home_pos.z = 0.0f;
    guard->kind = ACTOR_KIND_DEAD_GUARD;
    guard->alert_type = GUARD_ALERT_DEAD;
    guard->alert_timer = 0.0f;
    ai->anim_substate = GUARD_ALERT_DEAD;
    GuardAI_SetState(guard, GUARD_STATE_STATE_133);
}

void GuardAI_TriggerDeathAnim(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    const u16 *clip_tbl = Mission_GetAnimClipTable(&gGuardAI_TriggerDeathAnim_Block);

    GuardAI_BeginDeathSequence(guard);
    Anim_StartActorClip(guard, clip_tbl[TwineRandom_Range(2)]);
}

void GuardAI_DropWeaponAndCollapse(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;

    ai->dodge_flag = 0;
    if ((guard->rig->weapon_slot != WEAPON_CLASS_HEAVY) || ((s32)ai->ai_flags >= 0)) {
        ai->ai_flags |= 0x80000000U;
        Weapon_SpawnDroppedFromActor(guard, 0, guard->rig->weapon_slot);
        Anim_SetActorAnimProfile(guard, 0);
    }
    Anim_StartActorClip(guard, 0x2D7);
    guard->alert_type = GUARD_ALERT_UNUSED_9;
    ai->anim_substate = GUARD_ALERT_UNUSED_9;
    if (ai->hit_count == 0) {
        ai->hit_count = (u8)guard->main_state;
    }
    guard->spawn_flags &= ~0x200U;
    if ((ai->ai_flags & 0x01E00000U) == 0x00200000U) {
        ai->patrol_points = NULL;
    }
    GuardAI_SetState(guard, GUARD_STATE_STATE_117);
}

s32 GuardAI_FindOpposingGuard(void **room_head, void *guard_ptr, void **best_out, f32 *dist_out) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *cur = *room_head;
    s32 found = 0;

    while (cur != NULL) {
        if ((cur->kind == ACTOR_KIND_GUARD) && (cur != guard) && (cur->room != NULL)) {
            u32 cur_team = cur->ai->ai_flags & 0x01E00000U;
            u32 my_team = ai->ai_flags & 0x01E00000U;
            s32 opposing = (((cur_team == 0x00400000U) && (my_team == 0x00200000U)) ||
                            ((cur_team == 0x00200000U) && (my_team == 0x00400000U)));

            if (opposing && ((Math_Fabsf(guard->pos.y - cur->pos.y) < 1.0f) || (guard->room == cur->room))) {
                f32 dist = Vec3_DistanceApprox(&guard->pos, &cur->pos);
                if (dist < *dist_out) {
                    found = 1;
                    *dist_out = dist;
                    *best_out = cur;
                }
            }
        }
        cur = cur->next;
    }
    return found;
}

s32 GuardAI_ActivateNearbyAlarm(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *cur = guard->room->actors_head;

    while (cur != NULL) {
        if ((cur->kind >= 0x5E) && (cur->kind < 0x61) &&
            ((GuardAI_IsWithinCylinderRange(guard, &cur->pos, 1.0f) & 0xFF) != 0) &&
            (Mission_GetStageAlertFlag(Mission_GetDoorState(cur)->lock_mask) == 0)) {
            cur->runtime_flags |= 0x800U;
            Anim_StartActorClip(guard, TwineRandom_Range(2) + 0x2F1);
            ai->ai_flags &= ~0x02000000U;
            GuardAI_SetState(guard, GUARD_STATE_STATE_135);
            return 1;
        }
        cur = cur->next;
    }
    return 0;
}

s32 GuardAI_MoveToAlarmSwitch(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    MissionActor *cur = guard->room->actors_head;
    s32 started = 0;

    while (cur != NULL) {
        if ((cur->kind >= 0x5E) && (cur->kind < 0x61) &&
            (Mission_GetStageAlertFlag(Mission_GetDoorState(cur)->lock_mask) == 0)) {
            GuardAiState *ai = guard->ai;

            ai->ai_flags |= 0x02000000U;
            if ((GuardAI_SteerAlongPath(guard, &cur->pos.x, 6, GUARD_STATE_MOVE_TO_COVER) & 0xFF) == 0) {
                started = 1;
                ai->dest_pos = cur->pos;
                ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                GuardAI_SetState(guard, GUARD_STATE_STATE_135);
            } else {
                GuardAI_ActivateNearbyAlarm(guard);
                if (guard->main_state != GUARD_STATE_MOVE_TO_COVER) {
                    started = 1;
                }
            }
        }
        cur = cur->next;
    }
    return started;
}

void *GuardAI_SelectCombatTarget(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    u8 mode = ai->behavior_mode;
    void *best_target = NULL;
    f32 best_dist;
    s32 found;
    u16 stamp;
    MissionRoomNode *root_room;
    RoomPortalNode *p1;

    if (mode == GUARD_MODE_RIVAL_30) {
        if (gGuardAI_ResetGlobalState_Value <= guard->alert_timer) {
            MissionActor *cur = guard->room->actors_head;
            while (cur != NULL) {
                if ((cur->kind == ACTOR_KIND_GUARD) && ((cur->ai->ai_flags & 0x01E00000U) == 0x00600000U)) {
                    return cur;
                }
                cur = cur->next;
            }
        }
        return NULL;
    }

    if (mode == GUARD_MODE_FRIENDLY_31) {
        MissionActor *cur = guard->room->actors_head;
        while (cur != NULL) {
            if ((cur->kind == ACTOR_KIND_GUARD) && ((cur->ai->ai_flags & 0x01E00000U) == 0x00800000U)) {
                return cur;
            }
            cur = cur->next;
        }
        return NULL;
    }

    if ((ai->ai_flags & 0x01E00000U) != 0x00200000U) {
        best_target = NULL;
        best_dist = 65536.0f;
    } else {
        MissionActor *player = Mission_GetPlayerActor();
        best_dist = Vec3_DistanceApprox(&guard->pos, &player->pos);
        best_target = player;
    }

    stamp = gCamera_RenderSceneForViewport_Counter + 1;
    gCamera_RenderSceneForViewport_Counter = stamp;
    found = 0;

    if (gGuardAI_SpawnGuard_Counter_1 != 0) {
        void *room_actors;
        root_room = guard->room;
        guard->runtime_flags &= 0xFFFE8FFFU;
        root_room->room_meta->visit_stamp = stamp;

        room_actors = root_room->actors_head;
        if ((GuardAI_FindOpposingGuard(&room_actors, guard, &best_target, &best_dist) & 0xFF) != 0) {
            found = 1;
            guard->runtime_flags |= 0x1000U;
        }

        p1 = root_room->room_meta->portals_head;
        while ((p1 != NULL) && !found) {
            if ((p1->portal_flags & 0x2000U) != 0) {
                MissionRoomNode *r1 = p1->target_room;
                RoomMeta *m1 = r1->room_meta;

                if (m1->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                    RoomPortalNode *p2 = m1->portals_head;
                    m1->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                    room_actors = r1->actors_head;
                    if ((GuardAI_FindOpposingGuard(&room_actors, guard, &best_target, &best_dist) & 0xFF) != 0) {
                        found = 1;
                        guard->runtime_flags |= 0x2000U;
                    }
                    while ((p2 != NULL) && !found) {
                        if ((p2->portal_flags & 0x2000U) != 0) {
                            MissionRoomNode *r2 = p2->target_room;
                            RoomMeta *m2 = r2->room_meta;

                            if (m2->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                                RoomPortalNode *p3 = m2->portals_head;
                                m2->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                                room_actors = r2->actors_head;
                                if ((GuardAI_FindOpposingGuard(&room_actors, guard, &best_target, &best_dist) & 0xFF) != 0) {
                                    found = 1;
                                    guard->runtime_flags |= 0x4000U;
                                }
                                while ((p3 != NULL) && !found) {
                                    if ((p3->portal_flags & 0x2000U) != 0) {
                                        MissionRoomNode *r3 = p3->target_room;
                                        RoomMeta *m3 = r3->room_meta;

                                        if (m3->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                                            m3->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                                            room_actors = r3->actors_head;
                                            if ((GuardAI_FindOpposingGuard(&room_actors, guard, &best_target, &best_dist) & 0xFF) != 0) {
                                                found = 1;
                                                guard->runtime_flags |= 0x8000U;
                                            }
                                        }
                                    }
                                    p3 = p3->next;
                                }
                            }
                        }
                        p2 = p2->next;
                    }
                }
            }
            p1 = p1->next;
        }
    }

    return best_target;
}

s32 GuardAI_CheckAndBroadcastAlert(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *player;

    if ((guard->runtime_flags & 0x3000U) == 0) {
        return 0;
    }

    player = Mission_GetPlayerActor();
    if ((GuardAI_IsWithinCylinderRange(guard, &player->pos, 2.0f) & 0xFF) == 0) {
        return 0;
    }

    if ((ai->ai_flags & 0x41E00000U) != 0x00200000U) {
        return 0;
    }

    switch ((GuardBehaviorMode)ai->behavior_mode) {
        case GUARD_MODE_LOOKOUT_3:
        case GUARD_MODE_PATROL_15:
        case GUARD_MODE_CHASE_35:
        case GUARD_MODE_SPECIAL_39:
        case GUARD_MODE_SPECIAL_40:
            GuardAI_EmitSightAlert(guard);
            return 0;

        case GUARD_MODE_LOOKOUT_4:
        case GUARD_MODE_LOOKOUT_5:
        case GUARD_MODE_LOOKOUT_6:
        case GUARD_MODE_LOOKOUT_7:
        case GUARD_MODE_LOOKOUT_8:
        case GUARD_MODE_LOOKOUT_10:
        case GUARD_MODE_LOOKOUT_11:
        case GUARD_MODE_PATROL_16:
        case GUARD_MODE_PATROL_17:
        case GUARD_MODE_ALLY_18:
        case GUARD_MODE_SCRIPTED_19:
        case GUARD_MODE_SCRIPTED_20:
        case GUARD_MODE_SPECIAL_43:
        case GUARD_MODE_SPECIAL_44:
            return 0;

        default:
            break;
    }

    switch ((PlayerWeaponRigId)player->rig->weapon_slot) {
        case RIG_ID_00:
        case RIG_ID_30:
        case RIG_ID_31:
        case RIG_ID_33:
        case RIG_ID_34:
        case RIG_ID_35:
        case RIG_ID_36:
        case RIG_ID_37:
        case RIG_ID_44:
        case RIG_ID_45:
        case RIG_ID_46:
        case RIG_ID_47:
        case RIG_ID_48:
        case RIG_ID_55:
        case RIG_ID_56:
            GuardAI_EmitSoundAlert(guard);
            ai->dest_pos = player->pos;
            GuardAI_SetState(guard, GUARD_STATE_PEEK_FIRE);
            return 0;

        default:
            Mission_PlayGuardInvestigateSfx(guard);
            GuardAI_SetState(guard, GUARD_STATE_SNIPER_WATCH);
            return 1;
    }
}
