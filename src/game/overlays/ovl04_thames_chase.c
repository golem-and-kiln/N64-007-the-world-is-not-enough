/* Modular unit overlays/ovl04_thames_chase: Ovl04_Mission_UpdateAllyAi, Ovl04_Mission_TickStage, Ovl04_Mission_UpdateSecondaryVip and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl04_Mission_UpdateAllyAi(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 steps_remaining = 1;
    s32 aim_flags;
    u16 idle_anim;

    if (actor->main_state == OVL_STATE_SUPPRESS_TICK) {
        return 0;
    }

    if ((actor->spawn_flags & 4U) != 0) {
        ai->damage_cooldown = (s16)(TwineRandom_Range(0x1E) + 0x1E);
    }
    if (ai->damage_cooldown > 0) {
        aim_flags = 5;
        idle_anim = 0x2D9;
        ai->damage_cooldown--;
    } else {
        aim_flags = 0;
        idle_anim = 0x14D;
    }

    do {
        steps_remaining--;
        switch ((OvlActorMainState)actor->main_state) {
            case OVL_STATE_PATROL_ROUTE:
            case OVL_STATE_DEAD_ALT_22:
            case OVL_STATE_CROUCH_IDLE:
            case OVL_STATE_DEAD_ALT_85:
                gOvl04_UpdateAllyAi_State = 0;
                OvlMission_DetonateByOwner(actor);
                MissionState_CompleteObjective(0xD);
                MissionState_CompleteObjective(0x10);
                break;
            case OVL_STATE_ALLY_IDLE:
                actor->state_flags |= 0x400000U;
                Turret_TrackPlayer(actor);
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x302);
                }
                if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0) {
                    if (gOvl02_TickStage_Buffer_3[0] != 0) {
                        Anim_StartActorClip(actor, 0x301);
                        Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateAllyAi_HudObjectivePrompt_1, 5);
                        ai->ai_flags |= 0x40000000U;
                        ai->target_actor = player;
                        actor->state_flags &= 0xFFBFFFFFU;
                        GuardAI_SetState(actor, OVL_STATE_ALLY_GREET);
                    } else if (gOvl04_UpdateAllyAi_Flag_2 == 0) {
                        gOvl04_UpdateAllyAi_Flag_2 = 1;
                        Anim_StartActorClip(actor, 0x301);
                        if (gOvl04_TickStage_Buffer_6[0] != 0) {
                            Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateAllyAi_HudObjectivePrompt_2, 2);
                        } else {
                            Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateAllyAi_HudObjectivePrompt_3, 3);
                        }
                    }
                }
                break;
            case OVL_STATE_ALLY_GREET:
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x302);
                }
                Turret_TrackPlayer(actor);
                GuardAI_SetState(actor, OVL_STATE_ALLY_WAIT);
                break;
            case OVL_STATE_ALLY_WAIT: {
                OvlActor *room_actor;

                Anim_StartActorClip(actor, (s16)idle_anim);
                Turret_TrackPlayer(actor);
                if (gOvl04_UpdateAllyAi_Flag_1 != 0) {
                    room_actor = actor->room->actors_head;
                    while (room_actor != NULL) {
                        if ((room_actor->kind == 1) && (room_actor->rig->model_clip_id == 0x2AC)) {
                            ai->target_actor = room_actor;
                            GuardAI_SetState(actor, OVL_STATE_ALLY_ESCORT_TARGET);
                            return 0;
                        }
                        room_actor = room_actor->next;
                    }
                }
                if (actor->room == player->room) {
                    GuardAI_SetState(actor, OVL_STATE_ALLY_FOLLOW_A);
                } else {
                    ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &player->pos);
                    if (ai->dest_dist > 3.5f) {
                        GuardAI_SetState(actor, OVL_STATE_ALLY_SEARCH_PORTAL);
                    }
                }
                break;
            }
            case OVL_STATE_ALLY_ESCORT_TARGET: {
                OvlActor *target = ai->target_actor;
                Vec3f target_pos = target->pos;
                Vec3f delta;
                f32 dist;

                delta.x = target_pos.x - actor->pos.x;
                delta.y = target_pos.y - actor->pos.y;
                delta.z = target_pos.z - actor->pos.z;
                Vec3_Normalize(&delta, &delta);
                Vec3_Sub(&target_pos, &delta, &ai->dest_pos);
                dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                ai->dest_dist = dist;
                if (dist > 0.25f) {
                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Anim_StartClipWithQueue(actor, 0x4D, 0x2E0);
                    MissionState_CompleteObjective(6);
                    GuardAI_SetState(actor, OVL_STATE_ALLY_REACHED_TARGET);
                }
                break;
            }
            case OVL_STATE_ALLY_FOLLOW_A:
            case OVL_STATE_ALLY_FOLLOW_B: {
                Vec3f player_pos = player->pos;
                Vec3f delta;
                f32 dist;

                if (actor->room != player->room) {
                    GuardAI_SetState(actor, OVL_STATE_ALLY_WAIT);
                }
                delta.x = player_pos.x - actor->pos.x;
                delta.y = player_pos.y - actor->pos.y;
                delta.z = player_pos.z - actor->pos.z;
                Vec3_Normalize(&delta, &delta);
                Vec3_Sub(&player_pos, &delta, &ai->dest_pos);
                dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                ai->dest_dist = dist;
                switch ((OvlActorMainState)actor->main_state) {
                    case OVL_STATE_ALLY_FOLLOW_A:
                        if (dist > 1.0f) {
                            GuardAI_SetState(actor, OVL_STATE_ALLY_FOLLOW_B);
                        } else {
                            Turret_TrackPlayer(actor);
                            Anim_StartActorClip(actor, (s16)idle_anim);
                        }
                        break;
                    case OVL_STATE_ALLY_FOLLOW_B:
                        if (dist > 0.5f) {
                            if ((GuardAI_SteerAlongPath(actor, &ai->dest_pos.x, OVL_STATE_ALLY_APPROACH_PORTAL, OVL_STATE_ALLY_WAIT) & 0xFF) == 0) {
                                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                                GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                            }
                        } else {
                            GuardAI_SetState(actor, OVL_STATE_ALLY_FOLLOW_A);
                            Anim_StartActorClip(actor, (s16)idle_anim);
                        }
                        break;
                    default:
                        break;
                }
                break;
            }
            case OVL_STATE_ALLY_SEARCH_PORTAL:
                OvlMission_SteerThroughDoorPortal(actor, player, 0, 0U, OVL_STATE_ALLY_DOOR_PASS, OVL_STATE_ALLY_WAIT);
                break;
            case OVL_STATE_ALLY_APPROACH_PORTAL:
                if (ai->dest_dist > 0.0f) {
                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Anim_StartActorClip(actor, (s16)idle_anim);
                    GuardAI_SetState(actor, OVL_STATE_ALLY_WAIT);
                }
                break;
            case OVL_STATE_ALLY_DOOR_PASS:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    GuardAI_SetState(actor, OVL_STATE_ALLY_DOOR_OPEN);
                }
                break;
            case OVL_STATE_ALLY_DOOR_OPEN:
                OvlMission_HandlePortalDoorInteract(actor, ai, idle_anim, OVL_STATE_ALLY_DOOR_CLEAR);
                break;
            case OVL_STATE_ALLY_DOOR_CLEAR: {
                OvlActor *door = ai->door_target;

                if ((door != NULL) && (door->main_state != OVL_STATE_STAND_READY)) {
                    GuardAI_SetState(actor, OVL_STATE_ALLY_DOOR_OPEN);
                } else if (ai->waypoint_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, aim_flags);
                } else {
                    steps_remaining = 3;
                    GuardAI_SetState(actor, OVL_STATE_ALLY_WAIT);
                }
                break;
            }
            default:
                break;
        }
    } while (steps_remaining > 0);

    return 0;
}

void Ovl04_Mission_TickStage(void) {
    OvlActor *player = OvlMission_GetPlayerActor();

    if (player != NULL) {
        if ((player->room->col_bounds->room_id_flags & 0xFFFF0U) != 0x5A0U) {
            gOvl04_TickStage_Flag_6 = 1;
        }
        gOvl04_TickStage_Counter_2++;
        if ((gOvl04_TickStage_Flag_6 == 0) && (gOvl04_TickStage_Flag_7 == 0) && (gOvl04_TickStage_Counter_2 == 0xE10U)) {
            u32 *prompt = (gOvl04_TickStage_Flag_1 != 0) ? &gOvl04_TickStage_Block_3 : &gOvl04_TickStage_Block_4;

            Hud_ShowObjectiveStatus(NULL, prompt, 1);
            gOvl04_TickStage_Flag_7 = 1;
        }
        if ((gOvl04_TickStage_Flag_7 == 1) && (gOvl04_TickStage_Counter_2 == 0xF3CU)) {
            GameMode_Set(2);
        }
    }

    if (gOvl04_TickStage_Buffer_1[0] != 0) {
        MissionState_NotifyObjectiveHud(1);
        MissionState_CompleteObjective(1);
    }
    if (gOvl02_TickStage_Buffer_2[0] != 0) {
        MissionState_CompleteObjective(2);
    }
    if ((gOvl04_TickStage_Buffer_6[0] != 0) || (gOvl04_TickStage_Buffer_5[0] == 0)) {
        s32 obj2 = MissionState_GetObjectiveState(2, 0);

        if ((obj2 == 1) && (MissionState_GetObjectiveState(5, 0) == obj2)) {
            gOvl04_TickStage_Flag_2 = 1;
        }
    }
    if ((gOvl04_TickStage_Flag_2 != 0) && (gOvl04_TickStage_Flag_3 == 0) && (gGame_MainLoopTick_Buffer_5[0] != 0)) {
        gOvl04_TickStage_Counter_2++;
        if (gOvl04_TickStage_Counter_2 >= 0x79U) {
            u32 *prompt = (gOvl04_TickStage_Flag_1 != 0) ? &gOvl04_TickStage_Block_3 : &gOvl04_TickStage_Block_4;

            gOvl04_TickStage_Flag_3 = 1;
            gOvl04_TickStage_Buffer_2[0] = 1;
            Hud_ShowObjectiveStatus(NULL, prompt, 1);
        }
    }
    if ((player != NULL) && ((player->room->col_bounds->room_id_flags & 0xFFFF0U) == 0x600U)) {
        s32 any_failed = 0;
        s16 obj_id;

        for (obj_id = 1; obj_id <= 9; obj_id++) {
            if (MissionState_GetObjectiveState(obj_id, 0) == 2) {
                any_failed = 1;
            }
        }
        if (any_failed != 0) {
            GameMode_Set(0xA);
        } else {
            OvlMission_PlayIntroFromMenu(0xF);
        }
    }
    if ((gOvl_Difficulty[0] != 0) && (gOvl_Difficulty[0] < 3U) && (gOvl02_TickStage_Buffer_5[0] != 0) &&
        (gOvl04_TickStage_Flag_4 == 0)) {
        gOvl04_TickStage_Flag_4 = 1;
        gOvl04_TickStage_Counter_1 = 0xE10;
        if (gOvl04_TickStage_Flag_1 != 0) {
            u32 *prompt = (gOvl04_TickStage_Buffer_4[0] != 0) ? &gOvl04_TickStage_Block_1 : &gOvl04_TickStage_Block_2;

            Hud_ShowObjectiveStatus(NULL, prompt, 1);
        }
    }
    if ((gOvl04_TickStage_Buffer_3[0] != 0) && (gOvl04_TickStage_Flag_5 == 0)) {
        gOvl04_TickStage_Flag_5 = 1;
        MissionState_CompleteObjective(5);
    }
}

s32 Ovl04_Mission_UpdateSecondaryVip(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 steps_remaining = 1;
    s32 aim_flags;
    u16 idle_anim;

    if (actor->main_state == OVL_STATE_SUPPRESS_TICK) {
        return 0;
    }

    if ((actor->spawn_flags & 4U) != 0) {
        ai->damage_cooldown = (s16)(TwineRandom_Range(0x1E) + 0x1E);
    }
    if (ai->damage_cooldown > 0) {
        idle_anim = 0x2D9;
        aim_flags = 5;
        ai->damage_cooldown--;
    } else {
        idle_anim = 0x14D;
        aim_flags = 0;
    }

    do {
        steps_remaining--;
        switch ((OvlActorMainState)actor->main_state) {
            case OVL_STATE_PATROL_ROUTE:
            case OVL_STATE_DEAD_ALT_22:
            case OVL_STATE_CROUCH_IDLE:
            case OVL_STATE_DEAD_ALT_85:
                if (((ai->damage_source_flags & 0x1000U) == 0) && (gOvl04_UpdateSecondaryVip_Ptr_2 != 0)) {
                    gOvl04_UpdateSecondaryVip_State = 1;
                }
                gOvl04_TickStage_Flag_1 = 0;
                OvlMission_DetonateByOwner(actor);
                MissionState_CompleteObjective(0xD);
                MissionState_CompleteObjective(0x11);
                break;
            case OVL_STATE_VIP2_ALERT:
                OvlMission_PlaySfxAtPos(0xF6, &actor->pos);
                Camera_ApplyExplosionShake(&actor->pos, 0.005f);
                TwineSessionRecord_ResetAndUpdate(actor);
                GuardAI_SetState(actor, OVL_STATE_VIP2_GREET);
                break;
            case OVL_STATE_VIP2_GREET:
                if ((actor->rig->render_flags & 0x10U) != 0) {
                    u8 difficulty = gOvl_Difficulty[0];

                    Anim_StartActorClip(actor, 0x2E5);
                    Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateSecondaryVip_HudObjectivePrompt_1, 1);
                    if ((difficulty != 0) && (difficulty < 3U)) {
                        GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_START);
                    } else {
                        GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_WALK);
                    }
                }
                break;
            case OVL_STATE_VIP2_FOLLOW_START:
                if ((gGame_MainLoopTick_Buffer_5[0] != 0) && (gOvl04_TickStage_Flag_1 != 0)) {
                    if (gOvl04_TickStage_Counter_1 > 0) {
                        gOvl04_TickStage_Counter_1--;
                        if (gOvl04_TickStage_Counter_1 == 0) {
                            gOvl04_TickStage_Counter_1 = -1;
                            if (gOvl04_UpdateSecondaryVip_Ptr_2 != 0) {
                                gOvl04_UpdateSecondaryVip_State = 1;
                            }
                        }
                    }
                }
                actor->state_flags |= 0x400000U;
                Turret_TrackPlayer(actor);
                if ((gOvl02_TickStage_Buffer_5[0] != 0) && (gOvl04_UpdateSecondaryVip_Ptr_1 == 0) && (actor->room == player->room)) {
                    gOvl04_UpdateSecondaryVip_Ptr_1 = 1;
                    Hud_ShowObjectiveStatus(NULL, &gOvl04_UpdateSecondaryVip_HudObjectivePrompt_2, 1);
                }
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x2A9);
                }
                if (gOvl11_TickStage_Buffer_1[0] != 0) {
                    gOvl04_UpdateSecondaryVip_Ptr_2 = 0;
                    MissionState_CompleteObjective(8);
                    Anim_StartActorClip(actor, 0x2E6);
                    Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateSecondaryVip_HudObjectivePrompt_3, 1);
                    actor->state_flags &= 0xFFBFFFFFU;
                    GuardAI_SetState(actor, OVL_STATE_VIP2_ESCORT_DONE);
                }
                break;
            case OVL_STATE_VIP2_FOLLOW_WALK:
                if (ai->dest_dist > 0.0f) {
                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Turret_TrackPlayer(actor);
                    Anim_StartActorClip(actor, (s16)idle_anim);
                }
                break;
            case OVL_STATE_VIP2_ESCORT_DONE:
                if ((actor->spawn_flags & 0x10000000U) == 0) {
                    Anim_StartActorClip(actor, 0x2A9);
                    GuardAI_SetState(actor, OVL_STATE_VIP2_WAIT);
                }
                break;
            case OVL_STATE_VIP2_WAIT: {
                OvlRoomNode *actor_room = actor->room;
                OvlRoomNode *player_room = player->room;

                if (actor_room == player_room) {
                    GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_A);
                } else {
                    actor->state_flags |= 0x400000U;
                    if ((player_room->col_bounds->room_id_flags & 0xFFFF0U) != 0x7F0U) {
                        ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &player->pos);
                        if (ai->dest_dist > 3.5f) {
                            GuardAI_SetState(actor, OVL_STATE_VIP2_SEARCH_PORTAL);
                        }
                    } else {
                        ai->wait_timer--;
                        if (ai->wait_timer == 0) {
                            ai->wait_timer = 0xF0;
                            Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateSecondaryVip_HudObjectivePrompt_3, 1);
                        }
                        if ((actor_room->col_bounds->room_id_flags & 0xFFFF0U) == 0xB70U) {
                            actor->state_flags &= 0xFFBFFFFFU;
                            ai->dest_pos = actor_room->spawn_pos;
                            ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                            if (ai->dest_dist > 1.0f) {
                                GuardAI_SetState(actor, OVL_STATE_VIP2_APPROACH_PORTAL);
                            }
                        } else {
                            Anim_StartActorClip(actor, (s16)idle_anim);
                        }
                    }
                }
                break;
            }
            case OVL_STATE_VIP2_FOLLOW_A:
            case OVL_STATE_VIP2_FOLLOW_B: {
                OvlRoomNode *actor_room = actor->room;
                Vec3f player_pos = player->pos;
                Vec3f delta;
                f32 dist;

                if (actor_room != player->room) {
                    GuardAI_SetState(actor, OVL_STATE_VIP2_WAIT);
                }
                delta.x = player_pos.x - actor->pos.x;
                delta.y = player_pos.y - actor->pos.y;
                delta.z = player_pos.z - actor->pos.z;
                if (Math_Fabsf(delta.y) > 0.5f) {
                    Turret_TrackPlayer(actor);
                    Anim_StartActorClip(actor, (s16)idle_anim);
                } else {
                    Vec3_Normalize(&delta, &delta);
                    Vec3_Sub(&player_pos, &delta, &ai->dest_pos);
                    dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                    ai->dest_dist = dist;
                    switch ((OvlActorMainState)actor->main_state) {
                        case OVL_STATE_VIP2_FOLLOW_A:
                            if (dist > 1.0f) {
                                GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_B);
                            } else {
                                Turret_TrackPlayer(actor);
                                Anim_StartActorClip(actor, (s16)idle_anim);
                            }
                            break;
                        case OVL_STATE_VIP2_FOLLOW_B:
                            if (dist > 0.5f) {
                                if ((GuardAI_SteerAlongPath(actor, &ai->dest_pos.x, OVL_STATE_VIP2_APPROACH_PORTAL, OVL_STATE_VIP2_WAIT) & 0xFF) == 0) {
                                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                                }
                            } else if ((actor_room->col_bounds->room_id_flags & 0xFFFF0U) != 0x7D0U) {
                                GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_A);
                                Anim_StartActorClip(actor, (s16)idle_anim);
                            } else {
                                MissionState_CompleteObjective(7);
                                Anim_StartActorClip(actor, 0x2E7);
                                Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateSecondaryVip_HudObjectivePrompt_4, 2);
                                actor->state_flags |= 0x200U;
                                ai->dest_pos = actor_room->spawn_pos;
                                ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                                GuardAI_SetState(actor, OVL_STATE_VIP2_FOLLOW_WALK);
                                return 0;
                            }
                            break;
                        default:
                            break;
                    }
                }
                break;
            }
            case OVL_STATE_VIP2_SEARCH_PORTAL:
                OvlMission_SteerThroughDoorPortal(actor, player, 1, 0x7F0U, OVL_STATE_VIP2_DOOR_PASS, OVL_STATE_VIP2_WAIT);
                break;
            case OVL_STATE_VIP2_APPROACH_PORTAL:
                if (ai->dest_dist > 0.0f) {
                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Anim_StartActorClip(actor, (s16)idle_anim);
                    GuardAI_SetState(actor, OVL_STATE_VIP2_WAIT);
                }
                break;
            case OVL_STATE_VIP2_DOOR_PASS:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    GuardAI_SetState(actor, OVL_STATE_VIP2_DOOR_OPEN);
                }
                break;
            case OVL_STATE_VIP2_DOOR_OPEN:
                OvlMission_HandlePortalDoorInteract(actor, ai, idle_anim, OVL_STATE_VIP2_DOOR_CLEAR);
                break;
            case OVL_STATE_VIP2_DOOR_CLEAR: {
                OvlActor *door = ai->door_target;

                if ((door != NULL) && (door->main_state != OVL_STATE_STAND_READY)) {
                    GuardAI_SetState(actor, OVL_STATE_VIP2_DOOR_OPEN);
                } else if (ai->waypoint_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, aim_flags);
                } else {
                    steps_remaining = 3;
                    GuardAI_SetState(actor, OVL_STATE_VIP2_WAIT);
                }
                break;
            }
            default:
                break;
        }
    } while (steps_remaining > 0);

    return 0;
}

s32 Ovl04_Mission_UpdateDoorTrigger(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            OvlMission_DetonateByOwner(actor);
            gOvl04_TickStage_Buffer_4[0] = 0;
            MissionState_CompleteObjective(0xD);
            break;
        case OVL_STATE_DOOR_TRIGGER_WAIT:
            Turret_TrackPlayer(actor);
            if (((actor->spawn_flags & 0x1000U) != 0) &&
                ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateDoorTrigger_HudObjectivePrompt, 1);
                Pickup_GrantWeaponItem(player, 6, 1);
                ai->behavior_mode = 0x11;
                Anim_StartActorClip(actor, 0x2E4);
                GuardAI_SetState(actor, OVL_STATE_DOOR_TRIGGER_DONE);
            }
            break;
        case OVL_STATE_DOOR_TRIGGER_DONE:
            Turret_TrackPlayer(actor);
            if ((actor->rig->render_flags & 0x10U) != 0) {
                GuardAI_SetState(actor, OVL_STATE_WAIT_TURRET);
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateGuardA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        actor->spawn_flags = spawn_flags & 0xFBFFFE1DU;
        if ((ai->damage_source_flags & 0x1000U) != 0) {
            MissionState_CompleteObjective(0xD);
        }
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_SCRIPTED_45:
        case OVL_STATE_DEAD_ALT_85:
            OvlMission_DetonateByOwner(actor);
            Anim_StartActorClip(actor, 0x2E8);
            gOvl04_TickStage_Buffer_5[0] = 0;
            break;
        case OVL_STATE_GUARD_WOUNDED:
            Anim_StartActorClip(actor, 0x2AC);
            actor->alert_type = 8;
            if (((actor->spawn_flags & 0x1000U) != 0) &&
                ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                if (gOvl04_UpdateGuardA_Flag == 0) {
                    gOvl04_UpdateGuardA_Buffer[0] = 1;
                }
                Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateGuardA_HudObjectivePrompt, 3);
                gOvl04_TickStage_Buffer_6[0] = 1;
                actor->state_flags &= 0xFFF9F9FFU;
                Anim_StartActorClip(actor, 0x318);
                GuardAI_SetState(actor, OVL_STATE_DEAD_ALT_22);
                actor->kind = 0x4C;
                actor->alert_type = 0xC;
                ai->anim_substate = 0xC;
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateSwitchA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            OvlMission_DetonateByOwner(actor);
            MissionState_CompleteObjective(0xD);
            GameMode_Set(8);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateSwitchB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    u32 spawn_flags = actor->spawn_flags;

    if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
        ((ai->damage_source_flags & 0x1000U) != 0)) {
        Projectile_DetonateAllRemote();
        MissionState_CompleteObjective(0xE);
    }
    return 0;
}

s32 Ovl04_Mission_UpdateTerminalA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85: {
            u32 spawn_flags = actor->spawn_flags;

            if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
                ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
            }
            break;
        }
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateTrainDoor(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    if (gOvl04_TickStage_Counter_1 < 0) {
        ai->damage_cooldown = (s16)(s32)gGuardAI_ResetGlobalState_Value;
        ai->ai_flags |= 0x08000000U;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            gOvl11_TickStage_Buffer_1[0] = 1;
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateValveControl(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s16 state = actor->main_state;

    if ((state == OVL_STATE_PATROL_ROUTE) || (state == OVL_STATE_CROUCH_IDLE) || (state == OVL_STATE_DEAD_ALT_85)) {
        OvlMission_DetonateByOwner(actor);
        MissionState_CompleteObjective(0xD);
        return 0;
    }
    if ((state == OVL_STATE_PATROL_STOP) ||
        ((state >= OVL_STATE_FLINCH_REACT) && (state < 0x1E)) ||
        ((state >= 0x71) && (state < 0x77))) {
        return 0;
    }

    if (gOvl04_UpdateValveControl_Flag == 0) {
        if ((player->room == actor->room) && ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 4.0f) & 0xFF) != 0)) {
            Hud_ShowObjectiveStatus(actor, &gOvl04_UpdateValveControl_HudObjectivePrompt, 1);
            gOvl04_UpdateValveControl_Flag = 1;
            Anim_StartActorClip(actor, 0x2E1);
            GuardAI_SetState(actor, OVL_STATE_STAND_READY);
        }
    } else {
        Turret_CheckPlayerVisible(actor);
    }
    return 0;
}

s32 Ovl04_Mission_UpdateCheckpointTrigger(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            gOvl04_UpdateAllyAi_Flag_1 = 0;
            OvlMission_DetonateByOwner(actor);
            MissionState_CompleteObjective(0xD);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl04_Mission_ClearLockoutState(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if (actor->main_state == OVL_STATE_STAND_READY) {
        OvlGuardAi *ai = actor->ai;

        ai->alert_counter = 0;
    }
    return 0;
}

s32 Ovl04_Mission_UpdateGuardB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;

    if (gOvl02_TickStage_Buffer_5[0] != 0) {
        actor->spawn_flags |= 1U;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85: {
            u32 spawn_flags = actor->spawn_flags;

            if (((spawn_flags & 0x040001E2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
                ((ai->damage_source_flags & 0x1000U) != 0)) {
                Projectile_DetonateAllRemote();
                MissionState_CompleteObjective(0xE);
            }
            break;
        }
        default:
            break;
    }
    return 0;
}
