/* Modular unit player/vfx_particles_core: Vfx_SpawnSparkBurst, Vfx_SpawnDebrisBurst, Vfx_UpdateFadeParticle and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void Vfx_SpawnSparkBurst(void *vel_dir, f32 *pos, f32 spread, u32 count, s32 anim_id, s32 anim_flags) {
    PropActor *origin_actor = vel_dir;
    f32 half_spread = spread * 0.5f;
    u32 idx;

    for (idx = 0U; idx < count; idx++) {
        PropActor *spark = Actor_AllocAndInsertHead(0x20, (s32)(uintptr_t)(pos), 0);

        if (spark != NULL) {
            VfxParticleState *state = spark->extra_state;

            spark->actor_type = PLAYER_ACTOR_TYPE_SPARK_PARTICLE;
            state->lifetime = 0x1E;
            spark->scale = Random_Float(1.0f) + 0.25f;
            state->vel.x = Random_FloatSigned(spread, half_spread);
            state->vel.y = Random_FloatSigned(spread, half_spread);
            state->vel.z = Random_FloatSigned(spread, half_spread);
            state->rot_vel.x = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            state->rot_vel.y = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            state->rot_vel.z = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            spark->render_flags |= 0x10000U;
            ModelAsset_AttachToActor(spark, anim_id, anim_flags);
            Player_InsertIntoRoomList(spark, origin_actor->room);
        }
    }
}

void Vfx_SpawnDebrisBurst(void *vel_dir, f32 *pos, void *unused_arg, f32 spread, u32 count) {
    PropActor *origin_actor = vel_dir;
    Vec3f *base_vel = unused_arg;
    f32 half_spread = spread * 0.5f;
    u32 idx;

    for (idx = 0U; idx < count; idx++) {
        PropActor *debris = Actor_AllocAndInsertHead(0x20, (s32)(uintptr_t)(pos), 0);

        if (debris != NULL) {
            VfxParticleState *state = debris->extra_state;

            debris->sub_state = 0;
            debris->actor_type = PLAYER_ACTOR_TYPE_FALLING_DEBRIS;
            state->lifetime = (s16)(TwineRandom_Range(4U) + 4U);
            debris->color_a = 0xFFU;
            state->alpha_step = (u8)(0xFF / state->lifetime);
            debris->scale = Random_Float(0.5f) + 0.5f;
            state->vel.x = (base_vel->x + Random_Float(spread)) - half_spread;
            state->vel.y = (base_vel->y + Random_Float(spread)) - half_spread;
            state->vel.z = (base_vel->z + Random_Float(spread)) - half_spread;
            Vec3_Scale(&state->vel, 6.0f, &state->vel);
            state->speed_or_spread = Vec3_Normalize(NULL, &state->vel);
            debris->color_r = 0xFFU;
            debris->color_g = 0xFFU;
            debris->color_b = 0U;
            debris->render_flags |= 0x10000U;
            ModelAsset_AttachToActor(debris, (s32)(TwineRandom_Range(3U) + 0xFU), 0x1B);
            Vec3_ToPitchYawApprox(&debris->rot, state->vel.x, state->vel.y, state->vel.z);
            debris->rot.x = -debris->rot.x;
            Player_InsertIntoRoomList(debris, origin_actor->room);
        }
    }
}

void Vfx_UpdateFadeParticle(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;

    actor->color_a = (u8)(actor->color_a - state->alpha_step);
    if (state->lifetime > 0) {
        state->lifetime -= 1;
        actor->pos.x += state->vel.x * 0.033333335f;
        actor->pos.y += state->vel.y * 0.033333335f;
        actor->pos.z += state->vel.z * 0.033333335f;
    } else {
        actor->state_flags |= 1U;
    }
}

void Vfx_UpdateFallingDebris(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;

    if ((state->lifetime <= 0) || ((state->lifetime -= 1), (actor->pos.y < actor->room->bounds->min_y))) {
        actor->state_flags |= 1U;
        return;
    }
    actor->pos.x += state->vel.x * 0.033333335f;
    actor->pos.y += state->vel.y * 0.033333335f;
    actor->pos.z += state->vel.z * 0.033333335f;
    state->vel.y -= 0.32666668f;
    Vec3_Add(&state->rot_vel, &actor->rot, &actor->rot);
}

void Vfx_SpawnEmitter(f32 *pos, s32 rand_rate, s32 emit_type, s16 emit_param) {
    PropActor *actor = Actor_AllocAndInsertHead(8, (s32)(uintptr_t)(pos), 0);

    if (actor != NULL) {
        VfxEmitterState *state = actor->extra_state;

        state->spawn_table = emit_type;
        state->spawn_count = (u8)emit_param;
        actor->weapon_state = (s16)(rand_rate + 1);
        actor->actor_type = PLAYER_ACTOR_TYPE_VFX_EMITTER;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
}

void Vfx_UpdateEmitter(void *entity) {
    PropActor *actor = entity;

    if ((((actor->render_flags & 4U) != 0U) || ((actor->state_flags & 0x3000U) != 0U)) && (TwineRandom_Range((u32)(u16)actor->weapon_state) == 0U)) {
        VfxEmitterState *state = actor->extra_state;
        Vec3f spawn_pos = actor->pos;

        Pickup_GetRandomSpawnPos(state->spawn_table, (s32)state->spawn_count, &spawn_pos, NULL);
        Vfx_SpawnSmokePuff(actor->room, 1U, &spawn_pos.x, &spawn_pos.x);
    }
    actor->state_flags = 0U;
}

void Vfx_SpawnSmokePuff(void *unused_arg, u32 count, f32 *pos, f32 *vel) {
    PlayerRoom *room = unused_arg;
    Vec3f *start_pos = (Vec3f *)pos;
    Vec3f *end_pos = (Vec3f *)vel;
    u32 idx;

    for (idx = 0U; idx < count; idx++) {
        f32 t = Random_Float(1.0f);
        Vec3f cur_pos;

        cur_pos.y = (t * (end_pos->y - start_pos->y)) + start_pos->y;
        if (cur_pos.y < room->mesh_hdr->water_height) {
            PropActor *smoke;

            cur_pos.x = (t * (end_pos->x - start_pos->x)) + start_pos->x;
            cur_pos.z = (t * (end_pos->z - start_pos->z)) + start_pos->z;
            smoke = Actor_AllocAndInsertHead(0x20, (s32)(uintptr_t)(&cur_pos), 0);
            if (smoke != NULL) {
                VfxParticleState *state = smoke->extra_state;

                ModelAsset_AttachToActor(smoke, 0, 0x1B);
                smoke->actor_type = PLAYER_ACTOR_TYPE_RISING_SMOKE;
                state->lifetime = (s16)TwineRandom_Range(0xB4U);
                state->vel.y = 0.0f;
                state->vel.x = (f32)((f64)Random_Float(0.025f) - kConstFloat_Player_4128);
                state->vel.z = (f32)((f64)Random_Float(0.025f) - kConstFloat_Player_4128);
                smoke->scale = (f32)((f64)Random_Float(0.5f) + kConstFloat_Player_4130);
                Player_InsertIntoRoomList(smoke, room);
                smoke->color_r = 0U;
                smoke->color_g = 0U;
                smoke->color_b = 0x55U;
            }
        }
    }
}

void Vfx_UpdateRisingSmoke(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;
    PlayerRoom *room = actor->room;

    state->lifetime -= 1;
    actor->scale = (f32)((f64)actor->scale + kConstFloat_Player_4138);
    if (room != NULL) {
        f32 water_y = room->mesh_hdr->water_height;

        if (water_y < actor->pos.y) {
            actor->pos.y = water_y;
            Vfx_SpawnBillboard(actor->room, &actor->pos.x, NULL, NULL, 0.25f, 1.05f, 0x1C, 0x1BU, 0x2CU, 0x40008080U, 0x80808008U);
            actor->state_flags |= 1U;
            return;
        }
        if ((state->lifetime <= 0) || (room->bounds->max_y < actor->pos.y)) {
            actor->state_flags |= 1U;
            return;
        }
        Vec3_Add(&state->vel, &actor->pos, &actor->pos);
        state->vel.x = (f32)((f64)state->vel.x * kConstFloat_Player_4140);
        state->vel.z = (f32)((f64)state->vel.z * kConstFloat_Player_4140);
        state->vel.y += (actor->scale * 0.001f) + 0.0012760417f;
        actor->render_flags |= 1U;
        return;
    }
    actor->state_flags |= 1U;
}

void *Vfx_SpawnSteamVent(f32 *pos, s32 rand_rate) {
    PropActor *actor = Actor_AllocAndInsertHead(0xC, (s32)(uintptr_t)(pos), 0);

    if (actor != NULL) {
        actor->weapon_state = (s16)((rand_rate & 0xFF) + 1);
        actor->actor_type = PLAYER_ACTOR_TYPE_STEAM_VENT;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void Vfx_SpawnFireBurst(void *vel_dir, f32 *pos, f32 spread, u32 count, s32 anim_id, s32 anim_flags) {
    PropActor *origin_actor = vel_dir;
    f32 half_spread = spread * 0.5f;
    u32 idx;

    for (idx = 0U; idx < count; idx++) {
        PropActor *fire = Actor_AllocAndInsertHead(0x20, (s32)(uintptr_t)(pos), 0);

        if (fire != NULL) {
            VfxParticleState *state = fire->extra_state;

            fire->actor_type = PLAYER_ACTOR_TYPE_FIRE_PARTICLE;
            state->lifetime = 0x3C;
            fire->sub_state = 0;
            fire->scale = Random_Float(0.25f) + 0.25f;
            state->vel.x = Random_FloatSigned(spread, half_spread);
            state->vel.y = Random_FloatSigned(spread, half_spread);
            state->vel.z = Random_FloatSigned(spread, half_spread);
            state->rot_vel.x = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            state->rot_vel.y = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            state->rot_vel.z = (f32)(s32)(TwineRandom_Range(0x100U) - 0x80U);
            fire->color_b = 0xFFU;
            fire->color_r = 0U;
            fire->color_g = 0U;
            fire->render_flags |= 0x10000U;
            ModelAsset_AttachToActor(fire, anim_id, anim_flags);
            Player_InsertIntoRoomList(fire, origin_actor->room);
        }
    }
}

void Vfx_UpdateFireParticle(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;
    PlayerRoom *room = actor->room;

    actor->color_r += 1U;
    actor->color_g += 1U;
    actor->color_b -= 1U;
    if (state->lifetime > 0) {
        f32 min_y = room->bounds->min_y;

        state->lifetime -= 1;
        if (actor->pos.y < min_y) {
            actor->pos.y = min_y;
            state->vel.x *= Random_Float(0.9f) - 0.45f;
            state->vel.y = (f32)((f64)state->vel.y * kConstFloat_Player_4150);
            state->vel.z *= Random_Float(0.9f) - 0.45f;
            actor->scale = (f32)((f64)actor->scale * kConstFloat_Player_4158);
        }
        actor->pos.x += state->vel.x * 0.033333335f;
        actor->pos.y += state->vel.y * 0.033333335f;
        actor->pos.z += state->vel.z * 0.033333335f;
        state->vel.y = (f32)((f64)state->vel.y - kConstFloat_Player_4160);
        Vec3_Add(&state->rot_vel, &actor->rot, &actor->rot);
        if (actor->pos.y < room->mesh_hdr->water_height) {
            Vfx_SpawnBillboard(actor->room, &actor->pos.x, &actor->rot, NULL, 0.1f, 1.01f, 0x19, 0xFBU, 0x17U, 0x80U, 0x80808002U);
            Vfx_SpawnBillboard(actor->room, &actor->pos.x, NULL, NULL, 0.25f, Random_Float(0.05f) + 1.05f, 0x1C, 0x1BU, 0x2CU, 0x40008080U, 0x80808008U);
            actor->state_flags |= 1U;
        }
    } else {
        if (TwineRandom_Range(4U) == 0U) {
            Vfx_SpawnFireBurst(actor, &actor->pos.x, 2.0f, 2U, 0x16, 0xFB);
        }
        actor->state_flags |= 1U;
    }
}

void Vfx_UpdateSteamVent(void *entity) {
    PropActor *actor = entity;

    if (((actor->render_flags & 4U) != 0U) || ((actor->state_flags & 0x3000U) != 0U)) {
        actor->state_flags &= 1U;
        if (TwineRandom_Range((u32)(u16)actor->weapon_state) == 0U) {
            PlayerCameraState *cam = Player_GetCameraSlot(0);

            if ((cam != NULL) && ((cam->cam_flags & 8U) == 0U)) {
                Player_PlaySurfaceVentAtVec3(&actor->pos);
            }
            Vfx_SpawnFireBurst(actor, &actor->pos.x, 2.0f, TwineRandom_Range(4U) + 2U, 0x16, 0xFB);
        }
    }
}

s32 Vfx_SpawnDustCloud(f32 *pos, void *params) {
    PropActor *actor = Actor_AllocAndInsertHead(0xC, (s32)(uintptr_t)(pos), 0);
    PropSpawnDesc *desc = params;

    if (actor != NULL) {
        VfxParticleState *state = actor->extra_state;
        Vec3f ray_hit_a;
        Vec3f ray_hit_b;

        actor->weapon_state = (s16)(desc->param_2C + 1U);
        state->speed_or_spread = ((f32)desc->param_2E * 0.1f) + 1.0f;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
        state->vel.x = actor->pos.y - 150.0f;
        if ((Collision_RaycastWorldAndActors(actor->room, &actor->pos.x, &ray_hit_a, &ray_hit_b, 150.0f, NULL, NULL, NULL) & 0xFF) != 0) {
            state->vel.x = ray_hit_a.y;
        }
        if ((gVfx_SpawnDustCloud_Ptr != 0) && (state->vel.x < ray_hit_b.y)) {
            state->vel.x = ray_hit_b.y;
        }
        actor->actor_type = PLAYER_ACTOR_TYPE_DUST_SPAWNER;
    }
    return 0;
}

void Vfx_UpdateDustSpawner(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;

    if ((((actor->render_flags & 4U) != 0U) || ((actor->state_flags & 0x3000U) != 0U)) && (TwineRandom_Range((u32)(u16)actor->weapon_state) == 0U)) {
        Vec3f spawn_pos = actor->pos;
        PropActor *dust;

        spawn_pos.x += Random_FloatSigned(2.0f, 1.0f) * state->speed_or_spread;
        spawn_pos.z += Random_FloatSigned(2.0f, 1.0f) * state->speed_or_spread;
        dust = Actor_AllocAndInsertHead(0xC, (s32)(uintptr_t)(&spawn_pos), 0);
        if (dust != NULL) {
            VfxParticleState *dust_state = dust->extra_state;

            ModelAsset_AttachToActor(dust, 2, 0x1B);
            dust_state->vel.x = state->vel.x;
            dust_state->vel.y = -Random_Float(0.32666668f);
            dust->actor_type = PLAYER_ACTOR_TYPE_DUST_CLOUD;
            dust->color_r = 0U;
            dust->color_g = 0U;
            dust->color_b = 0U;
            dust->color_a = 0x40U;
            Player_InsertIntoRoomList(dust, actor->room);
        }
    }
    actor->state_flags = 0U;
}

void Vfx_UpdateDustCloud(void *entity) {
    PropActor *actor = entity;
    VfxParticleState *state = actor->extra_state;
    PlayerRoom *room = actor->room;
    s32 despawn = 0;

    if (state->vel.y > -6.533334f) {
        state->vel.y -= 0.32666668f;
    }
    actor->pos.y += state->vel.y * 0.033333335f;
    if (actor->pos.y < state->vel.x) {
        actor->pos.y = state->vel.x;
        despawn = 1;
    }
    if (room != NULL) {
        f32 water_y = room->mesh_hdr->water_height;

        if (actor->pos.y < water_y) {
            actor->pos.y = water_y;
            despawn = 1;
        }
    } else {
        despawn = 1;
    }
    if (despawn != 0) {
        Vfx_SpawnBillboard(actor->room, &actor->pos.x, NULL, NULL, 0.25f, 1.05f, 0x1C, 0x1BU, 0x2CU, 0x40008080U, 0x80808008U);
        actor->state_flags |= 1U;
    }
    if (room == NULL) {
        actor->state_flags |= 1U;
    } else {
        actor->render_flags |= 1U;
    }
}

void Vfx_SpawnParticleEx(s16 effect_type, f32 *pos, void *rot, s32 rand_rate, u16 min_scale, u16 max_scale, u8 flags, s32 model_id, u16 anim_id) {
    PropActor *actor = Actor_AllocAndInsertHead(0x2C, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    u32 idx = (u32)(u16)effect_type;

    if (actor != NULL) {
        VfxBillboardState *state = actor->extra_state;
        const u16 *model_tbl = Player_GetParticleModelTable();
        const u8 *r_tbl = Player_GetParticleColorR();
        const u8 *g_tbl = Player_GetParticleColorG();
        const u8 *b_tbl = Player_GetParticleColorB();

        state->spawn_table = model_id;
        state->pad_20 = (u8)(anim_id >> 8);
        state->spawn_count = (u8)(anim_id & 0xFFU);
        state->packed_model_bank = (state->packed_model_bank & 0xFU) | ((u32)model_tbl[idx] << 4) | 0x0FB00000U;
        actor->color_r = r_tbl[idx];
        actor->color_g = g_tbl[idx];
        actor->color_b = b_tbl[idx];
        actor->weapon_state = (s16)(rand_rate + 1);
        state->min_rate = (u8)(min_scale + 1U);
        state->max_rate = (u8)(max_scale + 1U);
        actor->sub_state = 0;
        actor->actor_type = (u16)effect_type;
        state->trigger_flag = flags;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
}

void Vfx_UpdateTimedEmitter(void *entity) {
    PropActor *actor = entity;

    if (((actor->render_flags & 4U) != 0U) || ((actor->state_flags & 0x3000U) != 0U)) {
        VfxBillboardState *state = actor->extra_state;

        switch ((VfxEmitterStateMode)actor->sub_state) {
        case VFX_EMITTER_STATE_INIT:
        {
            Vec3f dir = *Player_GetZeroVec3();
            Vec3s angles;
            TwineMatrix4f rot_mtx;

            angles.x = (s16)(s32)actor->rot.x;
            angles.y = (s16)(s32)actor->rot.y;
            angles.z = (s16)(s32)actor->rot.z;
            Math_Matrix3x3FromEulerZYX(&angles, &rot_mtx);
            Math_Matrix3x3TransformVec3InPlace(&rot_mtx, &dir);
            state->vel = dir;
            actor->sub_state = 1;
            break;
        }
        case VFX_EMITTER_STATE_ACTIVE:
            if ((state->trigger_flag == 0U) || (Player_GetStageFlag(state->trigger_flag) != 0U)) {
                if (TwineRandom_Range((u32)(u16)actor->weapon_state) == 0U) {
                    Vec3f spawn_pos = actor->pos;
                    Vec3f spawn_rot = actor->rot;
                    u32 notify_mask = 0U;

                    Pickup_GetRandomSpawnPos(state->spawn_table, (s32)state->spawn_count, &spawn_pos, &spawn_rot);
                    Vfx_SpawnShockwaveRing(actor);
                    Actor_AlertNearbyGuards(actor, 1.5f, 10.0f);
                    if (actor->actor_type >= PLAYER_ACTOR_TYPE_TIMED_EMITTER_A) {
                        if (actor->actor_type == PLAYER_ACTOR_TYPE_TIMED_EMITTER_C) {
                            notify_mask = 0x02000000U;
                        }
                        if (actor->room != NULL) {
                            PropActor *room_actor = actor->room->actors_head;

                            while (room_actor != NULL) {
                                room_actor->state_flags |= notify_mask;
                                room_actor = room_actor->next;
                            }
                        }
                    }
                }
                if (TwineRandom_Range((u32)state->min_rate) == 0U) {
                    actor->sub_state = 2;
                }
            }
            break;
        case VFX_EMITTER_STATE_COOLDOWN:
            if (TwineRandom_Range((u32)state->max_rate) == 0U) {
                actor->sub_state = 1;
            }
            break;
        default:
            break;
        }
    }
    actor->state_flags = 0U;
}

void Vfx_SpawnTrailParticle(f32 *pos, void *unused_rot, f32 *vel, s16 entity_type) {
    PropActor *origin = (PropActor *)pos;
    Vec3f *vel_vec = (Vec3f *)vel;
    PropActor *trail = Actor_AllocAndInsertHead(0x48, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(unused_rot));

    if (trail != NULL) {
        VfxTrailState *state = trail->extra_state;

        state->reserved_18 = 0;
        state->packed_model_bank = (((state->packed_model_bank & 0xFFF0000FU) | 0x190U) & 0x19FU) | 0x0FB00000U;
        trail->actor_type = (u16)entity_type;
        trail->sub_state = 0;
        if (vel_vec != NULL) {
            state->vel = *vel_vec;
        }
        state->timer = 0x12C;
        state->sfx_id = 0x42U;
        state->sfx_volume = 0xFFU;
        state->pad_44 = 0U;
        state->loop_mode_a = 0U;
        state->loop_mode_b = 0U;
        state->active_flag = 1U;
        state->volume = (f32)gVfx_SpawnTrailParticle_State_1;
        state->sfx_handle = -1;
        state->min_range = 1000.0f;
        state->max_range = 1000.0f;
        state->pitch = (f32)gVfx_SpawnTrailParticle_State_2;
        Player_InsertIntoRoomList(trail, origin->room);
    }
}

void Vfx_UpdateBeamSmoke(void *entity) {
    PropActor *actor = entity;
    VfxTrailState *state = actor->extra_state;

    Sfx_UpdateLooping3DSound(actor, &state->sfx_handle);
    if ((state->timer & 3) == 0) {
        Vfx_SpawnShockwaveRing(actor);
    }
    state->timer -= 1;
    if (state->timer < 0xF0) {
        Actor_AlertNearbyGuards(actor, 1.5f, 10.0f);
    }
    if ((state->timer == 0) || ((actor->state_flags & 0x3000U) == 0U)) {
        Sfx_StopLoopingChannel(&state->sfx_handle);
        actor->state_flags |= 1U;
    }
}

void Vfx_SpawnShockwaveRing(void *entity) {
    PropActor *origin = entity;
    PropActor *ring = Actor_AllocAndInsertHead(0x2C, (s32)(uintptr_t)(&origin->pos), 0);

    if (ring != NULL) {
        VfxBillboardState *state = ring->extra_state;
        VfxBillboardState *origin_state = origin->extra_state;
        u32 packed;

        ring->actor_type = PLAYER_ACTOR_TYPE_SHOCKWAVE_RING;
        state->vel = origin_state->vel;
        state->vel.x = ((state->vel.x * 0.06f) + Random_Float(0.02f)) - 0.01f;
        state->vel.y = ((state->vel.y * 0.06f) + Random_Float(0.02f)) - 0.01f;
        state->vel.z = ((state->vel.z * 0.06f) + Random_Float(0.02f)) - 0.01f;
        ring->rot.z = (f32)TwineRandom_Range(0x1000U);
        ring->scale = 0.2f;
        state->lifetime = 0x20;
        ring->color_a = 0xFFU;
        ring->color_r = origin->color_r;
        ring->color_g = origin->color_g;
        ring->color_b = origin->color_b;
        packed = origin_state->packed_model_bank;
        ModelAsset_AttachToActor(ring, (s32)((packed >> 4) & 0xFFFFU), (s32)(s16)(packed >> 20));
        Player_InsertIntoRoomList(ring, origin->room);
    }
}

void Vfx_UpdateShockwaveRing(void *entity) {
    PropActor *actor = entity;
    VfxBillboardState *state = actor->extra_state;
    PlayerRoom *room = actor->room;
    f32 water_y;
    f32 max_y;

    Vec3_Add(&state->vel, &actor->pos, &actor->pos);
    actor->scale += 0.02f;
    water_y = room->mesh_hdr->water_height;
    if (actor->pos.y < water_y) {
        actor->pos.y = water_y;
    }
    max_y = room->bounds->max_y;
    if (max_y < actor->pos.y) {
        actor->pos.y = max_y;
    }
    actor->color_a = (u8)(actor->color_a - 8U);
    state->lifetime -= 1;
    if (state->lifetime <= 0) {
        actor->state_flags |= 1U;
    }
}

void *Vfx_SpawnBillboard(void *room, f32 *pos, void *rot, f32 *vel, f32 scale, f32 growth, s32 entity_type, u32 model_id, u32 anim_id, u32 color_rgba, u32 blend_rgba) {
    PropActor *actor;

    if (room == NULL) {
        return NULL;
    }
    actor = Actor_AllocAndInsertHead(0x2C, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    if (actor != NULL) {
        VfxBillboardState *state = actor->extra_state;
        Vec3f *vel_vec = (Vec3f *)vel;

        if (vel_vec == NULL) {
            Vec3_Zero(&state->vel);
        } else {
            state->vel = *vel_vec;
        }
        actor->actor_type = (u16)anim_id;
        actor->scale = scale;
        state->growth_rate = growth;
        actor->color_r = (u8)(color_rgba >> 24);
        actor->color_g = (u8)(color_rgba >> 16);
        actor->color_b = (u8)(color_rgba >> 8);
        actor->color_a = (u8)color_rgba;
        state->delta_r = (s8)((blend_rgba >> 24) + 0x80U);
        state->delta_g = (s8)((blend_rgba >> 16) + 0x80U);
        state->delta_b = (s8)((blend_rgba >> 8) + 0x80U);
        state->delta_a = (s8)blend_rgba;
        ModelAsset_AttachToActor(actor, entity_type, (s32)model_id);
        if (room != NULL) {
            Player_InsertIntoRoomList(actor, room);
        } else {
            WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
        }
    }
    return actor;
}

void Vfx_UpdateBillboard(void *entity) {
    PropActor *actor = entity;
    VfxBillboardState *state = actor->extra_state;
    s32 alpha_next;
    s32 apply_growth = 0;

    Vec3_Add(&state->vel, &actor->pos, &actor->pos);
    switch ((PlayerActorTypeId)actor->actor_type) {
    case PLAYER_ACTOR_TYPE_BILLBOARD_SPARK:
    {
        PlayerRoom *room = actor->room;
        f32 next_y = actor->pos.y + 0.020416668f;
        f32 max_y = room->bounds->max_y;

        actor->rot.z += 16.0f;
        actor->pos.y = next_y;
        if (max_y < next_y) {
            actor->pos.x += state->vel.x;
            actor->pos.z += state->vel.z;
            actor->pos.y = max_y;
        } else {
            apply_growth = 1;
        }
        break;
    }
    case PLAYER_ACTOR_TYPE_BILLBOARD_GLOW:
    case PLAYER_ACTOR_TYPE_BILLBOARD_RING:
        apply_growth = 1;
        break;
    case PLAYER_ACTOR_TYPE_BILLBOARD_TRACER_A:
    {
        f32 next_y = actor->pos.y + 0.010208334f;
        f32 max_y = actor->room->bounds->max_y;

        actor->rot.z += 16.0f;
        actor->pos.y = next_y;
        if (max_y < next_y) {
            actor->pos.y = max_y;
        }
        apply_growth = 1;
        break;
    }
    default:
        break;
    }
    if (apply_growth != 0) {
        actor->scale *= state->growth_rate;
    }
    actor->color_r = (u8)((s32)actor->color_r + (s32)state->delta_r);
    actor->color_g = (u8)((s32)actor->color_g + (s32)state->delta_g);
    alpha_next = (s32)actor->color_a - (s32)(s8)state->delta_a;
    actor->color_b = (u8)((s32)actor->color_b + (s32)state->delta_b);
    if (alpha_next < 0) {
        actor->state_flags |= 1U;
    } else {
        actor->color_a = (u8)alpha_next;
    }
}

void *Vfx_SpawnWaterSplash(f32 *pos, void *rot, void *params) {
    PropActor *actor = Actor_AllocAndInsertHead(0xC, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropSpawnDesc *desc = params;

    if (actor != NULL) {
        VfxWaterSplashState *state = actor->extra_state;

        actor->actor_type = PLAYER_ACTOR_TYPE_WATER_SPLASH;
        state->packed_model_bank = (state->packed_model_bank & 0xFFFFFU) | ((u32)(*desc->bank_id_ptr) << 20);
        state->trigger_flag = (u8)desc->param_2C;
        state->required_flag_val = (u8)desc->param_2E;
        state->emit_droplets = (desc->param_30 == 1U) ? 1U : 0U;
        state->max_frames = (u8)desc->model_id;
        state->anim_frame_or_out = (u8)TwineRandom_Range((u32)(desc->model_id & 0xFFU));
        actor->sub_state = 0;
        actor->weapon_state = 0;
        actor->color_r = 0xFFU;
        actor->color_g = 0U;
        actor->color_b = 0U;
        actor->color_a = 0xFFU;
        ModelAsset_AttachToActor(actor, (s32)desc->model_id, (s32)(*desc->bank_id_ptr));
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void Vfx_EmitSplashDroplets(void *entity) {
    PropActor *actor = entity;
    Vec3f droplet_pos = actor->pos;
    Vec3f droplet_vel = { 0.0f, 0.0f, 0.0f };

    Vec3_AddRandomJitter(&droplet_pos, 1.0f, 0.5f);
    Vec3_AddRandomJitter(&droplet_vel, 0.02f, 0.01f);
    Vfx_SpawnBillboard(actor->room, &droplet_pos.x, &actor->rot, &droplet_vel.x, 0.1f, 1.034f, 0x1B, 0xFBU, 0x54U, 0xFFU, 0x80808002U);
}

void Vfx_UpdateWaterSplash(void *entity) {
    PropActor *actor = entity;
    VfxWaterSplashState *state = actor->extra_state;
    f32 alert_level;

    if (state->trigger_flag != 0U) {
        if (Player_GetStageFlag(state->trigger_flag) != state->required_flag_val) {
            actor->prop_def = NULL;
            actor->state_flags = 0U;
            return;
        }
    }
    alert_level = (state->emit_droplets != 0U) ? 200.0f : 10.0f;
    Actor_AlertNearbyGuards(actor, 2.0f, alert_level);
    state->anim_frame_or_out += 1U;
    if (state->max_frames < state->anim_frame_or_out) {
        state->anim_frame_or_out = 0U;
    }
    ModelAsset_AttachToActor(actor, (s32)state->anim_frame_or_out, (s32)(s16)(state->packed_model_bank >> 20));
    actor->anim_frame = 5U;
    if (((actor->state_flags & 0x7000U) != 0U) && (state->emit_droplets != 0U) && (TwineRandom_Range(0x1EU) == 0U)) {
        Vfx_EmitSplashDroplets(actor);
    }
    actor->state_flags = 0U;
}

void *Vfx_SpawnDoorOrPanel(f32 *pos, void *rot, void *panel_def) {
    PropActor *actor = Actor_AllocAndInsertHead(8, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropSpawnDesc *desc = panel_def;

    if (actor != NULL) {
        VfxWaterSplashState *state = actor->extra_state;
        u32 packed;

        actor->actor_type = PLAYER_ACTOR_TYPE_DOOR_PANEL;
        packed = (state->packed_model_bank & 0xFFFFFU) | ((u32)(*desc->bank_id_ptr) << 20);
        state->packed_model_bank = (packed & 0xFFF0000FU) | ((u32)desc->model_id << 4);
        state->trigger_flag = (u8)desc->param_2C;
        state->required_flag_val = (u8)desc->param_2E;
        state->anim_frame_or_out = (u8)desc->param_30;
        actor->color_r = 0xF0U;
        actor->color_g = 0xFFU;
        actor->color_b = 0xFFU;
        actor->sub_state = VFX_PANEL_STATE_IDLE;
        actor->color_a = 0x80U;
        ModelAsset_AttachToActor(actor, (s32)desc->model_id, (s32)(*desc->bank_id_ptr));
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void Vfx_UpdateDoorOrPanel(void *entity) {
    PropActor *actor = entity;
    VfxWaterSplashState *state = actor->extra_state;
    u32 packed;

    switch ((VfxPanelStateMode)actor->sub_state) {
    case VFX_PANEL_STATE_IDLE:
        if (Player_GetStageFlag(state->trigger_flag) == state->required_flag_val) {
            Player_SetStageFlag(state->anim_frame_or_out, 1U);
            packed = state->packed_model_bank;
            ModelAsset_AttachToActor(actor, (s32)(((packed >> 4) & 0xFFFFU) + 1U), (s32)(s16)(packed >> 20));
            actor->sub_state = VFX_PANEL_STATE_ACTIVE;
            actor->weapon_state = 0;
        }
        break;
    case VFX_PANEL_STATE_ACTIVE:
    {
        u32 rand_byte = TwineRandom_Next() & 0xFFU;

        actor->weapon_state += 1;
        actor->scale = ((((f32)rand_byte) - 128.0f) * 0.00015625f) + 1.0f;
        actor->color_a = (u8)((actor->color_a + (TwineRandom_Next() & 0xFFU)) >> 1);
        if (actor->weapon_state >= 0xA8D) {
            packed = state->packed_model_bank;
            ModelAsset_AttachToActor(actor, (s32)((packed >> 4) & 0xFFFFU), (s32)(s16)(packed >> 20));
            Player_SetStageFlag(state->anim_frame_or_out, 0U);
            actor->sub_state = VFX_PANEL_STATE_DONE;
        }
        break;
    }
    case VFX_PANEL_STATE_DONE:
    default:
        break;
    }
}

void *Vfx_SpawnBreakableGlass(f32 *pos, void *rot, s32 glass_flags, s16 glass_id) {
    PropActor *actor = Actor_AllocAndInsertHead(0x30, (s32)(uintptr_t)(pos), 0);
    PropSpawnDesc *desc = rot;

    if (actor != NULL) {
        VfxBreakableGlassState *state = actor->extra_state;

        actor->actor_type = PLAYER_ACTOR_TYPE_BREAKABLE_GLASS;
        actor->sub_state = VFX_GLASS_STATE_WAIT;
        actor->color_r = 0xFFU;
        actor->color_g = 0U;
        actor->color_b = 0U;
        actor->color_a = 0xFFU;
        actor->scale = 0.5f;
        if (desc->duration_ticks == 0U) {
            desc->duration_ticks = 0x1EU;
        }
        state->start_flag = (u8)desc->param_2C;
        state->spline_points = (OpaquePtr)(uintptr_t)(glass_flags);
        state->point_count = glass_id;
        state->current_point = 0;
        state->spline_t = 0.0f;
        state->done_flag = (u8)desc->param_2E;
        state->frame_index = 0U;
        state->pad_28 = 0U;
        state->loop_mode_a = 0U;
        state->loop_mode_b = 0U;
        state->sfx_volume = 0xFFU;
        state->sfx_id = 0xF2U;
        state->active_flag = 1U;
        state->spline_step = 1.0f / (f32)desc->duration_ticks;
        state->volume = (f32)gVfx_SpawnBreakableGlass_State_1;
        state->sfx_handle = -1;
        state->min_range = 1000.0f;
        state->max_range = 1000.0f;
        state->pitch = (f32)gVfx_SpawnBreakableGlass_State_2;
        ModelAsset_AttachToActor(actor, (s32)state->frame_index, (s32)gVfx_UpdateGlassShatter_State);
    }
    return actor;
}

void Vfx_UpdateBreakableGlass(void *entity) {
    PropActor *actor = entity;
    VfxBreakableGlassState *state = actor->extra_state;

    switch ((VfxGlassStateMode)actor->sub_state) {
    case VFX_GLASS_STATE_WAIT:
        if ((state->start_flag == 0U) || (Player_GetStageFlag(state->start_flag) != 0U)) {
            actor->sub_state = VFX_GLASS_STATE_SHATTERING;
        }
        if (actor->sub_state == VFX_GLASS_STATE_SHATTERING) {
            WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
        }
        break;
    case VFX_GLASS_STATE_SHATTERING:
        if ((actor->state_flags & 0x7000U) != 0U) {
            ModelAsset_AttachToActor(actor, (s32)state->frame_index, (s32)gVfx_UpdateGlassShatter_State);
            state->frame_index += 1U;
            if (state->frame_index >= 0x1DU) {
                state->frame_index = 0U;
            }
            if ((state->frame_index & 7U) == 0U) {
                PropActor *shard = Actor_AllocAndInsertHead(2, (s32)(uintptr_t)(&actor->pos), (s32)(uintptr_t)(&actor->rot));

                if (shard != NULL) {
                    u16 *shard_frame = shard->extra_state;

                    *shard_frame = (u16)TwineRandom_Range(0x1CU);
                    shard->actor_type = PLAYER_ACTOR_TYPE_GLASS_SHARD;
                    shard->color_r = 0xFFU;
                    shard->color_g = 0U;
                    shard->color_b = 0U;
                    shard->color_a = 0xFFU;
                    shard->scale = 0.5f;
                    ModelAsset_AttachToActor(shard, (s32)*shard_frame, (s32)gVfx_UpdateGlassShatter_State);
                    Player_InsertIntoRoomList(shard, actor->room);
                }
            }
        }
        Sfx_UpdateLooping3DSound(actor, &state->sfx_handle);
        state->spline_t += state->spline_step;
        Actor_AlertNearbyGuards(actor, 1.0f, 5.0f);
        Path_AdvanceEntityAlongSpline(actor, state);
        actor->rot.x = 0.0f;
        actor->rot.y = 0.0f;
        actor->rot.z = 2048.0f;
        if (state->current_point >= (state->point_count - 4)) {
            Player_SetStageFlag(state->done_flag, 1U);
            Sfx_StopLoopingChannel(&state->sfx_handle);
            actor->state_flags |= 1U;
        }
        actor->render_flags |= 1U;
        break;
    default:
        break;
    }
}

void Vfx_UpdateGlassShatter(void *entity) {
    PropActor *actor = entity;
    u16 *shard_frame = actor->extra_state;

    if ((actor->state_flags & 0x7000U) != 0U) {
        ModelAsset_AttachToActor(actor, (s32)*shard_frame, (s32)gVfx_UpdateGlassShatter_State);
        *shard_frame += 1U;
        if (*shard_frame >= 0x1DU) {
            *shard_frame = 0U;
        }
        actor->scale = (f32)((f64)actor->scale * ((f64)Random_Float(0.05f) + kConstFloat_Player_4260));
        actor->color_a = (u8)(actor->color_a - 4U);
        if (actor->color_a < 8U) {
            actor->state_flags |= 1U;
        }
    } else {
        actor->state_flags |= 1U;
    }
}

void Vfx_AdvanceAlongDirection(void *entity, f32 *dir) {
    PropActor *actor = entity;
    Vec3f *dir_vec = (Vec3f *)dir;

    if (actor != NULL) {
        actor->pos.x += dir_vec->x * 10.0f;
        actor->pos.y += dir_vec->y * 10.0f;
        actor->pos.z += dir_vec->z * 10.0f;
    }
}

void Vfx_SpawnExplosion(void *owner, f32 *pos, f32 radius, u8 explosion_type) {
    PropActor *owner_actor = owner;
    u32 ring_count;
    u32 spark_count;
    u32 idx;

    if (gStageMenu_BootConfig != 0) {
        ring_count = 2U;
        spark_count = 0U;
    } else {
        ring_count = 3U;
        spark_count = 4U;
    }
    Vfx_SpawnBillboard(owner_actor->room, &owner_actor->pos.x, &owner_actor->rot, NULL, 0.75f, 1.05f, 0x1D, 0xFBU, 0x22U, 0xFFFF00FFU, 0x7F7F8110U);
    Camera_ApplyExplosionShake(pos, radius * 0.001f);
    if ((explosion_type != 0U) && (gCutscene_UpdatePlayback_Buffer_1[0] == 0)) {
        Player_PlayExplosionSfxAtVec3((const Vec3f *)pos);
    }
    for (idx = 0U; idx < 2U; idx++) {
        PropActor *flash = Actor_AllocAndInsertHead(0, (s32)(uintptr_t)(pos), 0);

        if (flash != NULL) {
            f32 spread = radius * 0.5f;
            f32 half_spread = radius * 0.25f;
            s16 anim_idx;

            flash->rot.x = 0.0f;
            flash->rot.y = 0.0f;
            flash->rot.z = (Random_Float(2048.0f) + 2048.0f) - Random_Float(1024.0f);
            flash->pos.x += Random_FloatSigned(spread, half_spread);
            flash->pos.y += Random_FloatSigned(spread, half_spread);
            flash->pos.z += Random_FloatSigned(spread, half_spread);
            Vec3_Zero(&owner_actor->rot);
            anim_idx = (s16)TwineRandom_Range(0x10U);
            flash->sub_state = anim_idx;
            ModelAsset_AttachToActor(flash, (s32)anim_idx, 0xFB);
            flash->color_r = 0xFFU;
            flash->color_g = 0U;
            flash->color_b = 0U;
            flash->actor_type = PLAYER_ACTOR_TYPE_EXPLOSION_FLASH;
            flash->scale = (f32)((f64)(radius * 1.5f) + ((f64)Random_Float(radius) * kConstFloat_Player_4270));
            flash->scale = radius;
            Player_InsertIntoRoomList(flash, owner_actor->room);
        }
    }
    for (idx = 0U; idx < ring_count; idx++) {
        Vec3f vel = { 0.0f, 0.0f, 0.0f };
        f32 scale = (f32)((f64)radius * kConstFloat_Player_4280);
        PropActor *bb;

        Vec3_AddRandomJitter(&vel, (f32)((f64)radius * kConstFloat_Player_4278), radius * 0.2f);
        if (vel.y < 0.0f) {
            vel.y = -vel.y;
        }
        bb = Vfx_SpawnBillboard(owner_actor->room, pos, NULL, &vel.x, scale, (f32)((f64)radius * kConstFloat_Player_4288), 0x19, 0xFBU, 0x33U, 0x80U, 0x80808001U);
        Vfx_AdvanceAlongDirection(bb, &vel.x);

        vel.x = 0.0f;
        vel.y = 0.0f;
        vel.z = 0.0f;
        Vec3_AddRandomJitter(&vel, radius * 0.2f, radius * 0.1f);
        if (vel.y < 0.0f) {
            vel.y = -vel.y;
        }
        if (gStageMenu_BootConfig == 0) {
            u32 s_idx;

            bb = Vfx_SpawnBillboard(owner_actor->room, pos, NULL, &vel.x, scale, (f32)((f64)radius * kConstFloat_Player_4290), 0x1A, 0xFBU, 0x33U, 0xFFU, 0x80808004U);
            Vfx_AdvanceAlongDirection(bb, &vel.x);
            for (s_idx = 0U; s_idx < spark_count; s_idx++) {
                vel.x = 0.0f;
                vel.y = 0.0f;
                vel.z = 0.0f;
                Vec3_AddRandomJitter(&vel, radius * 0.6f, radius * 0.3f);
                if (vel.y < 0.0f) {
                    vel.y = -vel.y;
                }
                bb = Vfx_SpawnBillboard(owner_actor->room, pos, NULL, &vel.x, 1.0f, 0.0f, (s32)(TwineRandom_Range(2U) + 0x17U), 0xFBU, 0x68U, 0xFF0000FFU, 4U);
                Vfx_AdvanceAlongDirection(bb, &vel.x);
            }
        }
    }
}

void Vfx_SpawnTracerSpark(void *owner, f32 *pos, f32 speed, s32 flags) {
    PropActor *owner_actor = owner;
    Vec3f vel;
    s32 sfx_id;
    u32 color_rgba;
    PropActor *bb;

    (void)speed;
    (void)flags;
    vel.x = Random_FloatSigned(0.4f, 0.2f);
    vel.y = (f32)((f64)Random_Float(2.0f) + 2.5);
    vel.z = Random_FloatSigned(0.4f, 0.2f);
    sfx_id = 0x234;
    if ((f64)vel.y > 3.7) {
        sfx_id = 0x235;
    }
    if ((f64)vel.y < 3.2) {
        sfx_id = 0x233;
    }
    Sfx_Play2D(sfx_id, (s32)gVfx_SpawnTracerSpark_State, 0xFF);
    switch ((TracerSparkColorIndex)(TwineRandom_Range(0x17DU) % 6U)) {
    case TRACER_SPARK_COLOR_CYAN:
        color_rgba = 0x00FFFFFFU;
        break;
    case TRACER_SPARK_COLOR_WHITE:
        color_rgba = 0xFFFFFFFFU;
        break;
    case TRACER_SPARK_COLOR_RED:
        color_rgba = 0xFF0000FFU;
        break;
    case TRACER_SPARK_COLOR_YELLOW:
        color_rgba = 0xFFFF00FFU;
        break;
    case TRACER_SPARK_COLOR_GREEN:
        color_rgba = 0x00FF00FFU;
        break;
    case TRACER_SPARK_COLOR_MAGENTA:
        color_rgba = 0xFF00FFFFU;
        break;
    default:
        color_rgba = 0xFFFFFFFFU;
        break;
    }
    bb = Vfx_SpawnBillboard(owner_actor->room, pos, NULL, &vel.x, 1.0f, 0.0f, (s32)(TwineRandom_Range(2U) + 0x17U), 0xFBU, 0x6BU, color_rgba, 4U);
    bb->scale *= 8.0f;
}
