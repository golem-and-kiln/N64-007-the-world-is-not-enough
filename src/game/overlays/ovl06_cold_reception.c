/* Modular unit overlays/ovl06_cold_reception: Ovl06_Mission_ResetPanelState, Ovl06_Mission_TickStageObjectives, Ovl06_Mission_UpdateSwitchTrigger and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl06_Mission_ResetPanelState(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if (actor->main_state == OVL_STATE_FALLING_DEAD) {
        OvlGuardAi *ai = actor->ai;

        ai->alert_counter = 0;
    }
    return 0;
}

s32 Ovl06_Mission_TickStageObjectives(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    if ((gOvl06_TickStageObjectives_Flag_2 != 0) || (gOvl06_TickStageObjectives_Flag_1 != 0)) {
        gOvl06_TickStageObjectives_Counter_2++;
        if (gOvl06_TickStageObjectives_Counter_2 >= 0x97U) {
            if (gOvl06_TickStageObjectives_Flag_2 != 0) {
                s32 any_failed = 0;
                s16 obj_id;

                for (obj_id = 1; obj_id <= 4; obj_id++) {
                    if (MissionState_GetObjectiveState(obj_id, 0) == 2) {
                        any_failed = 1;
                    }
                }
                if (any_failed != 0) {
                    GameMode_Set(0xA);
                } else {
                    OvlMission_PlayIntroFromMenu(0x24);
                }
            } else {
                OvlMission_PlayIntroFromMenu(0x16);
            }
        }
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            OvlMission_DetonateByOwner(actor);
            gOvl06_TickStageObjectives_Flag_3 = 1;
            if (gOvl06_TickStageObjectives_Flag_1 == 0) {
                MissionState_CompleteObjective(3);
                gOvl06_TickStageObjectives_Flag_2 = 1;
            }
            break;
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_PANEL_STAGE_A:
            actor->rig->render_flags &= 0xFFDFFFFFU;
            Turret_TrackPlayer(actor);
            Anim_StartActorClip(actor, 0x14D);
            if ((gOvl06_TickStageObjectives_Ptr == 0) && ((actor->render_flags & 4U) != 0)) {
                Projectile_DetonateAllRemote();
                OvlMission_PlayOutro(0x27);
                gOvl06_TickStageObjectives_Ptr = 1;
                GuardAI_SetState(actor, OVL_STATE_PANEL_STAGE_B);
            }
            break;
        case OVL_STATE_SCRIPTED_45:
            gOvl06_TickStageObjectives_Counter_1 = 0x1C2U;
            break;
        case OVL_STATE_PANEL_STAGE_B:
            actor->rig->render_flags &= 0xFFDFFFFFU;
            Turret_TrackPlayer(actor);
            Anim_StartActorClip(actor, 0x14D);
            if ((gOvl06_TickStageObjectives_Flag_3 == 0) && (gOvl06_TickStageObjectives_Flag_1 == 0)) {
                gOvl06_TickStageObjectives_Counter_1++;
                if (gOvl06_TickStageObjectives_Counter_1 >= 0x1C3U) {
                    MissionState_CompleteObjective(0xD);
                    Hud_ShowObjectiveStatus(actor, &gOvl06_TickStageObjectives_HudObjectivePrompt, 2);
                    gOvl06_TickStageObjectives_Flag_1 = 1;
                    ai->behavior_mode = 0x1E;
                    ai->ai_flags |= 0x40000000U;
                    ai->damage_cooldown = (s16)(s32)gGuardAI_ResetGlobalState_Value;
                    GuardAI_SetState(actor, OVL_STATE_STAND_WATCH);
                }
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl06_Mission_UpdateSwitchTrigger(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            MissionState_CompleteObjective(0xC);
            GameMode_Set(8);
            break;
        case OVL_STATE_SWITCH_TRIGGER:
            if ((gOvl06_UpdateSwitchTrigger_Ptr == 0) && ((actor->spawn_flags & 0x3000U) != 0)) {
                Hud_ShowObjectiveStatus(actor, &gOvl06_UpdateSwitchTrigger_HudObjectivePrompt, 1);
                gOvl06_UpdateSwitchTrigger_Ptr = 1;
            }
            Turret_TrackPlayer(actor);
            if (gOvl04_TickStage_Buffer_1[0] != 0) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(2);
                OvlMission_PlayOutroFromMenu(0x26);
                OvlMission_SetSwitchTriggerActor(actor);
            }
            break;
        default:
            break;
    }
    return 0;
}

void Ovl06_Mission_TickStage(void) {
    OvlActor *player = OvlMission_GetPlayerActor();

    if ((gOvl06_TickStage_Flag_2 == 0) && (gOvl06_TickStage_Flag_1 != 0)) {
        MissionState_CompleteObjective(1);
    }
    if (gOvl06_TickStage_Buffer[0] != 0) {
        gOvl06_TickStage_Buffer[0] = 0;
        Pickup_GrantWeaponItem(player, 0x1E, 0);
    }
}

s32 Ovl06_Mission_UpdateGuardA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        OvlMission_DetonateByOwner(actor);
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            spawn_flags = actor->spawn_flags;
            if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
                ((ai->damage_source_flags & 0x1000U) != 0)) {
                MissionState_CompleteObjective(0xE);
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl06_Mission_UpdateLockMechanism(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;
    u32 spawn_flags;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_DEAD:
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_SCRIPTED_45:
        case OVL_STATE_DEAD_ALT_85:
            break;
        default:
            return 0;
    }

    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        actor->spawn_flags = spawn_flags & 0xFBFFFE1DU;
        if ((ai->damage_source_flags & 0x1000U) != 0) {
            MissionState_CompleteObjective(0xE);
        }
        Anim_StartActorClip(actor, 0x2AE);
        GuardAI_SetState(actor, OVL_STATE_DEAD_ALT_22);
        actor->kind = 0x4C;
        actor->alert_type = 0xC;
        ai->anim_substate = 0xC;
        return 0;
    }

    Anim_StartActorClip(actor, 0x2AC);
    if (((actor->spawn_flags & 0x1000U) != 0) &&
        ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
        ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
        if (gOvl06_UpdateLockMechanism_Flag == 0) {
            gOvl04_UpdateGuardA_Buffer[0] = 1;
        }
        Hud_ShowObjectiveStatus(actor, &gOvl06_UpdateLockMechanism_HudObjectivePrompt, 1);
        actor->state_flags &= 0xFFF9F9FFU;
        Anim_StartActorClip(actor, 0x318);
        GuardAI_SetState(actor, OVL_STATE_FALLING_DEAD);
        actor->alert_type = 0xC;
        ai->anim_substate = 0xC;
    }
    return 0;
}

s32 Ovl06_Mission_UpdateRadioRelay(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_STAND_READY:
            Turret_TrackPlayer(actor);
            ai->behavior_mode = 0x1F;
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            MissionState_CompleteObjective(0xC);
            break;
        default:
            break;
    }
    return 0;
}
