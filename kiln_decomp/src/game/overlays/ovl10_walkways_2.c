/* Modular unit overlays/ovl10_walkways_2: Ovl10_Mission_TickStage, Ovl10_Mission_UpdateGuardTrigger, Ovl10_Mission_UpdateConsoleA and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

void Ovl10_Mission_TickStage(void) {
    OvlLateActor * player = Ovl_PlayerActor();

    if ((gOvl10_TickStage_Ptr_2 == 0) && (player != NULL) && (gOvl10_TickStage_Ptr_1 != 0) && ((player->room->meta->room_flags & ~0xFU) == 0x029006A0U)) {
        gOvl10_TickStage_Ptr_2 = 1;
        Ovl_CutscenePlayIntroFromMenu(0x2D);
    }
    if ((gOvl10_TickStage_Flag == 0) && (gOvl10_TickStage_Ptr_1 != 0)) {
        gOvl10_TickStage_Flag = 1;
        MissionState_CompleteObjective(4);
    }
    if ((gOvl10_TickStage_Buffer[0] == 0) && (gOvl05_TickStage_Buffer_3[0] != 0)) {
        gOvl10_TickStage_Buffer[0] = 1;
        Projectile_DetonateAllRemote();
        Ovl_CutscenePlayOutroFromMenu(0x2E);
    }
}

s32 Ovl10_Mission_UpdateGuardTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    u32 flags = self->state_flags;

    if ((flags & 0x040001E2U) && !(flags & 0x20000000U)) {
        self->health = -1.0f;
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
    }

    switch (self->main_state) {
    case OVL_LATE_STATE_ACTIVE:
    case OVL_LATE_STATE_INTERACT_4:
        Turret_TrackPlayer(self);
        break;
    case OVL_LATE_STATE_TRIGGER_21:
    case OVL_LATE_STATE_TRIGGER_22:
    case OVL_LATE_STATE_TRIGGER_26:
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
        break;
    default:
        break;
    }
    return 0;
}

s32 Ovl10_Mission_UpdateConsoleA(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state == OVL_LATE_STATE_ACTIVE) || (state == OVL_LATE_STATE_INTERACT_4)) {
        Turret_TrackPlayer(self);
    } else if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        MissionState_CompleteObjective(0xC);
        GameMode_Set(8);
    }

    if (gOvl10_TickStage_Buffer[0] != 0) {
        self->state_flags |= 1U;
    }
    return 0;
}

s32 Ovl10_Mission_UpdateConsoleB(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s16 state = self->main_state;
    u32 flags = self->state_flags;

    if ((state == OVL_LATE_STATE_ACTIVE) || (state == OVL_LATE_STATE_INTERACT_4)) {
        Turret_TrackPlayer(self);
    } else if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        if ((flags & 0x040001E2U) && !(flags & 0x20000000U) && (ext->guard_flags & 0x1000U)) {
            MissionState_CompleteObjective(0xF);
        }
    }
    return 0;
}

s32 Ovl10_Mission_UpdateEscapeDoor(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state == OVL_LATE_STATE_ACTIVE) || (state == OVL_LATE_STATE_INTERACT_4)) {
        Turret_TrackPlayer(self);
    } else if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        MissionState_CompleteObjective(0xC);
        GameMode_Set(8);
    }
    return 0;
}
