/* Modular unit math/entity_helpers: Entity_DestroyAllGuardsInRoom, Entity_TriggerNearbyZones. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void Entity_DestroyAllGuardsInRoom(void **room_head) {
    if (room_head != NULL) {
        TwineUtilActor *cur = *room_head;

        while (cur != NULL) {
            if (cur->type_id == TWINE_UTIL_ACTOR_GUARD) {
                cur->flags |= 1U;
            }
            cur = cur->room_next;
        }
    }
}

void Entity_TriggerNearbyZones(void *origin_entity) {
    TwineUtilActor *origin = origin_entity;
    void **room_head = origin->room_head;

    if (room_head != NULL) {
        TwineUtilActor *cur = *room_head;

        while (cur != NULL) {
            if ((Vec3_DistanceApprox(&cur->pos, &origin->pos) < 2.5f) &&
                (cur->type_id == TWINE_UTIL_ACTOR_TRIGGER_ZONE)) {
                cur->flags |= 0x400000U;
            }
            cur = cur->room_next;
        }
    }
}
