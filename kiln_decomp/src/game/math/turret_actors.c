/* Modular unit math/turret_actors: Turret_Spawn, Turret_Update, Turret_ClearActiveFlags and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void *Turret_Spawn(f32 *pos, void *rot, s32 unused_a, s32 unused_b, s32 turret_model, s32 diff_a, s32 diff_b, s32 diff_c, u16 yaw_range, u16 pitch_range, s32 team_id, s32 fire_rate, s32 fire_burst, u8 aggro_flag, s32 sight_range) {
    TwineUtilActor *turret = NULL;

    (void)unused_a;
    (void)unused_b;
    if ((Pickup_ResolveMultiplayerItem((u16)diff_a, (u16)diff_b, (u16)diff_c) & 0xFF) != 0) {
        turret = Actor_AllocAndInsertHead(0x1C, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
        if (turret != NULL) {
            TwineTurretExt *ext = turret->ext_data;

            turret->type_id = TWINE_UTIL_ACTOR_TURRET;
            ext->is_alerted_flag = 0U;
            ext->health_a = 0x64U;
            ext->health_b = 0x64U;
            ext->health_c = 0x64U;
            ext->team_id = (s8)team_id;
            ext->aggro_flag = aggro_flag;
            ext->sight_range = (s8)sight_range;
            ext->spawned_guard = NULL;
            ext->patrol_path = NULL;
            ext->turret_model = (s16)turret_model;
            ext->yaw_range = yaw_range;
            ext->fire_rate = (s16)fire_rate;
            ext->fire_burst = (s16)fire_burst;
            ext->respawn_timer = 0;
            ext->pitch_range = pitch_range;
            WorldRoom_AssignActorToRoom(MathUtil_GetDefaultRoomList(), turret, 1U);
            turret->state = 0;
            turret->timer = (s16)(TwineRandom_Range(0x78) + 1);
        }
    }
    return turret;
}

void Turret_Update(void *turret_entity) {
    TwineUtilActor *turret = turret_entity;
    TwineTurretExt *ext = turret->ext_data;
    TwineUtilActor *spawned;
    s32 light_hits[16];
    s16 obj_idx;

    if (ext->respawn_timer > 0) {
        ext->respawn_timer--;
        return;
    }

    if ((ext->spawned_guard != NULL) && ((u16)ext->spawned_guard->type_id == TWINE_UTIL_ACTOR_GUARD)) {
        ext->respawn_timer = (s16)(TwineRandom_Range(0x1C2) + 0x1C2);
        turret->state = 1;
        return;
    }

    if (ext->aggro_flag != 0U) {
        u8 *mission_flags = MathUtil_GetMissionFlags();

        if (mission_flags[ext->aggro_flag] != 1U) {
            return;
        }
    }

    if (((turret->flags & 0x1000U) != 0U) || ((turret->flags & 0x6000U) == 0U)) {
        return;
    }

    turret->flags = 0U;
    {
        TwinePlayerActor **players = MathUtil_GetPlayers();

        if ((Light_CollectAffectingLights(&turret->pos, MathUtil_GetPlayerLightTarget(players[0]), turret->room_head, light_hits, 0, 0, 0, 1, 0) & 0xFF) != 0) {
            ext->respawn_timer = (s16)(TwineRandom_Range(0x96) + 0x96);
            return;
        }
    }

    spawned = GuardAI_SpawnGuard(
        &turret->pos.x,
        &turret->rot,
        ext->patrol_path,
        (s32)ext->is_alerted_flag,
        (s32)(u16)ext->turret_model,
        (s32)ext->health_a,
        (s32)ext->health_b,
        (s32)ext->health_c,
        (s32)ext->yaw_range,
        (s32)ext->pitch_range,
        (s32)ext->team_id,
        (s32)(u16)ext->fire_rate,
        (s32)(u16)ext->fire_burst,
        (s32)ext->aggro_flag,
        (s32)ext->sight_range,
        1
    );
    if (spawned != NULL) {
        MathTwineGuardExt *guard_ext = spawned->ext_data;

        guard_ext->behavior_flags |= 0x10000000U;
    }

    ext->spawned_guard = spawned;
    switch ((TwineTurretModelCase)ext->yaw_range) {
    case TWINE_TURRET_MODEL_28:
        obj_idx = 1;
        break;
    case TWINE_TURRET_MODEL_29:
    case TWINE_TURRET_MODEL_30:
        obj_idx = 2;
        break;
    default:
        return;
    }

    if (MissionState_GetObjectiveState(obj_idx, 0) == 1) {
        turret->flags |= 1U;
    }
}

void Turret_ClearActiveFlags(void *turret_entity) {
    TwineUtilActor *turret = turret_entity;
    MathTwineGuardExt *ext = turret->ext_data;
    u32 flags = turret->flags;

    if ((flags & 0x04000080U) != 0U) {
        u32 cleared = flags & 0xFBFFFF7FU;

        turret->flags = cleared;
        if (turret->timer != 0xC) {
            turret->flags = cleared | 0x40000000U;
            ext->ai_flags |= 0x1000U;
            ext->sight_distance = 500.0f;
            ext->behavior_flags = (ext->behavior_flags & 0xFFE1FFFFU) | 0x001C0000U;
        }
    }
}

void Turret_SetLockedState(void *turret_entity) {
    TwineUtilActor *turret = turret_entity;
    MathTwineGuardExt *ext = turret->ext_data;
    u32 flags = turret->flags;

    if (((flags & 0x40U) == 0U) && ((flags & 0x22U) != 0U) &&
        ((flags & 0x20000000U) == 0U) && ((ext->ai_flags & 0x1000U) != 0U)) {
        turret->flags = flags | 0x40000000U;
        ext->ai_flags |= 0x1000U;
        ext->sight_distance = 500.0f;
        ext->behavior_flags = (ext->behavior_flags & 0xFFE1FFFFU) | 0x001C0000U;
    }
}

s32 Turret_TrackPlayer(void *turret_entity) {
    TwineUtilActor *turret = turret_entity;
    s32 target_yaw;
    s32 is_locked = 0;

    if ((turret->flags & 0x3000U) != 0U) {
        MathTwineGuardExt *ext = turret->ext_data;
        TwinePlayerActor **players = MathUtil_GetPlayers();

        is_locked = 1;
        if ((GuardAI_IsTargetInViewAngle(turret, players[0], NULL) & 0xFF) == 0) {
            TwinePlayerActor *player = players[0];

            ext->target_pos = player->pos;
            is_locked = 1;
            if ((GuardAI_IsFacingPoint(turret, &ext->target_pos, &target_yaw) & 0xFF) == 0) {
                GuardAI_TurnTowardYaw(turret, target_yaw, 0.1f);
                is_locked = 0;
            }
        }
    }
    return is_locked;
}

void Turret_CheckPlayerVisible(void *turret_entity) {
    TwineUtilActor *turret = turret_entity;

    if ((turret->flags & 0x1000U) != 0U) {
        TwinePlayerActor **players = MathUtil_GetPlayers();

        GuardAI_IsTargetInViewAngle(turret, players[0], NULL);
    }
}

void Turret_UpdateTracking(void *turret_entity) {
    TwineUtilActor *drone = turret_entity;
    TwineDroneExt *ext = drone->ext_data;
    Vec3f *rotor_offsets = MathUtil_GetTurretRotorOffsets();
    f32 *yaw_offsets = MathUtil_GetTurretRotorYawOffsets();
    TwineMat3x3 rot_mtx;
    Vec3s euler_angles;
    f32 step_dist;
    f32 jitter_range;
    f32 spin_delta;
    u32 idx;

    euler_angles.x = (s16)(s32)drone->rot.x;
    euler_angles.y = (s16)(s32)drone->rot.y;
    euler_angles.z = (s16)(s32)drone->rot.z;
    Math_Matrix3x3FromEulerZYX(&euler_angles, &rot_mtx);

    step_dist = Vec3_DistanceXZ(&drone->pos, &drone->prev_pos);
    if (step_dist == 0.0f) {
        spin_delta = 0.0f;
        jitter_range = 0.0f;
    } else {
        jitter_range = (f32)((f64)step_dist * 0.1);
        spin_delta = (step_dist / 3.6442475f) * 4096.0f;
    }

    for (idx = 0U; idx < TWINE_NUM_DRONE_ROTORS; idx++) {
        TwineUtilActor *rotor = ext->rotor_actors[idx];
        Vec3f local_off = rotor_offsets[idx];

        local_off.y -= Random_Float(jitter_range);
        Math_Matrix3x3TransformVec3(&rot_mtx, &local_off, &rotor->pos);
        Vec3_Add(&drone->pos, &rotor->pos, &rotor->pos);
        rotor->prev_pos = rotor->pos;
        rotor->rot.y = drone->rot.y + yaw_offsets[idx];
        if (yaw_offsets[idx] == 0.0f) {
            rotor->rot.x -= spin_delta;
        } else {
            rotor->rot.x += spin_delta;
        }
        rotor->rot.z = drone->rot.z;
    }
}
