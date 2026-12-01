/* Modular unit overlays/ovl05_underground_lair: Ovl05_Mission_UpdateGuardA, Ovl05_Mission_UpdateGuardAlertA, Ovl05_Mission_UpdatePatrolGuard and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl05_Mission_UpdateGuardA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags = actor->spawn_flags;
    s32 yaw_out;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        OvlMission_DetonateByOwner(actor);
        gPlayer_HudNightVisionFlag_1[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
            if (((gPlayer_HudNightVisionFlag_1[0] != 0) || ((u32)(player->rig->weapon_id - 1) < 0x20U)) &&
                ((actor->spawn_flags & 0x3000U) != 0)) {
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 15.0f) & 0xFF) != 0)) {
                    GuardAI_SetState(actor, OVL_STATE_ALERT_HOSTILE);
                }
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            if (((actor->spawn_flags & 0x20000000U) == 0) && ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
                if (gPlayer_HudNightVisionFlag_2[0] == 0) {
                    Hud_ShowObjectiveStatus(NULL, &gPlayer_ObjectiveDefC4, 1);
                }
                gPlayer_HudNightVisionFlag_2[0] = 1;
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl05_Mission_UpdateGuardAlertA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    return Ovl05_Mission_UpdateGuardA(actor);
}

s32 Ovl05_Mission_UpdatePatrolGuard(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        OvlMission_DetonateByOwner(actor);
        gPlayer_HudNightVisionFlag_1[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
            if ((player != NULL) && ((gPlayer_HudNightVisionFlag_1[0] != 0) || ((u32)(player->rig->weapon_id - 1) < 0x20U))) {
                OvlGuardAi *ai = actor->ai;

                ai->behavior_mode = 0;
                ai->ai_flags = (ai->ai_flags & 0xFE1FFFFFU) | 0x200000U;
                actor->state_flags = (actor->state_flags & 0xFFFA19FFU) | 0x20600U;
                GuardAI_EmitSightAlert(actor);
                Anim_SetActorAnimProfile(actor, 4);
                gPlayer_HudNightVisionFlag_1[0] = 1;
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            Projectile_DetonateAllRemote();
            MissionState_CompleteObjective(0xE);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl05_Mission_UpdateGuardB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;

    if (actor == NULL) {
        return 0;
    }

    ai = actor->ai;
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        OvlMission_DetonateByOwner(actor);
        gPlayer_HudNightVisionFlag_1[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
            if ((player != NULL) && ((gPlayer_HudNightVisionFlag_1[0] != 0) || ((u32)(player->rig->weapon_id - 1) < 0x20U))) {
                ai->behavior_mode = 0;
                ai->ai_flags = (ai->ai_flags & 0xFE1FFFFFU) | 0x200000U;
                actor->state_flags = (actor->state_flags & 0xFFFA19FFU) | 0x20600U;
                GuardAI_EmitSightAlert(actor);
                Anim_SetActorAnimProfile(actor, 4);
                gPlayer_HudNightVisionFlag_1[0] = 1;
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            if (((actor->spawn_flags & 0x20000000U) == 0) && ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
                if (gPlayer_HudNightVisionFlag_2[0] == 0) {
                    Hud_ShowObjectiveStatus(NULL, &gPlayer_ObjectiveDefC4, 1);
                }
                gPlayer_HudNightVisionFlag_2[0] = 1;
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl05_Mission_UpdateGuardAlertB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    return Ovl05_Mission_UpdateGuardB(actor);
}

s32 Ovl05_Mission_UpdateDialogGuardA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    if (((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_STAND_READY)) &&
        ((actor->spawn_flags & 0x10000000U) == 0) && (gPlayer_HudNightVisionFlag_1[0] == 0)) {
        OvlGuardAi *ai = actor->ai;

        if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
            ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
            if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                switch ((OvlDialogVariant)TwineRandom_Range(2)) {
                    case OVL_DIALOG_VARIANT_A:
                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateDialogGuardA_HudObjectivePrompt_1, 1);
                        Anim_StartActorClip(actor, 0x34D);
                        break;
                    case OVL_DIALOG_VARIANT_B:
                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateDialogGuardA_HudObjectivePrompt_2, 2);
                        Anim_StartActorClip(actor, 0x345);
                        break;
                    default:
                        break;
                }
                GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
            }
        } else {
            ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
        }
    }
    return Ovl05_Mission_UpdateGuardA(actor);
}

s32 Ovl05_Mission_UpdateDialogGuardB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    if (((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_STAND_READY)) &&
        ((actor->spawn_flags & 0x10000000U) == 0)) {
        OvlGuardAi *ai = actor->ai;

        if (gPlayer_HudNightVisionFlag_1[0] == 0) {
            if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                    switch ((OvlDialogVariant)TwineRandom_Range(2)) {
                        case OVL_DIALOG_VARIANT_A:
                            Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateDialogGuardB_HudObjectivePrompt_1, 1);
                            Anim_StartActorClip(actor, 0x33B);
                            break;
                        case OVL_DIALOG_VARIANT_B:
                            Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateDialogGuardB_HudObjectivePrompt_2, 2);
                            Anim_StartActorClip(actor, 0x333);
                            break;
                        default:
                            break;
                    }
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
            } else {
                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
            }
        }
    }
    return Ovl05_Mission_UpdateGuardA(actor);
}

s32 Ovl05_Mission_UpdateCourierNpc(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_DIALOG_REACT:
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_STAND_READY:
            if ((player != NULL) &&
                ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0) &&
                (gPlayer_HudNightVisionFlag_1[0] == 0) &&
                ((actor->spawn_flags & 0x800U) != 0) &&
                ((Inventory_HasItem((s32)(uintptr_t)(player->ai), 2, 1) & 0xFF) != 0)) {
                gGadget_UseNightVision_Buffer[0] = 1;
                Inventory_SetItemFlag((s32)(uintptr_t)(player->ai), 3, 1);
                gOvl02_TickStage_Buffer_1[0] = 1;
                Projectile_DetonateAllRemote();
                Player_ExecuteWeaponCommand(player, 0, 0);
                OvlMission_PlayOutro(3);
                actor->spawn_flags |= 1U;
            } else if ((actor->spawn_flags & 0x10000000U) == 0) {
                if (player != NULL) {
                    if ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) {
                        if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) == 0) {
                            ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                        } else if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                            ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                            if (gPlayer_HudNightVisionFlag_1[0] == 0) {
                                switch ((OvlDialogVariant)TwineRandom_Range(2)) {
                                    case OVL_DIALOG_VARIANT_A:
                                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateCourierNpc_HudObjectivePrompt_1, 1);
                                        Anim_StartActorClip(actor, 0x332);
                                        break;
                                    case OVL_DIALOG_VARIANT_B:
                                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateCourierNpc_HudObjectivePrompt_2, 1);
                                        Anim_StartActorClip(actor, 0x333);
                                        break;
                                    default:
                                        break;
                                }
                                gHud_UpdateMissionPrompt_Flag = 1;
                                GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                            }
                        }
                    } else {
                        ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                    }
                }
            } else {
                gHud_UpdateMissionPrompt_Flag = 0;
            }
            break;
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
        default:
            if (((actor->spawn_flags & 0x20000000U) == 0) && ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
                if (gPlayer_HudNightVisionFlag_2[0] == 0) {
                    Hud_ShowObjectiveStatus(NULL, &gPlayer_ObjectiveDefC4, 1);
                }
                gPlayer_HudNightVisionFlag_2[0] = 1;
            }
            break;
    }
    return Ovl05_Mission_UpdateGuardB(actor);
}

void Ovl05_Mission_TickStage(void) {
    OvlActor *player = OvlMission_GetPlayerActor();

    if ((gOvl05_TickStage_Flag_4 == 0) && (gOvl05_TickStage_Buffer_3[0] != 0)) {
        gPlayer_HudNightVisionFlag_1[0] = 0;
        gOvl05_TickStage_Flag_4 = 1;
    }

    if (gOvl05_TickStage_Flag_5 == 0) {
        s32 complete_bonus = 0;

        if (gOvl_Difficulty[0] == 0) {
            if (MissionState_GetObjectiveState(2, 0) == 1) {
                complete_bonus = 1;
            }
        } else {
            s32 obj2 = MissionState_GetObjectiveState(2, 0);

            if ((obj2 == 1) && (MissionState_GetObjectiveState(3, 0) == obj2)) {
                complete_bonus = 1;
            }
        }
        if (complete_bonus != 0) {
            gOvl05_TickStage_Flag_5 = 1;
            MissionState_CompleteObjective(0x19);
        }
    }

    if ((gGadget_UseNightVision_Buffer[0] == 0) && (gPlayer_HudNightVisionFlag_2[0] == 0) && (gPlayer_HudNightVisionFlag_1[0] != 0)) {
        Hud_CreatePauseBanner();
        MissionState_CompleteObjective(0xC);
        Hud_ShowObjectiveStatus(NULL, &gPlayer_ObjectiveDefC4, 1);
        gPlayer_HudNightVisionFlag_2[0] = 1;
    }

    if (player != NULL) {
        s32 player_inv = (s32)(uintptr_t)(player->ai);

        if ((gOvl05_TickStage_Flag_2 == 0) &&
            ((Inventory_HasItem(player_inv, 2, 1) & 0xFF) != 0) &&
            ((Inventory_HasItem(player_inv, 3, 1) & 0xFF) != 0)) {
            gOvl05_TickStage_Flag_2 = 1;
            MissionState_CompleteObjective(1);
            if (gPlayer_HudNightVisionFlag_1[0] == 0) {
                MissionState_CompleteObjective(0x16);
            }
        }
        if ((gOvl05_TickStage_Flag_3 == 0) && ((Inventory_HasItem(player_inv, 1, 1) & 0xFF) != 0)) {
            gOvl05_TickStage_Flag_3 = 1;
            MissionState_CompleteObjective(6);
        }
        if ((gOvl05_TickStage_Flag_1 == 0) && ((Inventory_HasItem(player_inv, 0x1C, 1) & 0xFF) != 0)) {
            gOvl05_TickStage_Flag_1 = 1;
        }
    }

    if (gOvl05_TickStage_Buffer_2[0] != 0) {
        gPlayer_HudNightVisionFlag_1[0] = 1;
    }
    if (gOvl02_TickStage_Buffer_2[0] != 0) {
        MissionState_CompleteObjective(3);
    }
    if (gOvl05_TickStage_Buffer_1[0] != 0) {
        if (gOvl05_TickStage_Flag_1 != 0) {
            s32 any_failed = 0;
            s16 obj_id;

            if (MissionState_GetObjectiveState(2, 0) == 1) {
                MissionState_CompleteObjective(5);
            }
            for (obj_id = 1; obj_id <= 6; obj_id++) {
                if (MissionState_GetObjectiveState(obj_id, 0) == 2) {
                    any_failed = 1;
                }
            }
            if (any_failed != 0) {
                GameMode_Set(0xA);
            } else {
                OvlMission_PlayIntroFromMenu(2);
            }
        }
        if (gPlayer_HudNightVisionFlag_2[0] != 0) {
            if (MissionState_GetObjectiveState(2, 0) == 1) {
                MissionState_CompleteObjective(5);
            }
            GameMode_Set(2);
        }
    }
}

s32 Ovl05_Mission_CheckStealthFailure(void) {
    return Ovl05_Mission_UpdateGuardB(NULL);
}

s32 Ovl05_Mission_UpdateTargetNpc(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    if (((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_STAND_READY)) &&
        (gPlayer_HudNightVisionFlag_1[0] == 0) && ((actor->spawn_flags & 0x10000000U) == 0)) {
        OvlGuardAi *ai = actor->ai;
        s32 in_range = 0;

        if ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) {
            in_range = (GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0;
        }

        switch ((OvlDialogStage)ai->dialog_stage) {
            case OVL_DIALOG_STAGE_INIT:
                if (in_range != 0) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                    Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateTargetNpc_HudObjectivePrompt_1, 3);
                    Anim_StartActorClip(actor, 0x348);
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
                break;
            case OVL_DIALOG_STAGE_SPOKEN:
                if (in_range == 0) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                }
                break;
            case OVL_DIALOG_STAGE_ACTIVE:
                if (in_range != 0) {
                    if (MissionState_GetObjectiveState(1, 0) == 1) {
                        ai->dialog_stage = OVL_DIALOG_STAGE_COOLDOWN;
                    } else {
                        ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateTargetNpc_HudObjectivePrompt_2, 1);
                        Anim_StartActorClip(actor, 0x348);
                        GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                    }
                }
                break;
            case OVL_DIALOG_STAGE_COOLDOWN:
                if (in_range == 0) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_COMPLETE;
                }
                break;
            case OVL_DIALOG_STAGE_COMPLETE:
                if (in_range != 0) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_COOLDOWN;
                    Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateTargetNpc_HudObjectivePrompt_3, 1);
                    Anim_StartActorClip(actor, 0x348);
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
                break;
            default:
                break;
        }
    }
    return Ovl05_Mission_UpdateGuardA(actor);
}

s32 Ovl05_Mission_UpdateSecureTerminal(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_STAND_READY:
            if ((gPlayer_HudNightVisionFlag_1[0] == 0) && (MissionState_GetObjectiveState(1, 0) == 0) &&
                ((actor->spawn_flags & 0x10000000U) == 0) && (player != NULL)) {
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                    if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                        ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                        Hud_ShowObjectiveStatus(actor, &gOvl05_UpdateSecureTerminal_HudObjectivePrompt, 1);
                        Anim_StartActorClip(actor, 0x342);
                        GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                    }
                } else {
                    ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                }
            }
            break;
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
        default:
            if (((actor->spawn_flags & 0x20000000U) == 0) && ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
                if (gPlayer_HudNightVisionFlag_2[0] == 0) {
                    Hud_ShowObjectiveStatus(NULL, &gPlayer_ObjectiveDefC4, 1);
                }
                gPlayer_HudNightVisionFlag_2[0] = 1;
            }
            break;
    }
    return Ovl05_Mission_UpdateGuardB(actor);
}
