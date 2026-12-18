/* Modular unit overlays/ovl02_courier_core: Ovl02_Mission_CompleteObjectiveList, Ovl02_Mission_CompletePrimaryObjective, Ovl02_Mission_TickStage and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

static void OvlMission_AdvancePatrolWaypoint(OvlActor *actor, OvlGuardAi *ai, s32 aim_flags);

void OvlMission_SteerThroughDoorPortal(OvlActor *actor, OvlActor *player, s32 has_excluded_room, u32 excluded_room_tag, s16 door_pass_state, s16 wait_state) {
    OvlGuardAi *ai = actor->ai;
    OvlRoomNode *actor_room = actor->room;
    OvlRoomNode *player_room = player->room;
    OvlRoomPortal *portal = actor_room->room_meta->portals_head;
    OvlRoomPortal *selected_portal = NULL;

    if ((actor_room == player_room) || (portal == NULL)) {
        GuardAI_SetState(actor, wait_state);
    }

    ai->door_target = NULL;
    while (portal != NULL) {
        OvlRoomNode *target_room = portal->target_room;

        if (!has_excluded_room || ((target_room->col_bounds->room_id_flags & 0xFFFF0U) != excluded_room_tag)) {
            if (target_room == player_room) {
                if (((portal->portal_flags & 0x2000U) != 0) && ((GuardAI_HasRoomAlertActive(portal) & 0xFF) != 0)) {
                    OvlPortalProp *prop = portal->bounds_prop;
                    OvlPortalPropDef *prop_def = prop->prop_def;

                    if ((prop_def->min_y < actor->pos.y) && (actor->pos.y < prop_def->max_y) &&
                        (Math_Fabsf(prop->pos.y - actor->pos.y) < prop->radius)) {
                        selected_portal = portal;
                        break;
                    }
                }
            } else if (((portal->portal_flags & 0x2000U) != 0) && ((GuardAI_HasRoomAlertActive(portal) & 0xFF) != 0)) {
                OvlPortalProp *prop = portal->bounds_prop;
                OvlPortalPropDef *prop_def = prop->prop_def;

                if ((prop_def->min_y < actor->pos.y) && (actor->pos.y < prop_def->max_y) &&
                    (Math_Fabsf(prop->pos.y - actor->pos.y) < prop->radius)) {
                    OvlRoomPortal *sub_portal = target_room->room_meta->portals_head;

                    while (sub_portal != NULL) {
                        if ((sub_portal->target_room == player_room) && ((sub_portal->portal_flags & 0x2000U) != 0) &&
                            ((GuardAI_HasRoomAlertActive(sub_portal) & 0xFF) != 0)) {
                            OvlPortalProp *sub_prop = sub_portal->bounds_prop;
                            OvlPortalPropDef *sub_def = sub_prop->prop_def;

                            if ((sub_def->min_y < actor->pos.y) && (actor->pos.y < sub_def->max_y) &&
                                (Math_Fabsf(sub_prop->pos.y - actor->pos.y) < sub_prop->radius)) {
                                selected_portal = portal;
                            }
                        }
                        sub_portal = sub_portal->next;
                    }
                }
            }
        }
        portal = portal->next;
    }

    if (selected_portal != NULL) {
        OvlPortalProp *prop = selected_portal->bounds_prop;

        ai->waypoint_pos = prop->pos;
        ai->dest_pos.x = ai->waypoint_pos.x + (selected_portal->normal.x * 1.1f);
        ai->dest_pos.y = ai->waypoint_pos.y + (selected_portal->normal.y * 1.1f);
        ai->dest_pos.z = ai->waypoint_pos.z + (selected_portal->normal.z * 1.1f);
        ai->waypoint_pos.x -= selected_portal->normal.x * 1.375f;
        ai->waypoint_pos.y -= selected_portal->normal.y * 1.375f;
        ai->waypoint_pos.z -= selected_portal->normal.z * 1.375f;

        if ((GuardAI_SteerAlongPath(actor, &ai->dest_pos.x, door_pass_state, wait_state) & 0xFF) == 0) {
            ai->door_target = selected_portal->door_actor;
            ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
            GuardAI_SetState(actor, door_pass_state);
        }
    }
}

void OvlMission_HandlePortalDoorInteract(OvlActor *actor, OvlGuardAi *ai, u16 idle_anim, s16 clear_state) {
    OvlActor *door;

    GuardAI_TurnTowardPoint(actor, &ai->waypoint_pos, 0.2f);
    door = ai->door_target;
    if ((door != NULL) && (door->main_state != OVL_STATE_STAND_READY)) {
        actor->alert_type = 1;
        ai->anim_substate = 0;
        Anim_StartActorClip(actor, (s16)idle_anim);
        if (door->room == actor->room) {
            door->spawn_flags |= 8U;
        } else {
            door->spawn_flags &= ~8U;
        }
        door->spawn_flags |= 0x100800U;
    } else {
        f32 dist = Vec3_DistanceXZApprox(&actor->pos, &ai->waypoint_pos);

        ai->waypoint_dist = dist;
        ai->door_approach_dist = dist;
        GuardAI_SetState(actor, clear_state);
    }
}

static void OvlMission_AdvancePatrolWaypoint(OvlActor *actor, OvlGuardAi *ai, s32 aim_flags) {
    OvlPatrolPoint *path = ai->patrol_path;

    if (path != NULL) {
        if (ai->waypoint_dist > 0.0f) {
            GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, aim_flags);
        } else {
            ai->waypoint_index++;
            if (ai->waypoint_index > ai->waypoint_count) {
                ai->patrol_path = NULL;
                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                ai->wait_timer = 0;
                Anim_StartActorClip(actor, 0x1EF);
                GuardAI_SetState(actor, OVL_STATE_VAULT_WORK);
            } else {
                ai->waypoint_pos = path[ai->waypoint_index].pos;
                ai->waypoint_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->waypoint_pos);
                GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, aim_flags);
            }
        }
    }
}

void Ovl02_Mission_CompleteObjectiveList(s32 *obj_ids, u32 count) {
    u32 i;

    for (i = 0; i < count; i++) {
        void *room_root = OvlMission_GetStageRoomRootPtr();

        OvlMission_DestroyGuardsInRoom(WorldRoom_FindByPortalId(obj_ids[i], 0xB, room_root));
    }
}

void Ovl02_Mission_CompletePrimaryObjective(void) {
    Ovl02_Mission_CompleteObjectiveList(&gOvl02_CompletePrimaryObjective_Block, 1U);
}

void Ovl02_Mission_TickStage(void) {
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 room_tag = player->room->col_bounds->room_id_flags & 0xFFFF0U;

    if ((gOvl02_TickStage_Flag_1 != 0) && (gOvl02_TickStage_Flag_3 == 0)) {
        gOvl02_TickStage_Flag_3 = 1;
        MissionState_CompleteObjective(2);
    }
    if (room_tag == 0x3D0U) {
        gOvl02_TickStage_State = 1;
    }
    if (gOvl02_TickStage_Buffer_6[0] != 0) {
        MissionState_CompleteObjective(0xB);
        GameMode_Set(8);
    }
    if ((room_tag == 0x3D0U) && (gOvl02_TickStage_Buffer_5[0] != 0)) {
        gOvl02_TickStage_Buffer_3[0] = 1;
    }
    if ((gOvl02_TickStage_Flag_2 == 0) && (gOvl02_TickStage_Buffer_6[0] == 0) && (gOvl02_TickStage_Buffer_2[0] != 0)) {
        gOvl02_TickStage_Buffer_4[0] = 1;
        Music_StopCurrentTrack();
        Projectile_DetonateAllRemote();
        MissionState_CompleteObjective(1);
        OvlMission_PlayOutro(6);
        gOvl02_TickStage_Flag_2 = 1;
    }
    if (gOvl02_TickStage_Buffer_1[0] != 0) {
        OvlMission_PlayIntroFromMenu(5);
    }
}

s32 Ovl02_Mission_UpdateHostageA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_RUN_TO_ALARM:
        case OVL_STATE_PRESS_ALARM:
            if (player != NULL) {
                s32 player_triggered = 0;

                if (gOvl02_TickStage_Buffer_6[0] != 0) {
                    player_triggered = 1;
                } else if (((GuardAI_IsWithinCylinderRange(actor, &player->pos, 10.0f) & 0xFF) != 0) &&
                           ((u32)(player->rig->weapon_id - 1) < 0x20U)) {
                    player_triggered = 1;
                }
                if (player_triggered != 0) {
                    ai->behavior_mode = 0;
                    ai->ai_flags = (ai->ai_flags & 0xFE1FFFFFU) | 0x200000U;
                    actor->state_flags = (actor->state_flags & 0xFFFA19FFU) | 0x20600U;
                    GuardAI_EmitSightAlert(actor);
                    if (actor->rig->weapon_slot == 0) {
                        Anim_SetActorAnimProfile(actor, 9);
                    }
                    ai->behavior_mode = 0;
                    if (gOvl02_TickStage_Buffer_6[0] == 0) {
                        Projectile_DetonateAllRemote();
                    }
                    gOvl02_TickStage_Buffer_6[0] = 1;
                }
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            if (gOvl02_TickStage_Buffer_6[0] == 0) {
                Projectile_DetonateAllRemote();
            }
            MissionState_CompleteObjective(0x10);
            gOvl02_TickStage_Buffer_6[0] = 1;
            break;
        default:
            break;
    }
    return 0;
}

void Ovl02_Mission_CheckGuardAlert(void *actor_ptr, void *sensor_ptr, s32 flags) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (((actor->spawn_flags & 0x10000000U) == 0) && (player != NULL)) {
        OvlGuardAi *ai = actor->ai;

        if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
            ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
            if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                if (gOvl02_TickStage_Buffer_6[0] == 0) {
                    Hud_ShowObjectiveStatus(actor, sensor_ptr, (s8)flags);
                    Anim_StartActorClip(actor, 0x342);
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
            }
        } else {
            ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
        }
    }
}

s32 Ovl02_Mission_HandleScientistDialogA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if ((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_STAND_READY)) {
        u32 *prompt = (TwineRandom_Range(2) == 0) ? &gOvl02_HandleScientistDialogA_Block_1 : &gOvl02_HandleScientistDialogA_Block_2;

        Ovl02_Mission_CheckGuardAlert(actor, prompt, 1);
    }
    return Ovl02_Mission_UpdateHostageA(actor);
}

s32 Ovl02_Mission_HandleScientistDialogB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if ((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_STAND_READY)) {
        u32 *prompt = (TwineRandom_Range(2) == 0) ? &gOvl02_HandleScientistDialogB_Block_1 : &gOvl02_HandleScientistDialogB_Block_2;

        Ovl02_Mission_CheckGuardAlert(actor, prompt, 1);
    }
    return Ovl02_Mission_UpdateHostageA(actor);
}

s32 Ovl02_Mission_UpdateHostageB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }

    if ((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_RUN_TO_ALARM) ||
        (actor->main_state == OVL_STATE_PRESS_ALARM)) {
        OvlGuardAi *ai = actor->ai;

        if ((gOvl02_TickStage_Buffer_6[0] == 0) && (gOvl05_TickStage_Buffer_1[0] == 0) &&
            ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0)) {
            if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) == 0) {
                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
            } else if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateHostageB_HudObjectivePrompt, 1);
                Anim_StartActorClip(actor, 0x334);
                GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
            }
        }
    }
    return Ovl02_Mission_UpdateHostageA(actor);
}

s32 Ovl02_Mission_UpdateGuardA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_RUN_TO_ALARM:
        case OVL_STATE_PRESS_ALARM:
            if (gOvl02_TickStage_Buffer_6[0] == 0) {
                if (((GuardAI_IsWithinCylinderRange(actor, &player->pos, 10.0f) & 0xFF) != 0) &&
                    ((u32)(player->rig->weapon_id - 1) < 0x20U)) {
                    Projectile_DetonateAllRemote();
                    gOvl02_TickStage_Buffer_6[0] = 1;
                }
            }
            if (gOvl02_TickStage_Buffer_6[0] != 0) {
                if (((actor->spawn_flags & 0x3000U) != 0) &&
                    ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 15.0f) & 0xFF) != 0)) {
                    GuardAI_SetState(actor, OVL_STATE_ALERT_HOSTILE);
                }
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            if (gOvl02_TickStage_Buffer_6[0] == 0) {
                Projectile_DetonateAllRemote();
            }
            MissionState_CompleteObjective(0x10);
            gOvl02_TickStage_Buffer_6[0] = 1;
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl02_Mission_UpdateEscortTarget(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 steps_remaining = 1;
    u32 spawn_flags;
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
        ((ai->damage_source_flags & 0x1000U) != 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
    }

    if ((actor->kind == 1) && (actor->main_state != OVL_STATE_ALERT_HOSTILE)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            if (((GuardAI_IsWithinCylinderRange(actor, &player->pos, 10.0f) & 0xFF) != 0) &&
                ((u32)(player->rig->weapon_id - 1) < 0x20U)) {
                Projectile_DetonateAllRemote();
                gOvl02_TickStage_Buffer_6[0] = 1;
            }
        }
        if (gOvl02_TickStage_Buffer_6[0] != 0) {
            if (((actor->spawn_flags & 0x3000U) != 0) &&
                ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 15.0f) & 0xFF) != 0)) {
                GuardAI_SetState(actor, OVL_STATE_ALERT_HOSTILE);
            }
            return 0;
        }
    }

    do {
        steps_remaining--;
        switch ((OvlActorMainState)actor->main_state) {
            case OVL_STATE_PATROL_ROUTE:
            case OVL_STATE_DEAD_ALT_22:
            case OVL_STATE_CROUCH_IDLE:
            case OVL_STATE_DEAD_ALT_85:
                if (gOvl02_TickStage_Buffer_6[0] == 0) {
                    Projectile_DetonateAllRemote();
                }
                MissionState_CompleteObjective(0xD);
                gOvl02_TickStage_Buffer_6[0] = 1;
                GameMode_Set(8);
                break;
            case OVL_STATE_ESCORT_IDLE:
                Turret_TrackPlayer(actor);
                if (gOvl02_TickStage_Buffer_6[0] == 0) {
                    if (ai->dialog_stage == OVL_DIALOG_STAGE_ACTIVE) {
                        GuardAI_SetState(actor, OVL_STATE_ESCORT_WAIT);
                    }
                    if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                        ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                        if (((actor->spawn_flags & 0x800U) != 0) && (player->rig->weapon_id == 0x35U)) {
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateEscortTarget_HudObjectivePrompt_2, 1);
                            Anim_StartActorClip(actor, 0x343);
                            GuardAI_SetState(actor, OVL_STATE_ESCORT_STAND);
                            ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                        }
                        if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                            ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateEscortTarget_HudObjectivePrompt_1, 3);
                            Anim_StartActorClip(actor, 0x344);
                            GuardAI_SetState(actor, OVL_STATE_ESCORT_STAND);
                        }
                    }
                }
                break;
            case OVL_STATE_ESCORT_STAND:
                Turret_TrackPlayer(actor);
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x14D);
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_IDLE);
                }
                break;
            case OVL_STATE_ESCORT_SCRIPTED_HOLD:
                Turret_TrackPlayer(actor);
                if (gOvl02_UpdateEscortTarget_Flag == 0) {
                    switch ((OvlDialogStage)ai->dialog_stage) {
                        case OVL_DIALOG_STAGE_INIT:
                            ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                            Hud_ShowObjectiveStatus(NULL, &gOvl02_UpdateEscortTarget_HudObjectivePrompt_3, 3);
                            Anim_StartActorClip(actor, 0x347);
                            break;
                        case OVL_DIALOG_STAGE_SPOKEN:
                            if ((actor->spawn_flags & 0x10000000U) == 0) {
                                Anim_StartActorClip(actor, 0x14D);
                            }
                            if (gOvl04_TickStage_Buffer_1[0] != 0) {
                                Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateEscortTarget_HudObjectivePrompt_4, 2);
                                Anim_StartActorClip(actor, 0x347);
                                ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                            }
                            break;
                        case OVL_DIALOG_STAGE_ACTIVE:
                            if ((actor->spawn_flags & 0x10000000U) == 0) {
                                GuardAI_SetState(actor, OVL_STATE_ESCORT_TALK);
                            }
                            break;
                        default:
                            break;
                    }
                }
                break;
            case OVL_STATE_ESCORT_REACT:
                Turret_TrackPlayer(actor);
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x14D);
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_SCRIPTED_HOLD);
                }
                break;
            case OVL_STATE_ESCORT_RESUME:
                Turret_TrackPlayer(actor);
                Anim_StartActorClip(actor, 0x14D);
                /* fallthrough */
            case OVL_STATE_ESCORT_WAIT:
                if (((actor->room->col_bounds->room_id_flags & 0xFFFF0U) == 0xDD0U) && (gOvl10_TickStage_Ptr_1 == 1)) {
                    Anim_StartActorClip(actor, 0x14D);
                    ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_SCRIPTED_HOLD);
                } else if (actor->room != player->room) {
                    ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &player->pos);
                    if (ai->dest_dist > 3.5f) {
                        GuardAI_SetState(actor, OVL_STATE_ESCORT_SEARCH_PORTAL);
                    }
                } else if (((actor->room->col_bounds->room_id_flags & 0xFFFF0U) == 0xDC0U) && (gOvl10_TickStage_Ptr_1 == 0)) {
                    Ovl02_Mission_CompletePrimaryObjective();
                    Anim_StartActorClip(actor, 0x14D);
                    gOvl10_TickStage_Ptr_1 = 1;
                    Music_RestartCurrentTrack();
                    ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_SCRIPTED_HOLD);
                } else {
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_FOLLOW_A);
                }
                break;
            case OVL_STATE_ESCORT_CHECK_DONE:
                Anim_StartActorClip(actor, 0x14D);
                if ((Turret_TrackPlayer(actor) & 0xFF) != 0) {
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_FOLLOW_A);
                }
                break;
            case OVL_STATE_ESCORT_FOLLOW_A:
            case OVL_STATE_ESCORT_FOLLOW_B: {
                Vec3f player_pos = player->pos;
                Vec3f delta;
                f32 dist;

                if (actor->room != player->room) {
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_WAIT);
                }
                delta.x = player_pos.x - actor->pos.x;
                delta.y = player_pos.y - actor->pos.y;
                delta.z = player_pos.z - actor->pos.z;
                if (delta.y > 0.5f) {
                    Turret_TrackPlayer(actor);
                    Anim_StartActorClip(actor, 0x14D);
                } else {
                    Vec3_Normalize(&delta, &delta);
                    Vec3_Sub(&player_pos, &delta, &ai->dest_pos);
                    dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                    ai->dest_dist = dist;
                    switch ((OvlActorMainState)actor->main_state) {
                        case OVL_STATE_ESCORT_FOLLOW_A:
                            if (dist > 1.0f) {
                                GuardAI_SetState(actor, OVL_STATE_ESCORT_FOLLOW_B);
                            } else {
                                Turret_TrackPlayer(actor);
                                Anim_StartActorClip(actor, 0x14D);
                            }
                            break;
                        case OVL_STATE_ESCORT_FOLLOW_B:
                            if (dist > 0.5f) {
                                if ((GuardAI_SteerAlongPath(actor, &ai->dest_pos.x, OVL_STATE_ESCORT_APPROACH_PORTAL, OVL_STATE_ESCORT_CHECK_DONE) & 0xFF) == 0) {
                                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, 0);
                                }
                            } else {
                                GuardAI_SetState(actor, OVL_STATE_ESCORT_FOLLOW_A);
                                Anim_StartActorClip(actor, 0x14D);
                            }
                            break;
                        default:
                            break;
                    }
                }
                break;
            }
            case OVL_STATE_ESCORT_SEARCH_PORTAL:
                OvlMission_SteerThroughDoorPortal(actor, player, 0, 0U, OVL_STATE_ESCORT_DOOR_PASS, OVL_STATE_ESCORT_WAIT);
                break;
            case OVL_STATE_ESCORT_APPROACH_PORTAL:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, 0);
                } else {
                    Anim_StartActorClip(actor, 0x14D);
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_WAIT);
                }
                break;
            case OVL_STATE_ESCORT_DOOR_PASS:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, 0);
                } else {
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_DOOR_OPEN);
                }
                break;
            case OVL_STATE_ESCORT_DOOR_OPEN:
                OvlMission_HandlePortalDoorInteract(actor, ai, 0x14D, OVL_STATE_ESCORT_DOOR_CLEAR);
                break;
            case OVL_STATE_ESCORT_DOOR_CLEAR: {
                OvlActor *door = ai->door_target;

                if ((door != NULL) && (door->main_state != OVL_STATE_STAND_READY)) {
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_DOOR_OPEN);
                } else if (ai->waypoint_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, 0);
                } else {
                    steps_remaining = 3;
                    GuardAI_SetState(actor, OVL_STATE_ESCORT_WAIT);
                }
                break;
            }
            case OVL_STATE_ESCORT_PATH_DONE:
                if ((actor->spawn_flags & 0x01000000U) != 0) {
                    Turret_TrackPlayer(actor);
                    Anim_StartActorClip(actor, 0x14D);
                } else {
                    OvlPatrolPoint *path = ai->patrol_path;

                    if (path != NULL) {
                        if (ai->waypoint_dist > 0.0f) {
                            GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, 6);
                        } else {
                            ai->waypoint_index++;
                            if (ai->waypoint_index > ai->waypoint_count) {
                                ai->patrol_path = NULL;
                                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                                GuardAI_SetState(actor, OVL_STATE_ESCORT_PATH_DONE + 1);
                            } else {
                                ai->waypoint_pos = path[ai->waypoint_index].pos;
                                ai->waypoint_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->waypoint_pos);
                                GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, 6);
                            }
                        }
                    }
                }
                break;
            case OVL_STATE_ESCORT_TALK:
                Turret_TrackPlayer(actor);
                Anim_StartActorClip(actor, 0x14D);
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                    switch ((OvlDialogStage)ai->dialog_stage) {
                        case OVL_DIALOG_STAGE_INIT:
                            ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateEscortTarget_HudObjectivePrompt_4, 2);
                            Anim_StartActorClip(actor, 0x346);
                            break;
                        case OVL_DIALOG_STAGE_SPOKEN:
                            if ((actor->spawn_flags & 0x10000000U) == 0) {
                                Anim_StartActorClip(actor, 0x14D);
                            }
                            break;
                        default:
                            break;
                    }
                }
                break;
            default:
                break;
        }
    } while (steps_remaining > 0);

    return 0;
}

s32 Ovl02_Mission_UpdateSecurityChief(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags = actor->spawn_flags;
    s32 yaw_out;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }
    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
            if (gOvl02_TickStage_Buffer_6[0] == 0) {
                Projectile_DetonateAllRemote();
            }
            MissionState_CompleteObjective(0x10);
            gOvl02_TickStage_Buffer_6[0] = 1;
            break;
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_RUN_TO_ALARM:
        case OVL_STATE_PRESS_ALARM: {
            OvlGuardAi *ai = actor->ai;

            if ((gOvl02_TickStage_Buffer_6[0] == 0) &&
                ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0)) {
                if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) == 0) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                } else if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                    switch ((OvlDialogVariant)TwineRandom_Range(2)) {
                        case OVL_DIALOG_VARIANT_A:
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateSecurityChief_HudObjectivePrompt_1, 2);
                            break;
                        case OVL_DIALOG_VARIANT_B:
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateSecurityChief_HudObjectivePrompt_2, 2);
                            break;
                        default:
                            break;
                    }
                    Anim_StartActorClip(actor, 0x334);
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
            }
            break;
        }
        default:
            break;
    }
    return Ovl02_Mission_UpdateGuardA(actor);
}

s32 Ovl02_Mission_UpdateGuardB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }

    if ((actor->main_state == OVL_STATE_STAND_WATCH) || (actor->main_state == OVL_STATE_RUN_TO_ALARM) ||
        (actor->main_state == OVL_STATE_PRESS_ALARM)) {
        OvlGuardAi *ai = actor->ai;

        if ((gOvl02_TickStage_Buffer_6[0] == 0) &&
            ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0)) {
            if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) == 0) {
                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
            } else if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                switch ((OvlDialogVariant)TwineRandom_Range(2)) {
                    case OVL_DIALOG_VARIANT_A:
                        Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateGuardB_HudObjectivePrompt_1, 1);
                        break;
                    case OVL_DIALOG_VARIANT_B:
                        Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateGuardB_HudObjectivePrompt_2, 1);
                        break;
                    default:
                        break;
                }
                Anim_StartActorClip(actor, 0x334);
                GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
            }
        }
    }
    return Ovl02_Mission_UpdateHostageA(actor);
}

s32 Ovl02_Mission_UpdateAlarmGuard(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;
    s32 yaw_out;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        if (gOvl02_TickStage_Buffer_6[0] == 0) {
            Projectile_DetonateAllRemote();
        }
        gOvl02_TickStage_Buffer_6[0] = 1;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
            if (gOvl02_TickStage_Buffer_6[0] == 0) {
                Projectile_DetonateAllRemote();
            }
            MissionState_CompleteObjective(0x10);
            gOvl02_TickStage_Buffer_6[0] = 1;
            break;
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_STAND_READY:
        case OVL_STATE_RUN_TO_ALARM:
        case OVL_STATE_PRESS_ALARM: {
            OvlGuardAi *ai = actor->ai;

            Turret_TrackPlayer(actor);
            if ((gOvl02_TickStage_Buffer_6[0] == 0) &&
                ((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0)) {
                if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0) {
                    if (ai->dialog_stage != OVL_DIALOG_STAGE_COMPLETE) {
                        if (((actor->spawn_flags & 0x800U) != 0) && (player->rig->weapon_id == 0x35U)) {
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateAlarmGuard_HudObjectivePrompt_3, 1);
                            Anim_StartActorClip(actor, 0x331);
                            GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                            gOvl05_TickStage_Buffer_1[0] = 1;
                            ai->dialog_stage = OVL_DIALOG_STAGE_COMPLETE;
                        }
                    }
                    switch ((OvlDialogStage)ai->dialog_stage) {
                        case OVL_DIALOG_STAGE_INIT:
                            ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateAlarmGuard_HudObjectivePrompt_1, 3);
                            Anim_StartActorClip(actor, 0x333);
                            GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                            break;
                        case OVL_DIALOG_STAGE_SPOKEN:
                            ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                            break;
                        case OVL_DIALOG_STAGE_COOLDOWN:
                            Hud_ShowObjectiveStatus(actor, &gOvl02_UpdateAlarmGuard_HudObjectivePrompt_2, 1);
                            Anim_StartActorClip(actor, 0x336);
                            GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                            ai->dialog_stage = OVL_DIALOG_STAGE_ACTIVE;
                            break;
                        case OVL_DIALOG_STAGE_ACTIVE:
                        case OVL_DIALOG_STAGE_COMPLETE:
                        default:
                            break;
                    }
                } else if (ai->dialog_stage == OVL_DIALOG_STAGE_ACTIVE) {
                    ai->dialog_stage = OVL_DIALOG_STAGE_COOLDOWN;
                }
            }
            break;
        }
        default:
            break;
    }
    return Ovl02_Mission_UpdateHostageA(actor);
}

s32 Ovl02_Mission_UpdateVaultSwitch(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags = actor->spawn_flags;
    OvlGuardAi *ai = actor->ai;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
        ((ai->damage_source_flags & 0x1000U) != 0)) {
        MissionState_CompleteObjective(0xD);
        GameMode_Set(8);
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_VAULT_INIT:
            if (gOvl02_UpdateVaultSwitch_Flag == 0) {
                u8 difficulty = gOvl_Difficulty[0];

                gOvl02_UpdateVaultSwitch_Flag = 1;
                if ((difficulty != 0) && (difficulty < 3U)) {
                    MissionState_CompleteObjective(0x19);
                }
                MissionState_CompleteObjective(0x16);
            }
            Anim_StartActorClip(actor, 0x2D9);
            if (gOvl02_TickStage_Buffer_3[0] != 0) {
                GuardAI_SetState(actor, OVL_STATE_VAULT_WALK);
            }
            break;
        case OVL_STATE_VAULT_WALK:
            OvlMission_AdvancePatrolWaypoint(actor, ai, 0);
            break;
        case OVL_STATE_VAULT_WORK:
            ai->wait_timer++;
            if ((s16)ai->wait_timer >= 0x259) {
                gOvl02_TickStage_Buffer_3[0] = 0;
                gOvl05_TickStage_Buffer_2[0] = 1;
                GuardAI_SetState(actor, OVL_STATE_VAULT_GUARD);
            }
            if ((actor->rig->render_flags & 0x10U) != 0) {
                Anim_StartActorClip(actor, 0x1F0);
            }
            break;
        case OVL_STATE_VAULT_GUARD:
            if ((player != NULL) && (player->room != actor->room)) {
                GuardAI_SetState(actor, OVL_STATE_VAULT_WAIT_PLAYER);
            }
            Anim_StartActorClip(actor, 0x2D9);
            break;
        case OVL_STATE_VAULT_WAIT_PLAYER:
            Anim_StartActorClip(actor, 0x2D9);
            if ((player != NULL) && (player->room == actor->room)) {
                ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                Anim_StartActorClip(actor, 0x1EF);
                GuardAI_SetState(actor, OVL_STATE_VAULT_WORK);
            }
            break;
        default:
            MissionState_CompleteObjective(0xD);
            GameMode_Set(8);
            break;
    }

    if (gOvl02_CheckSafeDoor_Buffer[0] != 0) {
        actor->spawn_flags |= 1U;
    }
    return 0;
}

s32 Ovl02_Mission_CheckBriefcaseTrigger(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlRoomNode *room = actor->room;

    gOvl02_TickStage_Buffer_4[0] = 0;
    if ((gOvl02_CheckBriefcaseTrigger_Ptr == 0) && (room != NULL) && ((room->col_bounds->room_id_flags & 0xFFFF0U) == 0x40U)) {
        gOvl02_TickStage_Buffer_3[0] = 1;
        gOvl02_CheckBriefcaseTrigger_Ptr = 1;
    }
    return 0;
}

s32 Ovl02_Mission_CheckSafeDoor(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_SAFE_WAIT_INTERACT:
            if ((player != NULL) && ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 5.0f) & 0xFF) != 0)) {
                Hud_ShowObjectiveStatus(actor, &gOvl02_CheckSafeDoor_HudObjectivePrompt, 2);
                Anim_StartActorClip(actor, 0x312);
                GuardAI_SetState(actor, OVL_STATE_SAFE_OPENING);
            }
            break;
        case OVL_STATE_SAFE_OPENING:
            if ((actor->spawn_flags & 0x10000000U) == 0) {
                gOvl02_CheckSafeDoor_State = 0;
                GuardAI_SetState(actor, OVL_STATE_SAFE_WAIT_FLAG);
            }
            break;
        case OVL_STATE_SAFE_WAIT_FLAG:
            if (gOvl02_CheckSafeDoor_Buffer[0] != 0) {
                Ovl02_Mission_SpawnTimerController();
                GuardAI_SetState(actor, OVL_STATE_SAFE_TIMER_ACTIVE);
            }
            break;
        default:
            break;
    }
    return 0;
}

void *Ovl02_Mission_SpawnTimerController(void) {
    OvlActor *timer_actor = OvlMission_AllocActor(0x34, NULL, NULL);

    if (timer_actor != NULL) {
        OvlBombTimerState *timer_state = timer_actor->ai;
        OvlTimerHudElem *hud_elem;

        timer_state->ticks_remaining = 0xD2;
        timer_actor->main_state = OVL_STATE_IDLE;
        timer_actor->kind = 0x63;
        hud_elem = OverlayPool_PopFreeNode();
        timer_state->hud_elem = hud_elem;
        if (hud_elem != NULL) {
            hud_elem->text_ptr = timer_state->text_buf;
            hud_elem->pos_x = 0x104;
            hud_elem->pos_y = 0xA0;
            hud_elem->scale_flags = 0x800;
            hud_elem->text_len = 0;
            hud_elem->color_rgba = 0xFF0000FFU;
            hud_elem->flags_14 = 0;
            hud_elem->layer_flags = (hud_elem->layer_flags & ~0xFCU) | 0x10U;
            ListNode_InsertBefore(hud_elem, OvlMission_GetTimerQueueHead());
        }
    }
    return timer_actor;
}

void Ovl02_Mission_FormatCountdownText(void *timer_actor_ptr) {
    OvlActor *timer_actor = timer_actor_ptr;
    OvlBombTimerState *timer_state = timer_actor->ai;
    OvlTimerHudElem *hud_elem = timer_state->hud_elem;
    s32 minutes = timer_state->ticks_remaining / 1800;
    s32 sub_sec = timer_state->ticks_remaining % 30;
    u32 seconds = (u32)(timer_state->ticks_remaining % 1800) / 30U;
    const char *fmt = OvlMission_GetCountdownFormat(seconds < 10U);

    if (timer_actor->main_state == OVL_STATE_IDLE) {
        hud_elem->color_rgba = 0xFF0000FFU;
        sprintf(timer_state->text_buf, fmt, minutes, seconds);
    } else if (timer_actor->main_state == OVL_STATE_STAND_WATCH) {
        if ((hud_elem->color_rgba & 0xFFU) != 0) {
            hud_elem->color_rgba--;
        }
    }

    if ((minutes == 0) && (sub_sec == 0)) {
        OvlMission_PlaySfxAtPos(0xE9, &timer_actor->pos);
    }
    hud_elem->text_len = (u16)strlen(timer_state->text_buf);
}

void Ovl02_Mission_TickBombTimer(void *timer_actor_ptr) {
    OvlActor *timer_actor = timer_actor_ptr;
    OvlBombTimerState *timer_state = timer_actor->ai;

    if (timer_actor->main_state == OVL_STATE_IDLE) {
        Ovl02_Mission_FormatCountdownText(timer_actor);
        timer_state->ticks_remaining--;
        if (timer_state->ticks_remaining < 0) {
            TwineListNode_UnlinkAndNotify(timer_state->hud_elem);
            gOvl02_TickStage_Buffer_5[0] = 1;
            gOvl02_TickStage_Buffer_3[0] = 0;
            timer_actor->spawn_flags |= 1U;
        }
    }
}

s32 Ovl02_Mission_TriggerBombDetonation(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if ((actor->main_state >= OVL_STATE_FLINCH_REACT) && (actor->main_state < 0x1E) && (gOvl02_TriggerBombDetonation_Ptr == 0)) {
        OvlMission_SpawnPickupAtPos(&actor->pos, 0, 0x127, 1, 0x1D, 5, 0x64, 0x64, 0x64);
        gOvl02_TriggerBombDetonation_Ptr = 1;
    }
    return 0;
}

s32 Ovl02_Mission_UpdateKeycardDoor(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x04000162U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        OvlGuardAi *ai = actor->ai;

        if ((ai->damage_source_flags & 0x1000U) != 0) {
            MissionState_CompleteObjective(0x10);
            ai->alert_counter = 0;
        }
    }
    return 0;
}
