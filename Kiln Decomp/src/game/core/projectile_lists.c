/* Modular unit core/projectile_lists: Projectile_SpawnHoming, Projectile_StopAudioVoice, Projectile_UpdateForwardVector and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void *Projectile_SpawnHoming(s32 pos_ptr, void *room_ptr, void *spawn_desc) {
    TwineVec3Words *init_rot = room_ptr;
    TwineActorSpawnDesc *desc = spawn_desc;
    TwineActor *actor = Actor_AllocAndInsertHead(0x20, pos_ptr, (s32)(uintptr_t)(room_ptr));

    if (actor != NULL) {
        TwineProjectileExt *proj_ext = actor->ext_data;
        TwineVec3Words *rot_words = (TwineVec3Words *)&proj_ext->target_pitch;

        proj_ext->room_alert_id = (u8)desc->sp_item;
        actor->type_id = TWINE_ACTOR_TYPE_HOMING_MISSILE;
        actor->sub_state = TWINE_MISSILE_STATE_ALIGN_ONLY;
        actor->state_timer = 0U;
        *rot_words = *init_rot;
        proj_ext->voice_handle = -1;
        Vec3_Zero(&proj_ext->target_pos);
        ModelAsset_AttachToActor(actor, (s32)desc->model_entry_index, (s32)(*desc->bank_id_ptr));
        actor->render_flags |= 0x200U;
        WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor, 1U);
    }
    return actor;
}

void Projectile_StopAudioVoice(void *projectile) {
    TwineProjectileExt *proj_ext = projectile;
    s32 handle = proj_ext->voice_handle;

    if (handle != -1) {
        Sfx_StopVoiceAndUnregister(handle);
        proj_ext->voice_handle = -1;
    }
}

void Projectile_UpdateForwardVector(void *projectile) {
    TwineActor *actor = projectile;
    f32 rot_mtx[3][3];
    s16 angles[3];
    Vec3f forward_pos;

    angles[0] = (s16)(s32)actor->rot.x;
    angles[1] = (s16)(s32)actor->rot.y;
    angles[2] = (s16)(s32)actor->rot.z;
    Math_Matrix3x3FromEulerZYX(angles, rot_mtx);
    Math_Matrix3x3TransformVec3(rot_mtx, &gProjectile_UpdateForwardVector_VecBuf_1, &forward_pos);
    Vec3_Add(&actor->pos, &forward_pos, &forward_pos);
    Projectile_SpawnAndFire(-1, actor, &gProjectile_UpdateForwardVector_VecBuf_2, &forward_pos, &actor->rot, 0, 0x3E000);
}

void Projectile_SteerTowardTarget(void *projectile) {
    TwineActor *actor = projectile;
    TwineProjectileExt *proj_ext = actor->ext_data;
    Vec3f delta;
    f32 horiz_dist;
    f32 desired_pitch;
    f32 desired_yaw;
    f32 pitch_err;
    f32 yaw_err;

    Vec3_Sub(&proj_ext->target_pos, &actor->pos, &delta);
    horiz_dist = Vec2_LengthApprox(delta.x, delta.z);
    if (horiz_dist < 4.0f) {
        horiz_dist = 4.0f;
    }

    desired_pitch = -(Math_Atan2Fast(delta.y, horiz_dist) * 651.8986f);
    desired_yaw = Math_Atan2Fast(delta.x, delta.z) * 651.8986f;
    pitch_err = (f32)Angle_Diff12Bit((s32)desired_pitch, (s32)proj_ext->target_pitch);
    yaw_err = (f32)Angle_Diff12Bit((s32)desired_yaw, (s32)proj_ext->target_yaw);

    if (pitch_err < -56.88889f) {
        pitch_err = -56.88889f;
    } else if (pitch_err > 739.5556f) {
        pitch_err = 739.5556f;
    }
    if (yaw_err < -739.5556f) {
        yaw_err = -739.5556f;
    } else if (yaw_err > 739.5556f) {
        yaw_err = 739.5556f;
    }

    actor->rot.x = (f32)((f64)actor->rot.x + ((f64)((proj_ext->target_pitch - pitch_err) - actor->rot.x) * kConstFloat_Core_27B0));
    actor->rot.z = 0.0f;
    actor->rot.y = (f32)((f64)actor->rot.y + ((f64)((proj_ext->target_yaw - yaw_err) - actor->rot.y) * kConstFloat_Core_27B0));
}

s32 Projectile_UpdateFlight(void *projectile) {
    TwineActor *actor = projectile;
    TwineProjectileExt *proj_ext = actor->ext_data;

    switch ((TwineProjectileFlightState)actor->sub_state) {
    case TWINE_MISSILE_STATE_ALIGN_ONLY:
        actor->rot.x = (f32)((f64)actor->rot.x + ((f64)(proj_ext->target_pitch - actor->rot.x) * 0.1));
        actor->rot.y = (f32)((f64)actor->rot.y + ((f64)(proj_ext->target_yaw - actor->rot.y) * 0.1));
        break;
    case TWINE_MISSILE_STATE_ARMING:
        actor->state_timer -= 1U;
        if ((s16)actor->state_timer <= 0) {
            actor->sub_state = TWINE_MISSILE_STATE_START_BURN_A;
            actor->state_timer = 0xFU;
        }
        Projectile_SteerTowardTarget(actor);
        break;
    case TWINE_MISSILE_STATE_START_BURN_A:
        Projectile_SteerTowardTarget(actor);
        proj_ext->voice_handle = Core_PlaySfxAtPos(Core_GetMissileFireSfxId(), &actor->pos);
        actor->sub_state = TWINE_MISSILE_STATE_FLARE_A;
        break;
    case TWINE_MISSILE_STATE_CRUISE_A:
        Projectile_SteerTowardTarget(actor);
        Projectile_UpdateForwardVector(actor);
        actor->state_timer -= 1U;
        if ((s16)actor->state_timer <= 0) {
            Projectile_StopAudioVoice(proj_ext);
            actor->sub_state = TWINE_MISSILE_STATE_ARMING;
            actor->state_timer = 0x1EU;
        }
        break;
    case TWINE_MISSILE_STATE_FLARE_A:
        Projectile_SteerTowardTarget(actor);
        proj_ext->voice_handle = Core_PlaySfxAtPos(Core_GetMissileFireSfxId(), &actor->pos);
        actor->sub_state = TWINE_MISSILE_STATE_CRUISE_B;
        break;
    case TWINE_MISSILE_STATE_RESET:
        Projectile_StopAudioVoice(proj_ext);
        actor->state_timer = 0x1EU;
        actor->sub_state = TWINE_MISSILE_STATE_ALIGN_ONLY;
        break;
    case TWINE_MISSILE_STATE_START_BURN_B:
        Projectile_SteerTowardTarget(actor);
        Projectile_UpdateForwardVector(actor);
        if (proj_ext->room_alert_id != 0U) {
            *(&gAi_MissionFlagTable + proj_ext->room_alert_id) = 1U;
        }
        break;
    case TWINE_MISSILE_STATE_CRUISE_B:
        Projectile_SteerTowardTarget(actor);
        Projectile_UpdateForwardVector(actor);
        if (proj_ext->room_alert_id != 0U) {
            *(&gAi_MissionFlagTable + proj_ext->room_alert_id) = 1U;
        }
        break;
    case TWINE_MISSILE_STATE_REARM:
        Projectile_StopAudioVoice(proj_ext);
        actor->sub_state = TWINE_MISSILE_STATE_START_BURN_A;
        break;
    default:
        break;
    }
    return 0;
}
