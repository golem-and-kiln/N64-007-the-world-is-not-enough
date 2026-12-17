/* Modular unit overlays/ovl12_falling_out_core: Ovl12_Mission_DestroyChaseVehicle, Ovl12_Mission_InitChaseVehicle, Ovl12_Mission_UpdateChaseVehicle and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

static f32 sSkiDifficultyFactors[3] = { 0.25f, 0.5f, 0.75f };
static f32 sSkiLateralBounds[3] = { -10.0f, -20.0f, -30.0f };
static Vec3f sRiderOffsetLeft = { -0.585f, 0.75f, 0.35f };
static Vec3f sRiderOffsetRight = { 0.585f, 0.75f, 0.35f };
static Vec3f sRiderOffsetSingle = { 0.0f, 0.75f, 0.35f };
static void * Ovl12_Mission_SpawnChaseVehicleInternal(s32 vehicle_type, void * pos, void * rot, void * spawn_desc, s32 path_ptr, s32 point_count);

void Ovl12_Mission_DestroyChaseVehicle(void * vehicle_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(vehicle_actor);

    if (gGuardAI_ResetGlobalState_Counter == 0) {
        gGuardAI_ResetGlobalState_Counter += 1;
        Ovl12_Mission_SpawnChaseVehicleInternal(OVL_CHASE_VEHICLE_SNOWMOBILE, &actor->pos, &actor->rot, NULL, 0, 0);
    }
    GuardAI_StopVoiceSound(actor);
    actor->state_flags |= 1U;
}

void Ovl12_Mission_InitChaseVehicle(void * vehicle_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(vehicle_actor);
    OvlSkiGuardData * guard_data = Ovl_SkiGuardData(actor);

    if (gGuardAI_StepMainState_Counter_1 < 3U) {
        Anim_InitActorRig(actor, 0x60, 1, -1);
        guard_data->mount_role = 4U;
        Ovl_InitWalker(actor, &guard_data->walker);
        guard_data->walker->speed = 1.6f;
        guard_data->active_time = 0.0f;
        guard_data->air_time = 0.0f;
        guard_data->boost_cooldown = 0.0f;
        gGuardAI_StepMainState_Counter_1 += 1U;
        guard_data->saved_profile = (u8)actor->collision->contact_id;
        Anim_SetActorAnimProfile(actor, 0);
        Ovl_SfxPlayMissionAlarm(&actor->pos);
        GuardAI_SetState(actor, 0x36);
        return;
    }
    GuardAI_StopVoiceSound(actor);
    actor->state_flags |= 1U;
}

void Ovl12_Mission_UpdateChaseVehicle(void * vehicle_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(vehicle_actor);
    OvlSkiGuardData * guard_data = Ovl_SkiGuardData(actor);
    OvlTrackWalker * walker = guard_data->walker;
    OvlTrackWalker * player_walker = Ovl_PlayerTrackWalker();
    f32 player_speed = player_walker->speed;
    f32 progress_diff;
    f32 steer_bias = 0.0f;
    f32 target_speed;
    f32 swap_tmp;
    Vec3f spray_pos;
    u32 idx_a;
    u32 idx_b;
    s16 clip_id;
    s32 airborne;

    progress_diff = (f32)Ovl12_Mission_CompareTrackProgress(walker, player_walker);
    if (progress_diff < 0.0f) {
        guard_data->smoke_timer -= 1;
        if ((s16)guard_data->smoke_timer <= 0) {
            guard_data->smoke_timer = 0x1EU;
            if (TwineRandom_Range(4U) == 0U) {
                Ovl12_Mission_SpawnSmokeTrail(actor);
            }
        }
    }

    if (actor->collision->flags_c & 8U) {
        if (walker->lane_pos != -1.0f) {
            steer_bias = (walker->lane_pos - sSkiDifficultyFactors[gGuardAI_ResetCombatCounters_Counter]) * 0.1f;
        }
        if (guard_data->boost_cooldown > 0.0f) {
            guard_data->boost_cooldown -= 1.0f;
        }
        guard_data->air_time = 0.0f;
        if (guard_data->active_time > 240.0f) {
            walker->speed = (f32)((f64)walker->speed + (((((f64)player_speed * 1.5) - (f64)walker->speed) * 0.2)));
        } else {
            if (progress_diff == 99999.0f) {
                walker->speed = (f32)((f64)walker->speed + (((f64)player_speed - (f64)walker->speed) * 0.2));
            }
            if (sSkiLateralBounds[gGuardAI_ResetCombatCounters_Counter] < progress_diff) {
                walker->speed = (f32)((f64)walker->speed + (((((f64)player_speed * 1.5) - (f64)walker->speed) * 0.2)));
            } else {
                target_speed = (f32)((f64)player_speed * 0.75);
                walker->speed = (f32)((f64)walker->speed + (((f64)target_speed - (f64)walker->speed) * 0.1));
            }
        }
    } else {
        if (guard_data->boost_cooldown < 15.0f) {
            guard_data->boost_cooldown += 1.0f;
        }
        target_speed = (f32)((f64)player_speed * 0.75);
        guard_data->air_time += 1.0f;
        walker->speed = (f32)((f64)walker->speed + (((f64)target_speed - (f64)walker->speed) * 0.1));
    }

    airborne = (guard_data->air_time < 15.0f) ? 1 : 0;
    Ovl12_Mission_TickSkiPhysicsInternal(actor, walker, walker->speed, steer_bias, airborne, 0U);
    if (walker->track_idx < 0) {
        gGuardAI_StepMainState_Counter_1 -= 1U;
        GuardAI_StopVoiceSound(actor);
        actor->state_flags |= 1U;
    }

    gGuardAI_ResetCombatCounters_Counter += 1U;
    if (TwineRandom_Range(0x3CU) == 0U) {
        idx_a = TwineRandom_Range(3U);
        idx_b = TwineRandom_Range(3U);
        swap_tmp = sSkiDifficultyFactors[idx_a];
        sSkiDifficultyFactors[idx_a] = sSkiDifficultyFactors[idx_b];
        sSkiDifficultyFactors[idx_b] = swap_tmp;
    }

    guard_data->active_time += 1.0f;
    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
    if (actor->collision->flags_c & 8U) {
        spray_pos = actor->pos;
        spray_pos.y = actor->collision->ground_y;
        Vfx_SpawnBillboard(actor->room, &spray_pos.x, &actor->rot, NULL, 1.0f, 1.02f, 0x19, 0xFB, 0x17, 0x40U, 0x80808008U);
        if ((guard_data->slope_pitch < 0.0f) && (guard_data->active_time > 360.0f)) {
            clip_id = (TwineRandom_Range(2U) == 0U) ? 0x2C3 : 0x2C2;
            Anim_StartActorClip(actor, clip_id);
            Vec3_Sub(&actor->pos, &actor->prev_pos, &guard_data->knockback_vel);
            GuardAI_SetState(actor, 0x37);
        }
    }
}

void Ovl12_Mission_SpawnSmokeTrail(void * vehicle_actor) {
    OvlLateActor * src = Ovl_ActorFromVoid(vehicle_actor);
    OvlLateActor * trail = Ovl_AllocActor(0x18, &src->pos, src->room);
    OvlSmokeTrailData * data;

    if (trail != NULL) {
        data = Ovl_SmokeTrailData(trail);
        Vec3_Sub(&src->pos, &src->prev_pos, &data->vel);
        data->lifetime = 0x78;
        data->vel_y = 0.0f;
        trail->actor_type = OVL_LATE_TYPE_SMOKE_TRAIL;
        trail->rot = src->rot;
        trail->prev_rot = trail->rot;
        trail->pos.y = (f32)((f64)trail->pos.y - 0.25);
        data->floor_y = trail->pos.y - 10.0f;
        trail->color_a = 0xFFU;
        trail->color_b = 0xFFU;
        trail->color_g = 0xFFU;
        trail->color_r = 0xFFU;
        trail->main_state = OVL_SMOKE_FALLING;
        ModelAsset_AttachToActor(trail, 0, 0xEF);
        trail->scale = 0.015625f;
        WorldRoom_LinkActorNode(src->room, trail);
    }
}

void Ovl12_Mission_TickSmokeTrail(void * smoke_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(smoke_actor);
    OvlSmokeTrailData * data = Ovl_SmokeTrailData(actor);
    Vec3f hit_pos;
    Vec3f ray_start;
    Vec3f hit_normal;

    switch (actor->main_state) {
    case OVL_SMOKE_FALLING:
        Vec3_Add(&data->vel, &actor->pos, &actor->pos);
        Vec3_Scale(&data->vel, 0.95f, &data->vel);
        data->vel_y -= 0.32666668f;
        actor->pos.y += data->vel_y * 0.033333335f;
        ray_start = actor->pos;
        ray_start.y += 0.5f;
        if ((Collision_RaycastWorldAndActors(actor->room, &ray_start.x, &hit_pos, &hit_normal, 1.0f, NULL, NULL, NULL) & 0xFF) != 0) {
            data->floor_y = hit_pos.y;
        }
        if (actor->pos.y < data->floor_y) {
            actor->pos.y = data->floor_y;
            actor->main_state = OVL_SMOKE_GROUNDED;
        }
        data->lifetime -= 1;
        break;

    case OVL_SMOKE_GROUNDED:
        data->lifetime -= 1;
        if ((Ovl_PlayerActor() != NULL) && ((f64)data->lifetime < 105.0) && (Vec3_DistanceApprox(&Ovl_PlayerActor()->pos, &actor->pos) < 1.5f)) {
            data->lifetime = -1;
        }
        if (data->lifetime < 0) {
            actor->state_flags |= 1U;
            Vfx_SpawnExplosion(actor, &actor->pos.x, 1.0f, 1);
            Surface_ApplyHitImpact(NULL, 166.66667f, 2.0f, actor, &actor->pos, 0x20, NULL);
        }
        break;

    default:
        break;
    }

    actor->phys_flags |= 1U;
}

void Ovl12_Mission_TickStage(void) {
    if ((gOvl12_TickStage_Flag_2 == 0) && (gOvl12_TickStage_Buffer_1[0] != 0)) {
        gOvl12_TickStage_Flag_2 = 1;
        MissionState_CompleteObjective(2);
    }
    if ((gOvl12_TickStage_Flag_2 == 0) && (gOvl12_TickStage_Flag_4 == 0) && (gOvl04_TickStage_Buffer_2[0] != 0)) {
        gOvl12_TickStage_Flag_4 = 1;
        MissionState_CompleteObjective(0xC);
    }
    if (gOvl12_TickStage_Flag_3 == 0) {
        if (gOvl12_TickStage_Buffer_2[0] != 0) {
            gOvl12_TickStage_Flag_3 = 1;
            MissionState_CompleteObjective(3);
        }
        if ((gOvl12_TickStage_Flag_3 == 0) && (gOvl12_TickStage_Flag_5 == 0) && (gOvl12_TickStage_Flag_1 != 0)) {
            gOvl12_TickStage_Flag_5 = 1;
            MissionState_CompleteObjective(0xD);
        }
    }
}

void Ovl12_Mission_TickFallingDebris(void * debris_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(debris_actor);
    OvlSkiGuardData * guard_data = Ovl_SkiGuardData(actor);

    Vec3_Add(&guard_data->knockback_vel, &actor->pos, &actor->pos);
    Vec3_Scale(&guard_data->knockback_vel, 0.95f, &guard_data->knockback_vel);
    if (actor->collision->contact_flags & 0x10U) {
        gGuardAI_StepMainState_Counter_1 -= 1U;
        Anim_SetActorAnimProfile(actor, (s8)guard_data->saved_profile);
        guard_data->mount_role = 0xAU;
        actor->rot.y += 2048.0f;
        Anim_StartActorClip(actor, 0x155);
        Anim_AdvanceActorPose(actor);
        actor->sub_state = 0;
        guard_data->fall_flag = 0U;
        GuardAI_StartAlertPursuit(actor);
    }
}

static void * Ovl12_Mission_SpawnChaseVehicleInternal(s32 vehicle_type, void * pos, void * rot, void * spawn_desc, s32 path_ptr, s32 point_count) {
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(spawn_desc);
    OvlLateActor * actor = Ovl_AllocActor(0x48, pos, rot);
    OvlChaseVehicleData * data;
    s32 model_entry;
    s32 body_preset;
    s16 angles[3];
    OvlTransform3x3 mtx;

    if (actor != NULL) {
        data = Ovl_ChaseVehicleData(actor);
        data->driver = NULL;
        data->passenger = NULL;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->render_flags |= 0x404U;

        if ((vehicle_type == OVL_CHASE_VEHICLE_SNOWMOBILE) || (vehicle_type != OVL_CHASE_VEHICLE_PARAGLIDER)) {
            actor->actor_type = OVL_LATE_TYPE_SKI_RIDER_A;
            data->engine_sfx.sound_id = 0xC5U;
            data->engine_sfx.alpha = 0xFFU;
            data->engine_sfx.loop_param_c = 0U;
            data->engine_sfx.loop_param_a = 0U;
            data->engine_sfx.loop_param_b = 0U;
            data->engine_sfx.active = 1U;
            data->engine_sfx.volume = (f32)gOvl12_SpawnChaseVehicleInternal_State_1;
            data->engine_sfx.voice_handle = -1;
            data->engine_sfx.ref_dist = 1000.0f;
            data->engine_sfx.max_dist = 1000.0f;
            data->engine_sfx.pitch = (f32)gOvl12_SpawnChaseVehicleInternal_State_2;
            model_entry = 2;
            body_preset = 6;
        } else {
            actor->actor_type = OVL_LATE_TYPE_SKI_RIDER_B;
            data->engine_sfx.sound_id = 0xC4U;
            data->engine_sfx.alpha = 0xFFU;
            data->engine_sfx.loop_param_c = 0U;
            data->engine_sfx.loop_param_a = 0U;
            data->engine_sfx.loop_param_b = 0U;
            data->engine_sfx.voice_handle = -1;
            data->engine_sfx.volume = 50.0f;
            data->engine_sfx.pitch = 100.0f;
            data->engine_sfx.ref_dist = 1000.0f;
            data->engine_sfx.max_dist = 1000.0f;
            model_entry = 0;
            body_preset = 8;
            if (desc->duration == 0) {
                desc->duration = 0xFU;
            }
            data->spline.points = Ovl_PathNodesFromInt(path_ptr);
            data->spline.point_count = (s16)point_count;
            data->spline.point_index = 0;
            data->spline.progress = 0.0f;
            data->spline.speed = 0.01f;
            data->spline_step = 1.0f / (f32)desc->duration;
            data->gun_flags = (data->gun_flags & 0xFFFFFF00U) | (desc->param_2c & 0xFFU);
            Path_EvaluateSplinePoint(&data->spline, 0, 0.0f);
        }

        actor->health = 100.0f;
        ModelAsset_AttachToActor(actor, model_entry, 0x142);
        Ovl_InitWalker(actor, &data->walker);
        data->vel_y = 0.0f;
        data->walker->lane_pos = 0.5f;
        data->walker->speed = 0.8f;
        data->target_speed = 0.0f;
        data->driver = Ovl_ActorFromVoid(GuardAI_SpawnGuard(&actor->pos.x, &actor->rot, NULL, 0, 0, 0x64, 0x64, 0x64, 0, 0, 0x4E, 0, body_preset, 0, 0, 0));
        if (vehicle_type != OVL_CHASE_VEHICLE_SNOWMOBILE) {
            data->passenger = NULL;
        } else {
            data->passenger = Ovl_ActorFromVoid(GuardAI_SpawnGuard(&actor->pos.x, &actor->rot, NULL, 0, 0, 0x64, 0x64, 0x64, 0, 0, 0x4E, 0xF, 7, 0, 0, 0));
        }

        data->gun_flags = (data->gun_flags & 0xFFFF00FFU) | 0x4000U;
        data->gun_flags &= 0x00FFFFFFU;
        Ovl_AssignActorToDefaultRoom(actor);
        actor->phys_flags |= 0x20000U;

        angles[0] = (s16)(s32)actor->rot.x;
        angles[1] = (s16)(s32)actor->rot.y;
        angles[2] = (s16)(s32)actor->rot.z;
        Math_Matrix3x3FromEulerZYX(angles, &mtx);
        Ovl12_Mission_SpawnPathCheckpoint(actor, &mtx);
    }
    return actor;
}

void * Ovl12_Mission_SpawnChaseVehicle(s32 vehicle_type, void * pos, void * rot, s32 path_id, s32 flags) {
    return Ovl12_Mission_SpawnChaseVehicleInternal(vehicle_type, pos, rot, NULL, path_id, flags);
}

void Ovl12_Mission_SpawnPathCheckpoint(void * actor, void * checkpoint_desc) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlChaseVehicleData * data = Ovl_ChaseVehicleData(self);
    OvlLateActor * driver = data->driver;
    OvlLateActor * passenger;
    Vec3f offset_left = sRiderOffsetLeft;
    Vec3f offset_right = sRiderOffsetRight;
    Vec3f offset_single = sRiderOffsetSingle;
    Vec3f * chosen_offset;
    u8 mount_role;
    s16 driver_state;

    if (driver != NULL) {
        if (self->room != driver->room) {
            ListNode_Unlink(driver);
            Ovl_InsertActorInRoom(driver, self->room);
        }
        if (driver->actor_type != OVL_LATE_TYPE_GUARD) {
            data->driver = NULL;
        } else {
            driver_state = driver->main_state;
            if ((driver_state == OVL_LATE_STATE_IDLE) || (driver_state == OVL_LATE_STATE_MOUNT_READY)) {
                mount_role = Ovl_ActorExt(driver)->variant_id;
                if (mount_role == 8U) {
                    chosen_offset = &offset_left;
                    Math_Matrix3x3TransformVec3(checkpoint_desc, chosen_offset, &driver->pos);
                } else if (mount_role == 6U) {
                    chosen_offset = &offset_right;
                    Math_Matrix3x3TransformVec3(checkpoint_desc, chosen_offset, &driver->pos);
                }
                Vec3_Add(&self->pos, &driver->pos, &driver->pos);
                driver->rot = self->rot;
            }
        }
    } else {
        self->main_state = OVL_LATE_STATE_DONE;
    }

    if (self->actor_type == OVL_LATE_TYPE_SKI_RIDER_A) {
        passenger = data->passenger;
        if (passenger != NULL) {
            if (self->room != passenger->room) {
                ListNode_Unlink(passenger);
                Ovl_InsertActorInRoom(passenger, self->room);
            }
            if (passenger->actor_type != OVL_LATE_TYPE_GUARD) {
                data->passenger = NULL;
                return;
            }
            driver_state = passenger->main_state;
            if ((driver_state == OVL_LATE_STATE_IDLE) || ((driver_state >= OVL_LATE_STATE_MOUNT_SLOT_A) && (driver_state <= OVL_LATE_STATE_MOUNT_SLOT_B))) {
                Math_Matrix3x3TransformVec3(checkpoint_desc, &offset_single, &passenger->pos);
                Vec3_Add(&self->pos, &passenger->pos, &passenger->pos);
                passenger->rot = self->rot;
            }
        } else {
            self->main_state = OVL_LATE_STATE_DONE;
        }
    }
}

void Ovl12_Mission_CleanupRiderMount(void * rider_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(rider_actor);
    OvlChaseVehicleData * data = Ovl_ChaseVehicleData(actor);

    if (data->driver != NULL) {
        GuardAI_StopVoiceSound(data->driver);
        data->driver->state_flags |= 1U;
        data->driver = NULL;
    }
    if (data->passenger != NULL) {
        GuardAI_StopVoiceSound(data->passenger);
        data->passenger->state_flags |= 1U;
        data->passenger = NULL;
    }
    gGuardAI_ResetGlobalState_Counter -= 1U;
    Sfx_StopLoopingChannel(&data->engine_sfx);
    actor->state_flags |= 1U;
}

void Ovl12_Mission_UpdateEnemySkier(void * skier_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(skier_actor);
    OvlChaseVehicleData * data = Ovl_ChaseVehicleData(actor);
    OvlTrackWalker * walker = data->walker;
    OvlTrackWalker * player_walker = Ovl_PlayerTrackWalker();
    OvlLateActor * player = Ovl_PlayerActor();
    f32 player_speed = player_walker->speed;
    f32 steer_bias;
    f32 hit_y;
    s32 yaw_delta;
    s32 progress_diff;
    Vec3f ray_start;
    Vec3f hit_pos;
    Vec3f hit_normal;
    OvlTransform3x3 mtx;
    s16 angles[3];
    Vec3f heading_vec;
    s32 yaw_a;
    s32 yaw_b;
    s32 run_step = 0;

    Sfx_UpdateLooping3DSound(actor, &data->engine_sfx);

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        actor->main_state = OVL_LATE_STATE_ACTIVE;
        run_step = 1;
        break;
    case OVL_LATE_STATE_DONE:
        if ((actor->room != NULL) && (player->room != NULL) && (((actor->room->meta->room_flags >> 4) & 0xFFFFU) < ((player->room->meta->room_flags >> 4) & 0xFFFFU))) {
            Ovl12_Mission_CleanupRiderMount(actor);
            return;
        }
        run_step = 1;
        break;
    default:
        run_step = 1;
        break;
    }

    if (run_step != 0) {
        steer_bias = 0.0f;
        if ((actor->main_state == OVL_LATE_STATE_ACTIVE) || (actor->main_state == OVL_LATE_STATE_DONE)) {
            if (actor->main_state == OVL_LATE_STATE_DONE) {
                steer_bias = 0.1f;
            }
            walker->heading_dir.x = 0.0f;
            walker->heading_dir.y = 1.0f;
            walker->heading_dir.z = 0.0f;
            Ovl12_Mission_TickSkiPhysicsInternal(actor, walker, walker->speed, steer_bias, 1, 0U);
            if (walker->track_idx < 0) {
                Ovl12_Mission_CleanupRiderMount(actor);
                return;
            }

            ray_start = actor->pos;
            ray_start.y += 2.0f;
            angles[0] = (s16)(s32)actor->rot.x;
            angles[1] = (s16)(s32)actor->rot.y;
            angles[2] = (s16)(s32)actor->rot.z;
            Math_Matrix3x3FromEulerZYX(angles, &mtx);

            yaw_a = (s32)(u32)(actor->prev_rot.y - 2048.0f);
            yaw_b = (s32)(u32)(actor->rot.y - 2048.0f);
            yaw_delta = (yaw_a - yaw_b) & 0xFFF;
            walker->yaw_history[0] = (f32)(u32)yaw_delta;

            if (data->driver != NULL) {
                progress_diff = Ovl12_Mission_CompareTrackProgress(walker, player_walker);
                if (progress_diff == 0x1869F) {
                    data->target_speed = (f32)((f64)data->target_speed + (((f64)player_speed - (f64)data->target_speed) * 0.4));
                }
                if ((f32)progress_diff > -15.0f) {
                    data->target_speed = (f32)((f64)data->target_speed + (((((f64)player_speed * 1.5) - (f64)data->target_speed) * 0.4)));
                } else {
                    data->target_speed = (f32)((f64)data->target_speed + (((((f64)player_speed * 0.75) - (f64)data->target_speed) * 0.2)));
                }
            }

            data->vel_y -= 0.32666668f;
            actor->pos.y += data->vel_y * 0.033333335f;

            if ((Collision_RaycastWorldAndActors(actor->room, &ray_start.x, &hit_pos, &hit_normal, 4.0f, NULL, NULL, &walker->heading_dir) & 0xFF) != 0) {
                hit_y = hit_pos.y;
                Vfx_SpawnBillboard(actor->room, &hit_pos.x, &actor->rot, NULL, 1.0f, 1.02f, 0x19, 0xFB, 0x17, 0x40U, 0x80808008U);
                if ((data->driver != NULL) && (data->driver->collision != NULL)) {
                    data->driver->collision->ground_y = hit_y;
                }
                if ((data->passenger != NULL) && (data->passenger->collision != NULL)) {
                    data->passenger->collision->ground_y = hit_y;
                }
                if (actor->pos.y < hit_y) {
                    data->vel_y = (f32)((f64)data->vel_y + ((f64)(((hit_y - actor->pos.y) * 30.0f) - data->vel_y) * 0.1));
                    actor->pos.y = hit_y;
                    heading_vec.x = Math_CosBinaryAngle(actor->rot.y);
                    heading_vec.y = 0.0f;
                    heading_vec.z = Math_SinBinaryAngle(actor->rot.y);
                    actor->rot.x += (f32)((f64)((((heading_vec.x * walker->heading_dir.x) + (heading_vec.y * walker->heading_dir.y) + (heading_vec.z * walker->heading_dir.z)) * 651.8986f) - actor->rot.x) * 0.1);
                } else {
                    actor->rot.x += (f32)((f64)(-actor->rot.x) * 0.025);
                }

                if (actor->main_state != OVL_LATE_STATE_DONE) {
                    walker->speed = data->target_speed;
                } else {
                    walker->speed = (f32)((f64)walker->speed * 0.95);
                }
            }
        }

        if (actor->health > 0.0f) {
            if (actor->state_flags & 2U) {
                actor->health -= 55.0f;
            }
            if (actor->health < 0.0f) {
                actor->health = 0.0f;
                if (data->driver != NULL) {
                    GuardAI_EvaluateHitReaction(data->driver);
                }
                if (data->passenger != NULL) {
                    GuardAI_EvaluateHitReaction(data->passenger);
                }
                Vfx_SpawnExplosion(actor, &actor->pos.x, 2.0f, 1);
                Surface_ApplyHitImpact(NULL, 333.33334f, 2.0f, actor, &actor->pos, 0x20, NULL);
                actor->state_flags |= 1U;
            }
        }

        Actor_UpdateRoomMembership(actor);
        if ((actor->main_state > OVL_LATE_STATE_IDLE) && (actor->main_state < OVL_LATE_STATE_EXIT)) {
            Ovl12_Mission_SpawnPathCheckpoint(actor, &mtx);
        }
        actor->state_flags &= ~1U;
    }
}

void Ovl12_Mission_UpdatePlayerSkiMount(void * player_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(player_actor);
    OvlChaseVehicleData * data = Ovl_ChaseVehicleData(actor);
    OvlLateActor * player = Ovl_PlayerActor();
    u8 * mission_flags = Ovl_MissionFlags();
    OvlTransform3x3 mtx;
    s16 angles[3];
    Vec3f aim_target;
    Vec3f los_hit;
    Vec3f muzzle_pos;
    Vec3f fire_rot;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz_dist;
    u32 burst_count;
    u8 charge;

    Sfx_UpdateLooping3DSound(actor, &data->engine_sfx);

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        if (mission_flags[Ovl_GetVehicleStartFlag(data)] != 0) {
            actor->main_state = OVL_LATE_STATE_ACTIVE;
        }
        break;
    case OVL_LATE_STATE_ACTIVE:
        if ((actor->room != NULL) && (player->room != NULL) && (((actor->room->meta->room_flags >> 4) & 0xFFFFU) < ((player->room->meta->room_flags >> 4) & 0xFFFFU))) {
            actor->main_state = OVL_LATE_STATE_DONE;
        }
        break;
    case OVL_LATE_STATE_DONE:
        if (data->driver != NULL) {
            GuardAI_EvaluateHitReaction(data->driver);
        }
        Sfx_StopLoopingChannel(&data->engine_sfx);
        actor->state_flags |= 1U;
        actor->render_flags = (actor->render_flags & 0xFFCFFFFFU) | 0x200U;
        Vfx_SpawnExplosion(actor, &actor->pos.x, 0.5f, 1);
        Surface_ApplyHitImpact(NULL, 333.33334f, 1.0f, actor, &actor->pos, 0x20, NULL);
        return;
    default:
        break;
    }

    if ((actor->main_state == OVL_LATE_STATE_ACTIVE) || (actor->main_state == OVL_LATE_STATE_DONE)) {
        angles[0] = (s16)(s32)actor->rot.x;
        angles[1] = (s16)(s32)actor->rot.y;
        angles[2] = (s16)(s32)actor->rot.z;
        Math_Matrix3x3FromEulerZYX(angles, &mtx);
        data->spline.progress += data->spline_step;
        Path_AdvanceEntityAlongSpline(actor, &data->spline);
        if (data->spline.point_index == (data->spline.point_count - 4)) {
            actor->main_state = OVL_LATE_STATE_DONE;
        }
    }

    if (actor->health > 0.0f) {
        if (actor->state_flags & 2U) {
            actor->health -= 55.0f;
        }
        if (actor->health < 0.0f) {
            actor->health = 0.0f;
            if (data->driver != NULL) {
                GuardAI_EvaluateHitReaction(data->driver);
            }
            Vfx_SpawnExplosion(actor, &actor->pos.x, 2.0f, 1);
            Surface_ApplyHitImpact(NULL, 333.33334f, 2.0f, actor, &actor->pos, 0x20, NULL);
            actor->state_flags |= 1U;
        }
    }

    switch (actor->main_state) {
    case OVL_LATE_STATE_ACTIVE:
        if (actor->phys_flags & 4U) {
            aim_target.x = player->pos.x + (Math_CosBinaryAngle(player->rot.y) * 7.5f);
            aim_target.y = player->pos.y;
            aim_target.z = player->pos.z + (Math_SinBinaryAngle(player->rot.y) * 7.5f);
            if ((Light_CollectAffectingLights(&actor->pos, &player->pos, actor->room, &los_hit, NULL, 0, 0, 1, 0) & 0xFF) != 0) {
                charge = Ovl_GetGunShotCharge(data);
                if (charge < 3U) {
                    Ovl_SetGunShotCharge(data, (u32)charge + 1U);
                } else if ((TwineRandom_Range(4U) == 0U) && (Ovl_GetGunBurstCount(data) != 0U)) {
                    muzzle_pos = actor->pos;
                    muzzle_pos.y -= 1.0f;
                    dx = aim_target.x - actor->pos.x;
                    dy = aim_target.y - actor->pos.y;
                    dz = aim_target.z - actor->pos.z;
                    horiz_dist = Vec2_LengthApprox(dx, dz);
                    burst_count = Ovl_GetGunBurstCount(data);
                    Ovl_SetGunBurstCount(data, burst_count - 1U);
                    fire_rot.x = -(Math_Atan2Fast(dy, horiz_dist) * 651.8986f);
                    fire_rot.y = Math_Atan2Fast(dx, dz) * 651.8986f;
                    fire_rot.z = 0.0f;
                    Projectile_SpawnAndFire(-1, actor, &gOvl12_UpdatePlayerSkiMount_VecBuf, &muzzle_pos, &fire_rot, 0, 0x1E000);
                }
            } else {
                Ovl_SetGunShotCharge(data, 0U);
            }
        }
        /* fallthrough */
    case OVL_LATE_STATE_DONE:
        Actor_UpdateRoomMembership(actor);
        Ovl12_Mission_SpawnPathCheckpoint(actor, &mtx);
        break;
    default:
        break;
    }

    actor->state_flags &= ~1U;
}

s32 Ovl12_Mission_IntersectLineSegments2D(void * p1, void * p2, void * q1, void * q2, void * out_a, void * out_b) {
    Vec3f * a0 = Ovl_Vec3f(p1);
    Vec3f * a1 = Ovl_Vec3f(p2);
    Vec3f * b0 = Ovl_Vec3f(q1);
    Vec3f * b1 = Ovl_Vec3f(q2);
    Vec3f * pt = Ovl_Vec3f(out_a);
    Vec3f * uv = Ovl_Vec3f(out_b);
    f32 x0 = a0->x;
    f32 z0 = a0->z;
    f32 x1 = a1->x;
    f32 z1 = a1->z;
    f32 x2 = b0->x;
    f32 z2 = b0->z;
    f32 x3 = b1->x;
    f32 z3 = b1->z;
    f32 px = pt->x;
    f32 pz = pt->z;
    f32 coeff_a;
    f32 coeff_b;
    f32 coeff_c;
    f32 u;
    f32 v;
    f32 denom_v;
    s32 err_flags = 0;

    coeff_a = ((((((-x2 * z0) + (x3 * z0) + (x2 * z1)) - (x3 * z1)) + (x0 * z2)) - (x1 * z2)) - (x0 * z3)) + (x1 * z3);
    coeff_c = ((((x0 * pz) - (x3 * pz) - (px * z0)) + (x3 * z0) + (px * z3)) - (x0 * z3));
    {
        f64 term_b = (f64)((((-x0 * pz) + (x1 * pz)) - (x2 * pz)) + (x3 * pz) + (px * z0) + (x2 * z0));
        term_b = term_b - (2.0 * (f64)x3 * (f64)z0) - (f64)(px * z1) + (f64)(x3 * z1)
               + (f64)(px * z2) - (f64)(x0 * z2) - (f64)(px * z3) + (2.0 * (f64)x0 * (f64)z3) - (f64)(x1 * z3);
        coeff_b = (f32)term_b;
    }

    if ((coeff_a > 0.0002f) || (coeff_a < -0.0002f)) {
        u = (-coeff_b - Math_SqrtfSafe((coeff_b * coeff_b) - (coeff_a * (coeff_c * 4.0f)))) / (2.0f * coeff_a);
    } else if ((coeff_b > 0.0002f) || (coeff_b < -0.0002f)) {
        u = coeff_c / -coeff_b;
    } else {
        err_flags = 1;
        u = 0.0f;
    }

    denom_v = (((u - 1.0f) * x0) + x3) - (u * ((x1 - x2) + x3));
    if ((denom_v > 0.0002f) || (denom_v < -0.0002f)) {
        v = (((u * (x2 - x3)) + x3) - px) / denom_v;
    } else {
        err_flags |= 2;
        v = 0.0f;
    }

    uv->x = u;
    uv->z = v;
    return err_flags;
}

void Ovl12_Mission_ProjectPointToSegment2D(void * seg_start, void * seg_end, void * point, void * out_proj, f32 clamp_t) {
    Vec3f * s = Ovl_Vec3f(seg_start);
    Vec3f * e = Ovl_Vec3f(seg_end);
    Vec3f * p = Ovl_Vec3f(point);
    Vec3f * out = Ovl_Vec3f(out_proj);
    f32 dx = e->x - s->x;
    f32 dz = e->z - s->z;
    f32 t = ((dx * (p->x - s->x)) - (dz * (s->z - p->z))) / ((dx * dx) + (dz * dz));
    f32 max_t;

    if (t < clamp_t) {
        t = clamp_t;
    } else {
        max_t = 1.0f - clamp_t;
        if (max_t < t) {
            t = max_t;
        }
    }

    out->x = (dx * t) + s->x;
    out->z = (dz * t) + s->z;
}

s32 Ovl12_Mission_ArePointsClose(void * vec_a, void * vec_b) {
    Vec3f * a = Ovl_Vec3f(vec_a);
    Vec3f * b = Ovl_Vec3f(vec_b);

    if ((Math_Fabsf(a->x - b->x) <= 1.0f) && (Math_Fabsf(a->y - b->y) <= 1.0f) && (Math_Fabsf(a->z - b->z) <= 1.0f)) {
        return 1;
    }
    return 0;
}

void Ovl12_Mission_BuildSkiTrackGraph(void) {
    OvlTrackSegment * segs = Ovl_GetTrackSegments();
    OvlTrackLink * links = Ovl_GetTrackLinks();
    s32 link_idx = 0;
    s16 track_a;
    s16 track_b;
    s16 seg_a;
    u16 seg_b;

    for (track_a = 0; track_a < gOvl12_AllocTrackTables_State; track_a++) {
        for (track_b = 0; track_b < gOvl12_AllocTrackTables_State; track_b++) {
            if (track_b == track_a) {
                continue;
            }
            for (seg_a = 0; seg_a < (segs[track_a].left_count - 1); seg_a++) {
                for (seg_b = 0U; (s32)seg_b < (segs[track_b].left_count - 1); seg_b++) {
                    if (Ovl12_Mission_ArePointsClose(&segs[track_a].left_nodes[seg_a].pos, &segs[track_b].left_nodes[seg_b].pos) &&
                        Ovl12_Mission_ArePointsClose(&segs[track_a].left_nodes[seg_a + 1].pos, &segs[track_b].left_nodes[seg_b + 1U].pos) &&
                        Ovl12_Mission_ArePointsClose(&segs[track_a].right_nodes[seg_a].pos, &segs[track_b].right_nodes[seg_b].pos) &&
                        Ovl12_Mission_ArePointsClose(&segs[track_a].right_nodes[seg_a + 1].pos, &segs[track_b].right_nodes[seg_b + 1U].pos)) {
                        links[link_idx].src_track = track_a;
                        links[link_idx].src_seg = seg_a;
                        links[link_idx].dst_track = track_b;
                        links[link_idx].dst_seg = (s16)seg_b;
                        link_idx += 1;
                    }
                }
            }
        }
    }
    links[link_idx].src_track = -1;
}

void * Ovl12_Mission_FindTrackNodeByCoord(void * pos) {
    OvlTrackWalker * walker = Ovl_TrackWalker(pos);
    OvlTrackLink * link = Ovl_GetTrackLinks();

    while (link->src_track >= 0) {
        if ((link->src_track == walker->track_idx) && (link->src_seg == walker->seg_idx)) {
            if ((link->dst_track != walker->prev_track_idx) || (link->dst_seg != walker->prev_seg_idx)) {
                return link;
            }
        }
        link += 1;
    }
    return NULL;
}

void Ovl12_Mission_AllocTrackTables(void) {
    Ovl_SetTrackSegments((OvlTrackSegment *)(uintptr_t)Memory_AllocTagged(0xC0, 0x29));
    Ovl_SetTrackLinks((OvlTrackLink *)(uintptr_t)Memory_AllocTagged(0x100, 0x2A));
    gOvl12_AllocTrackTables_State = 0;
    gOvl12_AllocTrackTables_Flag = 0;
}

void Ovl12_Mission_SetTrackSegmentStart(s32 seg_idx, s32 node_ptr, s16 flags) {
    OvlTrackSegment * segs = Ovl_GetTrackSegments();
    s16 min_count = (s16)(seg_idx + 1);

    segs[seg_idx].left_nodes = Ovl_TrackNodeFromPtr(node_ptr);
    segs[seg_idx].left_count = flags;
    if (gOvl12_AllocTrackTables_State < min_count) {
        gOvl12_AllocTrackTables_State = min_count;
    }
}

void Ovl12_Mission_SetTrackSegmentEnd(s32 seg_idx, s32 node_ptr, s16 flags) {
    OvlTrackSegment * segs = Ovl_GetTrackSegments();

    segs[seg_idx].right_nodes = Ovl_TrackNodeFromPtr(node_ptr);
    segs[seg_idx].right_count = flags;
}

void Ovl12_Mission_InitTrackWalker(void * actor, u16 ** out_walker) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlTrackWalker * walker = (OvlTrackWalker *)(uintptr_t)Memory_AllocTagged(0xA0, 0x2B);
    s32 i;

    Ovl_StoreTrackWalkerOut(out_walker, walker);
    walker->track_idx = -1;
    walker->height_history[1] = 0.0f;
    walker->air_state = 0;
    walker->anim_state = 0;
    walker->brake_frames = 0U;
    walker->heading_dir.x = 0.0f;
    walker->heading_dir.z = 0.0f;
    walker->height_history[0] = self->pos.y;
    walker->jump_anim_blend = 0.5f;
    walker->heading_dir.y = 1.0f;

    for (i = 2; i >= 0; i--) {
        walker->height_history[i] = 0.0f;
    }
    for (i = 3; i >= 0; i--) {
        walker->yaw_history[i] = 0.0f;
    }
    walker->lane_pos = -1.0f;
    if (self->actor_type == OVL_LATE_TYPE_PLAYER) {
        gOvl12_InitTrackWalker_State = -1;
    }
}

s32 Ovl12_Mission_CompareTrackProgress(void * walker_a, void * walker_b) {
    OvlTrackWalker * a = Ovl_TrackWalker(walker_a);
    OvlTrackWalker * b = Ovl_TrackWalker(walker_b);

    if (a->track_idx == b->track_idx) {
        return (s32)(((f32)(b->seg_idx << 5) + (b->seg_t * 32.0f)) - ((f32)(a->seg_idx << 5) + (a->seg_t * 32.0f)));
    }
    return 0x1869F;
}

s32 Ovl12_Mission_UpdateTrackPosition(void * actor, void * walker) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlTrackWalker * w = Ovl_TrackWalker(walker);
    OvlTrackSegment * segs = Ovl_GetTrackSegments();
    f32 poly_x[4];
    f32 poly_z[4];
    f32 best_y_dist = 5.0f;
    f32 y_dist;
    s16 best_track = -1;
    s16 best_seg = -1;
    s16 track_i;
    s16 seg_i;
    s32 slot_i;
    s32 clamped_seg;
    s32 max_seg;

    for (track_i = 0; track_i < gOvl12_AllocTrackTables_State; track_i++) {
        for (seg_i = 0; seg_i < (segs[track_i].left_count - 1); seg_i++) {
            poly_x[0] = segs[track_i].left_nodes[seg_i].pos.x;
            poly_z[0] = segs[track_i].left_nodes[seg_i].pos.z;
            poly_x[1] = segs[track_i].right_nodes[seg_i].pos.x;
            poly_z[1] = segs[track_i].right_nodes[seg_i].pos.z;
            poly_x[2] = segs[track_i].right_nodes[seg_i + 1].pos.x;
            poly_z[2] = segs[track_i].right_nodes[seg_i + 1].pos.z;
            poly_x[3] = segs[track_i].left_nodes[seg_i + 1].pos.x;
            poly_z[3] = segs[track_i].left_nodes[seg_i + 1].pos.z;

            if (Math_EvaluatePolynomial(4, poly_x, poly_z, self->pos.x, self->pos.z) != 0) {
                y_dist = Math_Fabsf(((segs[track_i].left_nodes[seg_i].pos.y + segs[track_i].right_nodes[seg_i].pos.y + segs[track_i].left_nodes[seg_i + 1].pos.y + segs[track_i].right_nodes[seg_i + 1].pos.y) * 0.25f) - self->pos.y);
                if (y_dist < best_y_dist) {
                    best_y_dist = y_dist;
                    best_track = track_i;
                    best_seg = seg_i;
                }
            }
        }
    }

    w->track_idx = best_track;
    w->seg_idx = best_seg;
    if (w->track_idx < 0) {
        return 0;
    }

    w->lane_pos = -1.0f;
    for (slot_i = 0; slot_i < 4; slot_i++) {
        w->node_tracks[slot_i] = w->track_idx;
        clamped_seg = (w->seg_idx + slot_i) - 1;
        max_seg = segs[w->track_idx].left_count - 1;
        if (max_seg < clamped_seg) {
            clamped_seg = max_seg;
        }
        if (clamped_seg < 0) {
            clamped_seg = 0;
        }
        w->node_segs[slot_i] = (s16)clamped_seg;
    }
    w->prev_track_idx = -1;
    w->prev_seg_idx = -1;
    return 1;
}

void Ovl12_Mission_ToggleSkiBoostSound(void * actor, s32 active) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);

    if (self->actor_type == OVL_LATE_TYPE_PLAYER) {
        if (active != 0) {
            if (gOvl12_InitTrackWalker_State == -1) {
                gOvl12_InitTrackWalker_State = Ovl_SfxPlayUiSound(0xBE);
            }
        } else if (gOvl12_InitTrackWalker_State != -1) {
            Sfx_StopVoiceAndUnregister(gOvl12_InitTrackWalker_State);
            gOvl12_InitTrackWalker_State = -1;
        }
    }
}

s16 Ovl12_ClampTrackSeg(s32 seg_idx, s16 seg_count) {
    s32 max_seg = seg_count - 1;

    if (max_seg < seg_idx) {
        seg_idx = max_seg;
    }
    if (seg_idx < 0) {
        seg_idx = 0;
    }
    return (s16)seg_idx;
}

void Ovl12_EvalEdgeSplines(OvlTrackSegment * segs, OvlTrackWalker * walker, Vec3f * out_left, Vec3f * out_right) {
    Spline_EvaluateHermite(&segs[walker->node_tracks[0]].left_nodes[walker->node_segs[0]].pos,
                           &segs[walker->node_tracks[1]].left_nodes[walker->node_segs[1]].pos,
                           &segs[walker->node_tracks[2]].left_nodes[walker->node_segs[2]].pos,
                           &segs[walker->node_tracks[3]].left_nodes[walker->node_segs[3]].pos,
                           walker->seg_t, out_left);
    Spline_EvaluateHermite(&segs[walker->node_tracks[0]].right_nodes[walker->node_segs[0]].pos,
                           &segs[walker->node_tracks[1]].right_nodes[walker->node_segs[1]].pos,
                           &segs[walker->node_tracks[2]].right_nodes[walker->node_segs[2]].pos,
                           &segs[walker->node_tracks[3]].right_nodes[walker->node_segs[3]].pos,
                           walker->seg_t, out_right);
}
