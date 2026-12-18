/* Modular unit player/prop_debris: PropDebris_InitFragments, PropDebris_SpawnRandom, PropDebris_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void PropDebris_InitFragments(void *state, void *pos, s32 flags, void *bounds) {
    MineState *mine_state = state;
    MineSpawnPosEntry *entries = pos;
    Vec3f *fallback_pos = bounds;
    u32 count = (u32)(flags & 0xFFFF);
    u32 idx = 0U;

    if (entries != NULL) {
        mine_state->fragment_pos[0] = entries[0].pos;
        idx = 1U;
        while ((idx < 3U) && (idx < count)) {
            mine_state->fragment_pos[idx] = entries[idx].pos;
            idx += 1U;
        }
    }
    while (idx < 3U) {
        mine_state->fragment_pos[idx] = *fallback_pos;
        idx += 1U;
    }
}

void PropDebris_SpawnRandom(void *entity) {
    PropActor *actor = entity;
    MineState *state = actor->extra_state;
    u32 frag_idx = TwineRandom_Next() & 1U;
    Vec3f chosen = state->fragment_pos[frag_idx];
    Vec3f ray_start = chosen;
    Vec3f ray_hit;

    actor->pos = chosen;
    ListNode_Unlink(actor);
    WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    Collision_RaycastWorldAndActors(actor->room, &actor->pos.x, &ray_start, &ray_hit, 250.0f, NULL, NULL, NULL);
    state->ground_y = ray_start.y;
    if (Math_Fabsf(ray_start.y - actor->pos.y) > 1.0f) {
        actor->sub_state = 0;
        actor->actor_type = PLAYER_ACTOR_TYPE_MINE_FALLING;
        actor->render_flags |= 1U;
    } else {
        actor->sub_state = 0;
        actor->actor_type = PLAYER_ACTOR_TYPE_MINE_PLANTED;
    }
    PropDebris_Update(actor);
    TwineVisualComponent_ClearRenderFlags(actor);
    state->pad_28 = 0U;
    state->vel_y = 0.0f;
    state->pad_30 = 0U;
}

void PropDebris_Update(void *entity) {
    PropActor *actor = entity;
    MineState *state;
    s16 model_idx;
    u16 mode;

    if ((actor == NULL) || (actor->extra_state == NULL)) {
        return;
    }
    state = actor->extra_state;
    if (actor->actor_type == PLAYER_ACTOR_TYPE_MINE_PLANTED) {
        mode = state->detonate_mode;
        if (mode == 0U) {
            model_idx = 2;
        } else if (mode == 2U) {
            model_idx = 0;
        } else {
            model_idx = 1;
        }
        ModelAsset_AttachToActor(actor, (s32)model_idx, 0x149);
        actor->scale = 0.015625f;
        actor->pos.y = state->ground_y - actor->prop_def->bottom_y;
        return;
    }

    actor->scale = 1.0f;
    switch ((PropDebrisStateMode)actor->sub_state) {
    case DEBRIS_STATE_IDLE:
    case DEBRIS_STATE_SETTLED:
        actor->pos.y = state->fragment_pos[0].y;
        /* fall through */
    case DEBRIS_STATE_ROTATE:
        mode = state->detonate_mode;
        if (mode == 0U) {
            model_idx = 7;
        } else if (mode == 2U) {
            model_idx = 3;
        } else {
            model_idx = 5;
        }
        ModelAsset_AttachToActor(actor, (s32)model_idx, 0x141);
        break;
    case DEBRIS_STATE_SPIN_ALT:
        mode = state->detonate_mode;
        if (mode == 0U) {
            model_idx = 8;
        } else if (mode == 2U) {
            model_idx = 4;
        } else {
            model_idx = 6;
        }
        ModelAsset_AttachToActor(actor, (s32)model_idx, 0x141);
        break;
    default:
        mode = state->detonate_mode;
        if (mode == 0U) {
            model_idx = 2;
        } else if (mode == 2U) {
            model_idx = 0;
        } else {
            model_idx = 1;
        }
        ModelAsset_AttachToActor(actor, (s32)model_idx, 0x149);
        actor->scale = 0.015625f;
        if (actor->prop_def != NULL) {
            actor->pos.y = state->ground_y - actor->prop_def->bottom_y;
        } else {
            actor->pos.y = state->ground_y;
        }
        break;
    }
}
