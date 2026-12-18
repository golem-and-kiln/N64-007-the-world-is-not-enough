/* Modular unit level/projectile_physics_core: Projectile_SpawnAndFire, Projectile_SpawnSmokeTrail, Projectile_SpawnFlameTrail and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"


void * Portal_PackFlagsAsPtr(u32 flags) {
    union {
        u64 raw_bits;
        void * ptr;
    } packer;

    packer.raw_bits = (u64)flags;
    return packer.ptr;
}

void * Projectile_SpawnAndFire(
    s16 proj_type,
    void * owner,
    void * start_pos,
    void * target_pos,
    void * rot,
    s32 unused_arg,
    s32 damage_flags
) {
    WorldActor * owner_actor = owner;
    ProjectileDef * proj_def = start_pos;
    WorldActor * actor = Actor_AllocAndInsertHead(0x5C, (s32)(u64)target_pos, 0);
    ProjectileState * proj;
    RoomNeighborNode * step_hit;
    f32 spread;
    f32 spread2;

    if (actor == NULL) {
        return NULL;
    }

    proj = actor->extra_state;
    switch (proj_def->type & 0x7FFFU) {
        case PROJ_TYPE_BULLET:
        case PROJ_TYPE_SILENCED:
        case PROJ_TYPE_SHOTGUN:
        case PROJ_TYPE_LASER:
        case PROJ_TYPE_NO_FLASH_5:
        case PROJ_TYPE_NO_FLASH_B:
        case PROJ_TYPE_NO_FLASH_C:
        case PROJ_TYPE_NO_FLASH_16:
        case PROJ_TYPE_NO_FLASH_1E:
        case PROJ_TYPE_NO_FLASH_1F:
        case PROJ_TYPE_NO_FLASH_20:
            break;
        default:
            Actor_AdjustTintColor(owner_actor, 0xC0, 0xA0, 0x40);
            break;
    }

    proj->flags_28 = 0U;
    proj->player_slot = proj_type;
    proj->def = proj_def;
    proj->flags_24 = (u32)damage_flags;
    proj->owner_actor_type = (u16)owner_actor->actor_type;
    if (TwineRandom_Range(0x32U) >= 0x1AU) {
        proj->flags_24 &= ~0x80000U;
    }

    Vec3_Copy(rot, &actor->rot);
    actor->rot.z = 0.0f;
    actor->vel.z = 0.0f;

    spread = proj_def->spread;
    spread2 = spread + spread;
    if (unused_arg == 0) {
        f32 cos_pitch;
        f32 sin_pitch;
        f32 cos_yaw;
        f32 sin_yaw;

        actor->rot.x += Random_FloatSigned(spread2, spread);
        actor->rot.y += Random_FloatSigned(spread2, spread);
        (void)Math_CosBinaryAngle(actor->rot.y);
        cos_pitch = Math_CosBinaryAngle(actor->rot.y);
        sin_pitch = Math_SinBinaryAngle(actor->rot.y);
        cos_yaw = Math_CosBinaryAngle(actor->rot.x);
        sin_yaw = Math_SinBinaryAngle(actor->rot.x);
        proj->dir.x = sin_yaw * cos_pitch;
        proj->dir.y = -cos_yaw;
        proj->dir.z = Math_SinBinaryAngle(actor->rot.x) * sin_pitch;
    } else {
        Vec3f * aim_dir = (Vec3f *)(u64)unused_arg;
        f32 jx = Random_FloatSigned(spread2, spread) * 0.001f;
        f32 jz = Random_FloatSigned(spread2, spread) * 0.001f;
        f32 jy = Random_FloatSigned(spread2, spread) * 0.001f;

        proj->dir.x = aim_dir->x + jx;
        proj->dir.z = aim_dir->z + jz;
        proj->dir.y = aim_dir->y + jy;
        Vec3_Normalize(&proj->dir, &proj->dir);
    }

    proj->timer = 0.0f;
    proj->distance_traveled = 0.0f;
    actor->sub_state = 0;
    actor->homing_locked = 0;
    proj->splash_count = 0U;
    actor->flags_58 |= 0x10000U;
    actor->height = 1.0f;

    {
        void * room_head = owner_actor->room;
        ListNode_InsertIntoRoomList(actor, room_head);
    }

    actor->prev_pos = owner_actor->pos;
    step_hit = Collision_StepRoomAndMesh(actor->room, &actor->prev_pos, &actor->pos, NULL);
    if (step_hit != NULL) {
        WorldRoom * new_room = step_hit->room;
        void * new_room_head = new_room;

        ListNode_Unlink(actor);
        ListNode_InsertIntoRoomList(actor, new_room_head);
        actor->room = new_room;
        actor->state_flags |= 0x400U;
        actor->prev_pos = actor->pos;
        actor->vel = actor->rot;
        if ((step_hit->flags_26 & 0x1000U) != 0U) {
            Decal_SpawnImpactEffect(step_hit, &actor->pos, (s32)(u64)new_room);
        }
    }

    actor->actor_type = 6;
    proj->tracer_camera_actor = NULL;
    if ((proj_def->flags_60 & 0x8U) != 0U) {
        if (((damage_flags & 0x80000) == 0) && (gStageMenu_BootConfig == 0)) {
            WorldActor * tracer_cam = Camera_SpawnPlayerCameraActor(&actor->pos, NULL, 0x1E);
            proj->tracer_camera_actor = tracer_cam;
            tracer_cam->owner_actor = actor;
            if (proj->tracer_camera_actor != NULL) {
                Camera_SnapToActorPose(actor, Level_GetPlayerCamera2());
                Level_GetPlayerCamera2()->prev_pos = Level_GetPlayerCamera2()->pos;
                Level_GetPlayerCamera2()->tracked_room = owner_actor->room;
            }
        }
        actor->actor_type = 7;
    }

    if (proj_def->sfx_id != 0U) {
        u16 sfx_id = proj_def->sfx_id;
        proj->sfx_state_54 = 0U;
        proj->sfx_state_55 = 0xFFU;
        proj->sfx_state_52 = 0U;
        proj->sfx_state_53 = 0U;
        proj->sfx_state_56 = 1U;
        proj->sound_id = sfx_id;
        proj->sfx_param_48 = (f32)Level_GetSurfaceMaterialColorLut()[sfx_id];
        proj->sfx_param_4C = (f32)Level_GetSurfaceMaterialSpecLut()[sfx_id];
        proj->sfx_handle = -1;
        proj->sfx_param_40 = 1000.0f;
        proj->sfx_param_44 = 1000.0f;
    }

    if ((proj->def->flags_60 & 0x1000U) != 0U) {
        proj->speed = proj_def->speed * 0.25f;
    } else {
        proj->speed = proj_def->speed;
    }

    proj->life_ticks = 0x69;
    if ((proj->def->flags_64 & 0x8000U) != 0U) {
        proj->life_ticks = 0x96;
    }

    return actor;
}

void Projectile_SpawnSmokeTrail(void * actor) {
    WorldActor * proj_actor = actor;
    Vfx_SpawnBillboard(
        proj_actor->room,
        &proj_actor->pos.x,
        &proj_actor->rot,
        NULL,
        0.25f,
        1.0f,
        0x1B,
        0xFBU,
        0x17U,
        0x40U,
        0x80808010U);
}

void Projectile_SpawnFlameTrail(void * actor) {
    WorldActor * proj_actor = actor;
    Vfx_SpawnBillboard(
        proj_actor->room,
        &proj_actor->pos.x,
        &proj_actor->rot,
        NULL,
        0.3f,
        0.9f,
        0x19,
        0xFBU,
        0x17U,
        0x80U,
        0x80808020U);
}

s32 Projectile_ApplyHitToTarget(void * unused_ctx, void * projectile, void * hit_pos) {
    WorldActor * proj_actor = projectile;
    ProjectileState * proj = proj_actor->extra_state;

    (void)unused_ctx;

    if ((Level_GetCollisionHitProp() != NULL) && ((Level_GetCollisionHitProp()->flags & 0x300000U) != 0U)) {
        void * prop_handle = Level_GetCollisionHitProp();
        Surface_DamageProp(proj_actor->room, prop_handle, hit_pos, proj->def->damage, Portal_PackFlagsAsPtr(proj->flags_24));
        return 1;
    }

    if ((Level_GetCollisionHitActor() != NULL) && ((Level_GetCollisionHitActor()->flags_5C & 0x300000U) != 0U)) {
        Surface_DamageActor(Level_GetCollisionHitActor(), hit_pos, proj->def->damage, Portal_PackFlagsAsPtr(proj->flags_24));
        return 1;
    }

    return 0;
}
