/* Modular unit player/remote_mine: RemoteMine_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void RemoteMine_Update(void *mine_entity) {
    PropActor *mine = mine_entity;
    MineState *state = mine->extra_state;

    switch ((RemoteMineStateMode)mine->sub_state) {
    case REMOTE_MINE_STATE_ARMING:
        mine->state_flags &= ~2U;
        state->fuse_timer += 1;
        TwineVisualComponent_ClearRenderFlags(mine);
        if (state->fuse_timer >= 0x384) {
            PropDebris_Update(mine);
            TwineVisualComponent_SetRenderFlags(mine);
            Mine_DetachStub();
            state->vel_y = -4.0f;
            state->fuse_timer = (s32)(TwineRandom_Next() % 450U);
            mine->sub_state = REMOTE_MINE_STATE_FALLING;
        }
        break;
    case REMOTE_MINE_STATE_FALLING:
        mine->rot.y += 16.0f;
        mine->pos.y += state->vel_y * 0.033333335f;
        if (mine->pos.y < state->ground_y) {
            mine->pos.y = state->ground_y;
            mine->sub_state = REMOTE_MINE_STATE_SETTLED;
            PropDebris_Update(mine);
        }
        if ((mine->state_flags & 2U) != 0U) {
            mine->sub_state = REMOTE_MINE_STATE_BOUNCE;
            PropDebris_Update(mine);
        }
        break;
    case REMOTE_MINE_STATE_BOUNCE:
        mine->rot.y += 32.0f;
        state->vel_y -= 0.32666668f;
        mine->pos.y += state->vel_y * 0.033333335f;
        if (50.0f < state->vel_y) {
            state->vel_y = 50.0f;
        }
        if (mine->pos.y < state->ground_y) {
            mine->pos.y = state->ground_y;
            if (state->vel_y < -10.0f) {
                Surface_ApplyHitImpact(NULL, 250.0f, 5.0f, mine, &mine->pos, 0x20, NULL);
                Vfx_SpawnExplosion(mine, &mine->pos.x, 1.0f, 1U);
                Camera_ApplyExplosionShake(&mine->pos, 0.001f);
                Player_PlayExplosionSfxAtVec3(&mine->pos);
                mine->sub_state = REMOTE_MINE_STATE_DETONATED;
            } else {
                mine->sub_state = REMOTE_MINE_STATE_SETTLED;
                PropDebris_Update(mine);
            }
        }
        break;
    case REMOTE_MINE_STATE_SETTLED:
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
    case REMOTE_MINE_STATE_DETONATED:
    default:
        break;
    }
}
