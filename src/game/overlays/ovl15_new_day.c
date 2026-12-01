/* Modular unit overlays/ovl15_new_day: Ovl15_Mission_UpdateControlSwitchA, Ovl15_Mission_UpdateControlSwitchB, Ovl15_Mission_UpdateReactorRodA and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

s32 Ovl15_Mission_UpdateControlSwitchA(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl15_Mission_UpdateControlSwitchB(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl15_Mission_UpdateReactorRodA(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    u32 flags = self->state_flags;
    s16 state = self->main_state;

    if ((flags & 0x040001E2U) && !(flags & 0x20000000U)) {
        gOvl15_UpdateReactorRodA_Ptr = 1;
        MissionState_CompleteObjective(0xB);
        if (gOvl15_UpdateReactorRodA_Flag == 0) {
            gOvl15_UpdateReactorRodA_Flag = 0x5A;
        }
    }
    if ((ext->ai_flags & 0x40000000U) && (gOvl15_UpdateReactorRodA_Ptr == 0) && ((GuardAI_HasLineOfSightToActor(self, ext->linked_actor) & 0xFF) != 0)) {
        gOvl15_UpdateReactorRodA_Ptr = 1;
        MissionState_CompleteObjective(0xB);
        if (gOvl15_UpdateReactorRodA_Flag == 0) {
            gOvl15_UpdateReactorRodA_Flag = 0x5A;
        }
    }
    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl15_Mission_UpdateReactorRodB(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    u32 flags = self->state_flags;
    s16 state = self->main_state;

    if ((flags & 0x040001E2U) && !(flags & 0x20000000U)) {
        gOvl15_UpdateReactorRodB_Ptr = 1;
        MissionState_CompleteObjective(0xC);
        if (gOvl15_UpdateReactorRodA_Flag == 0) {
            gOvl15_UpdateReactorRodA_Flag = 0x5A;
        }
    }
    if ((ext->ai_flags & 0x40000000U) && (gOvl15_UpdateReactorRodB_Ptr == 0) && ((GuardAI_HasLineOfSightToActor(self, ext->linked_actor) & 0xFF) != 0)) {
        gOvl15_UpdateReactorRodB_Ptr = 1;
        MissionState_CompleteObjective(0xC);
        if (gOvl15_UpdateReactorRodA_Flag == 0) {
            gOvl15_UpdateReactorRodA_Flag = 0x5A;
        }
    }
    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl15_Mission_UpdateFinalSwitch(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    u32 flags = self->state_flags;

    if ((flags & 0x040001E2U) && !(flags & 0x20000000U)) {
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
    }
    self->main_state = OVL_LATE_STATE_FINAL_DONE;
    return 0;
}

void Ovl15_Mission_TickStage(void) {
    u8 diff = Ovl_GetDifficulty();
    u8 target_count;
    s32 next_ticks;
    s32 cutscene_id;

    if (diff == 1U) {
        target_count = 3U;
        gOvl15_TickStage_Buffer_2[0] = 3U;
    } else if (diff == 2U) {
        target_count = 3U;
        gOvl15_TickStage_Buffer_2[0] = 4U;
    } else {
        target_count = 2U;
        gOvl15_TickStage_Buffer_2[0] = 2U;
    }
    gOvl15_TickStage_Buffer_3[0] = target_count;

    if (gOvl15_TickStage_Buffer_2[0] == gOvl15_TickStage_Buffer_1[0]) {
        MissionState_CompleteObjective(4);
        gOvl15_TickStage_Buffer_1[0] += 1U;
    }
    if (gOvl15_TickStage_Buffer_3[0] == gOvl15_TickStage_Buffer_4[0]) {
        MissionState_CompleteObjective(6);
        gOvl15_TickStage_Buffer_4[0] += 1U;
    }

    if (gOvl15_TickStage_Flag_3 == 0) {
        if ((MissionState_GetObjectiveState(4, 0) == 1) && (MissionState_GetObjectiveState(6, 0) == 1)) {
            MissionState_CompleteObjective(0x19);
            gOvl15_TickStage_Flag_3 = 1;
        }
    }

    if ((gOvl15_TickStage_Flag_4 == 0) && (gOvl02_TickStage_Buffer_4[0] != 0)) {
        gOvl15_TickStage_Flag_4 = 1;
        Projectile_DetonateAllRemote();
        Ovl_CutscenePlayOutro(0x2B);
    }

    if ((gOvl15_TickStage_Flag_5 == 0) && (gOvl06_TickStage_Buffer[0] != 0)) {
        gOvl15_TickStage_Flag_5 = 1;
        MissionState_CompleteObjective(0xB);
        gOvl15_UpdateReactorRodA_Flag = 0x5A;
    }

    next_ticks = gOvl15_UpdateReactorRodA_Flag - 1;
    if (gOvl15_UpdateReactorRodA_Flag > 0) {
        gOvl15_UpdateReactorRodA_Flag = next_ticks;
        if (next_ticks <= 0) {
            Ovl_CutscenePlayIntroFromMenu(0x2A);
        }
    }

    if (((gOvl12_TickStage_Buffer_1[0] != 0) || (gOvl12_TickStage_Buffer_2[0] != 0) || (gOvl15_TickStage_Flag_2 != 0)) && (gOvl15_TickStage_State == 0)) {
        MissionState_CompleteObjective(0xC);
        gOvl15_TickStage_State = 1;
    }

    if ((gOvl15_TickStage_Flag_3 != 0) && (gOvl15_TickStage_Flag_1 != 0)) {
        if ((gOvl12_TickStage_Buffer_1[0] == 0) && (gOvl12_TickStage_Buffer_2[0] == 0) && (gOvl15_TickStage_Flag_2 == 0)) {
            MissionState_CompleteObjective(5);
            cutscene_id = 0x29;
        } else {
            if (MissionState_GetObjectiveState(1, 0) == 0) {
                MissionState_CompleteObjective(1);
            }
            MissionState_CompleteObjective(0xC);
            if (MissionState_GetObjectiveState(3, 0) == 0) {
                MissionState_CompleteObjective(3);
            }
            MissionState_CompleteObjective(0xF);
            cutscene_id = 0x2A;
        }
        Ovl_CutscenePlayIntroFromMenu(cutscene_id);
    }
}
