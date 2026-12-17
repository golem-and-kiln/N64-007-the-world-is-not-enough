/* Modular unit player/trigger_zones: TriggerZone_Spawn, TriggerZone_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *TriggerZone_Spawn(f32 *pos, void *rot, void *zone_def, s8 trigger_flag) {
    PropActor *actor = Actor_AllocAndInsertHead(1, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropModelDef *model_def = zone_def;

    if (actor != NULL) {
        u8 *flag_ptr = actor->extra_state;

        *flag_ptr = (u8)trigger_flag;
        actor->actor_type = PLAYER_ACTOR_TYPE_TRIGGER_ZONE;
        if (model_def != NULL) {
            actor->prop_def = model_def;
            actor->anim_frame = model_def->default_frame;
            actor->radius = model_def->radius;
        }
        actor->sub_state = 0;
        actor->flags_5C |= 0x600U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void TriggerZone_Update(void *entity) {
    PropActor *actor = entity;

    if ((actor->state_flags & 0x400000U) != 0U) {
        u8 *flag_ptr = actor->extra_state;

        actor->state_flags &= ~0x400000U;
        if (*flag_ptr != 0U) {
            Player_SetStageFlag(*flag_ptr, 1U);
        }
    }
}
