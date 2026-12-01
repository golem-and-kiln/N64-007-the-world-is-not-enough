/* Modular unit overlays/ovl09_walkways_1: Ovl09_Mission_TickStage, Ovl09_Mission_CheckTimedObjective, Ovl09_Mission_CheckDifficultyTrigger and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

void Ovl09_Mission_TickStage(void) {
    OvlLateActor * player = Ovl_PlayerActor();
    u16 * timers = Ovl_Stage9Timers();
    OvlObjectiveEntry * entries = Ovl_Stage9Objectives();
    u8 diff = Ovl_GetDifficulty();
    s32 next_ticks;
    s32 next_countdown;
    f32 elapsed_f;

    if (player != NULL) {
        if ((player->room != NULL) && ((player->room->meta->room_flags & 0xFFFF0U) == 0x190U)) {
            gOvl09_TickStage_Flag_4 = 1;
            if (MissionState_GetObjectiveState(1, 0) == 0) {
                Ovl_CutscenePlayIntroFromMenu(0xA);
            } else {
                gOvl09_TickStage_State_1 = 1;
            }
        }
    }

    if (gOvl09_TickStage_Flag_4 == 0) {
        next_ticks = gOvl09_TickStage_State_2 + 1;
        gOvl09_TickStage_State_2 = next_ticks;
        elapsed_f = (f32)(u32)next_ticks;
        if (elapsed_f == ((f32)(timers[diff] >> 1) * 30.0f)) {
            if (entries[gOvl09_TickStage_HudObjectivePrompt].def_ptr != NULL) {
                Hud_ShowObjectiveStatus(NULL, entries[gOvl09_TickStage_HudObjectivePrompt].def_ptr, entries[gOvl09_TickStage_HudObjectivePrompt].status_code);
                gOvl09_TickStage_HudObjectivePrompt += 1;
            }
        }
        if (((f32)timers[diff] * 30.0f) < (f32)(u32)gOvl09_TickStage_State_2) {
            MissionState_CompleteObjective(0xB);
        }
    }

    if (gOvl09_TickStage_Flag_2 != 0) {
        if (gOvl09_TickStage_Flag_1 != 0) {
            MissionState_CompleteObjective(1);
        }
        GameMode_Set(2);
    }

    next_countdown = gOvl09_TickStage_Flag_3 - 1;
    if (gOvl09_TickStage_Flag_3 != 0) {
        gOvl09_TickStage_Flag_3 = next_countdown;
        if (next_countdown == 0) {
            GameMode_Set(0xA);
        }
    }
}

s32 Ovl09_Mission_CheckTimedObjective(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    u16 * timers = Ovl_Stage9Timers();
    u8 diff = Ovl_GetDifficulty();

    if (((f32)(u32)gOvl09_TickStage_State_2 < ((f32)timers[diff] * 30.0f)) && (self->main_state != 0x27) && (self->phys_flags & 4U)) {
        gOvl09_TickStage_State_2 = 0;
    }
    return 0;
}

s32 Ovl09_Mission_CheckDifficultyTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    u8 diff = Ovl_GetDifficulty();

    if ((self->main_state == OVL_LATE_STATE_DIFFICULTY_TRIGGER) && (diff != 0) && (diff < 3U)) {
        MissionState_CompleteObjective(0xC);
    }
    return 0;
}

s32 Ovl09_Mission_UpdateBriefingActor(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s16 state = self->main_state;
    u32 flags = self->state_flags;

    if (state == OVL_LATE_STATE_EXIT) {
        Hud_ShowObjectiveStatus(NULL, &gOvl09_UpdateBriefingActor_HudObjectivePrompt, 2);
        GuardAI_SetState(self, 0x1D);
        GameMode_Set(8);
    } else if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        if ((flags & 0x040001E2U) && !(flags & 0x20000000U) && (ext->guard_flags & 0x1000U)) {
            MissionState_CompleteObjective(0xE);
            GameMode_Set(8);
        }
    }
    return 0;
}

s32 Ovl09_Mission_CheckObjectiveFlag(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s32 trigger = 0;

    if (self->state_flags & 0x040001E2U) {
        trigger = (s32)((ext->guard_flags >> 0xC) & 1U);
    }
    if (self->main_state == OVL_LATE_STATE_DIFFICULTY_TRIGGER) {
        gOvl09_TickStage_Flag_3 = 0x1C2;
        trigger = 1;
    }
    if (trigger != 0) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

s32 Ovl09_Mission_UpdateElevatorSwitch(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    OvlLateActor * player = Ovl_PlayerActor();
    s32 next_ticks;
    s16 state = self->main_state;

    switch (state) {
    case OVL_LATE_STATE_TRIGGER_21:
    case OVL_LATE_STATE_TRIGGER_26:
    case OVL_LATE_STATE_SCRIPTED_45:
    case OVL_LATE_STATE_TRIGGER_133:
        gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        gOvl09_TickStage_Flag_3 = 0x1C2;
        return 0;
    case OVL_LATE_STATE_ELEVATOR_WAIT:
        if ((player->room->meta->room_flags & 0xFFFF0U) == 0x190U) {
            ext->ai_flags |= 0x40000000U;
            Hud_ShowObjectiveStatus(NULL, &gOvl09_UpdateElevatorSwitch_HudObjectivePrompt_1, 1);
            GuardAI_SetState(self, OVL_LATE_STATE_ELEVATOR_ARMED);
        }
        return 0;
    case OVL_LATE_STATE_ELEVATOR_ARMED:
        if ((self->state_flags & 0x040001E2U) && (ext->guard_flags & 0x1000U)) {
            gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        }
        if (self->room == player->room) {
            if (player->collision->contact_id == 0) {
                Hud_ShowObjectiveStatus(NULL, &gOvl09_UpdateElevatorSwitch_HudObjectivePrompt_2, 3);
                GuardAI_SetState(self, OVL_LATE_STATE_ELEVATOR_HOLD);
            } else {
                next_ticks = gOvl09_UpdateElevatorSwitch_State + 1;
                gOvl09_UpdateElevatorSwitch_State = next_ticks;
                if ((f32)(u32)next_ticks > 450.0f) {
                    gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
                }
            }
        }
        break;
    case OVL_LATE_STATE_ELEVATOR_HOLD:
        if (self->room != player->room) {
            gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        }
        if (player->collision->contact_id != 0) {
            gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        }
        break;
    default:
        return 0;
    }

    if (gOvl09_UpdateElevatorSwitch_Buffer[0] == 1) {
        ext->variant_id = 0x1E;
        ext->switch_param = (s16)(s32)gGuardAI_ResetGlobalState_Value;
        GuardAI_SetState(self, OVL_LATE_STATE_ACTIVE);
    }
    return 0;
}

s32 Ovl09_Mission_UpdateHatchControl(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);

    switch (self->main_state) {
    case OVL_LATE_STATE_SCRIPTED_45:
    case OVL_LATE_STATE_TRIGGER_133:
    case OVL_LATE_STATE_TRIGGER_21:
    case OVL_LATE_STATE_TRIGGER_26:
        gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        ext->variant_id = 0;
        break;
    case OVL_LATE_STATE_HATCH_ACTIVE:
        ext->ai_flags |= 0x40000000U;
        if ((self->state_flags & 0x040001E2U) && (ext->guard_flags & 0x1000U)) {
            gOvl09_UpdateElevatorSwitch_Buffer[0] = 1;
        }
        if (gOvl09_UpdateElevatorSwitch_Buffer[0] == 1) {
            ext->variant_id = 0;
            GuardAI_SetState(self, 1);
        }
        break;
    default:
        break;
    }
    return 0;
}

s32 Ovl09_Mission_UpdateExitTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s16 state = self->main_state;
    u32 flags = self->state_flags;

    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        if (!(flags & 0x040001E2U) || !(flags & 0x20000000U) || !(ext->guard_flags & 0x1000U)) {
            MissionState_CompleteObjective(0xE);
        }
    }
    return 0;
}
