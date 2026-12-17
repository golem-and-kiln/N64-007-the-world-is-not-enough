/* Modular unit player/mine: Mine_SpawnProjectile, Mine_DetachStub, Mine_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *Mine_SpawnProjectile(f32 *pos, void *rot, f32 *vel, void *owner, u16 weapon_id, u16 timer_ticks, u16 detonate_flags, u16 damage_scale, s32 room_id, s32 flags_a, s32 flags_b, s32 flags_c, s32 flags_d, s32 flags_e) {
    u16 model_id = (u16)(s32)(uintptr_t)(vel);
    u16 bank_id = (u16)(s32)(uintptr_t)(owner);
    u16 chosen_packed;
    PropActor *mine;
    MineState *mine_state;
    Vec3f *spawn_rot = rot;
    u32 mode_bits;

    switch ((MineDifficultyTier)gMenu_EnterDifficultySelect_TextPrompt[0]) {
    case MINE_DIFF_TIER_0:
        chosen_packed = weapon_id;
        break;
    case MINE_DIFF_TIER_1:
        chosen_packed = timer_ticks;
        break;
    case MINE_DIFF_TIER_2:
        chosen_packed = detonate_flags;
        break;
    case MINE_DIFF_TIER_3:
        chosen_packed = damage_scale;
        break;
    case MINE_DIFF_TIER_4:
        chosen_packed = (u16)room_id;
        break;
    case MINE_DIFF_TIER_5:
        chosen_packed = (u16)flags_a;
        break;
    case MINE_DIFF_TIER_6:
        chosen_packed = (u16)flags_b;
        break;
    case MINE_DIFF_TIER_7:
        chosen_packed = (u16)flags_c;
        break;
    case MINE_DIFF_TIER_8:
        chosen_packed = (u16)flags_d;
        break;
    default:
        chosen_packed = (u16)flags_e;
        break;
    }

    if (chosen_packed == 0x1000U) {
        return NULL;
    }
    mine = Actor_AllocAndInsertHead(0x40, 0, 0);
    if (mine == NULL) {
        return NULL;
    }
    mine_state = mine->extra_state;
    if (spawn_rot != NULL) {
        mine->rot = *spawn_rot;
    } else {
        Vec3_Zero(&mine->rot);
    }
    mine_state->packed_model_bank = (mine_state->packed_model_bank & 0xFU) | ((u32)model_id << 4) | ((u32)bank_id << 20);
    mode_bits = chosen_packed & 0xF000U;
    if (mode_bits == 0x2000U) {
        mine_state->detonate_mode = 2U;
    } else if (mode_bits == 0x1000U) {
        mine_state->detonate_mode = 0U;
    } else if (mode_bits == 0x3000U) {
        mine_state->detonate_mode = 1U;
    }
    mine_state->owner_slot = chosen_packed & 0xFFFU;
    PropDebris_InitFragments(mine_state, NULL, 0, pos);
    PropDebris_SpawnRandom(mine);
    mine_state->fuse_timer = (s32)(0x384U - (TwineRandom_Next() % 90U));
    Vec3_CopyToTwo(pos, &mine->pos, &mine->prev_pos);
    mine->flags_5C |= 0x400U;
    TwineVisualComponent_ClearRenderFlags(mine);
    return mine;
}

void Mine_DetachStub(void) {
}

void Mine_Update(void *mine_entity) {
    PropActor *mine = mine_entity;
    MineState *state = mine->extra_state;

    switch ((MineStateMode)mine->sub_state) {
    case MINE_STATE_ARMING:
        mine->state_flags &= ~2U;
        state->fuse_timer += 1;
        TwineVisualComponent_ClearRenderFlags(mine);
        if (state->fuse_timer >= 0x384) {
            PropDebris_Update(mine);
            TwineVisualComponent_SetRenderFlags(mine);
            Mine_DetachStub();
            state->fuse_timer = (s32)(TwineRandom_Next() % 450U);
            mine->sub_state = MINE_STATE_ARMED;
        }
        break;
    case MINE_STATE_ARMED:
        if ((mine->state_flags & 2U) != 0U) {
            mine->state_flags &= ~2U;
            Surface_ApplyHitImpact(NULL, 250.0f, 5.0f, mine, &mine->pos, 0x20, NULL);
            Vfx_SpawnExplosion(mine, &mine->pos.x, 1.0f, 1U);
            Camera_ApplyExplosionShake(&mine->pos, 0.001f);
            Player_PlayExplosionSfxAtVec3(&mine->pos);
            PropDebris_SpawnRandom(mine);
        } else if ((Pickup_CheckAllPlayers(mine) & 0xFF) != 0) {
            PropDebris_SpawnRandom(mine);
        }
        break;
    default:
        break;
    }
}
