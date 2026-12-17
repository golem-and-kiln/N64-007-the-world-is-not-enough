/* Modular unit overlays/ovl07_night_watch: Ovl07_Mission_UpdateVipHostage, Ovl07_Mission_UpdateObjectiveSwitch, Ovl07_Mission_UpdateSecurityConsole and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl07_Mission_UpdateVipHostage(void *actor_ptr) {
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
        idle_anim = 0x14D;
        aim_flags = 0;
    }

    do {
        steps_remaining--;
        switch ((OvlActorMainState)actor->main_state) {
            case OVL_STATE_PATROL_ROUTE:
            case OVL_STATE_CROUCH_IDLE:
            case OVL_STATE_DEAD_ALT_85:
                MissionState_CompleteObjective(0xC);
                MissionState_CompleteObjective(0xE);
                GameMode_Set(8);
                break;
            case OVL_STATE_VIP7_WAIT_PLAYER:
                GuardAI_TurnTowardPoint(actor, &player->pos, 0.2f);
                if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0) {
                    Hud_ShowObjectiveStatus(actor, &gOvl07_UpdateVipHostage_HudObjectivePrompt_1, 3);
                    GuardAI_SetState(actor, OVL_STATE_VIP7_CHECK_ROOM);
                }
                break;
            case OVL_STATE_VIP7_EXIT_PATH:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Turret_TrackPlayer(actor);
                    Anim_StartActorClip(actor, (s16)idle_anim);
                }
                break;
            case OVL_STATE_VIP7_CHECK_ROOM: {
                OvlRoomNode *actor_room = actor->room;

                if (actor_room == player->room) {
                    if ((actor_room->col_bounds->room_id_flags & 0xFFFF0U) == 0x3B0U) {
                        Hud_ShowObjectiveStatus(actor, &gOvl07_UpdateVipHostage_HudObjectivePrompt_2, 2);
                        MissionState_CompleteObjective(4);
                        ai->dest_pos = gOvl07_UpdateVipHostage_State;
                        ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                        GuardAI_SetState(actor, OVL_STATE_VIP7_EXIT_PATH);
                    } else {
                        GuardAI_SetState(actor, OVL_STATE_VIP7_FOLLOW_A);
                    }
                } else {
                    ai->dest_dist = Vec3_DistanceXZApprox(&actor->pos, &player->pos);
                    if (ai->dest_dist > 3.5f) {
                        GuardAI_SetState(actor, OVL_STATE_VIP7_SEARCH_PORTAL);
                    }
                }
                break;
            }
            case OVL_STATE_VIP7_FOLLOW_A:
            case OVL_STATE_VIP7_FOLLOW_B: {
                Vec3f player_pos = player->pos;
                Vec3f delta;
                f32 dist;

                if (actor->room != player->room) {
                    GuardAI_SetState(actor, OVL_STATE_VIP7_CHECK_ROOM);
                }
                delta.x = (player_pos.x - actor->pos.x) * 1.5f;
                delta.y = (player_pos.y - actor->pos.y) * 1.5f;
                delta.z = (player_pos.z - actor->pos.z) * 1.5f;
                Vec3_Normalize(&delta, &delta);
                Vec3_Sub(&player_pos, &delta, &ai->dest_pos);
                dist = Vec3_DistanceXZApprox(&actor->pos, &ai->dest_pos);
                ai->dest_dist = dist;
                switch ((OvlActorMainState)actor->main_state) {
                    case OVL_STATE_VIP7_FOLLOW_A:
                        if (dist > 1.5f) {
                            GuardAI_SetState(actor, OVL_STATE_VIP7_FOLLOW_B);
                        } else {
                            Turret_TrackPlayer(actor);
                            Anim_StartActorClip(actor, (s16)idle_anim);
                        }
                        break;
                    case OVL_STATE_VIP7_FOLLOW_B:
                        if (dist > 1.0f) {
                            if ((GuardAI_SteerAlongPath(actor, &ai->dest_pos.x, OVL_STATE_VIP7_APPROACH_PORTAL, OVL_STATE_VIP7_CHECK_ROOM) & 0xFF) == 0) {
                                gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                                GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                            }
                        } else {
                            GuardAI_SetState(actor, OVL_STATE_VIP7_FOLLOW_A);
                            Anim_StartActorClip(actor, (s16)idle_anim);
                        }
                        break;
                    default:
                        break;
                }
                break;
            }
            case OVL_STATE_VIP7_SEARCH_PORTAL:
                OvlMission_SteerThroughDoorPortal(actor, player, 0, 0U, OVL_STATE_VIP7_DOOR_PASS, OVL_STATE_VIP7_CHECK_ROOM);
                break;
            case OVL_STATE_VIP7_APPROACH_PORTAL:
                if (ai->dest_dist > 0.0f) {
                    gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    Anim_StartActorClip(actor, (s16)idle_anim);
                    GuardAI_SetState(actor, OVL_STATE_VIP7_CHECK_ROOM);
                }
                break;
            case OVL_STATE_VIP7_DOOR_PASS:
                if (ai->dest_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->dest_pos, &ai->dest_dist, aim_flags);
                } else {
                    GuardAI_SetState(actor, OVL_STATE_VIP7_DOOR_OPEN);
                }
                break;
            case OVL_STATE_VIP7_DOOR_OPEN:
                OvlMission_HandlePortalDoorInteract(actor, ai, idle_anim, OVL_STATE_VIP7_DOOR_CLEAR);
                break;
            case OVL_STATE_VIP7_DOOR_CLEAR: {
                OvlActor *door = ai->door_target;

                if ((door != NULL) && (door->main_state != OVL_STATE_STAND_READY)) {
                    GuardAI_SetState(actor, OVL_STATE_VIP7_DOOR_OPEN);
                } else if (ai->waypoint_dist > 0.0f) {
                    GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, aim_flags);
                } else {
                    steps_remaining = 3;
                    GuardAI_SetState(actor, OVL_STATE_VIP7_CHECK_ROOM);
                }
                break;
            }
            default:
                break;
        }
    } while (steps_remaining > 0);

    return 0;
}

s32 Ovl07_Mission_UpdateObjectiveSwitch(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            MissionState_CompleteObjective(0xC);
            GameMode_Set(8);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl07_Mission_UpdateSecurityConsole(void *actor_ptr) {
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
                MissionState_CompleteObjective(0x10);
            }
            break;
        }
        default:
            break;
    }
    return 0;
}

void Ovl07_Mission_TickStage(void) {
    OvlActor *player = OvlMission_GetPlayerActor();

    if (gOvl07_TickStage_Flag_5 != 0) {
        s32 countdown;

        gOvl07_TickStage_Flag_5 = 0;
        if (gOvl_Difficulty[0] == 1) {
            countdown = 0x2328;
        } else if (gOvl_Difficulty[0] == 2) {
            countdown = 0x1C20;
        } else {
            countdown = 0x2A30;
        }
        gOvl07_TickStage_Counter_1 = countdown;
    }

    if (gOvl07_TickStage_Flag_3 == 0) {
        gOvl07_TickStage_Counter_1--;
        if (gOvl07_TickStage_Buffer_1[0] != 0) {
            MissionState_CompleteObjective(0xB);
            if (gOvl07_TickStage_Flag_1 == 0) {
                gOvl07_TickStage_Flag_1 = 1;
                gOvl07_TickStage_Counter_2 = 0x96;
            }
        }
        if (gOvl07_TickStage_Counter_2 > 0) {
            gOvl07_TickStage_Counter_2--;
            if (gOvl07_TickStage_Counter_2 == 0) {
                OvlMission_PlayIntroFromMenu(0x14);
            }
        }
        if (gOvl07_TickStage_Counter_1 < 0x1C2) {
            gOvl07_TickStage_Flag_1 = 1;
        }
        if (gOvl07_TickStage_Counter_1 == 0) {
            MissionState_CompleteObjective(0xB);
        }
        if (gOvl07_TickStage_Counter_1 < -0x1C2) {
            OvlMission_PlayIntroFromMenu(0x16);
        }
        if (player != NULL) {
            OvlRoomNode *room = player->room;

            if ((room != NULL) && ((room->col_bounds->room_id_flags & 0xFFFF0U) == 0x8E0U)) {
                MissionState_CompleteObjective(1);
                gOvl07_TickStage_Flag_1 = 1;
                gOvl07_TickStage_Flag_3 = 1;
                Music_PlaySequence(7);
            }
        }
    } else {
        gOvl07_TickStage_Buffer_2[0] = 1;
        if ((gOvl07_TickStage_Flag_6 == 0) && (player != NULL)) {
            OvlRoomNode *room = player->room;

            if ((room != NULL) && ((room->col_bounds->room_id_flags & 0xFFFF0U) == 0x8C0U)) {
                gOvl07_TickStage_Flag_6 = 1;
                MissionState_CompleteObjective(3);
                MissionState_CompleteObjective(0x19);
            }
        }
    }

    if ((gOvl07_TickStage_Flag_2 != 0) && (gOvl07_TickStage_Flag_4 == 0)) {
        MissionState_CompleteObjective(5);
        gOvl07_TickStage_Flag_4 = 1;
        gOvl07_TickStage_Counter_3 = 0x96;
    }
    if (gOvl07_TickStage_Counter_3 > 0) {
        gOvl07_TickStage_Counter_3--;
        if (gOvl07_TickStage_Counter_3 == 0) {
            OvlMission_PlayIntroFromMenu(0x15);
        }
    }
}
