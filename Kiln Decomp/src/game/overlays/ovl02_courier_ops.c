/* Modular unit overlays/ovl02_courier_ops: Ovl02_Mission_UpdateTerminalSwitch, Ovl02_Mission_UpdateEscapeDoor. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl02_Mission_UpdateTerminalSwitch(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x040001C2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
        ((ai->damage_source_flags & 0x1000U) != 0)) {
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            MissionState_CompleteObjective(0xD);
            GameMode_Set(8);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl02_Mission_UpdateEscapeDoor(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85: {
            u32 spawn_flags = actor->spawn_flags;

            if (((spawn_flags & 0x04000162U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
                ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0x10);
                ai->alert_counter = 0;
            }
            break;
        }
        default:
            break;
    }
    return 0;
}
