/* Modular unit ai/player_gadgets_ops: Player_UpdatePhysicsAndCamera, Player_UpdateViewmodelEffects, Player_UpdateDamageFlash. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Player_UpdatePhysicsAndCamera(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiRoomNode *start_room = actor->room;
    s8 player_idx = player_data->player_index;
    s32 out_ground = 0;
    void *out_room = NULL;
    void *out_hit_actor = NULL;
    s32 out_surface_flags = 0;
    void *out_hit_tri = NULL;

    if (gGame_MainLoopTick_Buffer_5[0] == 0) {
        player_data->vertical_velocity = 0.0f;
        Ai_StopVoiceIfActive(player_data);
        Ai_ApplyCollisionStep(actor->room, actor, 0, &out_ground, &out_room, &out_hit_actor, &out_surface_flags, &out_hit_tri);
        Anim_AdvanceActorPose(actor);
        Hud_UpdatePlayerDisplay(actor);
        if ((actor->lifecycle_state == AI_LIFECYCLE_DYING || actor->lifecycle_state == AI_LIFECYCLE_DEAD) &&
            player_data->scanner_state == AI_SCANNER_FADE_IN) {
            Player_HandleDeath(actor, 2U);
        }
        actor->flags = 0U;
        return;
    }

    if (gStage_ProfileSlotStats[0] != 0U) {
        return;
    }

    gPlayer_UpdatePhysicsAndCamera_State_5 = 0x10U;
    gAi_ExecuteWeaponShot_State_1 = 0U;

    if (player_data != NULL) {
        if (player_data->zoom_active == 1U) {
            if (player_data->zoom_fov_step < 2U) {
                Sfx_PlayUiSound(0x58);
                Player_EquipWeaponBySlot(0, player_data);
            } else {
                player_data->zoom_fov_step -= 1U;
                Player_UpdateCrosshairRecoil(player_data);
            }
        } else if (player_data->zoom_fov_step < 0x706U) {
            player_data->zoom_fov_step += 2U;
        }

        if (gPlayer_UpdateFootstepTimers_State != 0x546) {
            Ai_SetOverlayLayerMode(player_data->flash_overlay_a, 0x10U);
            Ai_SetOverlayLayerMode(player_data->flash_overlay_b, 0x10U);
            Ai_SetOverlayLayerMode(player_data->flash_overlay_c, 0x10U);
            if ((player_data->flash_overlay_a->rgba_top & 0xFFU) < 0xF7U) {
                player_data->flash_overlay_a->rgba_top += 8U;
                player_data->flash_overlay_b->rgba_top += 4U;
                player_data->flash_overlay_c->rgba_top += 8U;
            }
            player_data->flash_overlay_a->scale_x = (s16)((f32)gPlayer_UpdateFootstepTimers_State * 0.035555556f);
        } else if ((player_data->flash_overlay_a->rgba_top & 0xFFU) >= 8U) {
            player_data->flash_overlay_a->rgba_top -= 8U;
            player_data->flash_overlay_b->rgba_top -= 4U;
            player_data->flash_overlay_c->rgba_top -= 8U;
        } else {
            Ai_SetOverlayLayerMode(player_data->flash_overlay_a, 0x1CU);
            Ai_SetOverlayLayerMode(player_data->flash_overlay_b, 0x1CU);
            Ai_SetOverlayLayerMode(player_data->flash_overlay_c, 0x1CU);
        }
    }

    gPlayer_UpdatePhysicsAndCamera_State_3 = (u32)actor->anim_state->motion_flags;

    if (actor->lifecycle_state == AI_LIFECYCLE_SPAWN) {
        player_data->pitch_rad = 0.0f;
        player_data->lean_target_pitch = 0.0f;
        player_data->lean_pitch = 0.0f;
        player_data->lean_delay_ticks = 0U;
        player_data->view_roll_offset = 1.0f;
        player_data->view_yaw_offset = 1.0f;
        player_data->view_pitch_offset = 1.0f;
        Mission_ClearLevelConfig(player_idx);
        Player_Respawn(actor, &actor->pos, &actor->rot);
        player_data->mount_actor = NULL;
        if (gAi_ApplyCollisionStep_State == 0x19) {
            Player_SetWeaponState(actor, 2);
            Ovl12_Mission_InitTrackWalker(actor, Ai_GetMountTrackWalkerPtr(player_data));
            Ai_AsSkiMount(player_data->mount_actor)->speed = player_data->pitch_rad;
            gPlayer_UpdatePhysicsAndCamera_State_4 = 0U;
            Stats_MarkPlayerActive(player_idx);
        }
        switch ((AiStageId)gAi_ApplyCollisionStep_State) {
        case AI_STAGE_01:
        case AI_STAGE_16:
        case AI_STAGE_20:
        case AI_STAGE_25:
        case AI_STAGE_29:
        case AI_STAGE_33:
        case AI_STAGE_34:
        case AI_STAGE_40:
        case AI_STAGE_41:
            Player_SwitchNextWeapon(actor, 0);
            break;
        default:
            break;
        }
        if (gStageMenu_BootConfig != 0 && gGame_MainLoopTick_State_5 < player_idx + 1) {
            actor->type = AI_ACTOR_KIND_GUARD;
            actor->lifecycle_state = AI_LIFECYCLE_SPAWN;
        }
    } else if (actor->lifecycle_state == AI_LIFECYCLE_ACTIVE) {
        f32 delta_x = 0.0f;
        f32 delta_y = 0.0f;
        f32 delta_z = 0.0f;
        f32 delta_pitch = 0.0f;
        f32 delta_roll = 0.0f;

        gPlayer_UpdatePhysicsAndCamera_Value = 0.0f;
        Player_Update(actor);
        if (gAi_ExecuteWeaponShot_Buffer[0] != 0U) {
            gPlayer_UpdateFootstepTimers_State += 8;
            if (gPlayer_UpdateFootstepTimers_State >= 0x547) {
                gPlayer_UpdateFootstepTimers_State = 0x546;
            }
        }
        if (player_data->hazard_cooldown != 0U) {
            player_data->hazard_cooldown -= 1U;
        }
        if (player_data->weapon_lock_timer != 0) {
            player_data->weapon_lock_timer -= 1;
        }

        switch ((AiPlayerActionMode)actor->action_mode) {
        case AI_ACTION_ON_FOOT:
            if (Player_CheckWaterSubmersion(actor) == 0) {
                f32 fwd_in;
                f32 abs_fwd;
                f32 rate;
                f32 smoothed_fwd;
                f32 abs_smoothed;
                Vec3f delta_vec;
                f32 move_dist;
                u8 anim_bucket = 1U;
                f32 mult;
                f32 turn_in;
                f32 target_turn;
                f32 smoothed_turn;
                f32 strafe_in;
                f32 strafe_rate;
                f32 smoothed_strafe;

                if ((actor->anim_state->clip_flags & 0x410000U) == 0U) {
                    fwd_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                    abs_fwd = Math_Fabsf(fwd_in);
                    if ((actor->anim_state->motion_flags & 0x8U) != 0U) {
                        if (!Ai_IsNearZeroInput(fwd_in)) {
                            fwd_in = (fwd_in > 0.0f) ? ((fwd_in * fwd_in * 0.2f) + 0.01f) : ((fwd_in * fwd_in * -0.1f) - 0.01f);
                        }
                        rate = 0.2f;
                    } else {
                        if (!Ai_IsNearZeroInput(fwd_in)) {
                            fwd_in = (fwd_in > 0.0f) ? (fwd_in * fwd_in * 0.1f) : (fwd_in * fwd_in * -0.1f);
                        }
                        rate = 0.01f;
                    }
                    if ((actor->anim_state->motion_flags & 0x4U) != 0U) {
                        fwd_in *= 0.5f;
                    }
                    if ((actor->anim_state->motion_flags & 0x200U) != 0U) {
                        fwd_in *= player_data->crouch_speed_mult;
                    }
                    smoothed_fwd = Ai_ApplyStickyAxisStep(fwd_in, player_data->move_forward_speed, rate, 0.01f, 0.2f);
                    player_data->move_forward_speed = smoothed_fwd;
                    if (!Ai_IsNearZeroInput(smoothed_fwd)) {
                        gAi_ExecuteWeaponShot_State_1 |= 0x80000U;
                    }
                    delta_x += smoothed_fwd * Math_CosBinaryAngle(actor->rot.y);
                    delta_z += smoothed_fwd * Math_SinBinaryAngle(actor->rot.y);
                    abs_smoothed = Math_Fabsf(smoothed_fwd);
                    actor->anim_state->clip_speed = smoothed_fwd;
                    Vec3_Sub(&player_data->prev_world_pos, &actor->pos, &delta_vec);
                    player_data->prev_world_pos = actor->pos;
                    move_dist = Vec3_Length(&delta_vec);
                    if (move_dist <= 0.001f) {
                        TwineVisualComponent_ResetMotionMetrics(actor);
                    } else {
                        f32 scaled_speed = abs_smoothed * 5.0f;
                        if (!Ai_IsNearZeroInput(scaled_speed) && !Ai_IsNearZeroInput(abs_fwd)) {
                            if (abs_fwd > 0.0f && abs_fwd < 1.0f) {
                                if (scaled_speed < 0.375f) {
                                    anim_bucket = 2U;
                                } else if (scaled_speed < 0.75f) {
                                    anim_bucket = 3U;
                                } else {
                                    anim_bucket = 4U;
                                }
                            } else {
                                anim_bucket = 4U;
                            }
                        }
                    }
                    if (anim_bucket != player_data->move_anim_bucket ||
                        (!Ai_IsNearZeroInput(abs_smoothed * 5.0f) &&
                         Math_Fabsf((abs_smoothed * 5.0f) - player_data->prev_move_speed) > 0.03f)) {
                        player_data->prev_move_speed = abs_smoothed * 5.0f;
                        player_data->move_anim_bucket = anim_bucket;
                        Ai_ResetActorClipAndStart(actor, (u16)Ai_GetMoveAnimClipTable()[anim_bucket]);
                        actor->anim_state->clip_frame_timer = 0;
                    }
                    mult = Player_ComputeDamageMultiplier(Ai_PtrAsS32Val(start_room), actor);
                    Player_UpdateMoveInput(actor, abs_fwd, Ai_F32ToS32(mult));
                    if (Stats_GetCounterA(player_idx, 0xC) != 0 &&
                        player_data->death_fade_state == AI_DEATH_FADE_NONE &&
                        (actor->anim_state->motion_flags & 0x20U) == 0U) {
                        player_data->lean_delay_ticks = 0U;
                        player_data->death_fade_state = AI_DEATH_FADE_IN;
                        player_data->vertical_velocity = (f32)((f64)player_data->vertical_velocity + 1.470000073313713);
                        actor->anim_state->motion_flags &= ~0x34U;
                        Sfx_PlayUiSound(0xFF);
                        if (gStageMenu_BootConfig != 0 &&
                            Ai_IsNearZeroInput(player_data->move_forward_speed) &&
                            Ai_IsNearZeroInput(player_data->move_strafe_speed)) {
                            Ai_ResetActorClipAndStart(actor, 0x1ADU);
                        }
                    }
                }
                turn_in = Stats_ComputeAccuracyRatio(player_idx, 4, 5);
                target_turn = (turn_in < 0.0f) ? -(turn_in * turn_in * 82.8f) : (turn_in * turn_in * 82.8f);
                smoothed_turn = Ai_ClampStickAxis(((target_turn - player_data->turn_rate) * 0.8f) + player_data->turn_rate, 82.8f);
                player_data->turn_rate = smoothed_turn;
                gPlayer_UpdatePhysicsAndCamera_Value -= smoothed_turn;
                if (actor->anim_state->clip_speed <= 0.0f) {
                    actor->anim_state->tilt_angle = Math_Fabsf(actor->anim_state->tilt_angle);
                } else {
                    actor->anim_state->tilt_angle = -Math_Fabsf(actor->anim_state->tilt_angle);
                }
                if ((actor->anim_state->motion_flags & 0x8U) != 0U &&
                    Stats_GetCounterC(player_idx, 0xD) != 0 &&
                    player_data->death_fade_state == AI_DEATH_FADE_NONE) {
                    actor->anim_state->motion_flags |= 0x40U;
                    Ai_ResetActorClipAndStart(actor, 0x177U);
                    Player_SetWeaponState(actor, 6);
                }
                strafe_in = Stats_ComputeAccuracyRatio(player_idx, 2, 3);
                if ((actor->anim_state->motion_flags & 0x8U) != 0U) {
                    strafe_in *= 0.15f;
                    strafe_rate = 0.2f;
                } else {
                    strafe_in *= 0.15f;
                    strafe_rate = 0.01f;
                }
                if ((actor->anim_state->motion_flags & 0x4U) != 0U) {
                    strafe_in *= 0.5f;
                }
                if ((actor->anim_state->motion_flags & 0x200U) != 0U) {
                    strafe_in *= player_data->crouch_speed_mult;
                }
                smoothed_strafe = Ai_ApplyStickyAxisStep(strafe_in, player_data->move_strafe_speed, strafe_rate, 0.01f, 0.15f);
                player_data->move_strafe_speed = smoothed_strafe;
                delta_x += smoothed_strafe * Math_CosBinaryAngle(actor->rot.y + 1024.0f);
                delta_z += smoothed_strafe * Math_SinBinaryAngle(actor->rot.y + 1024.0f);
                if ((actor->anim_state->motion_flags & 0x40U) == 0U && player_data->move_anim_bucket == 1U) {
                    if (Ai_IsNearZeroInput(smoothed_strafe)) {
                        if (actor->anim_state->clip_id != 0x1AD || (actor->flags & 0x20U) != 0U) {
                            Anim_StartActorClip(actor, 0x159);
                        }
                    } else if (smoothed_strafe < 0.0f) {
                        Anim_StartActorClip(actor, 0x1A9);
                        actor->anim_state->clip_speed = -smoothed_strafe;
                    } else if (smoothed_strafe > 0.0f) {
                        Anim_StartActorClip(actor, 0x1A3);
                        actor->anim_state->clip_speed = smoothed_strafe;
                    }
                }
            }
            break;

        case AI_ACTION_JETPACK_OR_GLIDE:
            if (Player_CheckWaterSubmersion(actor) == 0) {
                f32 fwd_in;
                f32 strafe_in;
                f32 rate;
                f32 smoothed_fwd;
                f32 smoothed_strafe;

                if ((actor->anim_state->clip_flags & 0x410000U) == 0U) {
                    f32 mult;
                    s32 exited_jetpack = 0;

                    fwd_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                    mult = Player_ComputeDamageMultiplier(Ai_PtrAsS32Val(start_room), actor);
                    Player_UpdateMoveInput(actor, fwd_in, Ai_F32ToS32(mult));
                    if ((actor->anim_state->motion_flags & 0x1U) == 0U) {
                        if ((actor->anim_state->motion_flags & 0x8U) != 0U &&
                            (Stats_GetCounterC(player_idx, 0xD) != 0 || Stats_GetCounterC(player_idx, 0xC) != 0)) {
                            Vec3f los_hit;
                            if ((Collision_LineOfSightTest(start_room, &actor->pos.x, &los_hit, 2.0f) & 0xFF) == 0) {
                                los_hit = actor->pos;
                                los_hit.y += 2.0f;
                            }
                            if ((actor->pos.y + 1.46f) < los_hit.y) {
                                Anim_RestartLoopingClip(actor);
                                Player_SetWeaponState(actor, 0);
                                actor->anim_state->motion_flags |= 0x40U;
                                exited_jetpack = 1;
                            }
                        }
                        if (exited_jetpack == 0 && actor->action_mode != AI_ACTION_ON_FOOT) {
                            f32 turn_in = Stats_ComputeAccuracyRatio(player_idx, 4, 5);
                            f32 target_turn = (turn_in < 0.0f) ? -(turn_in * turn_in * 82.8f) : (turn_in * turn_in * 82.8f);
                            f32 smoothed_turn = Ai_ClampStickAxis(((target_turn - player_data->turn_rate) * 0.8f) + player_data->turn_rate, 82.8f);
                            player_data->turn_rate = smoothed_turn;
                            gPlayer_UpdatePhysicsAndCamera_Value -= smoothed_turn;
                            fwd_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                            if ((actor->anim_state->motion_flags & 0x8U) != 0U) {
                                if (!Ai_IsNearZeroInput(fwd_in)) {
                                    fwd_in = (fwd_in > 0.0f) ? ((fwd_in * fwd_in * 0.09f) + 0.01f) : ((fwd_in * fwd_in * -0.045f) - 0.01f);
                                }
                                rate = 0.2f;
                            } else {
                                rate = 0.01f;
                            }
                            if ((actor->anim_state->motion_flags & 0x4U) != 0U) {
                                fwd_in *= 0.5f;
                            }
                            if ((actor->anim_state->motion_flags & 0x200U) != 0U) {
                                fwd_in *= player_data->crouch_speed_mult;
                            }
                            smoothed_fwd = Ai_ApplyStickyAxisStep(fwd_in, player_data->move_forward_speed, rate, 0.01f, 0.09f);
                            player_data->move_forward_speed = smoothed_fwd;
                            strafe_in = player_data->move_strafe_speed;
                            if (Ai_IsNearZeroInput(smoothed_fwd)) {
                                if (Ai_IsNearZeroInput(strafe_in)) {
                                    actor->anim_state->clip_frame_timer = 0;
                                    Anim_StartActorClip(actor, 0x17D);
                                } else {
                                    actor->anim_state->clip_speed = strafe_in;
                                    Anim_StartActorClip(actor, (strafe_in > 0.0f) ? 0x189 : 0x18F);
                                }
                            } else {
                                Anim_StartActorClip(actor, 0x183);
                                actor->anim_state->clip_speed = smoothed_fwd;
                                delta_x += smoothed_fwd * Math_CosBinaryAngle(actor->rot.y);
                                delta_z += smoothed_fwd * Math_SinBinaryAngle(actor->rot.y);
                            }
                        }
                    }
                }
                strafe_in = Stats_ComputeAccuracyRatio(player_idx, 2, 3) * 0.075f;
                rate = ((actor->anim_state->motion_flags & 0x8U) != 0U) ? 0.2f : 0.01f;
                smoothed_strafe = Ai_ApplyStickyAxisStep(strafe_in, player_data->move_strafe_speed, rate, 0.01f, 0.075f);
                player_data->move_strafe_speed = smoothed_strafe;
                delta_x += smoothed_strafe * Math_CosBinaryAngle(actor->rot.y + 1024.0f);
                delta_z += smoothed_strafe * Math_SinBinaryAngle(actor->rot.y + 1024.0f);
                player_data->vertical_velocity = 0.0f;
            }
            break;

        case AI_ACTION_LADDER:
            if ((actor->anim_state->motion_flags & 0x1U) == 0U) {
                switch ((AiLadderSubState)player_data->ladder_substate) {
                case AI_LADDER_CLIMBING:
                    if ((actor->anim_state->motion_flags & 0x40U) == 0U) {
                        f32 climb_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                        f32 climb_speed = climb_in;
                        f32 next_y;

                        if ((actor->anim_state->motion_flags & 0x200U) != 0U) {
                            climb_speed = Ai_ClampStickAxis(climb_in * 0.04f * player_data->crouch_speed_mult, 0.04f);
                        }
                        next_y = actor->pos.y + climb_speed;
                        if (Stats_GetCounterA(player_idx, 0xC) != 0) {
                            player_data->ladder_substate = AI_LADDER_RELEASE;
                            Sfx_PlayUiSound(0xFF);
                        } else if (next_y > player_data->ladder_top_y) {
                            Vec3f los_hit;
                            if ((Collision_LineOfSightTest(start_room, &actor->pos.x, &los_hit, 2.0f) & 0xFF) == 0) {
                                los_hit = actor->pos;
                                los_hit.y += 2.0f;
                            }
                            if ((actor->pos.y + 1.46f) < los_hit.y) {
                                f32 step = Player_ComputeAngleStep(actor->rot.y, player_data->ladder_yaw, 128.0f);
                                if (step == 0.0f) {
                                    actor->pos.y = player_data->ladder_top_y;
                                    Anim_StartActorClip(actor, 0x298);
                                    actor->anim_state->motion_flags |= 0x40U;
                                    player_data->ladder_substate = AI_LADDER_MOUNTING_TOP;
                                    player_data->lean_state = 2;
                                    Player_UpdateMoveInput(actor, climb_in, 0);
                                    player_data->lean_delay_ticks = 8U;
                                    climb_speed = 0.0f;
                                } else {
                                    actor->rot.y += step;
                                    climb_speed = 0.0f;
                                }
                            } else {
                                climb_speed = 0.0f;
                            }
                        } else if (player_data->ladder_bottom_y > 0.0f) {
                            actor->pos.y = player_data->ladder_bottom_y;
                            player_data->ladder_substate = AI_LADDER_EXIT_TOP;
                            player_data->lean_state = 2;
                            Player_UpdateMoveInput(actor, climb_in, 0);
                        } else {
                            f32 dig_y = Input_ApplyDigitalThresholdY(climb_in);
                            actor->pos.y = 0.0f;
                            Anim_StartActorClip(actor, 0x295);
                            Player_UpdateMoveInput(actor, climb_in, Ai_F32ToS32(dig_y));
                        }
                        actor->anim_state->clip_speed = climb_speed;
                        player_data->move_forward_speed = climb_speed * 5.0f;
                    }
                    break;
                case AI_LADDER_MOUNTING_TOP:
                    if ((actor->anim_state->motion_flags & 0x40U) == 0U) {
                        player_data->ladder_substate = AI_LADDER_EXIT_TOP;
                    }
                    break;
                case AI_LADDER_RELEASE:
                    player_data->move_forward_speed = 0.2f;
                    delta_x = Math_CosBinaryAngle(actor->rot.y) * 0.2f;
                    delta_z = Math_SinBinaryAngle(actor->rot.y) * 0.2f;
                    player_data->vertical_velocity = 0.0f;
                    player_data->hazard_cooldown = 0xA;
                    if (Player_CheckWaterSubmersion(actor) == 0) {
                        actor->anim_state->clip_frame_timer = 0;
                        Anim_StartActorClip(actor, 0x159);
                        Player_SetWeaponState(actor, 0);
                    }
                    break;
                case AI_LADDER_EXIT_TOP:
                    TwineVisualComponent_ResetMotionMetrics(actor);
                    player_data->vertical_velocity = 0.0f;
                    player_data->hazard_cooldown = 0xA;
                    if (Player_CheckWaterSubmersion(actor) == 0) {
                        actor->anim_state->clip_frame_timer = 0;
                        Anim_StartActorClip(actor, 0x159);
                        Player_SetWeaponState(actor, 0);
                    }
                    break;
                default:
                    break;
                }
            }
            break;

        case AI_ACTION_SKIING:
            if (gPlayer_UpdatePhysicsAndCamera_State_4 > 0) {
                gPlayer_UpdatePhysicsAndCamera_State_4 -= 1U;
            } else {
                AiSkiMount *ski = Ai_AsSkiMount(player_data->mount_actor);
                gPlayer_UpdatePhysicsAndCamera_State_1 = (u32)Ai_F32ToS32(0.495f);
                if (ski->mount_flags < 0xF) {
                    if (Stats_GetCounterC(player_idx, 0x1B) != 0) {
                        gPlayer_UpdatePhysicsAndCamera_State_4 = 0x3CU;
                        gPlayer_UpdatePhysicsAndCamera_State_1 = (u32)Ai_F32ToS32(0.88f);
                    } else if (Stats_GetCounterC(player_idx, 0x1C) != 0) {
                        gPlayer_UpdatePhysicsAndCamera_State_4 = 0x3CU;
                        gPlayer_UpdatePhysicsAndCamera_State_1 = (u32)Ai_F32ToS32(0.275f);
                    }
                }
            }
            {
                AiSkiMount *ski = Ai_AsSkiMount(player_data->mount_actor);
                f32 steer_in = Stats_ComputeAccuracyRatio(player_idx, 2, 3) * 0.2f;
                f32 smoothed_steer;

                ski->speed = Ai_ClampF32(((Ai_S32ToF32((s32)gPlayer_UpdatePhysicsAndCamera_State_1) - ski->speed) * 0.02f) + ski->speed, 0.275f, 0.88f);
                smoothed_steer = Ai_ClampStickAxis(((steer_in - player_data->move_strafe_speed) * 0.3f) + player_data->move_strafe_speed, 0.2f);
                player_data->move_strafe_speed = smoothed_steer;
                Ovl12_Mission_TickSkiPhysics(actor, ski, Ai_F32ToS32(ski->speed), 1);
            }
            break;

        case AI_ACTION_SWIMMING:
            if ((actor->anim_state->motion_flags & 0x1U) != 0U) {
                gPlayer_UpdatePhysicsAndCamera_Flag = 0;
                player_data->vertical_velocity = 0.0f;
            } else if (Stats_GetCounterD(player_idx, 0xC) != 0) {
                player_data->move_forward_speed = 0.2f;
                delta_x = Math_CosBinaryAngle(actor->rot.y) * 0.2f;
                delta_z = Math_SinBinaryAngle(actor->rot.y) * 0.2f;
                player_data->vertical_velocity = 0.0f;
                Player_SetWeaponState(actor, 0);
                player_data->weapon_lock_timer = 0x14;
                player_data->lean_target_pitch = 0.0f;
                player_data->lean_state = 2;
                Sfx_PlayUiSound(0xFF);
            } else if (gPlayer_UpdatePhysicsAndCamera_Flag == 0) {
                f32 fwd_in = -Stats_ComputeAccuracyRatio(player_idx, 4, 5);
                f32 v_in;
                f32 yaw_target;
                f32 aim_yaw;
                f32 lift;

                if (Ai_IsNearZeroInput(fwd_in)) {
                    fwd_in = Stats_ComputeAccuracyRatio(player_idx, 2, 3);
                }
                v_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                if (!Ai_IsNearZeroInput(fwd_in) || !Ai_IsNearZeroInput(v_in)) {
                    f32 step = Player_ComputeAngleStep(actor->rot.y, gPlayer_UpdatePhysicsAndCamera_State_2 + 2048.0f, 64.0f);
                    if (Ai_IsNearZeroInput(step)) {
                        gPlayer_UpdatePhysicsAndCamera_Flag = 1;
                        player_data->vertical_velocity = 0.0f;
                        break;
                    }
                }
                player_data->turn_rate = Ai_ClampStickAxis((((fwd_in * 32.0f) - player_data->turn_rate) * 0.1f) + player_data->turn_rate, 32.0f);
                aim_yaw = gPlayer_UpdatePhysicsAndCamera_State_2 + player_data->turn_rate;
                gPlayer_UpdatePhysicsAndCamera_State_2 = aim_yaw;
                if (Ai_IsNearZeroInput(player_data->turn_rate)) {
                    actor->rot.y = aim_yaw + 2048.0f;
                }
                actor->pos.x = gPlayer_UpdateViewmodelBob_State_1 + player_data->grapple_start_pos.x + (Math_CosBinaryAngle(aim_yaw) * 0.225f);
                actor->pos.z = gPlayer_UpdateViewmodelBob_State_2 + player_data->grapple_start_pos.z + (Math_SinBinaryAngle(aim_yaw) * 0.225f);
                Player_UpdateMoveInput(actor, v_in, Ai_F32ToS32(Input_ApplyDigitalThresholdY(v_in)));
                lift = Ai_ClampStickAxis((((v_in * 0.12f) - player_data->move_forward_speed) * 0.2f) + player_data->move_forward_speed, 0.12f);
                player_data->move_forward_speed = lift;
                if (lift < 0.0f) {
                    lift *= 1.5f;
                }
                if ((lift > 0.0f && (player_data->grapple_end_pos.y - actor->pos.y) <= 1.5f) ||
                    (lift < 0.0f && (actor->pos.y - player_data->grapple_start_pos.y) <= 1.5f)) {
                    lift = 0.0f;
                }
                actor->pos.y += lift;
                player_data->vertical_velocity = 0.0f;
                (void)yaw_target;
            } else if (gPlayer_UpdatePhysicsAndCamera_Flag == 1) {
                f32 step = Player_ComputeAngleStep(actor->rot.y, gPlayer_UpdatePhysicsAndCamera_State_2 + 2048.0f, 64.0f);
                actor->rot.y += step;
                if (step == 0.0f) {
                    gPlayer_UpdatePhysicsAndCamera_Flag = 0;
                }
                player_data->vertical_velocity = 0.0f;
            } else {
                player_data->vertical_velocity = 0.0f;
            }
            break;

        case AI_ACTION_VEHICLE_EXIT:
            {
                AiActor *scan = player_data->turret_actor;
                s32 need_search = 0;

                if (scan == NULL) {
                    need_search = 1;
                    scan = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead()));
                } else {
                    scan = scan->list_next;
                    if (Stats_GetCounterD(player_idx, 0x12) != 0) {
                        AiCameraState *cam = Ai_GetCamera(player_idx);
                        player_data->turret_actor = NULL;
                        Player_SetWeaponState(actor, 0);
                        player_data->gadget_overlay_id = 0U;
                        actor->anim_state->previous_weapon = actor->anim_state->current_weapon;
                        actor->anim_state->pending_weapon = (s8)player_data->saved_weapon_slot;
                        gRender_DrawFrameScene_Buffer_1[0] |= 0x21U;
                        VisualComponent_SetDepthLayer(player_data->viewmodel, player_idx);
                        actor->prev_pos = actor->pos;
                        cam->world_pos = actor->prev_pos;
                        cam->focus_pos = cam->world_pos;
                        cam->room = actor->room;
                        Stats_SetWeaponUsedFlag(player_idx, 0x12);
                        break;
                    }
                    if (Stats_GetCounterD(player_idx, 0xE) != 0) {
                        need_search = 1;
                    }
                }
                if (need_search != 0) {
                    while (scan != NULL) {
                        if (scan->type == AI_ACTOR_KIND_SKI_GATE || scan->type == AI_ACTOR_KIND_SKI_POLE_OR_VEHICLE) {
                            player_data->turret_actor = scan;
                            break;
                        }
                        scan = scan->list_next;
                    }
                }
                if (scan == NULL) {
                    player_data->turret_actor = NULL;
                } else {
                    player_data->gadget_overlay_id = 3U;
                }
            }
            break;

        case AI_ACTION_FREEFALL_OR_SLIDE:
            {
                f32 pitch_deg = actor->rot.x - (player_data->lean_pitch * 1024.0f);
                f32 fwd_in = Stats_ComputeAccuracyRatio(player_idx, 0, 1);
                AiRoomMeta *rmeta = start_room->meta;
                f32 bob_x;
                f32 bob_z;
                f32 bob_phase;
                f32 turn_in;
                f32 strafe_in;
                f32 s_y;
                f32 crouch_or_swim;
                s32 swim_dir = 0;
                Vec3f swim_vec;
                f32 strafe_rate = 0.05f;
                f32 abs_fwd_rate = 0.05f;

                if (actor->pos.y >= (rmeta->floor_height + 0.3f)) {
                    Player_SetWeaponState(actor, 0);
                    delta_pitch = 0.0f;
                    actor->rot.x = 0.0f;
                    player_data->lean_state = 2;
                    break;
                }
                if ((actor->anim_state->motion_flags & 0x1U) != 0U) {
                    break;
                }
                bob_x = Ai_GetGlobalVec3(&gPlayer_UpdatePhysicsAndCamera_VecBuf_1)[0];
                bob_z = Ai_GetGlobalVec3(&gPlayer_UpdatePhysicsAndCamera_VecBuf_2)[0];
                delta_x -= bob_x;
                delta_z -= bob_z;
                bob_phase = gPlayer_Respawn_State_1;
                {
                    f32 c3 = Math_CosRadians(bob_phase * 3.0f);
                    f32 s1 = Math_SinRadians(bob_phase);
                    f32 s3 = Math_SinRadians(bob_phase * 3.0f);
                    f32 new_bx = c3 * s1 * 0.1f;
                    f32 new_bz = s3 * (Math_SinRadians(bob_phase) * 0.1f);

                    gPlayer_Respawn_State_1 = bob_phase + 0.01f;
                    Ai_GetGlobalVec3(&gPlayer_UpdatePhysicsAndCamera_VecBuf_1)[0] = new_bx;
                    Ai_GetGlobalVec3(&gPlayer_UpdatePhysicsAndCamera_VecBuf_2)[0] = new_bz;
                    delta_x += new_bx;
                    delta_z += new_bz;
                }
                turn_in = Stats_ComputeAccuracyRatio(player_idx, 4, 5);
                player_data->turn_rate = Ai_ClampStickAxis((((turn_in * 32.0f) - player_data->turn_rate) * 0.1f) + player_data->turn_rate, 32.0f);
                gPlayer_UpdatePhysicsAndCamera_Value -= (gAi_ExecuteWeaponShot_Buffer[0] != 0U) ? (player_data->turn_rate * 2.0f) : player_data->turn_rate;
                if (Stats_GetCounterA(player_idx, 0x16) != 0 || Stats_GetCounterA(player_idx, 0xC) != 0) {
                    swim_dir = 1;
                } else if (Stats_GetCounterA(player_idx, 0x17) != 0 || Stats_GetCounterA(player_idx, 0xD) != 0) {
                    swim_dir = -1;
                }
                {
                    f32 v_target = (f32)swim_dir * 0.05f;
                    player_data->swim_pitch_speed = Ai_ClampStickAxis(((v_target - player_data->swim_pitch_speed) * 0.05f) + player_data->swim_pitch_speed, 0.05f);
                }
                Vec3_FromSphericalAngles(&swim_vec, player_data->swim_pitch_speed, actor->rot.y * 0.0015339808f, (pitch_deg * 0.0015339808f) - 1.5707964f);
                delta_x += swim_vec.x;
                delta_y -= swim_vec.y;
                delta_z += swim_vec.z;
                strafe_in = Stats_ComputeAccuracyRatio(player_idx, 2, 3) * strafe_rate;
                player_data->move_strafe_speed = Ai_ClampStickAxis(((strafe_in - player_data->move_strafe_speed) * strafe_rate) + player_data->move_strafe_speed, strafe_rate);
                delta_x += player_data->move_strafe_speed * Math_CosBinaryAngle(actor->rot.y + 1024.0f);
                delta_z += player_data->move_strafe_speed * Math_SinBinaryAngle(actor->rot.y + 1024.0f);
                player_data->move_forward_speed = Ai_ClampStickAxis((((fwd_in * 0.15f) - player_data->move_forward_speed) * abs_fwd_rate) + player_data->move_forward_speed, 0.15f);
                Vec3_FromSphericalAngles(&swim_vec, player_data->move_forward_speed, actor->rot.y * 0.0015339808f, pitch_deg * 0.0015339808f);
                delta_x += swim_vec.x;
                delta_y -= swim_vec.y;
                delta_z += swim_vec.z;
                actor->anim_state->clip_speed = 0.0f;
                s_y = start_room->meta->floor_height - 0.3f;
                if (actor->pos.y < s_y) {
                    if ((actor->pos.y + delta_y) > s_y) {
                        delta_y = s_y - actor->pos.y;
                    }
                } else {
                    crouch_or_swim = actor->anim_state->clip_speed;
                    if (crouch_or_swim < delta_y) {
                        delta_y = crouch_or_swim;
                    }
                }
            }
            break;

        case AI_ACTION_MOUNTED_TURRET:
            {
                AiActor *turret = player_data->turret_actor;
                AiPlayerData *turret_data = Ai_AsPlayerData(turret->data);
                switch ((AiMountedSubState)player_data->mounted_substate) {
                case AI_MOUNTED_ENTER:
                    player_data->saved_hud_flag = Ai_GetMissionHudBlock(player_idx)->hide_hud_flag;
                    Ai_GetMissionHudBlock(player_idx)->hide_hud_flag = 1U;
                    player_data->mounted_substate = AI_MOUNTED_ACTIVE;
                    actor->rot.x = 0.0f;
                    actor->rot.z = 0.0f;
                    actor->rot.y = Ai_GetTurretYaw(turret_data);
                    Anim_StartActorClip(actor, 0x20D);
                    gPlayer_UpdatePhysicsAndCamera_Value = 0.0f;
                    delta_pitch = 0.0f;
                    delta_roll = 0.0f;
                    actor->pos.x = turret->pos.x - (Math_CosBinaryAngle(actor->rot.y) * 1.5f);
                    actor->pos.z = turret->pos.z - (Math_SinBinaryAngle(actor->rot.y) * 1.5f);
                    break;
                case AI_MOUNTED_ACTIVE:
                    actor->pos.x = turret->pos.x - (Math_CosBinaryAngle(turret->rot.y) * 1.5f);
                    actor->pos.z = turret->pos.z - (Math_SinBinaryAngle(turret->rot.y) * 1.5f);
                    actor->rot.y = turret->rot.y;
                    if (Stats_GetCounterD(player_idx, 0x12) != 0) {
                        Ai_GetMissionHudBlock(player_idx)->hide_hud_flag = player_data->saved_hud_flag;
                        player_data->mounted_substate = AI_MOUNTED_EXIT;
                    } else if (Stats_GetCounterB(player_idx, 0xE) != 0) {
                        if (turret->lifecycle_state == AI_LIFECYCLE_DYING) {
                            turret->lifecycle_state = AI_LIFECYCLE_STATE_6;
                        }
                    } else if (turret->lifecycle_state == AI_LIFECYCLE_STATE_7) {
                        turret->lifecycle_state = AI_LIFECYCLE_STATE_8;
                    }
                    break;
                case AI_MOUNTED_EXIT:
                    Player_SetWeaponState(actor, 0);
                    actor->rot.x = 0.0f;
                    player_data->turret_actor->lifecycle_state = AI_LIFECYCLE_WAIT_5;
                    actor->anim_state->previous_weapon = actor->anim_state->current_weapon;
                    actor->anim_state->pending_weapon = (s8)player_data->saved_weapon_slot;
                    break;
                default:
                    break;
                }
            }
            break;

        default:
            break;
        }

        Player_UpdateFootstepTimers(actor);
        if ((actor->anim_state->motion_flags & 0x8U) == 0U) {
            if (player_data->land_sfx_cooldown < 8U) {
                player_data->land_sfx_cooldown += 1U;
            }
        } else if (player_data->land_sfx_cooldown >= 8U) {
            gAi_ExecuteWeaponShot_State_1 |= 0x20000U;
            Sfx_PlayUiSound(0x100);
            player_data->land_sfx_cooldown = 0U;
        } else {
            player_data->land_sfx_cooldown = 0U;
        }

        if (player_data->death_fade_state == AI_DEATH_FADE_IN) {
            if ((actor->anim_state->motion_flags & 0x20U) == 0U && Stats_GetCounterA(player_idx, 0xC) != 0) {
                if ((s32)(s8)player_data->death_fade_ticks < 5) {
                    player_data->death_fade_ticks += 1U;
                    player_data->vertical_velocity = (f32)((f64)player_data->vertical_velocity + 0.36750001832842827);
                } else {
                    player_data->death_fade_state = AI_DEATH_FADE_HOLD;
                }
            } else {
                player_data->death_fade_state = AI_DEATH_FADE_HOLD;
            }
        } else if (player_data->death_fade_state == AI_DEATH_FADE_HOLD) {
            if ((actor->anim_state->motion_flags & 0x8U) != 0U &&
                Stats_GetCounterA(player_idx, 0xC) == 0 &&
                (actor->anim_state->motion_flags & 0x1U) == 0U) {
                player_data->death_fade_state = AI_DEATH_FADE_NONE;
            }
        }

        if (Ai_GetMissionHudBlock(player_idx)->hide_hud_flag == 0U &&
            player_data->lean_state >= 2 && player_data->lean_state < 4) {
            if (player_data->lean_delay_ticks != 0U) {
                player_data->lean_delay_ticks -= 1U;
            } else {
                f32 lean_step = (player_data->lean_target_pitch - player_data->lean_pitch) * 0.15f;
                if (actor->action_mode != AI_ACTION_ON_FOOT || player_data->death_fade_state == AI_DEATH_FADE_NONE) {
                    f32 next_lean = Ai_ClampStickAxis(player_data->lean_pitch + lean_step, 1.0f);
                    player_data->lean_pitch = next_lean;
                    if (Ai_IsNearZeroInput(lean_step) && player_data->lean_state == 2) {
                        player_data->lean_state = 3;
                    }
                }
            }
        }

        if (actor->action_mode == AI_ACTION_ON_FOOT || actor->action_mode == AI_ACTION_JETPACK_OR_GLIDE) {
            delta_x -= player_data->move_delta.x;
            delta_z -= player_data->move_delta.z;
        }
        Vec3_Scale(&player_data->move_delta, 0.8f, &player_data->move_delta);
        actor->pos.x += delta_x;
        actor->pos.y += delta_y;
        actor->pos.z += delta_z;
        actor->rot.y += gPlayer_UpdatePhysicsAndCamera_Value;
        actor->rot.x += delta_pitch;
        actor->rot.z += delta_roll;
    } else if (actor->lifecycle_state == AI_LIFECYCLE_DEAD) {
        if (player_data->scanner_state == AI_SCANNER_FADE_IN) {
            Player_HandleDeath(actor, 2U);
        }
    }

    Anim_AdvanceActorPose(actor);
    Player_UpdateWeaponsAndGadgets(actor);

    if (actor->lifecycle_state == AI_LIFECYCLE_ACTIVE || actor->lifecycle_state == AI_LIFECYCLE_RESPAWNING) {
        s8 regen_timer = (s8)(player_data->health_regen_timer - 1);
        player_data->health_regen_timer = regen_timer;
        if (player_data->display_health < player_data->target_health) {
            player_data->target_health = player_data->display_health;
        }
        if (player_data->target_health < player_data->display_health) {
            player_data->display_health = player_data->target_health;
        }
        if (regen_timer < 0) {
            player_data->health_regen_timer = 0xF;
            if (player_data->display_health < 100) {
                player_data->display_health += 1;
            }
            player_data->target_health = player_data->display_health;
        }
        Player_UpdateCrosshairState(actor);
        Player_UpdateViewmodelIdleSway(actor);
        Hud_UpdatePlayerDisplay(actor);
        if (actor->action_mode != AI_ACTION_MOUNTED_TURRET && actor->action_mode != AI_ACTION_VEHICLE_EXIT) {
            Player_UpdateWeaponCombat(actor, NULL);
        }
        Actor_BroadcastFlagToNearbyRooms(&actor->pos, Ai_RoomAsActorSlotPtr(start_room), (s32)gAi_ExecuteWeaponShot_State_1, (s32)gAi_ExecuteWeaponShot_State_2);
    } else if (actor->lifecycle_state == AI_LIFECYCLE_DYING || actor->lifecycle_state == AI_LIFECYCLE_DEAD) {
        Player_UpdateViewmodelIdleSway(actor);
        Hud_UpdatePlayerDisplay(actor);
    }

    Camera_ApplyWalkingBob(Ai_GetCamera(player_idx), Ai_GetWeaponDef(actor->anim_state->current_weapon)->bob_scale);
    Player_UpdateDualWeaponHands(actor);
}

void Player_UpdateViewmodelEffects(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiRoomNode *room = actor->room;
    s8 player_idx = player_data->player_index;
    AiCameraState *cam = Ai_GetCamera(player_idx);

    if (player_data->gadget_overlay_id == 0U) {
        VisualComponent_SetBlendLayer(actor, player_idx);
        if (actor->action_mode == AI_ACTION_MOUNTED_TURRET) {
            AiActor *turret = player_data->turret_actor;
            cam->fov_y = player_data->view_pitch_offset;
            Camera_SnapToPlayerEye(actor, cam);
            cam->world_pos = turret->pos;
            cam->world_pos.y = (f32)((f64)cam->world_pos.y + 0.42);
        } else {
            f32 eye_target = (gAi_ExecuteWeaponShot_Buffer[0] != 0U) ? 0.55f : 0.0f;
            player_data->crouch_eye_offset = ((eye_target - player_data->crouch_eye_offset) * 0.1f) + player_data->crouch_eye_offset;
            cam->fov_y = player_data->view_pitch_offset;
            Camera_SnapToPlayerEye(actor, cam);
            if (actor->action_mode == AI_ACTION_JETPACK_OR_GLIDE) {
                cam->zoom_blend += 0.040000003f;
                if (cam->zoom_blend > 0.4f) {
                    cam->zoom_blend = 0.4f;
                }
            } else {
                cam->zoom_blend -= 0.040000003f;
                if (cam->zoom_blend < 0.0f) {
                    cam->zoom_blend = 0.0f;
                }
            }
            if ((u32)(actor->lifecycle_state - AI_LIFECYCLE_DYING) < 2U) {
                cam->zoom_blend = 0.0f;
            }
            cam->world_pos.y -= cam->zoom_blend;
            cam->world_pos.y = ((cam->world_pos.y - cam->focus_pos.y) * 0.5f) + cam->focus_pos.y;
        }
    } else if (player_data->gadget_overlay_id == 1U) {
        TwineVisualComponent_SetRenderFlags(actor);
        Camera_OrbitBehindTarget(&actor->pos, &actor->rot, cam, 1.0f, 10.0f);
        Camera_SmoothHeightToActor(actor, cam, 1.0f, 0.0f);
        Camera_AimYawAtActor(actor, cam);
        Camera_SmoothPitchToActor(actor, cam, 1.0f);
        cam->fov_y = 1.0f;
        cam->room = room;
    } else if (player_data->gadget_overlay_id == 2U) {
        TwineVisualComponent_SetRenderFlags(actor);
        cam->world_pos.x = actor->pos.x;
        cam->world_pos.z = actor->pos.z;
        cam->world_pos.y = (f32)((f64)actor->pos.y + 2.0 + (f64)kConstFloat_Level_9D4C);
        cam->pitch_rad = 0.0f;
        cam->yaw_rad = -1.5707964f;
        cam->roll_rad = 0.0f;
        cam->fov_y = 1.0f;
        cam->room = room;
    } else if (player_data->gadget_overlay_id == 3U) {
        AiActor *turret = player_data->turret_actor;
        if (turret != NULL) {
            Vec3f cam_offset;
            s16 euler_s16[3];
            f32 basis[9];

            cam_offset.x = 0.0f;
            cam_offset.y = 0.0f;
            cam_offset.z = -0.2f;
            TwineVisualComponent_SetRenderFlags(actor);
            euler_s16[0] = (s16)(s32)turret->rot.x;
            euler_s16[1] = (s16)(s32)turret->rot.y;
            euler_s16[2] = (s16)(s32)turret->rot.z;
            Math_Matrix3x3FromEulerZYX(euler_s16, basis);
            Math_Matrix3x3TransformVec3InPlace(basis, &cam_offset);
            cam_offset.x += turret->pos.x;
            cam_offset.y += turret->pos.y;
            cam_offset.z += turret->pos.z;
            Vec3_Copy(&cam_offset, &cam->world_pos);
            cam->yaw_rad = turret->rot.x * 0.0015339808f;
            cam->pitch_rad = (turret->rot.y * 0.0015339808f) + 3.1415927f;
            cam->roll_rad = (turret->rot.z * 0.0015339808f) + 3.1415927f;
            cam->fov_y = 1.0f;
            cam->room = turret->room;
        }
    }
}

void Player_UpdateDamageFlash(void *player) {
    AiActor *actor = Ai_AsActor(player);
    AiPlayerData *player_data = Ai_AsPlayerData(actor->data);
    AiOverlayElem *flash = player_data->hit_dir_elem;

    if (flash != NULL) {
        s32 alpha = (s32)(actor->health * 2.55f);
        u32 red_shift;
        u32 blue_green;

        if ((u32)alpha >= 0x100U) {
            alpha = 0xFF;
        }
        red_shift = ((u32)alpha >> 1U) << 16U;
        blue_green = (u32)(0xFF - alpha) | 0x40U;
        flash->rgba_top = red_shift | 0xFF000000U | blue_green;
        flash->rgba_bottom = (red_shift >> 1U) | 0x7F800000U | (blue_green >> 1U);
    }
}
