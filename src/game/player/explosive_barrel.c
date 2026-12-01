/* Modular unit player/explosive_barrel: ExplosiveBarrel_Spawn, ExplosiveBarrel_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *ExplosiveBarrel_Spawn(f32 *pos, void *prop_def, s16 entity_type) {
    PropActor *actor = Actor_AllocAndInsertHead(0x10, (s32)(uintptr_t)(pos), 0);
    PropSpawnDesc *desc = prop_def;

    if (actor != NULL) {
        ExplosiveBarrelState *state = actor->extra_state;

        actor->actor_type = (u16)entity_type;
        state->trigger_flag = (u8)desc->param_2C;
        state->trigger_value = (u8)desc->param_2E;
        state->play_sound = (desc->param_30 == 0U) ? 1U : 0U;
        state->fuse_timer = (s16)(desc->param_32 * 0xFU);
        state->apply_impact = (desc->param_34 == 1U) ? 1U : 0U;
        state->explosion_sfx_id = desc->param_36;
        state->explosion_radius = ((f32)desc->param_38 * 0.1f) + 0.5f;
        state->output_flag = (u8)desc->param_3A;
        state->silent_flag = (desc->param_40 == 1U) ? 1U : 0U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void ExplosiveBarrel_Update(void *entity) {
    PropActor *actor = entity;
    ExplosiveBarrelState *state = actor->extra_state;

    switch ((PlayerActorTypeId)actor->actor_type) {
    case PLAYER_ACTOR_TYPE_BARREL_BOMB:
        if (Player_GetStageFlag(state->trigger_flag) == state->trigger_value) {
            if (state->fuse_timer > 0) {
                state->fuse_timer -= 1;
                return;
            }
            if (state->apply_impact != 0U) {
                Surface_ApplyHitImpact(NULL, 250.0f, state->explosion_radius * 10.0f, actor, &actor->pos, 0x20, NULL);
            }
            if (state->silent_flag == 0U) {
                Vfx_SpawnExplosion(actor, &actor->pos.x, state->explosion_radius, state->play_sound);
            } else {
                Camera_ApplyExplosionShake(&actor->pos, state->explosion_radius * 0.001f);
                if ((state->play_sound != 0U) && (gCutscene_UpdatePlayback_Buffer_1[0] == 0)) {
                    Player_PlayExplosionSfxAtVec3(&actor->pos);
                }
            }
            if ((state->explosion_sfx_id != 0U) && (gCutscene_UpdatePlayback_Buffer_1[0] == 0)) {
                Player_PlaySfxAtVec3((s32)state->explosion_sfx_id, &actor->pos);
            }
            if (state->output_flag != 0U) {
                Player_SetStageFlag(state->output_flag, 1U);
            }
            actor->state_flags |= 1U;
        }
        break;
    case PLAYER_ACTOR_TYPE_BARREL_CHAIN:
        if (TwineRandom_Range((u32)((s32)(s8)state->trigger_flag * 0x1E)) == 0U) {
            Vfx_SpawnExplosion(actor, &actor->pos.x, 0.5f, state->play_sound);
        }
        break;
    default:
        break;
    }
}
