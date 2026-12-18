/* Modular unit player/vfx_particles_ops: Vfx_SpawnFireHazard, Vfx_UpdateFireHazard, Vfx_SpawnTracerBeam and helpers. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *Vfx_SpawnFireHazard(f32 *pos, s32 room_flag) {
    PropActor *actor = Actor_AllocAndInsertHead(0, (s32)(uintptr_t)(pos), 0);

    gVfx_SpawnTracerSpark_State = 0xFF;
    if (actor != NULL) {
        actor->actor_type = PLAYER_ACTOR_TYPE_FIRE_HAZARD;
        actor->weapon_state = 0;
        actor->health = (f32)(room_flag & 0xFFFF);
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void Vfx_UpdateFireHazard(void *entity) {
    PropActor *actor = entity;

    if (Player_GetStageFlag((u32)(s16)(s32)actor->health) != 0U) {
        actor->weapon_state -= 1;
        if (actor->weapon_state <= 0) {
            actor->weapon_state = (s16)(TwineRandom_Range(0x12CU) + 1U);
            Vfx_SpawnTracerSpark(actor, &actor->pos.x, 1.0f, 0);
        }
    }
}

void Vfx_SpawnTracerBeam(void *owner, f32 *pos, f32 speed) {
    PropActor *owner_actor = owner;
    const s16 *sfx_tbl = Player_GetTracerBeamSfxTable();
    u32 rand_val = TwineRandom_Range(0x30U);
    s16 sfx_idx = (s16)(rand_val >> 3);
    u32 count = rand_val + 0x30U;
    u32 color_rgba = ((u32)owner_actor->color_r << 24) | ((u32)owner_actor->color_g << 16) | ((u32)owner_actor->color_b << 8) | 0xFFU;
    u32 idx;

    if (sfx_idx >= 6) {
        sfx_idx = 5;
    }
    Sfx_Play2D((s32)sfx_tbl[sfx_idx], (s32)gVfx_SpawnTracerSpark_State, 0xFF);
    for (idx = 0U; idx < count; idx++) {
        Vec3f vel;
        f32 theta = Random_Float(6.2831855f);
        f32 phi = Random_Float(6.2831855f);
        f32 cos_phi = cosf(phi);
        PropActor *bb;

        vel.x = (sinf(theta) * speed) * cos_phi;
        vel.z = (cosf(theta) * speed) * cos_phi;
        vel.y = sinf(phi) * speed;
        bb = Vfx_SpawnBillboard(owner_actor->room, pos, NULL, &vel.x, 1.0f, 0.0f, (s32)(TwineRandom_Range(2U) + 0x17U), 0xFBU, 0x68U, color_rgba, 4U);
        Vfx_AdvanceAlongDirection(bb, &vel.x);
        bb->scale *= 16.0f;
    }
}

void Vfx_UpdateTracerBeam(void *entity) {
    PropActor *actor = entity;

    actor->sub_state += 1;
    if (actor->sub_state >= 0x2C) {
        if (actor->sub_state >= (s16)(TwineRandom_Range(0x1EU) + 0x1EU)) {
            Surface_PropagateBlastDamage(actor, &actor->pos);
            actor->state_flags |= 1U;
        }
    } else {
        ModelAsset_AttachToActor(actor, (s32)(actor->sub_state >> 1), 0xFB);
    }
    if ((gStageMenu_BootConfig == 0) && ((actor->sub_state & 1) == 0) && (actor->sub_state < 0x16)) {
        Vec3f vel = { 0.0f, 0.0f, 0.0f };
        PropActor *bb;

        Vec3_AddRandomJitter(&vel, 0.4f, 0.2f);
        if (vel.y < 0.0f) {
            vel.y = -vel.y;
        }
        bb = Vfx_SpawnBillboard(actor->room, &actor->pos.x, NULL, &vel.x, 1.0f, 0.0f, (s32)(TwineRandom_Range(1U) + 0x17U), 0xFBU, 0x33U, 0xFF0000FFU, 6U);
        Vfx_AdvanceAlongDirection(bb, &vel.x);
    }
}

void Vfx_UpdateSmokeTrail(void *entity) {
    PropActor *actor = entity;
    VfxBillboardState *state = actor->extra_state;
    s32 alpha_next;

    actor->scale += state->growth_rate;
    actor->rot.z += Random_Float(32.0f) - Random_Float(16.0f);
    Vec3_Add(&state->vel, &actor->pos, &actor->pos);
    state->vel.y -= 0.0025520835f;
    Vec3_Scale(&state->vel, 0.95f, &state->vel);
    alpha_next = (s32)actor->color_a - (s32)(u8)state->delta_a;
    if (alpha_next < 0) {
        actor->state_flags |= 1U;
    } else {
        actor->color_a = (u8)alpha_next;
    }
}

void Vfx_UpdateFireballTrail(void *entity) {
    PropActor *actor = entity;
    VfxBillboardState *state = actor->extra_state;

    actor->scale += state->growth_rate;
    actor->rot.z += Random_Float(32.0f) - Random_Float(16.0f);
    Vec3_Add(&state->vel, &actor->pos, &actor->pos);
    state->vel.y -= 0.0025520835f;
    Vec3_Scale(&state->vel, 0.95f, &state->vel);
    if (state->vel.y <= 0.0f) {
        Vfx_SpawnTracerBeam(actor, &actor->pos.x, (f32)((f64)Random_Float(0.4f) + kConstFloat_Player_42D8));
        actor->state_flags |= 1U;
    }
}
