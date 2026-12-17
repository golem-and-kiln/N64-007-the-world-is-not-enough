/* Modular unit core/pickup_lists: Pickup_Stub, Pickup_ResolveMultiplayerItem, Pickup_GetRandomSpawnPos and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void Pickup_Stub(void) {
}

s32 Pickup_ResolveMultiplayerItem(u16 sp_item, u16 unused_item, u16 mp_item) {
    u16 chance;

    if (gOvl_Difficulty[0] == 1U) {
        chance = unused_item;
    } else if (gOvl_Difficulty[0] == 2U) {
        chance = mp_item;
    } else {
        chance = sp_item;
    }

    if ((sp_item == 0U) && (unused_item == 0U) && (mp_item == 0U)) {
        chance = 0x64U;
    }

    if (chance == 0x64U) {
        return 1;
    }
    if (chance == 0U) {
        return 0;
    }
    return TwineRandom_Range(0x64U) < (u32)chance;
}

void Pickup_GetRandomSpawnPos(s32 spawn_table, s32 count, void *out_pos, void *out_rot) {
    TwinePickupSpawnPoint *points = (OpaquePtr)(uintptr_t)(u32)(spawn_table);
    Vec3f *pos_out = out_pos;
    Vec3f *rot_out = out_rot;

    if (points != NULL) {
        s32 idx = TwineRandom_Range((u32)(count & 0xFF));
        TwinePickupSpawnPoint *chosen = &points[idx];

        *pos_out = chosen->pos;
        if (rot_out != NULL) {
            rot_out->x = chosen->rot.x * 0.0027777778f;
            rot_out->y = chosen->rot.y * 0.0027777778f;
            rot_out->z = chosen->rot.z * 0.0027777778f;
        }
    }
}

void *Pickup_SpawnItem(s32 pos_ptr, s32 room_ptr, void *spawn_desc) {
    TwineActorSpawnDesc *desc = spawn_desc;
    TwineActor *actor = NULL;

    if ((s8)Pickup_ResolveMultiplayerItem(desc->sp_item, desc->unused_item, desc->mp_item) != 0) {
        actor = Actor_AllocAndInsertHead(0, pos_ptr, room_ptr);
        if (actor != NULL) {
            actor->type_id = TWINE_ACTOR_TYPE_ITEM_PICKUP;
            actor->sub_state = TWINE_PICKUP_STATE_IDLE;
            actor->state_timer = 0U;
            actor->render_flags |= 0x600U;
            ModelAsset_AttachToActor(actor, (s32)desc->model_entry_index, (s32)(*desc->bank_id_ptr));
            WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor, 1U);
        }
    }
    return actor;
}

void Pickup_UpdateState(void *actor) {
    TwineActor *actor_obj = actor;
    TwineActor **players = Core_GetPlayerActorTable();
    TwineActor *primary_player = players[0];

    switch ((TwinePickupSubState)actor_obj->sub_state) {
    case TWINE_PICKUP_STATE_IDLE:
        if ((gOvl_Difficulty[0] == 0U) && (primary_player != NULL) && (actor_obj->flags & 4U)) {
            u8 tint_val = 0xFFU;

            if (Vec3_DistanceApprox(&actor_obj->pos, &primary_player->pos) < 4.0f) {
                u16 timer = actor_obj->state_timer + 1U;

                actor_obj->state_timer = timer;
                if (timer & 0x10U) {
                    actor_obj->tint_r = 0xFFU;
                    actor_obj->tint_g = 0xFFU;
                    actor_obj->tint_b = 0xFFU;
                    return;
                }
                tint_val = 0x7FU;
            }
            actor_obj->tint_b = tint_val;
            actor_obj->tint_g = tint_val;
            actor_obj->tint_r = tint_val;
        }
        break;
    case TWINE_PICKUP_STATE_COLLECTED:
        actor_obj->tint_r = 0xFFU;
        actor_obj->tint_g = 0xFFU;
        actor_obj->tint_b = 0xFFU;
        actor_obj->sub_state = TWINE_PICKUP_STATE_DONE;
        break;
    default:
        break;
    }
}
