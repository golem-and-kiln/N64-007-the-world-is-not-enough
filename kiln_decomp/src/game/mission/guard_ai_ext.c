/* Modular unit mission/guard_ai_ext: GuardAI_TurnTowardYaw, GuardAI_TurnTowardPoint, GuardAI_PlayIdleGesture and helpers. */

#include "game_api.h"
#include "mission/mission_and_effects.h"

static s32 GuardAI_CanStepInClip(MissionActor *guard, s32 clip_id);
static s32 GuardAI_ShouldSkipVisibilityCull(s16 main_state);

f32 GuardAI_TurnTowardYawStep(MissionActor *guard, s32 target_yaw, f32 turn_rate) {
    s32 diff = Angle_Diff12Bit((s32)guard->yaw, target_yaw);
    f32 step = (f32)diff * turn_rate;

    guard->yaw += step;
    return step;
}

void GuardAI_TurnTowardYaw(void *guard_ptr, s32 target_yaw, f32 turn_rate) {
    MissionActor *guard = guard_ptr;
    GuardAI_TurnTowardYawStep(guard, target_yaw, turn_rate);
}

void GuardAI_TurnTowardPoint(void *guard_ptr, void *target_pos, f32 turn_rate) {
    MissionActor *guard = guard_ptr;
    s32 target_yaw;

    GuardAI_ComputeYawToPoint(&guard->move_speed, target_pos, &target_yaw);
    GuardAI_TurnTowardYaw(guard, target_yaw, turn_rate);
}

s32 GuardAI_PlayIdleGestureImpl(MissionActor *guard) {
    GuardAiState *ai = guard->ai;
    WeaponBehaviorClass weapon_class = (WeaponBehaviorClass)Mission_GetWeaponConfig(guard->rig->weapon_slot)->behavior_class;

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_COMBAT:
            if ((ai->ai_flags & 0x40000000U) == 0) {
                GuardAI_StartCombatStance(guard);
                return 1;
            }
            if (weapon_class == WEAPON_CLASS_UNARMED) {
                const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_2);
                Anim_StartActorClip(guard, tbl[TwineRandom_Range(1)]);
                GuardAI_SetState(guard, GUARD_STATE_STATE_129);
                return 1;
            }
            if (weapon_class == WEAPON_CLASS_PISTOL) {
                const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_4);
                Anim_StartActorClip(guard, tbl[TwineRandom_Range(1)]);
                GuardAI_SetState(guard, GUARD_STATE_STATE_129);
                return 1;
            }
            if (weapon_class == WEAPON_CLASS_RIFLE) {
                const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_5);
                Anim_StartActorClip(guard, tbl[TwineRandom_Range(5)]);
                GuardAI_SetState(guard, GUARD_STATE_STATE_129);
                return 1;
            }
            Anim_StartActorClip(guard, 0x129);
            GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
            return 1;

        case GUARD_ALERT_PATROL:
            if ((guard->state_flags & 4U) == 0) {
                return 0;
            }
            if (weapon_class == WEAPON_CLASS_UNARMED) {
                const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_2);
                Anim_StartActorClip(guard, tbl[TwineRandom_Range(1)]);
                GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
                return 1;
            }
            if (weapon_class == WEAPON_CLASS_RIFLE) {
                const u16 *tbl = (ai->stance_type == GUARD_STANCE_STAND_1)
                    ? Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_3)
                    : Mission_GetAnimClipTable(&gGuardAI_PlayIdleGestureImpl_Block_1);
                s32 count = (ai->stance_type == GUARD_STANCE_STAND_1) ? 5 : 8;
                Anim_StartActorClip(guard, tbl[TwineRandom_Range(count)]);
                GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
                return 1;
            }
            return 0;

        default:
            return 0;
    }
}

void GuardAI_PlayIdleGesture(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAI_PlayIdleGestureImpl(guard);
}

void GuardAI_TryIdleGesture(void *guard_ptr) {
    MissionActor *guard = guard_ptr;

    if ((guard->rig->flags & 4) == 0) {
        GuardAI_PlayIdleGesture(guard);
    }
}

static s32 GuardAI_CanStepInClip(MissionActor *guard, s32 clip_id) {
    Vec3f step_pos;
    Vec3f hit_pos;
    Vec3f hit_normal;
    Vec3f slide_pos;
    Vec3f slide_normal;

    Anim_ComputeClipDisplacement(guard, clip_id, &step_pos);
    step_pos.x += guard->pos.x;
    step_pos.y += guard->pos.y;
    step_pos.z += guard->pos.z;

    if ((Light_CollectAffectingLights(&guard->pos, &step_pos, guard->room, &hit_pos, 0, 0, 0, 1, 0) & 0xFF) != 0) {
        hit_normal.x = guard->rig->torso_roll + 0.25f;
        hit_normal.y = 0.0f;
        hit_normal.z = 0.0f;
        if ((Collision_RaycastWorldFiltered(guard->room, &step_pos.x, &slide_pos, &slide_normal, hit_normal.x, 0, 0, 0) & 0xFF) != 0) {
            return 1;
        }
    }
    return 0;
}

s32 GuardAI_CanStepInDirection(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    return GuardAI_CanStepInClip(guard, 0);
}

s32 GuardAI_PickDodgeAnim(void *guard_ptr, void *anim_table_ptr, s32 count) {
    MissionActor *guard = guard_ptr;
    const DodgeAnimEntry *entries = anim_table_ptr;
    GuardAiState *ai = guard->ai;
    u8 max_weight = entries[count - 1].threshold;
    s32 attempt;

    for (attempt = 0; attempt < 3; attempt++) {
        u32 roll = (u32)TwineRandom_Range(max_weight);
        s32 i;

        for (i = 0; i < count - 1; i++) {
            if (roll <= entries[i + 1].threshold) {
                u16 clip_id = entries[i].clip_id;
                if (clip_id == 0) {
                    return 0;
                }
                if ((GuardAI_CanStepInClip(guard, clip_id) & 0xFF) != 0) {
                    ai->anim_substate = entries[i].anim_substate;
                    Anim_StartActorClip(guard, clip_id);
                    return 1;
                }
            }
        }
    }
    return 0;
}

void GuardAI_PlayFlinchAnim(void *guard_ptr) {
    MissionActor *guard = guard_ptr;

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
        case GUARD_ALERT_PATROL:
        case GUARD_ALERT_COMBAT: {
            const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_PlayFlinchAnim_Block);
            Anim_StartActorClip(guard, tbl[TwineRandom_Range(2)]);
            break;
        }
        case GUARD_ALERT_SEARCH:
            Anim_StartActorClip(guard, 0x1EB);
            break;
        case GUARD_ALERT_PRONE:
            Anim_StartActorClip(guard, 0x1ED);
            break;
        default:
            break;
    }
}

void GuardAI_UpdateEvasiveMove(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    f32 target_dist = 0.0f;
    s32 is_close;
    WeaponBehaviorClass weapon_class;

    if (ai->target != NULL) {
        target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->target->pos);
    }
    is_close = (target_dist < 10.0f) ? 1 : 0;

    if ((ai->ai_flags & 0x04000000U) != 0) {
        switch ((GuardAlertType)guard->alert_type) {
            case GUARD_ALERT_NONE:
                if ((GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_11), 2) & 0xFF) == 0) {
                    Anim_StartActorClip(guard, 0x14D);
                }
                return;
            case GUARD_ALERT_PATROL:
                GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_10), 2);
                return;
            case GUARD_ALERT_SEARCH:
                GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_12), 4);
                return;
            case GUARD_ALERT_COMBAT:
                GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_13), 2);
                return;
            case GUARD_ALERT_PRONE:
                GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_14), 2);
                return;
            default:
                return;
        }
    }

    weapon_class = (WeaponBehaviorClass)Mission_GetWeaponConfig(guard->rig->weapon_slot)->behavior_class;

    if ((ai->behavior_mode < GUARD_MODE_LOOKOUT_9) || ((ai->behavior_mode >= GUARD_MODE_LOOKOUT_12) && (ai->behavior_mode != GUARD_MODE_RIVAL_30))) {
        if (weapon_class == WEAPON_CLASS_MELEE) {
            GuardAI_PlayFlinchAnim(guard);
            return;
        }

        switch ((GuardAlertType)guard->alert_type) {
            case GUARD_ALERT_NONE:
                if (is_close != 0) {
                    if ((GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_3), 4) & 0xFF) == 0) {
                        Anim_StartActorClip(guard, 0x14D);
                    }
                } else {
                    if ((GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_2), 8) & 0xFF) == 0) {
                        Anim_StartActorClip(guard, 0x14D);
                    }
                }
                return;
            case GUARD_ALERT_PATROL:
                GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_1), 6);
                return;
            case GUARD_ALERT_SEARCH:
                if (is_close != 0) {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_5), 4);
                } else {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_4), 6);
                }
                return;
            case GUARD_ALERT_COMBAT:
                if (is_close != 0) {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_7), 2);
                } else {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_6), 9);
                }
                return;
            case GUARD_ALERT_PRONE:
                if (is_close != 0) {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_8), 2);
                } else {
                    GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_9), 5);
                }
                return;
            default:
                return;
        }
    }

    if (weapon_class == WEAPON_CLASS_MELEE) {
        GuardAI_PlayFlinchAnim(guard);
        return;
    }

    switch ((GuardAlertType)guard->alert_type) {
        case GUARD_ALERT_NONE:
            GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_16), 4);
            return;
        case GUARD_ALERT_PATROL:
            if ((GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_15), 4) & 0xFF) == 0) {
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                }
            }
            return;
        case GUARD_ALERT_SEARCH:
            GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_17), 4);
            return;
        case GUARD_ALERT_COMBAT:
            GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_18), 3);
            return;
        case GUARD_ALERT_PRONE:
            GuardAI_PickDodgeAnim(guard, Mission_GetDodgeAnimTable(&gGuardAI_UpdateEvasiveMove_Block_19), 3);
            return;
        default:
            return;
    }
}

void GuardAI_AimAtTarget(void *guard_ptr, void *target_pos_ptr, void *target_rot_ptr, s32 fire_flags) {
    MissionActor *guard = guard_ptr;
    const Vec3f *target_pos = target_pos_ptr;
    f32 *dist_out = target_rot_ptr;
    GuardAiState *ai = guard->ai;
    f32 speed_scale;
    f32 cur_dist;
    f32 step_mult = 0.0f;
    s32 clip_id = 0;
    f32 move_step;

    speed_scale = (f32)(Mission_QueryWeaponSecondaryStat(guard->rig->anim_state) & 0xFF) * 0.01f;
    cur_dist = Vec3_DistanceXZApprox(&guard->pos, Mission_UnconstVec3f(target_pos));
    if (cur_dist < *dist_out) {
        *dist_out = cur_dist;
    }

    if ((guard->alert_type < GUARD_ALERT_NONE) ||
        ((guard->alert_type >= GUARD_ALERT_SEARCH) && (guard->alert_type != GUARD_ALERT_COMBAT))) {
        GuardAI_CanAcquireTarget(guard);
        return;
    }

    switch ((GuardAimStep)fire_flags) {
        case AIM_STEP_SINGLE:
        case AIM_STEP_AUTO:
        default:
            step_mult = 0.12061068f;
            clip_id = 7;
            break;
        case AIM_STEP_RAPID:
            step_mult = 0.12061068f;
            clip_id = 0x165;
            break;
        case AIM_STEP_BURST_HOLD:
            break;
        case AIM_STEP_HEAVY:
            step_mult = 0.15752044f;
            clip_id = 0x16B;
            break;
        case AIM_STEP_SPRAY:
            step_mult = 0.15752044f;
            clip_id = 0x1FD;
            break;
        case AIM_STEP_SNIPER:
            step_mult = 0.04785334f;
            clip_id = 2;
            break;
    }

    move_step = speed_scale * step_mult;
    Anim_StartActorClip(guard, clip_id & 0xFFFF);
    guard->alert_type = GUARD_ALERT_COMBAT;
    ai->anim_substate = GUARD_ALERT_COMBAT;

    {
        f32 remaining = *dist_out - move_step;
        f32 dx = target_pos->x - guard->pos.x;
        f32 dz = target_pos->z - guard->pos.z;

        if ((remaining * 4.0f) < move_step) {
            *dist_out = 0.0f;
        } else {
            f32 desired_yaw;
            *dist_out = remaining;
            if ((dx == 0.0f) && (dz == 0.0f)) {
                desired_yaw = guard->yaw;
            } else {
                desired_yaw = Math_Atan2Fast(dx, dz) * 651.8986f;
            }
            GuardAI_TurnTowardYaw(guard, (s32)desired_yaw, 0.2f);
        }
    }

    guard->pos.x += move_step * Math_CosBinaryAngle(guard->yaw);
    guard->pos.z += move_step * Math_SinBinaryAngle(guard->yaw);
    guard->rig->torso_yaw = move_step;
    Math_Fabsf(move_step);
}

s32 GuardAI_UpdateWeaponBurst(void *guard_ptr, void *target_pos_ptr) {
    MissionActor *guard = guard_ptr;
    const Vec3f *target_pos = target_pos_ptr;
    GuardAiState *ai = guard->ai;
    const WeaponConfig *weapon_cfg = Mission_GetWeaponConfig(guard->rig->weapon_slot);
    Vec3f aim_target = *target_pos;
    Vec3f shot_angles;
    f32 spread_base;
    f32 spread_amt;
    s32 fire_flags;
    u32 pellet_idx;

    if ((ai->hearing_pct == -1) && (ai->burst_delay == 0)) {
        if (weapon_cfg->fire_sfx_id != 0) {
            ai->voice_handle = Mission_PlaySfxAtPos(weapon_cfg->fire_sfx_id, &guard->pos);
        }
        ai->burst_delay = (s16)(TwineRandom_Range(weapon_cfg->burst_count_max) + 1);
        ai->burst_remaining = (s16)weapon_cfg->fire_interval;
    } else if (ai->burst_remaining > 0) {
        ai->burst_remaining -= 1;
        if (ai->burst_remaining != 0) {
            return 1;
        }
        ai->burst_delay -= 1;
        if (ai->burst_delay <= 0) {
            ai->burst_remaining = 0;
            ai->hearing_pct = 0xF;
            GuardAI_StopVoiceSound(guard);
            return 0;
        }
        ai->burst_remaining = (s16)weapon_cfg->fire_interval;
    } else {
        return 1;
    }

    {
        ActorModelInstance *model = guard->rig->model_inst;
        f32 dx = aim_target.x - model->muzzle_offset.x;
        f32 dy = aim_target.y - model->muzzle_offset.y;
        f32 dz = aim_target.z - model->muzzle_offset.z;

        shot_angles.x = -(Math_Atan2Fast(dy, Vec2_LengthApprox(dx, dz)) * 651.8986f);
        shot_angles.y = (f32)(s32)(Math_Atan2Fast(dx, dz) * 651.8986f);
        shot_angles.z = 0.0f;
    }

    if (ai->behavior_mode == GUARD_MODE_LOOKOUT_9) {
        switch ((DifficultyLevel)gOvl_Difficulty[0]) {
            case DIFFICULTY_SECRET_AGENT:
                spread_base = 36.125f;
                break;
            case DIFFICULTY_00_AGENT:
                spread_base = 31.875f;
                break;
            default:
                spread_base = 42.5f;
                break;
        }
    } else if (guard->rig->weapon_slot == 0x1B) {
        spread_base = (gOvl_Difficulty[0] == DIFFICULTY_00_AGENT) ? 56.25f : 75.0f;
    } else {
        switch ((DifficultyLevel)gOvl_Difficulty[0]) {
            case DIFFICULTY_SECRET_AGENT:
                spread_base = 72.25f;
                break;
            case DIFFICULTY_00_AGENT:
                spread_base = 63.75f;
                break;
            default:
                spread_base = 85.0f;
                break;
        }
    }

    spread_amt = spread_base * (1.0f - ((f32)(Mission_QueryWeaponRangeOrSpeed(guard->rig->anim_state) & 0xFF) * 0.01f));
    shot_angles.x += Random_FloatSigned(2.0f * spread_amt, spread_amt);
    shot_angles.y += Random_FloatSigned(2.0f * spread_amt, spread_amt);

    fire_flags = ((ai->ai_flags & 0x01E00000U) == 0x00400000U) ? 0xA0000 : 0xDE000;
    for (pellet_idx = 0; pellet_idx < weapon_cfg->pellets_per_shot; pellet_idx++) {
        MissionActorRig *rig = guard->rig;
        Projectile_SpawnAndFire(-1, guard, Mission_GetWeaponConfigMutable(rig->weapon_slot),
            &rig->model_inst->muzzle_offset, &shot_angles, 0, fire_flags);
    }

    Mission_BroadcastFlagToNearbyRooms(&guard->pos, guard->room, 0x10000, weapon_cfg->alert_radius);
    guard->rig->model_entry = ModelAsset_GetEntry(weapon_cfg->muzzle_model, weapon_cfg->muzzle_scale);
    return 1;
}

void GuardAI_ResetCombatCounters(void) {
    u16 saved_alert = gGuardAI_ResetGlobalState_State_2;

    gGuardAI_FireWeaponAtTarget_Counter = 0;
    gGuardAI_RunPostUpdate_Counter_2 = 0;
    gGuardAI_RunPostUpdate_Counter_1 = 0;
    gGuardAI_ResetGlobalState_State_2 = 0;
    gGuardAI_ResetCombatCounters_Counter = 0;
    gGuardAI_ResetGlobalState_State_1 = saved_alert;
    if (gGuardAI_EmitSightAlert_Flag > 0) {
        gGuardAI_EmitSightAlert_Flag -= 1;
    }
}

s32 GuardAI_SteerAlongPath(void *guard_ptr, f32 *target_pos_ptr, s32 speed_mode, s32 flags) {
    MissionActor *guard = guard_ptr;
    const Vec3f *target_pos = (const Vec3f *)target_pos_ptr;
    GuardAiState *ai = guard->ai;
    MissionRoomNode *room = guard->room;
    Vec3f dir;
    f32 dist;

    dir.x = target_pos->x - guard->pos.x;
    dir.y = target_pos->y - guard->pos.y;
    dir.z = target_pos->z - guard->pos.z;
    dist = Vec3_Normalize(&dir, &dir);
    if (dist < 0.01f) {
        return 0;
    }

    if ((Collision_FindFloorBelowPoint(room, &guard->pos.x, &dir, dist) & 0xFF) == 0) {
        return 0;
    }

    {
        PlayerActor *active_view = Mission_GetActivePlayerView();
        ActorRenderBounds *bounds = active_view->bounds;
        f32 x_min = bounds->min_x - 0.55f;
        f32 x_max = bounds->max_x + 0.55f;
        f32 y_min = bounds->min_y - 0.55f;
        f32 y_max = bounds->max_y + 0.55f;
        f32 z_min = bounds->min_z - 0.55f;
        f32 z_max = bounds->max_z + 0.55f;
        TwineMatrix4f rot_mat;
        TwineMatrix4f inv_mat;
        Vec3f local_target;
        Vec3f probe_pts[8];
        s32 i;
        s32 best_through = -1;
        s32 best_partial = -1;
        f32 best_through_dist = 65536.0f;
        f32 best_partial_dist = 65536.0f;

        probe_pts[0].x = x_min; probe_pts[0].y = y_min; probe_pts[0].z = z_min;
        probe_pts[1].x = x_max; probe_pts[1].y = y_min; probe_pts[1].z = z_min;
        probe_pts[2].x = x_max; probe_pts[2].y = y_max; probe_pts[2].z = z_min;
        probe_pts[3].x = x_min; probe_pts[3].y = y_max; probe_pts[3].z = z_min;
        probe_pts[4].x = x_min; probe_pts[4].y = y_min; probe_pts[4].z = z_max;
        probe_pts[5].x = x_max; probe_pts[5].y = y_min; probe_pts[5].z = z_max;
        probe_pts[6].x = x_max; probe_pts[6].y = y_max; probe_pts[6].z = z_max;
        probe_pts[7].x = x_min; probe_pts[7].y = y_max; probe_pts[7].z = z_max;

        Mission_BuildActorMatrices(active_view, &rot_mat, &inv_mat);
        local_target.x = target_pos->x - active_view->pos.x;
        local_target.y = target_pos->y - active_view->pos.y;
        local_target.z = target_pos->z - active_view->pos.z;
        Math_Matrix3x3RotateVec3InPlace(&inv_mat, &local_target);

        if (((WorldRoom_ContainsActorPos(&local_target, active_view) & 0xFF) != 0) && (flags != 0)) {
            GuardAI_SetState(guard, (s16)flags);
            return 1;
        }

        for (i = 0; i < 8; i++) {
            Math_Matrix3x3RotateVec3InPlace(&rot_mat, &probe_pts[i]);
            probe_pts[i].x += active_view->pos.x;
            probe_pts[i].y = guard->pos.y;
            probe_pts[i].z += active_view->pos.z;
        }

        for (i = 0; i < 8; i++) {
            f32 seg1_len;
            dir.x = probe_pts[i].x - guard->pos.x;
            dir.y = probe_pts[i].y - guard->pos.y;
            dir.z = probe_pts[i].z - guard->pos.z;
            seg1_len = Vec3_Normalize(&dir, &dir);

            if (((Collision_FindFloorBelowPoint(room, &guard->pos.x, &dir, seg1_len) & 0xFF) == 0) &&
                ((Mission_SweepRoomWithTriTest(room, &guard->pos.x, &dir.x, 0, seg1_len, 0, 1, 0) & 0xFF) == 0)) {
                f32 seg2_len;
                dir.x = target_pos->x - probe_pts[i].x;
                dir.y = target_pos->y - probe_pts[i].y;
                dir.z = target_pos->z - probe_pts[i].z;
                seg2_len = Vec3_Normalize(&dir, &dir);

                if (((Collision_FindFloorBelowPoint(room, &probe_pts[i].x, &dir, seg2_len) & 0xFF) == 0) &&
                    ((Mission_SweepRoomWithTriTest(room, &probe_pts[i].x, &dir.x, 0, seg2_len, 0, 1, 0) & 0xFF) == 0)) {
                    f32 total_d = Vec3_DistanceXZApprox(&guard->pos, &probe_pts[i]) + Vec3_DistanceXZApprox(Mission_UnconstVec3f(target_pos), &probe_pts[i]);
                    if (total_d < best_through_dist) {
                        best_through = i;
                        best_through_dist = total_d;
                    }
                } else {
                    f32 partial_d = Vec3_DistanceXZApprox(Mission_UnconstVec3f(target_pos), &probe_pts[i]);
                    if (partial_d < best_partial_dist) {
                        best_partial = i;
                        best_partial_dist = partial_d;
                    }
                }
            }
        }

        if (best_through != -1) {
            f32 step_d;
            ai->dest_pos = probe_pts[best_through];
            step_d = Vec3_DistanceXZApprox(&guard->pos, &probe_pts[best_through]);
            ai->target_dist = step_d;
            ai->step_dist = step_d;
            GuardAI_SetState(guard, (s16)speed_mode);
            return 1;
        }

        if (best_partial != best_through) {
            f32 step_d;
            ai->dest_pos = probe_pts[best_partial];
            step_d = Vec3_DistanceXZApprox(&guard->pos, &probe_pts[best_partial]);
            ai->target_dist = step_d;
            ai->step_dist = step_d;
            GuardAI_SetState(guard, (s16)speed_mode);
            return 1;
        }

        if (flags != 0) {
            MissionActor *target = ai->target;
            if (target != NULL) {
                ai->dest_pos = target->pos;
                if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
                    Anim_StartActorClip(guard, 0x14D);
                    GuardAI_SetState(guard, (s16)flags);
                }
            }
            return 1;
        }
    }

    return 0;
}

s32 GuardAI_IsWithinCylinderRange(void *guard_ptr, void *pos_ptr, f32 max_dist) {
    MissionActor *guard = guard_ptr;
    const Vec3f *pos = pos_ptr;

    if ((Math_Fabsf(pos->y - guard->pos.y) < 2.0f) && (Vec3_DistanceApprox(Mission_UnconstVec3f(pos), &guard->pos) < max_dist)) {
        return 1;
    }
    return 0;
}

s32 GuardAI_CanDetectFootsteps(void *guard_ptr, void *pos_ptr, f32 max_dist) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    const f32 *sight_ranges = Mission_GetDifficultySightRanges();
    u8 mode = ai->behavior_mode;
    f32 scale;

    if ((mode == GUARD_MODE_LOOKOUT_9) || (mode == GUARD_MODE_LOOKOUT_10) || (mode == GUARD_MODE_LOOKOUT_11)) {
        scale = 1.0f;
    } else if ((ai->ai_flags & 0x40000000U) != 0) {
        scale = 0.95f;
    } else if ((ai->ai_flags & 0x20000000U) != 0) {
        scale = 0.75f;
    } else {
        scale = 0.25f;
    }

    return GuardAI_IsWithinCylinderRange(guard, pos_ptr, sight_ranges[gGuardAI_UpdateAwareness_State] * scale * max_dist);
}

s32 GuardAI_HasLineOfSightToActor(void *guard_ptr, void *target_actor_ptr) {
    MissionActor *guard = guard_ptr;
    MissionActor *target = target_actor_ptr;
    GuardAiState *ai;
    const f32 *sight_ranges;
    u8 mode;
    f32 base_range;
    f32 min_range;
    f32 scaled_range;
    s32 unused_yaw;
    Vec3f hit_pos;

    if ((target == NULL) || (target->rig == NULL)) {
        return 0;
    }

    ai = guard->ai;
    sight_ranges = Mission_GetDifficultySightRanges();
    mode = ai->behavior_mode;

    if ((mode == GUARD_MODE_LOOKOUT_9) || (mode == GUARD_MODE_LOOKOUT_10) || (mode == GUARD_MODE_LOOKOUT_11)) {
        base_range = sight_ranges[gGuardAI_UpdateAwareness_State];
    } else if ((ai->ai_flags & 0x40000000U) != 0) {
        base_range = 256.0f;
    } else {
        f32 scale = ((ai->ai_flags & 0x20000000U) != 0) ? 0.75f : 0.25f;
        base_range = sight_ranges[gGuardAI_UpdateAwareness_State] * scale;
    }

    scaled_range = base_range * ((f32)(target->tint_b + target->tint_r + target->tint_g) * 0.0013071896f);
    min_range = sight_ranges[gGuardAI_UpdateAwareness_State] * 0.1f;
    if (scaled_range < min_range) {
        scaled_range = min_range;
    }

    if ((GuardAI_CheckSightConeAndDist(guard, &target->pos, &unused_yaw, scaled_range) & 0xFF) != 0) {
        s32 bone_idx = TwineRandom_Range(target->rig->posture);
        return (Light_CollectAffectingLights(
                    &guard->rig->model_inst->eye_pos,
                    Mission_GetRigProfilePoint(target->rig, bone_idx),
                    guard->room, &hit_pos, 0, 0, 0, 1, 0) & 0xFF) != 0;
    }

    return 0;
}

s32 GuardAI_UpdateTargetTracking(void *guard_ptr, s32 force_check) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *target;

    if (guard->rig->weapon_slot == 0) {
        return 0;
    }

    target = ai->target;
    if (target == NULL) {
        return 0;
    }

    if (((force_check & 0xFF) == 0) && (TwineRandom_Range(15) != 0)) {
        return 0;
    }

    if ((GuardAI_HasLineOfSightToActor(guard, target) & 0xFF) == 0) {
        return 0;
    }

    GuardAI_EmitSightAlert(guard);
    if ((gPlayer_GlobalSwitchRenderFlag[0] != 0) && ((GuardAI_MoveToAlarmSwitch(guard) & 0xFF) != 0)) {
        return 1;
    }

    ai->dest_pos.x = target->pos.x + ((target->pos.x - guard->pos.x) * 0.5f) + Random_FloatSigned(2.0f, 1.0f);
    ai->dest_pos.y = target->pos.y + ((target->pos.y - guard->pos.y) * 0.5f);
    ai->dest_pos.z = target->pos.z + ((target->pos.z - guard->pos.z) * 0.5f) + Random_FloatSigned(2.0f, 1.0f);
    ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);

    {
        f32 roll = (ai->target_dist > 5.0f) ? Random_Float(ai->target_dist * 3.0f) : 0.0f;
        if ((ai->behavior_mode == GUARD_MODE_LOOKOUT_9) ||
            (ai->behavior_mode == GUARD_MODE_LOOKOUT_10) ||
            (ai->behavior_mode == GUARD_MODE_LOOKOUT_11) ||
            (ai->behavior_mode == GUARD_MODE_RIVAL_30)) {
            roll = 0.0f;
        }
        if ((roll < 8.0f) && ((guard->rig->flags & 8) != 0)) {
            GuardAI_UpdateEvasiveMove(guard);
            GuardAI_SetState(guard, GUARD_STATE_CHASE_VEHICLE);
            return 1;
        }
    }

    if ((guard->alert_type >= GUARD_ALERT_NONE) &&
        ((guard->alert_type < GUARD_ALERT_SEARCH) || (guard->alert_type == GUARD_ALERT_COMBAT))) {
        f32 t = (f32)(u32)TwineRandom_Range(0) + 0.25f;
        ai->dest_pos.x = guard->pos.x + ((target->pos.x - guard->pos.x) * t);
        ai->dest_pos.y = guard->pos.y + ((target->pos.y - guard->pos.y) * t);
        ai->dest_pos.z = guard->pos.z + ((target->pos.z - guard->pos.z) * t);

        if (target->room == guard->room) {
            if ((GuardAI_SteerAlongPath(guard, &ai->dest_pos.x, 6, GUARD_STATE_MOVE_TO_COVER) & 0xFF) == 0) {
                ai->target_dist = Vec3_DistanceXZApprox(&guard->pos, &ai->dest_pos);
                GuardAI_SetState(guard, GUARD_STATE_RETREAT);
            }
            return 1;
        }
        GuardAI_SetState(guard, GUARD_STATE_GUARD_HOSTAGE);
        return 1;
    }

    GuardAI_StartAlertPursuit(guard);
    return 0;
}

s32 GuardAI_IsTargetInViewAngle(void *guard_ptr, void *target_actor_ptr, void *unused_arg) {
    MissionActor *guard = guard_ptr;
    MissionActor *target = target_actor_ptr;
    const Vec3f *fallback_pos = unused_arg;
    Vec3f aim_pos;
    s32 yaw_err;

    if (gGuardAI_IsTargetInViewAngle_Buffer[0] != 0) {
        return 1;
    }

    if (target != NULL) {
        if ((target->kind == ACTOR_KIND_PLAYER) || (target->kind == ACTOR_KIND_DEAD_PLAYER)) {
            CameraState *cam = Mission_GetCameraSlot(target->ai->player_index);
            aim_pos = cam->view_pos;
            aim_pos.y -= 0.1f;
        } else {
            aim_pos = target->pos;
            aim_pos.y += 0.5f;
        }
    } else if (fallback_pos != NULL) {
        aim_pos = *fallback_pos;
    } else {
        return 1;
    }

    if (guard->rig->anim_state != 0x72) {
        yaw_err = Anim_UpdateActorBlendAndHeading(guard, &aim_pos, 1, 0x40);
    } else {
        yaw_err = 0;
    }
    Anim_UpdateActorBlendAndHeading(guard, &aim_pos, 0, 0xFA);
    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
    return (Math_AbsS32(yaw_err) < 0x1AA) ? 1 : 0;
}

s32 GuardAI_VerifyAndPursueTarget(void *guard_ptr, s32 flags) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    MissionActor *target = ai->target;

    if (target != NULL) {
        if ((u32)(target->kind - 1) < 2U) {
            return 0;
        }
        GuardAI_StopVoiceSound(guard);
        ai->target = NULL;
        if ((flags & 0xFF) == 0) {
            return 1;
        }
        if ((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) {
            Anim_StartActorClip(guard, 0x14D);
            GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
        }
        return 1;
    }

    if (((GuardAI_CanAcquireTarget(guard) & 0xFF) != 0) && ((flags & 0xFF) != 0)) {
        Anim_StartActorClip(guard, 0x14D);
        GuardAI_SetState(guard, GUARD_STATE_STAND_READY);
    }
    return 1;
}

void GuardAI_UpdateAlertTimers(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    s32 clip_id;
    s16 next_state;
    s32 set_alert_flag = 0;

    Anim_SetActorMaskBits(guard, 0);
    ai->behavior_mode = GUARD_MODE_DEFAULT;

    switch ((GuardStanceType)ai->stance_type) {
        case GUARD_STANCE_STAND_1: {
            const u16 *tbl = Mission_GetAnimClipTable(&gGuardAI_UpdateAlertTimers_Block);
            clip_id = tbl[TwineRandom_Range(2)];
            next_state = GUARD_STATE_STATE_173;
            set_alert_flag = 1;
            break;
        }
        case GUARD_STANCE_STAND_2:
            clip_id = 0x2AC;
            guard->alert_type = GUARD_ALERT_FLEE;
            next_state = GUARD_STATE_DEAD;
            break;
        case GUARD_STANCE_CROUCH_3:
            clip_id = 0x2AD;
            guard->alert_type = GUARD_ALERT_FLEE;
            next_state = GUARD_STATE_DEAD;
            break;
        case GUARD_STANCE_PRONE_5:
            clip_id = 0x3C2;
            next_state = GUARD_STATE_DEAD;
            set_alert_flag = 1;
            break;
        case GUARD_STANCE_PRONE_6:
            clip_id = 0x3C4;
            next_state = GUARD_STATE_DEAD;
            set_alert_flag = 1;
            break;
        case GUARD_STANCE_COVER_7:
            guard->alert_type = GUARD_ALERT_FLEE;
            next_state = GUARD_STATE_STATE_163;
            clip_id = ((ai->ai_flags & 0x01E00000U) == 0x00600000U) ? 0x217 : 0x214;
            break;
        case GUARD_STANCE_CROUCH_4:
        default:
            clip_id = 0x4D;
            next_state = GUARD_STATE_PATROL;
            set_alert_flag = 1;
            ai->anim_substate = GUARD_ALERT_PRONE;
            guard->alert_type = GUARD_ALERT_PRONE;
            break;
    }

    Anim_StartActorClip(guard, clip_id);
    if (set_alert_flag != 0) {
        ai->ai_flags |= 0x40000000U;
    }
    GuardAI_SetState(guard, next_state);
}

void GuardAI_ResetToIdleState(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;

    GuardAI_StopVoiceSound(guard);
    switch ((GuardBehaviorMode)ai->behavior_mode) {
        case GUARD_MODE_SENTRY_2:
        case GUARD_MODE_LOOKOUT_3:
        case GUARD_MODE_PATROL_15:
        case GUARD_MODE_SCIENTIST_23:
        case GUARD_MODE_VIP_24:
        case GUARD_MODE_TECH_25:
        case GUARD_MODE_CHASE_35:
        case GUARD_MODE_TURRET_36:
        case GUARD_MODE_COMMANDO_37:
        case GUARD_MODE_SPECIAL_41:
            GuardAI_SetState(guard, GUARD_STATE_FALLING_DEAD);
            break;

        default:
            GuardAI_SetState(guard, GUARD_STATE_FLINCH_REACT);
            break;
    }
}

void GuardAI_UpdatePhysicsStep(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    GuardAiState *ai = guard->ai;
    Vec3f steer_dir;

    Vec3_Add(&ai->home_pos, &guard->pos, &guard->pos);
    Vec3_Scale(&ai->home_pos, 0.95f, &ai->home_pos);

    if ((guard->runtime_flags & 0x22U) != 0) {
        f32 speed;
        Vec3_Sub(&guard->pos, &ai->alert_pos, &steer_dir);
        Vec3_Normalize(&steer_dir, &steer_dir);
        Vec3_Scale(&steer_dir, 0.075f, &steer_dir);
        Vec3_Add(&steer_dir, &ai->home_pos, &ai->home_pos);
        speed = Vec3_Normalize(&ai->home_pos, &ai->home_pos);
        if ((f64)speed > 0.07500000298023224) {
            speed = 0.075f;
        }
        Vec3_Scale(&ai->home_pos, speed, &ai->home_pos);
    }
}

void GuardAI_PlayFallOrDeathAnim(void *guard_ptr) {
    MissionActor *guard = guard_ptr;
    u16 clip_id = 0x209;

    if ((guard->rig->weapon_slot == WEAPON_CLASS_UNARMED) &&
        ((guard->ai->ai_flags & 0x01E00000U) != 0x00600000U)) {
        Anim_SetActorAnimProfile(guard, 4);
        if (guard->rig->weapon_slot != WEAPON_CLASS_UNARMED) {
            clip_id = 0x208;
        }
    }
    Anim_StartActorClip(guard, clip_id);
}

static s32 GuardAI_ShouldSkipVisibilityCull(s16 main_state) {
    switch ((GuardMainState)main_state) {
        case GUARD_STATE_IDLE:
        case GUARD_STATE_COMBAT_AIM_WAIT:
        case GUARD_STATE_PATROL_ROUTE:
        case GUARD_STATE_PATROL_STOP:
        case GUARD_STATE_STAND_TALK:
        case GUARD_STATE_CROUCH_IDLE:
        case GUARD_STATE_FLINCH_REACT:
        case GUARD_STATE_KNOCKBACK:
        case GUARD_STATE_FALLING_DEAD:
        case GUARD_STATE_WAIT_ALARM:
        case GUARD_STATE_SCRIPTED_41:
        case GUARD_STATE_SCRIPTED_42:
        case GUARD_STATE_SCRIPTED_43:
        case GUARD_STATE_SCRIPTED_44:
        case GUARD_STATE_SIDESTEP:
        case GUARD_STATE_THROW_GRENADE:
        case GUARD_STATE_ROLL_DODGE:
        case GUARD_STATE_ALLY_WAIT:
        case GUARD_STATE_SENTRY_SCAN:
        case GUARD_STATE_SENTRY_FIRE:
        case GUARD_STATE_RADIO_CALL:
        case GUARD_STATE_STATE_79:
        case GUARD_STATE_STATE_117:
        case GUARD_STATE_STATE_118:
        case GUARD_STATE_STATE_119:
        case GUARD_STATE_STATE_124:
        case GUARD_STATE_STATE_125:
        case GUARD_STATE_STATE_133:
        case GUARD_STATE_STATE_149:
        case GUARD_STATE_STATE_161:
        case GUARD_STATE_STATE_162:
        case GUARD_STATE_STATE_173:
            return 1;

        default:
            return 0;
    }
}

s32 GuardAI_CheckActiveOrCull(MissionActor *guard, s32 *advance_flag_out) {
    GuardAiState *ai = guard->ai;

    guard->state_flags &= ~1U;
    if ((guard->room != NULL) && ((WorldRoom_ContainsPoint(&guard->pos.x, guard->room) & 0xFF) == 0)) {
        Actor_UpdateRoomMembership(guard);
    }

    if (guard->main_state == GUARD_STATE_INIT_SPAWN) {
        if (Mission_GetStageAlertFlag(ai->patrol_loop_flag) == ai->squad_role) {
            return 0;
        }
        return 1;
    }

    if (GuardAI_ShouldSkipVisibilityCull(guard->main_state) != 0) {
        return 1;
    }

    if ((ai->behavior_mode == GUARD_MODE_RIVAL_30) && (ai->target != NULL) && ((ai->ai_flags & 0x40000000U) != 0)) {
        if ((ai->ai_flags & 0x40000000U) != 0) {
            gGuardAI_ResetGlobalState_State_2 += 1;
        }
        return 1;
    }

    if (ai->behavior_mode == GUARD_MODE_SPECIAL_40) {
        if ((ai->ai_flags & 0x40000000U) != 0) {
            gGuardAI_ResetGlobalState_State_2 += 1;
        }
        return 1;
    }

    if (((guard->state_flags & 4U) == 0) && ((guard->runtime_flags & 0x7006U) == 0)) {
        GuardAI_StopVoiceSound(guard);
        guard->runtime_flags &= 1U;
        if ((guard->runtime_flags & 0x01000000U) != 0) {
            *advance_flag_out = 1;
            return 2;
        }
        return 0;
    }

    if ((ai->ai_flags & 0x40000000U) != 0) {
        gGuardAI_ResetGlobalState_State_2 += 1;
    }
    return 1;
}

s32 GuardAI_IsBehaviorModeDamageImmune(u8 mode) {
    if ((mode >= GUARD_MODE_LOOKOUT_6) && (mode < GUARD_MODE_LOOKOUT_9)) {
        return 1;
    }
    if ((mode == GUARD_MODE_LOOKOUT_4) || (mode == GUARD_MODE_ALLY_18)) {
        return 1;
    }
    return 0;
}
