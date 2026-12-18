/* Modular unit overlays/ovl14_meltdown: Ovl14_Mission_UpdateSwitchA, Ovl14_Mission_TickStage, Ovl14_Mission_UpdateGuardTrigger and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

s32 Ovl14_Mission_UpdateSwitchA(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;
    u32 obj_idx;

    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        obj_idx = (Ovl_ActorExt(self)->variant_id == 0x1FU) ? 0xBU : 0xEU;
        MissionState_CompleteObjective(obj_idx);
    }
    return 0;
}

void Ovl14_Mission_TickStage(void) {
    OvlGlobalViewState * view = Ovl_GlobalViewState();

    if (gGuardAI_SpawnGuard_Counter_2 == 0U) {
        gGuardAI_SpawnGuard_Counter_2 -= 1U;
        MissionState_CompleteObjective(1);
    }
    if (gOvl14_TickStage_Flag_1 != 0) {
        MissionState_CompleteObjective(0xC);
        gOvl14_TickStage_Flag_2 = 1;
    }
    if (gOvl14_TickStage_Flag_2 == 1) {
        view->fade_alpha += 0.13333334f;
        gOvl14_TickStage_Counter_2 += 1U;
        if (view->fade_alpha > 1.0f) {
            view->fade_alpha = 1.0f;
        }
        if (gOvl14_TickStage_Counter_2 >= 0x97U) {
            Ovl_CutscenePlayIntro(0x1E);
        }
    }
    if (gOvl14_TickStage_Counter_1 == 1) {
        MissionState_CompleteObjective(2);
    }
}

s32 Ovl14_Mission_UpdateGuardTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlLateActor * player;
    s32 look_yaw;

    if (self->main_state == OVL_LATE_STATE_ACTIVE) {
        Turret_TrackPlayer(self);
        player = Ovl_PlayerActor();
        if ((gOvl14_UpdateGuardTrigger_Ptr == 0) && (self->state_flags & 0x1000U) && (player != NULL)) {
            if (((GuardAI_IsWithinLookCone(player, &self->pos, &look_yaw, 512.0f) & 0xFF) != 0) &&
                ((GuardAI_IsWithinCylinderRange(self, &player->pos, 2.0f) & 0xFF) != 0)) {
                gOvl14_UpdateGuardTrigger_Ptr = 1;
                Hud_ShowObjectiveStatus(self, &gOvl14_UpdateGuardTrigger_HudObjectivePrompt, 1);
                Pickup_GrantWeaponItem(player, 0xE, 1);
                GuardAI_SetState(self, 4);
            }
        }
    }
    return 0;
}

void * Ovl14_Mission_SpawnReactorTimer(s32 timer_type, void * pos, void * rot) {
    OvlLateActor * actor = Ovl_AllocActorFromVal(0x34, timer_type, pos);
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(rot);
    OvlReactorTimerData * data;
    OvlHudElem * text_elem;
    OvlHudElem * bar_elem;
    OvlReactorBarConfig * bar_cfgs = Ovl_ReactorBarConfigs();
    u8 diff = Ovl_GetDifficulty();
    u32 i;

    if (actor != NULL) {
        data = Ovl_ReactorTimerData(actor);
        if (diff == 1U) {
            data->ticks_left = 0x26AC;
        } else if (diff == 2U) {
            data->ticks_left = 0x2328;
        } else {
            data->ticks_left = 0x2A30;
        }

        data->objective_shown = 0U;
        data->alarm_voice = -1;
        data->end_flag_idx = desc->param_2c;
        data->pressure_a = 100.0f;
        data->pressure_b = 0.0f;
        data->spawn_param_22 = desc->param_2e;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->sub_state = 0;
        actor->actor_type = OVL_LATE_TYPE_REACTOR_TIMER;
        ModelAsset_AttachToActor(actor, (s32)desc->asset_entry, (s32)*desc->bank_ptr);
        actor->render_flags |= 0x600U;

        text_elem = Ovl_PopOverlayElem();
        data->timer_text = text_elem;
        if (text_elem != NULL) {
            text_elem->text_ptr = data->text_buf;
            text_elem->pos_x = 0x104;
            text_elem->pos_y = 0xA0;
            text_elem->flags = 0x800U;
            text_elem->text_len = 0;
            text_elem->color_rgba = 0xFF0000FFU;
            text_elem->alpha = 0U;
            text_elem->blend_flags = (u8)((text_elem->blend_flags & ~0xFCU) | 0x10U);
            Ovl_LinkHudElem(text_elem);
        }

        for (i = 0U; i < 4U; i++) {
            bar_elem = Ovl_PopOverlayElem();
            data->bars[i] = bar_elem;
            if (bar_elem != NULL) {
                Ovl_ApplyHudBankEntry(bar_elem, 3, 0x2A);
                bar_elem->pos_x = (s16)(bar_cfgs[i].offset_x + 0x64);
                bar_elem->pos_y = (s16)(bar_cfgs[i].offset_y + 0x10);
                bar_elem->width = (s16)bar_cfgs[i].width;
                bar_elem->bar_style = (u8)bar_cfgs[i].bar_style;
                bar_elem->alpha = 0U;
                bar_elem->color_rgba = bar_cfgs[i].base_color;
                bar_elem->flags = 0U;
                bar_elem->blend_flags = (u8)((bar_elem->blend_flags & ~0xFCU) | ((u8)(bar_cfgs[i].blend_mode & 0x3FU) << 2));
                Ovl_LinkHudElem(bar_elem);
            }
        }
        Ovl_AssignActorToDefaultRoom(actor);
    }
    return actor;
}

void Ovl14_Mission_FormatEscapeTimer(void * timer_actor, s32 show_ms) {
    OvlLateActor * actor = Ovl_ActorFromVoid(timer_actor);
    OvlReactorTimerData * data = Ovl_ReactorTimerData(actor);
    OvlHudElem * text_elem = data->timer_text;
    OvlReactorBarConfig * bar_cfgs = Ovl_ReactorBarConfigs();
    OvlLateActor * player = Ovl_PlayerActor();
    s32 minutes = data->ticks_left / 1800;
    u32 seconds = (u32)(data->ticks_left % 1800) / 30U;
    s32 allow_voice = 1;
    const char * fmt;
    u32 i;
    s32 voice_sfx = 0;

    if (data->pressure_b > 0.0f) {
        data->pressure_b += Random_Float(0.1f);
        data->pressure_b -= Random_Float(1.0f);
    }

    if (data->pressure_a < 0.0f) {
        if (actor->main_state == OVL_LATE_STATE_IDLE) {
            gOvl14_TickStage_Counter_1 += 1;
        }
        data->pressure_a = 0.0f;
        actor->main_state = OVL_LATE_STATE_ACTIVE;
        allow_voice = 0;
        Sfx_StopVoiceAndUnregister(data->alarm_voice);
        Ovl_SfxPlayAtPosById(0xE8, &actor->pos);
        if ((minutes == 0) && (seconds == 7U)) {
            Music_PlayAmbientStream((s32)Ovl_ReactorMusicIds()[TwineRandom_Range(1U)], 0x64);
            player->health = 100.0f;
            Ovl_ActorExt(player)->hit_damage = 100.0f;
            Ovl_ActorExt(player)->hit_impulse = 100.0f;
        }
    }

    if (data->pressure_b < 0.0f) {
        data->pressure_b = 0.0f;
    }

    if (data->pressure_b > 100.0f) {
        if (data->ticks_left >= 0x5B) {
            data->ticks_left = 0x5A;
        }
        allow_voice = 0;
        data->pressure_b = 100.0f;
        Sfx_StopVoiceAndUnregister(data->alarm_voice);
    }

    fmt = Ovl_TimerFormatStr((seconds < 10U) ? gOvlMission_CountdownFormat_1 : gOvlMission_CountdownFormat_2);

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        text_elem->color_rgba = 0xFF0000FFU;
        sprintf(data->text_buf, fmt, minutes, seconds);
        break;
    case OVL_LATE_STATE_ACTIVE:
        if (text_elem->color_rgba & 0xFFU) {
            text_elem->color_rgba -= 1U;
        }
        break;
    default:
        break;
    }

    if ((allow_voice != 0) && (actor->main_state == OVL_LATE_STATE_IDLE)) {
        switch (data->ticks_left) {
        case OVL_TIMER_VOICE_5SEC:
            voice_sfx = 0x222;
            break;
        case OVL_TIMER_VOICE_15SEC:
            voice_sfx = 0x221;
            break;
        case OVL_TIMER_VOICE_30SEC:
            voice_sfx = 0x220;
            break;
        case OVL_TIMER_VOICE_60SEC:
            voice_sfx = 0x21F;
            break;
        default:
            break;
        }
        if (voice_sfx != 0) {
            Sfx_StopVoiceAndUnregister(data->alarm_voice);
            data->alarm_voice = Ovl_SfxPlayAtPosById(voice_sfx, &actor->pos);
        }
    }

    text_elem->text_len = (s16)strlen(data->text_buf);
    for (i = 0U; i < 4U; i++) {
        if (data->bars[i] != NULL) {
            data->bars[i]->color_rgba = bar_cfgs[i].base_color | (u32)(show_ms & 0xFF);
        }
    }
    data->bars[2]->width = (s16)(s32)((f64)(data->pressure_a * 32.0f) * 0.01);
    data->bars[3]->width = (s16)(s32)((f64)(data->pressure_b * 32.0f) * 0.01);
}

void Ovl14_Mission_TickEscapeTimer(void * timer_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(timer_actor);
    OvlReactorTimerData * data = Ovl_ReactorTimerData(actor);
    OvlLateActor * player = Ovl_PlayerActor();
    u8 * mission_flags = Ovl_MissionFlags();
    u8 diff = Ovl_GetDifficulty();
    s32 bar_alpha = 0;
    s32 next_ticks;
    u32 i;

    if ((player != NULL) && ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
        if (data->objective_shown == 0U) {
            data->objective_shown = 1U;
            if ((diff == 0U) || (diff >= 3U)) {
                Hud_ShowObjectiveStatus(actor, &gOvl14_TickEscapeTimer_HudObjectivePrompt, 1);
            }
        }
        bar_alpha = 0xFF;
    }

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        Ovl14_Mission_FormatEscapeTimer(actor, bar_alpha);
        if (actor->state_flags & 0x040001E2U) {
            data->ticks_left = 0;
        }
        next_ticks = data->ticks_left - 1;
        data->ticks_left = next_ticks;
        if (next_ticks < 0) {
            mission_flags[data->end_flag_idx] = 1;
            actor->main_state = OVL_LATE_STATE_DONE;
            Sfx_StopVoiceAndUnregister(data->alarm_voice);
        } else if (actor->state_flags & 0x08000000U) {
            actor->state_flags &= 0xF7FFFFFFU;
            data->pressure_a -= Random_Float(2.5f);
            data->pressure_b += Random_Float((f32)(((f64)data->pressure_b * 0.1) + 5.0));
            if (actor->sub_state == 0) {
                actor->sub_state = 1;
                data->pressure_b += Random_Float((f32)(((f64)data->pressure_b * 0.05) + 2.5));
            }
        } else {
            actor->sub_state = 0;
        }
        break;

    case OVL_LATE_STATE_ACTIVE:
        Ovl14_Mission_FormatEscapeTimer(actor, bar_alpha);
        break;

    case OVL_LATE_STATE_DONE:
        gGame_MainLoopTick_Buffer_5[0] = 0;
        TwineListNode_UnlinkAndNotify(data->timer_text);
        for (i = 0U; i < 4U; i++) {
            if (data->bars[i] != NULL) {
                TwineListNode_UnlinkAndNotify(data->bars[i]);
            }
        }
        actor->state_flags |= 1U;
        break;

    default:
        break;
    }

    if ((player != NULL) && (player->actor_type != OVL_LATE_TYPE_PLAYER)) {
        actor->state_flags |= 1U;
    }
}

void * Ovl14_Mission_SpawnEscapeSubmarine(s32 sub_type, void * pos, void * rot) {
    OvlLateActor * actor = Ovl_AllocActorFromVal(2, sub_type, pos);
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(rot);

    if (actor != NULL) {
        actor->actor_type = OVL_LATE_TYPE_ESCAPE_SUB;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->sub_state = 0;
        Ovl_EscapeSubData(actor)->start_flag_idx = desc->param_2c;
        ModelAsset_AttachToActor(actor, (s32)desc->asset_entry, (s32)*desc->bank_ptr);
        actor->render_flags |= 0x600U;
        Ovl_AssignActorToDefaultRoom(actor);
    }
    return actor;
}

void Ovl14_Mission_TickEscapeSubmarine(void * sub_actor) {
    OvlLateActor * actor = Ovl_ActorFromVoid(sub_actor);
    OvlLateActor * player = Ovl_PlayerActor();
    u8 * mission_flags = Ovl_MissionFlags();
    s32 cutscene_id;
    s32 failed;

    switch (actor->main_state) {
    case OVL_LATE_STATE_IDLE:
        if (mission_flags[Ovl_EscapeSubData(actor)->start_flag_idx] != 0) {
            actor->main_state = OVL_LATE_STATE_ACTIVE;
        }
        break;

    case OVL_LATE_STATE_ACTIVE:
        Ovl_NotifyRoomRadius(actor->room, 0, 0x01000000, &actor->pos, 0.0f, 0);
        actor->sub_state += 1;
        actor->pos.y += 0.01f;
        if (actor->sub_state >= 0x1F5) {
            actor->rot.y = (f32)((f64)actor->rot.y + (1024.0 / 450.0));
        }
        if (actor->sub_state >= 0x2EF) {
            MissionState_CompleteObjective(0xD);
            Ovl_CutscenePlayOutro(0x21);
        }
        if ((gOvl14_TickEscapeSubmarine_Ptr == 0) && (player != NULL) && (Vec3_DistanceXZ(&actor->pos, &player->pos) < 3.0f)) {
            cutscene_id = 0x1E;
            if (MissionState_GetObjectiveState(2, 0) == 1) {
                failed = (MissionState_GetObjectiveState(1, 0) == 2) ||
                         (MissionState_GetObjectiveState(3, 0) == 2) ||
                         (MissionState_GetObjectiveState(4, 0) == 2);
                if (failed != 0) {
                    if ((MissionState_GetObjectiveState(3, 0) != 2) && (actor->sub_state < 0x1F4)) {
                        MissionState_CompleteObjective(3);
                    }
                    gOvl14_TickEscapeSubmarine_Ptr = 1;
                    GameMode_Set(2);
                    return;
                }
                gOvl14_TickEscapeSubmarine_Ptr = 1;
                if (actor->sub_state < 0x1F4) {
                    MissionState_CompleteObjective(3);
                    cutscene_id = 0x20;
                } else {
                    cutscene_id = 0x21;
                }
            }
            Ovl_CutscenePlayOutro(cutscene_id);
        }
        break;

    default:
        break;
    }
}

s32 Ovl14_Mission_UpdateHatchSwitch(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    self->state_flags |= 0x01000000U;
    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26) || (state == OVL_LATE_STATE_TRIGGER_133)) {
        MissionState_CompleteObjective(0xD);
        GameMode_Set(2);
    }
    return 0;
}

s32 Ovl14_Mission_UpdateBulkheadDoor(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    u32 flags = self->state_flags;

    if ((flags & 0x400001E2U) && !(flags & 0x20000000U) && (ext->guard_flags & 0x1000U)) {
        MissionState_CompleteObjective(0xE);
    }
    return 0;
}
