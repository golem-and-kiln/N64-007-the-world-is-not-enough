/* Modular unit overlays/ovl03_king_ransom: Ovl03_Mission_UpdateEscortVip, Ovl03_Mission_UpdateConsoleA, Ovl03_Mission_UpdateConsoleB and helpers. */

#include "game_api.h"
#include "overlays/missions_early.h"

s32 Ovl03_Mission_UpdateEscortVip(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    u32 spawn_flags;
    u32 frozen_flag = ai->ai_flags & 0x40000000U;
    s32 yaw_out;

    if (((actor->spawn_flags & 0x3000U) != 0) && (frozen_flag == 0)) {
        if ((TwineRandom_Range(0xF) == 0) && ((GuardAI_HasLineOfSightToActor(actor, player) & 0xFF) != 0)) {
            GuardAI_EmitSightAlert(actor);
        }
        if ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0) {
            GuardAI_EmitSightAlert(actor);
        }
    }

    spawn_flags = actor->spawn_flags;
    if (((spawn_flags & 0x040101C6U) != 0) && ((spawn_flags & 0x20000000U) == 0)) {
        GuardAI_EmitSightAlert(actor);
    }
    if ((actor->spawn_flags & 0x4000U) != 0) {
        ai->ai_flags &= 0xBFFFFFFFU;
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_FALLING_DEAD:
            MissionState_CompleteObjective(1);
            OvlMission_SpawnPickupAtPos(&actor->rig->profile->pickup_spawn_pos, 0, 0xEC, 1, 0x13, 2, 0x64, 0x64, 0x64);
            ai->alert_counter = 0;
            break;
        case OVL_STATE_GUARD_POST:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if ((actor->spawn_flags & 0x3000U) != 0) {
                GuardAI_SetState(actor, OVL_STATE_SENTRY_SCAN);
            } else {
                GuardAI_TryIdleGesture(actor);
            }
            break;
        case OVL_STATE_SENTRY_SCAN:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            OvlMission_NotifyRoomRadius(actor->room, 2, 0x200000, &actor->pos, 0.0f, 0);
            if (ai->waypoint_dist <= 0.0f) {
                if (ai->waypoint_index == 0x22) {
                    if (gOvl03_UpdateEscortVip_Flag == 0) {
                        ai->behavior_mode = 0xF;
                        ai->waypoint_index++;
                        actor->prev_pos = ai->patrol_path[ai->waypoint_index].pos;
                        actor->pos = actor->prev_pos;
                        GuardAI_StartCombatStance(actor);
                        GuardAI_SetState(actor, OVL_STATE_SENTRY_FIRE);
                        return 0;
                    }
                    ai->behavior_mode = 3;
                    ai->patrol_path = NULL;
                    ai->ai_flags = (ai->ai_flags & 0xFE1FFFFFU) | 0x200000U;
                    GuardAI_SetState(actor, OVL_STATE_STAND_WATCH);
                }
                ai->waypoint_index++;
                ai->waypoint_pos = ai->patrol_path[ai->waypoint_index].pos;
                ai->waypoint_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->waypoint_pos);
            } else {
                GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, (frozen_flag == 0) ? 6 : 4);
            }
            break;
        case OVL_STATE_SENTRY_FIRE:
            Anim_StartActorClip(actor, 0x14D);
            OvlMission_NotifyRoomRadius(actor->room, 2, 0x200200, &actor->pos, 0.0f, 0);
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            if (gOvl02_TickStage_Flag_1 == 1) {
                ai->behavior_mode = 3;
                GuardAI_SetState(actor, OVL_STATE_RADIO_CALL);
            }
            ai->dest_pos = player->pos;
            GuardAI_IsTargetInViewAngle(actor, NULL, &ai->dest_pos);
            if ((GuardAI_IsFacingPoint(actor, &ai->dest_pos, &yaw_out) & 0xFF) != 0) {
                if ((GuardAI_HasLineOfSightToActor(actor, player) & 0xFF) != 0) {
                    GuardAI_UpdateWeaponBurst(actor, &ai->dest_pos);
                }
            } else {
                GuardAI_TurnTowardYaw(actor, yaw_out, 0.2f);
            }
            break;
        case OVL_STATE_RADIO_CALL:
            gGuardAI_IsTargetInViewAngle_Buffer[0] = 1;
            OvlMission_NotifyRoomRadius(actor->room, 2, 0x200000, &actor->pos, 0.0f, 0);
            if (ai->waypoint_dist > 0.0f) {
                GuardAI_AimAtTarget(actor, &ai->waypoint_pos, &ai->waypoint_dist, (frozen_flag == 0) ? 6 : 4);
            } else {
                ai->waypoint_index++;
                if (ai->waypoint_index == ai->waypoint_count) {
                    ai->patrol_path = NULL;
                    ai->behavior_mode = 3;
                    GuardAI_StartAlertPursuit(actor);
                } else {
                    ai->waypoint_pos = ai->patrol_path[ai->waypoint_index].pos;
                    ai->waypoint_dist = Vec3_DistanceXZApprox(&actor->pos, &ai->waypoint_pos);
                }
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl03_Mission_UpdateConsoleA(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
            if (gOvl03_UpdateConsoleA_Flag_1 == 0) {
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 2.0f) & 0xFF) != 0)) {
                    Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateConsoleA_HudObjectivePrompt, 4);
                    gOvl03_UpdateConsoleA_Flag_1 = 1;
                    Anim_StartActorClip(actor, 0x342);
                    GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                }
            } else if (gOvl03_UpdateConsoleA_Flag_2 == 0) {
                gOvl03_UpdateConsoleA_Flag_2 = 1;
                gOvl02_TickStage_Buffer_1[0] = 1;
                MissionState_CompleteObjective(3);
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
            Projectile_DetonateAllRemote();
            Hud_CreatePauseBanner();
            GameMode_Set(8);
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl03_Mission_UpdateConsoleB(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlActor *player = OvlMission_GetPlayerActor();
    OvlGuardAi *ai = actor->ai;
    s32 yaw_out;

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
            if (((u32)(player->rig->weapon_id - 1) < 0x20U) && ((actor->spawn_flags & 0x3000U) != 0)) {
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    ((GuardAI_IsWithinCylinderRange(actor, &player->pos, 15.0f) & 0xFF) != 0)) {
                    GuardAI_SetState(actor, OVL_STATE_ALERT_HOSTILE);
                }
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
            if (((actor->spawn_flags & 0x20000002U) == 2U) && ((ai->damage_source_flags & 0x1000U) != 0)) {
                MissionState_CompleteObjective(0x11);
            }
            break;
        default:
            break;
    }
    return 0;
}

s32 Ovl03_Mission_UpdateSecurityTrigger(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlGuardAi *ai = actor->ai;
    OvlActor *player = OvlMission_GetPlayerActor();
    s32 yaw_out;

    if (gOvl03_UpdateSecurityTrigger_Ptr == 0) {
        u32 spawn_flags = actor->spawn_flags;

        if (((spawn_flags & 0x040001C2U) != 0) && ((spawn_flags & 0x20000000U) == 0) &&
            ((ai->damage_source_flags & 0x1000U) != 0)) {
            ai->behavior_mode = 0;
            gOvl03_UpdateSecurityTrigger_Ptr = 1;
            ai->ai_flags = (ai->ai_flags & 0xFE1FFFFFU) | 0x200000U;
            Projectile_DetonateAllRemote();
            MissionState_CompleteObjective(0x10);
            GameMode_Set(8);
        }
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_STAND_WATCH:
        case OVL_STATE_STAND_READY:
            if (gOvl07_TickStage_Buffer_1[0] == 1) {
                MissionState_CompleteObjective(6);
                OvlMission_PlayIntroFromMenu(0);
            }
            if (((actor->spawn_flags & 0x10000000U) == 0) && (gOvl03_UpdateSecurityTrigger_Ptr == 0)) {
                if (((GuardAI_IsWithinLookCone(player, &actor->pos, &yaw_out, 512.0f) & 0xFF) != 0) &&
                    (Vec3_DistanceApprox(&player->pos, &actor->pos) < 20.0f)) {
                    if (ai->dialog_stage == OVL_DIALOG_STAGE_INIT) {
                        u8 difficulty = gOvl_Difficulty[0];

                        ai->dialog_stage = OVL_DIALOG_STAGE_SPOKEN;
                        if ((difficulty == 0) || (difficulty >= 3U)) {
                            if (MissionState_GetObjectiveState(2, 0) != 0) {
                                Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_2, 6);
                                gOvl03_UpdateSecurityTrigger_State = 1;
                            } else {
                                Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_5, 4);
                            }
                        } else if (MissionState_GetObjectiveState(2, 0) == 0) {
                            Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_5, 4);
                        } else if (MissionState_GetObjectiveState(4, 0) == 0) {
                            Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_4, 3);
                        } else if (MissionState_GetObjectiveState(5, 0) == 0) {
                            Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_3, 6);
                        } else {
                            Hud_ShowObjectiveStatus(actor, &gOvl03_UpdateSecurityTrigger_HudObjectivePrompt_1, 8);
                            gOvl03_UpdateSecurityTrigger_State = 1;
                        }
                        Anim_StartActorClip(actor, 0x342);
                        actor->alert_type = 1;
                        GuardAI_SetState(actor, OVL_STATE_DIALOG_REACT);
                    }
                } else {
                    ai->dialog_stage = OVL_DIALOG_STAGE_INIT;
                }
            }
            break;
        case OVL_STATE_PATROL_ROUTE:
        case OVL_STATE_DEAD_ALT_22:
        case OVL_STATE_CROUCH_IDLE:
        case OVL_STATE_DEAD_ALT_85:
            OvlMission_DetonateByOwner(actor);
            MissionState_CompleteObjective(0x10);
            GameMode_Set(8);
            break;
        default:
            break;
    }
    return 0;
}

void Ovl03_Mission_InitParticleEmitter(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlLaserEmitterState *laser = actor->ai;
    u32 i;

    for (i = 0; i < 7U; i++) {
        OvlActor *part = OvlMission_AllocActor(0, &actor->pos, &actor->rot);

        laser->beam_parts[i] = part;
        if (part != NULL) {
            s32 model_entry = (i >= 4U) ? 2 : 1;

            part->kind = 0x30;
            part->owner = actor;
            part->alpha_or_scale = 0x80;
            part->sub_flag_7f = 0;
            part->sub_flag_80 = 0;
            part->sub_flag_81 = 0;
            ModelAsset_AttachToActor(part, model_entry, 0x160);
            WorldRoom_LinkActorNode(actor->room, part);
        }
    }
}

void *Ovl03_Mission_SpawnLaserEmitter(void *pos, void *rot, s32 flags, s16 emitter_type) {
    OvlActor *actor = OvlMission_AllocActor(0x50, pos, rot);

    if (actor != NULL) {
        OvlLaserEmitterState *laser = actor->ai;

        laser->spline.points = (OpaquePtr)(uintptr_t)(u32)(flags);
        laser->spline.point_count = emitter_type;
        laser->spline.segment_index = 0;
        laser->spline.progress = 0.0f;
        laser->spline.speed = 0.01f;
        Path_EvaluateSplinePoint(&laser->spline, 0, 0.0f);
        laser->sfx_id = 0x1F0;
        laser->sfx_gain = 0xFF;
        laser->sfx_param_c = 0;
        laser->sfx_param_a = 0;
        laser->sfx_param_b = 0;
        laser->sfx_active = 1;
        laser->param_c = (f32)gOvl03_SpawnLaserEmitter_State_1;
        laser->sound_handle = -1;
        laser->range_38 = 1044.0f;
        laser->scale_3c = 1.0f;
        laser->max_dist_a = 1000.0f;
        laser->max_dist_b = 1000.0f;
        laser->param_10 = (f32)gOvl03_SpawnLaserEmitter_State_2;
        actor->kind = 0x2A;
        actor->main_state = OVL_STATE_IDLE;
        ModelAsset_AttachToActor(actor, 0, 0x160);
        actor->state_flags |= 0x600U;
        actor->render_flags |= 0x20000U;
        WorldRoom_AssignActorToRoom(OvlMission_GetStageRoomRootPtr(), actor, 1);
        Ovl03_Mission_InitParticleEmitter(actor);
    }
    return actor;
}

void Ovl03_Mission_TickLaserBeam(void *actor_ptr) {
    OvlActor *actor = actor_ptr;

    if ((actor->render_flags & 4U) != 0) {
        OvlLaserEmitterState *laser = actor->ai;
        const Vec3f *offsets = OvlMission_GetLaserOffsets();
        const f32 *spin_speeds = OvlMission_GetLaserSpinSpeeds();
        OvlMatrix3x3 rot_mtx;
        Vec3s angles;
        Vec3f local_offset;
        u32 i;

        angles.x = (s16)(s32)actor->rot.x;
        angles.y = (s16)(s32)actor->rot.y;
        angles.z = (s16)(s32)actor->rot.z;
        Math_Matrix3x3FromEulerZYX(&angles, &rot_mtx);

        for (i = 0; i < 7U; i++) {
            OvlActor *part = laser->beam_parts[i];

            if (part != NULL) {
                s32 model_entry;

                local_offset = offsets[i];
                part->rot.y = actor->rot.y;
                part->rot.z = actor->rot.z;
                if (i < 4U) {
                    model_entry = 1;
                    part->rot.x += spin_speeds[i] * 120.0f;
                } else {
                    model_entry = 2;
                    part->alpha_or_scale -= 0x10;
                }
                ModelAsset_AttachToActor(part, model_entry, 0x160);
                Math_Matrix3x3TransformVec3(&rot_mtx, &local_offset, &part->pos);
                Vec3_Add(&actor->pos, &part->pos, &part->pos);
            }
        }
    }
}

void Ovl03_Mission_UpdateLaserController(void *actor_ptr) {
    OvlActor *actor = actor_ptr;
    OvlLaserEmitterState *laser = actor->ai;

    if (actor->main_state != OVL_STATE_IDLE) {
        Sfx_UpdateLooping3DSound(actor, laser);
    }

    switch ((OvlActorMainState)actor->main_state) {
        case OVL_STATE_IDLE:
            if (gOvl02_TickStage_Buffer_1[0] == 1) {
                actor->main_state = OVL_STATE_STAND_WATCH;
            }
            break;
        case OVL_STATE_STAND_WATCH:
            actor->render_flags |= 1U;
            laser->spline.progress += 0.033333335f;
            Path_AdvanceEntityAlongSpline(actor, &laser->spline);
            if (laser->spline.segment_index == 0x10) {
                gOvl04_TickStage_Buffer_3[0] = 1;
                actor->main_state = OVL_STATE_BEAM_DONE;
            }
            break;
        default:
            break;
    }

    Ovl03_Mission_TickLaserBeam(actor);
    actor->spawn_flags &= 1U;
}
