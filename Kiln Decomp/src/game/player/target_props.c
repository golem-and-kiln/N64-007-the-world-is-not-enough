/* Modular unit player/target_props: TargetProp_Spawn, TargetProp_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *TargetProp_Spawn(f32 *pos, void *rot, void *anim_def) {
    PropActor *actor = Actor_AllocAndInsertTail(0, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropSpawnDesc *desc = anim_def;

    if (actor != NULL) {
        actor->actor_type = PLAYER_ACTOR_TYPE_TARGET_PROP;
        actor->sub_state = TARGET_PROP_STATE_FIND_NEAREST;
        ModelAsset_AttachToActor(actor, (s32)desc->model_id, (s32)(*desc->bank_id_ptr));
        actor->sub_state = TARGET_PROP_STATE_FIND_NEAREST;
        actor->owner_actor = NULL;
        actor->render_flags |= 0x20000U;
        actor->flags_5C |= 0x600U;
    }
    return actor;
}

void TargetProp_Update(void *entity) {
    PropActor *actor = entity;

    switch ((TargetPropStateMode)actor->sub_state) {
    case TARGET_PROP_STATE_FIND_NEAREST:
    {
        PropActor *nearest = NULL;
        PropActor *cursor = Player_GetGlobalActorListHead();
        f32 best_dist = 65536.0f;

        while (cursor != NULL) {
            if (cursor->actor_type != PLAYER_ACTOR_TYPE_TARGET_PROP) {
                f32 dist = Vec3_DistanceApprox(&cursor->pos, &actor->pos);

                if (dist < best_dist) {
                    best_dist = dist;
                    nearest = cursor;
                }
            }
            cursor = cursor->next_global;
        }
        if (nearest != NULL) {
            actor->owner_actor = nearest;
            actor->sub_state = TARGET_PROP_STATE_FOLLOW;
        } else {
            actor->state_flags |= 1U;
        }
        break;
    }
    case TARGET_PROP_STATE_FOLLOW:
        actor->room = actor->owner_actor->room;
        Vec3_CopyToTwo(&actor->owner_actor->pos, &actor->pos, &actor->prev_pos);
        Vec3_CopyToTwo(&actor->owner_actor->rot, &actor->rot, &actor->vel);
        break;
    default:
        break;
    }
}
