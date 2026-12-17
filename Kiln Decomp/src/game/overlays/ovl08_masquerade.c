/* Modular unit overlays/ovl08_masquerade: Ovl08_Mission_TickStage, Ovl08_Mission_UpdateSecuritySwitch, Ovl08_Mission_UpdateTerminalTrigger. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

void Ovl08_Mission_TickStage(void) {
    f32 progress_px;
    s32 next_ticks;
    OvlHudElem * bg_elem;
    OvlHudElem * bar_elem;
    OvlLateActor * player;

    if (gOvl02_TickStage_Buffer_2[0] == 0) {
        next_ticks = gOvl08_TickStage_State + 1;
        gOvl08_TickStage_State = next_ticks;
        if (next_ticks >= 0x4651) {
            gOvl08_TickStage_State = 0x4650;
            MissionState_CompleteObjective(0xD);
            GameMode_Set(0xB);
        }
    } else {
        next_ticks = gOvl08_TickStage_State - 1;
        gOvl08_TickStage_State = next_ticks;
        if (next_ticks < 0) {
            gOvl08_TickStage_State = 0;
        }
    }

    bg_elem = Ovl_GetHudElemSlot(&gOvl08_TickStage_Block_1);
    if (bg_elem == NULL) {
        bg_elem = Ovl_PopOverlayElem();
        Ovl_SetHudElemSlot(&gOvl08_TickStage_Block_1, bg_elem);
        if (bg_elem != NULL) {
            Ovl_ApplyHudBankEntry(bg_elem, 0x76, 0x21);
            Ovl_LinkHudElem(bg_elem);
            bg_elem->pos_x = 0x60;
            bg_elem->pos_y = 0x10;
            bg_elem->color_rgba = 0x80808040U;
            bg_elem->alpha = 0xFFU;
            bg_elem->flags = (u16)(bg_elem->flags | 2U);
        }
    }

    bar_elem = Ovl_GetHudElemSlot(&gOvl08_TickStage_Block_2);
    if (bar_elem == NULL) {
        bar_elem = Ovl_PopOverlayElem();
        Ovl_SetHudElemSlot(&gOvl08_TickStage_Block_2, bar_elem);
        if (bar_elem != NULL) {
            Ovl_ApplyHudBankEntry(bar_elem, 3, 0x2A);
            Ovl_LinkHudElem(bar_elem);
            bar_elem->bar_style = 6;
            bar_elem->color_rgba = 0xFF0000FFU;
            bar_elem->alpha = 0xFFU;
            bar_elem->pos_x = 0x6A;
            bar_elem->pos_y = 0x14;
            bar_elem->width = 1;
            bar_elem->flags = (u16)(bar_elem->flags | 2U);
        }
    } else {
        progress_px = (f32)gOvl08_TickStage_State * 0.000055555556f * 108.0f;
        bar_elem->width = (s16)(u32)progress_px;
    }

    player = Ovl_PlayerActor();
    if (player != NULL) {
        if ((gOvl08_TickStage_Ptr == 0) && (player->room != NULL) && ((player->room->meta->room_flags & 0xFFFF0U) == 0x660U)) {
            MissionState_CompleteObjective(1);
            MissionState_CompleteObjective(0x17);
            gOvl08_TickStage_Ptr = 1;
        }
        if ((player->room != NULL) && ((player->room->meta->room_flags & 0xFFFF0U) == 0x250U) && (gOvl02_TickStage_Buffer_2[0] != 0)) {
            MissionState_CompleteObjective(4);
            Ovl_CutscenePlayIntroFromMenu(0x32);
        }
    }

    if ((gOvl08_TickStage_Flag == 0) && (gOvl02_TickStage_Buffer_2[0] != 0)) {
        gOvl08_TickStage_Flag = 1;
        Projectile_DetonateAllRemote();
        MissionState_CompleteObjective(3);
        MissionState_CompleteObjective(0x18);
        Ovl_CutscenePlayOutro(0x19);
    }
}

s32 Ovl08_Mission_UpdateSecuritySwitch(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);

    switch (self->main_state) {
    case OVL_LATE_STATE_ACTIVE:
        Anim_StartActorClip(self, 0x1F3);
        GuardAI_SetState(self, 0xA3);
        break;
    case OVL_LATE_STATE_TRIGGER_26:
    default:
        GameMode_Set(3);
        break;
    }

    if (gOvl02_TickStage_Buffer_2[0] != 0) {
        self->state_flags |= 1U;
    }
    return 0;
}

s32 Ovl08_Mission_UpdateTerminalTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    u32 flags = self->state_flags;
    s16 state = self->main_state;

    if ((flags & 0x040001E2U) && !(flags & 0x20000000U) && (ext->guard_flags & 0x1000U)) {
        MissionState_CompleteObjective(0xF);
        GameMode_Set(8);
    }

    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        MissionState_CompleteObjective(0xF);
        GameMode_Set(8);
    }
    return 0;
}
