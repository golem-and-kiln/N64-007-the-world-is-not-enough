/* Modular unit input/cutscene_playback_ops: Cutscene_ExecuteTimelineFrame, Cutscene_Tick. */

#include "game_api.h"
#include "input/controller_and_save.h"

s32 Cutscene_ExecuteTimelineFrame(s32 skip_flag) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneCamera *cam = Input_GetCutsceneCamera();
    const f32 deg_to_12bit = 11.377778f;
    s32 i;

    if (ctx->wait_frames <= 0) {
        s32 reading_stream = 1;

        while (reading_stream != 0) {
            u32 cmd_word = *ctx->stream_pc++;
            u32 cmd_arg = cmd_word >> 8;
            InputCutsceneOpcode opcode = (InputCutsceneOpcode)(cmd_word & 0x3FU);

            switch (opcode) {
            case INPUT_CS_CMD_SET_STAGE:
                ctx->stream_pc++;
                break;

            case INPUT_CS_CMD_CAMERA_POS: {
                InputCutsceneTrack *cam_pos = &ctx->tracks[0x35];
                Vec3f pos;

                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                cam_pos->start_pos = pos;
                cam_pos->end_pos = pos;
                break;
            }

            case INPUT_CS_CMD_CAMERA_POS_STEP: {
                InputCutsceneTrack *cam_pos = &ctx->tracks[0x35];
                Vec3f pos;

                cam_pos->pos_timer = 0;
                cam_pos->pos_duration = (s16)cmd_arg;
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                cam_pos->start_pos = cam_pos->end_pos;
                cam_pos->end_pos = pos;
                cam_pos->prev_pos.x = 999.0f;
                break;
            }

            case INPUT_CS_CMD_SKIP_12_A:
                Cutscene_ResetTrackTransform(0x35, cmd_arg);
                break;

            case INPUT_CS_CMD_CAMERA_TRACK_RESET:
                Cutscene_AdvanceTrackCommand(0x35, cmd_arg);
                break;

            case INPUT_CS_CMD_CAMERA_TARGET_POS: {
                InputCutsceneTrack *cam_tgt = &ctx->tracks[0x36];
                Vec3f pos;

                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                cam_tgt->start_pos = pos;
                cam_tgt->end_pos = pos;
                break;
            }

            case INPUT_CS_CMD_CAMERA_TARGET_STEP: {
                InputCutsceneTrack *cam_tgt = &ctx->tracks[0x36];
                Vec3f pos;

                cam_tgt->pos_timer = 0;
                cam_tgt->pos_duration = (s16)cmd_arg;
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                cam_tgt->start_pos = cam_tgt->end_pos;
                cam_tgt->end_pos = pos;
                cam_tgt->prev_pos.x = 999.0f;
                break;
            }

            case INPUT_CS_CMD_SKIP_12_B:
                Cutscene_ResetTrackTransform(0x36, cmd_arg);
                break;

            case INPUT_CS_CMD_CAMERA_TRACK_ADVANCE:
                Cutscene_AdvanceTrackCommand(0x36, cmd_arg);
                break;

            case INPUT_CS_CMD_CAMERA_FOV_INIT: {
                InputCutsceneTrack *fov_track = &ctx->tracks[0x37];
                f32 fov_val = Input_ReadStreamF32(&ctx->stream_pc);

                fov_track->start_pos.x = fov_val;
                fov_track->start_pos.y = 0.0f;
                fov_track->start_pos.z = 0.0f;
                fov_track->end_pos.x = fov_val;
                fov_track->end_pos.y = 0.0f;
                fov_track->end_pos.z = 0.0f;
                break;
            }

            case INPUT_CS_CMD_CAMERA_FOV_LERP: {
                InputCutsceneTrack *fov_track = &ctx->tracks[0x37];
                f32 fov_val;

                fov_track->pos_timer = 0;
                fov_track->pos_duration = (s16)cmd_arg;
                fov_val = Input_ReadStreamF32(&ctx->stream_pc);
                fov_track->end_pos.x = fov_val;
                fov_track->end_pos.y = 0.0f;
                fov_track->end_pos.z = 0.0f;
                break;
            }

            case INPUT_CS_CMD_PROP_A:
            case INPUT_CS_CMD_PROP_B:
            case INPUT_CS_CMD_PROP_C: {
                u32 prop_word = *ctx->stream_pc++;
                u8 parent_idx = (u8)((prop_word >> 8) & 0xFFU);
                u8 model_id = (u8)(prop_word & 0xFFU);
                Vec3f pos;
                Vec3f rot;
                u32 track_idx;
                s16 dur;
                InputCutsceneTrack *track;
                InputCutsceneActor *actor;

                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                rot.x = Input_ReadStreamF32(&ctx->stream_pc);
                rot.y = Input_ReadStreamF32(&ctx->stream_pc) + 180.0f;
                rot.z = Input_ReadStreamF32(&ctx->stream_pc);
                track_idx = cmd_arg & 0xFFU;
                dur = (s16)(cmd_arg >> 8);
                (void)dur;
                track = &ctx->tracks[track_idx];
                actor = track->actor;
                if (actor == NULL) {
                    actor = Actor_AllocAndInsertHead(0, (s32)(uintptr_t)(&pos), 0);
                    if (actor != NULL) {
                        track->actor = actor;
                        actor->sub_type = 0;
                        actor->actor_type = 0x46;
                        actor->rot.x = rot.x * deg_to_12bit;
                        actor->rot.y = rot.y * deg_to_12bit;
                        actor->rot.z = rot.z * deg_to_12bit;
                        track->parent_track = parent_idx;
                        track->curr_pos = actor->pos;
                        track->end_pos = track->curr_pos;
                        track->start_pos = track->end_pos;
                        Cutscene_InterpolateTrackPose((s16)track_idx);
                        WorldRoom_AssignActorToRoom(Input_GetDefaultRoomHead(), actor, 0);
                        Anim_InitActorRig(actor, model_id, 1, 0);
                        Anim_SetActorAnimProfile(actor, 0);
                        actor->active_flag = 1;
                        track->end_pos = track->start_pos;
                        track->curr_pos = track->end_pos;
                        track->end_rot = actor->rot;
                        track->start_rot = track->end_rot;
                    }
                } else {
                    actor->pos.x = pos.x;
                    if ((cmd_word & 0x80U) != 0U) {
                        actor->pos.y = pos.y;
                    }
                    actor->pos.z = pos.z;
                    actor->rot.x = rot.x * deg_to_12bit;
                    actor->rot.y = rot.y * deg_to_12bit;
                    actor->rot.z = rot.z * deg_to_12bit;
                    track->parent_track = parent_idx;
                    if (parent_idx == 0xFF) {
                        track->end_pos = actor->pos;
                    }
                    track->start_pos = track->end_pos;
                    track->curr_pos = track->start_pos;
                    track->end_rot = actor->rot;
                    track->start_rot = track->end_rot;
                }
                TwineSessionRecord_ResetAndUpdate(actor);
                actor->flags = (actor->flags | 0x2401U) & ~0x40000U;
                break;
            }

            case INPUT_CS_CMD_SET_TRACK_ANIM: {
                u32 track_idx = (cmd_word >> 9) & 0x7FU;
                u32 anim_mode = (cmd_word >> 6) & 3U;
                s16 speed_arg = (s16)(cmd_word >> 16);
                u32 anim_word = *ctx->stream_pc++;
                u32 clip_a = anim_word >> 16;
                u32 clip_b = anim_word & 0xFFFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;

                if (clip_a == 1U && clip_b == 2U) {
                    clip_b = clip_a;
                }
                track->anim_clip_a = (s16)(clip_a - 1U);
                track->anim_speed_arg = speed_arg;
                track->anim_clip_b = (s16)(clip_b - 1U);
                actor->anim->clip_a = track->anim_clip_a;
                actor->anim->clip_b = track->anim_clip_b;
                actor->anim->channel_flags = (actor->anim->channel_flags & ~0xCU) | (anim_mode << 2);
                actor->anim->playback_speed = Anim_GetClipPlaybackSpeed(actor, track->anim_clip_a, track->anim_speed_arg);
                break;
            }

            case INPUT_CS_CMD_MOVE_TRACK_TO: {
                u32 track_idx = cmd_arg & 0xFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                Vec3f pos;

                track->pos_timer = 0;
                track->pos_duration = (s16)(cmd_arg >> 8);
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                actor->pos = track->end_pos;
                track->start_pos = actor->pos;
                track->end_pos = pos;
                track->curr_pos = track->start_pos;
                track->prev_pos.x = 999.0f;
                break;
            }

            case INPUT_CS_CMD_ROTATE_TRACK_TO: {
                u32 track_idx = cmd_arg & 0xFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                Vec3f rot;

                track->rot_timer = 0;
                track->rot_duration = (s16)(cmd_arg >> 8);
                if (track->rot_duration == 0) {
                    track->rot_duration = 1;
                }
                rot.x = Input_ReadStreamF32(&ctx->stream_pc);
                rot.y = Input_ReadStreamF32(&ctx->stream_pc) + 180.0f;
                rot.z = Input_ReadStreamF32(&ctx->stream_pc);
                actor->rot = track->end_rot;
                track->start_rot = actor->rot;
                track->end_rot.x = rot.x * deg_to_12bit;
                track->end_rot.y = rot.y * deg_to_12bit;
                track->end_rot.z = rot.z * deg_to_12bit;
                break;
            }

            case INPUT_CS_CMD_SET_TRACK_POSE: {
                u32 track_idx = cmd_arg & 0xFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                s16 dur = (s16)(cmd_arg >> 8);
                Vec3f rot;
                Vec3f pos;

                track->rot_timer = 0;
                track->rot_duration = (dur != 0) ? dur : 1;
                rot.x = Input_ReadStreamF32(&ctx->stream_pc);
                rot.y = Input_ReadStreamF32(&ctx->stream_pc) + 180.0f;
                rot.z = Input_ReadStreamF32(&ctx->stream_pc);
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                actor->pos.x = track->end_pos.x;
                actor->pos.z = track->end_pos.z;
                actor->rot = track->end_rot;
                track->start_rot = actor->rot;
                track->end_rot.x = rot.x * deg_to_12bit;
                track->end_rot.y = rot.y * deg_to_12bit;
                track->end_rot.z = rot.z * deg_to_12bit;
                track->pos_timer = 0;
                track->pos_duration = track->rot_duration;
                track->start_pos = actor->pos;
                track->end_pos.x = pos.x;
                track->end_pos.y = actor->pos.y;
                track->end_pos.z = pos.z;
                track->curr_pos = track->start_pos;
                break;
            }

            case INPUT_CS_CMD_SPAWN_ACTOR_A:
            case INPUT_CS_CMD_SPAWN_ACTOR_B: {
                u32 parent_idx = cmd_arg >> 18;
                u32 bank_idx = (cmd_arg >> 8) & 0x3FFU;
                u32 track_idx = cmd_arg & 0xFFU;
                u16 model_id;
                Vec3f pos;
                Vec3f rot;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor;

                if (parent_idx == 0x3FU) {
                    parent_idx = 0xFFU;
                }
                model_id = *(const u16 *)(OpaquePtr)(uintptr_t)(u32)((s32)(*ctx->stream_pc++));
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                rot.x = Input_ReadStreamF32(&ctx->stream_pc);
                rot.y = Input_ReadStreamF32(&ctx->stream_pc);
                rot.z = -Input_ReadStreamF32(&ctx->stream_pc);
                actor = track->actor;
                if (actor == NULL) {
                    s32 is_laser = (bank_idx == 0U && model_id == 0x160U) ? 1 : 0;

                    actor = Actor_AllocAndInsertHead(is_laser != 0 ? 0x50 : 0, (s32)(uintptr_t)(&pos), 0);
                    if (actor != NULL) {
                        track->actor = actor;
                        actor->sub_type = 0;
                        actor->actor_type = 0x1F;
                        actor->rot.x = rot.x * deg_to_12bit;
                        actor->rot.y = rot.y * deg_to_12bit;
                        actor->rot.z = rot.z * deg_to_12bit;
                        ModelAsset_AttachToActor(actor, (s32)bank_idx, (s32)model_id);
                        if ((actor->model->flags_48 & 0x10U) != 0U) {
                            actor->scale = 0.015625f;
                        }
                        track->parent_track = (u8)parent_idx;
                        track->end_scale = actor->scale;
                        track->start_scale = actor->scale;
                        track->start_pos = actor->pos;
                        track->end_pos = actor->pos;
                        track->curr_pos = actor->pos;
                        Cutscene_InterpolateTrackPose((s16)track_idx);
                        WorldRoom_AssignActorToRoom(Input_GetDefaultRoomHead(), actor, 0);
                        if (is_laser != 0) {
                            Input_SetLaserTarget(actor);
                            Ovl03_Mission_InitParticleEmitter(actor);
                        }
                        if ((bank_idx == 1U || bank_idx == 3U) && model_id == 0x167U) {
                            gCutscene_UpdatePlayback_Flag_2 = (s32)(uintptr_t)(actor);
                            Cutscene_InitSubtitleActors((s32)(uintptr_t)(actor));
                        }
                        track->end_pos = track->start_pos;
                        track->curr_pos = track->end_pos;
                        track->end_rot = actor->rot;
                        track->start_rot = track->end_rot;
                    }
                } else {
                    actor->prev_pos = pos;
                    actor->pos = actor->prev_pos;
                    actor->rot.x = rot.x * deg_to_12bit;
                    actor->rot.y = rot.y * deg_to_12bit;
                    actor->rot.z = rot.z * deg_to_12bit;
                    ModelAsset_AttachToActor(actor, (s32)bank_idx, (s32)model_id);
                    if ((actor->model->flags_48 & 0x10U) != 0U) {
                        actor->scale = 0.015625f;
                    }
                    track->parent_track = (u8)parent_idx;
                    if (parent_idx == 0xFFU) {
                        track->end_pos = actor->pos;
                    }
                    track->start_pos = track->end_pos;
                    track->curr_pos = track->start_pos;
                    track->end_rot = actor->rot;
                    track->start_rot = track->end_rot;
                }
                if (actor != NULL) {
                    actor->flags = (actor->flags | 1U) & ~0x40000U;
                }
                break;
            }

            case INPUT_CS_CMD_MOVE_TRACK_POS: {
                u32 track_idx = cmd_arg & 0xFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                Vec3f pos;

                track->pos_timer = 0;
                track->pos_duration = (s16)(cmd_arg >> 8);
                pos.x = Input_ReadStreamF32(&ctx->stream_pc);
                pos.y = Input_ReadStreamF32(&ctx->stream_pc);
                pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
                actor->pos = track->end_pos;
                track->start_pos = actor->pos;
                track->end_pos = pos;
                track->curr_pos = track->start_pos;
                track->prev_pos.x = 999.0f;
                break;
            }

            case INPUT_CS_CMD_ROTATE_TRACK_EULER: {
                u32 track_idx = cmd_arg & 0xFFU;
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                Vec3f rot;

                track->rot_timer = 0;
                track->rot_duration = (s16)(cmd_arg >> 8);
                rot.x = Input_ReadStreamF32(&ctx->stream_pc);
                rot.y = Input_ReadStreamF32(&ctx->stream_pc);
                rot.z = -Input_ReadStreamF32(&ctx->stream_pc);
                actor->rot = track->end_rot;
                track->start_rot = actor->rot;
                track->end_rot.x = rot.x * deg_to_12bit;
                track->end_rot.y = rot.y * deg_to_12bit;
                track->end_rot.z = rot.z * deg_to_12bit;
                break;
            }

            case INPUT_CS_CMD_SET_TRACK_SCALE: {
                u32 track_idx = cmd_arg & 0xFFU;
                s16 dur = (s16)(cmd_arg >> 8);
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                f32 scale_val = Input_ReadStreamF32(&ctx->stream_pc);

                if (dur == 0) {
                    track->end_scale = scale_val;
                    actor->scale = scale_val;
                } else {
                    track->scale_timer = 0;
                    track->scale_duration = dur;
                    actor->scale = track->end_scale;
                    track->start_scale = track->end_scale;
                    track->end_scale = scale_val;
                }
                break;
            }

            case INPUT_CS_CMD_SET_TRACK_ALPHA: {
                u32 track_idx = cmd_arg & 0xFFU;
                s16 dur = (s16)(cmd_arg >> 8);
                InputCutsceneTrack *track = &ctx->tracks[track_idx];
                InputCutsceneActor *actor = track->actor;
                u32 rgba = *ctx->stream_pc++;
                u8 alpha_byte = (u8)(rgba >> 24);

                actor->color_r = (u8)(rgba & 0xFFU);
                actor->color_g = (u8)((rgba >> 8) & 0xFFU);
                actor->color_b = (u8)((rgba >> 16) & 0xFFU);
                if (dur == 0) {
                    f32 alpha_f = (f32)alpha_byte;
                    track->end_alpha = alpha_f;
                    actor->color_a = (u8)(s32)alpha_f;
                } else {
                    track->alpha_timer = 0;
                    track->alpha_duration = dur;
                    actor->color_a = (u8)(s32)track->end_alpha;
                    track->start_alpha = track->end_alpha;
                    track->end_alpha = (f32)alpha_byte;
                }
                break;
            }

            case INPUT_CS_CMD_SKIP_12_C:
                Cutscene_ResetTrackTransform((s32)(cmd_arg & 0xFFU), cmd_arg);
                break;

            case INPUT_CS_CMD_ADVANCE_TRACK_POS:
                Cutscene_AdvanceTrackCommand((s32)(cmd_arg & 0xFFU), cmd_arg);
                break;

            case INPUT_CS_CMD_CAMERA_FADE: {
                InputCutsceneTrack *fade_track = &ctx->tracks[0x34];
                f32 inv_255 = 1.0f / 255.0f;

                fade_track->pos_timer = 0;
                fade_track->pos_duration = (s16)cmd_arg;
                fade_track->start_pos.x = (f32)(s32)(*ctx->stream_pc++) * inv_255;
                fade_track->start_pos.y = 0.0f;
                fade_track->start_pos.z = 0.0f;
                fade_track->end_pos.x = (f32)(s32)(*ctx->stream_pc++) * inv_255;
                fade_track->end_pos.y = 0.0f;
                fade_track->end_pos.z = 0.0f;
                break;
            }

            case INPUT_CS_CMD_HUD_REMAINING_SEC:
                if (skip_flag == 0) {
                    Hud_ShowRemainingSeconds((s32)(cmd_word >> 17), (s32)((cmd_word >> 6) & 0x7FFU));
                }
                break;

            case INPUT_CS_CMD_TRACK_SOUND_OR_VFX: {
                u32 sound_word = *ctx->stream_pc++;
                u8 mode_byte = (u8)((sound_word >> 16) & 0xFFU);
                u8 pan_byte = (u8)((sound_word >> 8) & 0xFFU);
                u8 target_track_idx = (u8)(sound_word & 0xFFU);
                u32 sfx_id = cmd_arg >> 8;
                u8 flag_byte = (u8)(cmd_arg & 0xFFU);
                InputCutsceneTrack *target_track = &ctx->tracks[target_track_idx];

                if (skip_flag != 0) {
                    target_track->voice_handle = -1;
                } else if (mode_byte == 0xFFU) {
                    target_track->voice_handle = Sfx_Play2D((s32)sfx_id, (s32)flag_byte, (s32)pan_byte);
                } else {
                    const u8 *min_dists = Input_GetSfxMinDistTable();
                    const u8 *max_dists = Input_GetSfxMaxDistTable();

                    target_track->loop_state_byte_e4 = 0;
                    target_track->loop_state_byte_e2 = 0;
                    target_track->loop_sfx_id = (u16)sfx_id;
                    target_track->loop_state_byte_e3 = 0;
                    target_track->loop_state_byte_e5 = flag_byte;
                    target_track->loop_state_byte_e6 = 1;
                    target_track->sfx_min_dist = (f32)min_dists[sfx_id];
                    target_track->loop_handle = -1;
                    target_track->sound_track_ref = mode_byte;
                    target_track->loop_min_dist = 1000.0f;
                    target_track->loop_max_dist = 1000.0f;
                    target_track->sfx_max_dist = (f32)max_dists[sfx_id];
                }
                break;
            }

            case INPUT_CS_CMD_STOP_TRACK_SOUND: {
                InputCutsceneTrack *track = &ctx->tracks[cmd_arg];

                if (track->voice_handle != -1) {
                    Sfx_StopVoiceAndUnregister(track->voice_handle);
                    track->voice_handle = -1;
                }
                if (track->loop_sfx_id != 0U) {
                    Sfx_StopLoopingChannel(&track->loop_handle);
                    track->loop_sfx_id = 0;
                }
                break;
            }

            case INPUT_CS_CMD_HUD_OBJECTIVE_TIMER:
                if (skip_flag == 0) {
                    Hud_ShowObjectiveTimer((s32)(cmd_arg >> 8));
                }
                break;

            case INPUT_CS_CMD_RESTART_MUSIC:
                Input_RestartMusicTrackId((s32)(cmd_arg >> 8));
                break;

            case INPUT_CS_CMD_STOP_MUSIC:
                Music_StopCurrentTrack();
                break;

            case INPUT_CS_CMD_SPECIAL_EVENT: {
                u32 event_code = cmd_arg & 0xFFU;

                if (event_code >= 1U && event_code <= 0x2EU) {
                    Input_GetEntitySlotFlags()[cmd_arg] = 1;
                } else {
                    switch ((InputCutsceneSpecialEvent)event_code) {
                    case INPUT_CS_EVENT_EXPLOSION_SHAKE:
                        if (skip_flag == 0) {
                            Sfx_PlayAtPosById(0xF6, (OpaquePtr)(&cam->pos));
                            Camera_ApplyExplosionShake(&cam->pos, 0.005f);
                        }
                        break;

                    case INPUT_CS_EVENT_SET_CAMERA_RETRACK:
                        if (skip_flag == 0) {
                            gCutscene_UpdatePlayback_Flag_1 = 1;
                        }
                        break;

                    case INPUT_CS_EVENT_RESPAWN_GUARDS:
                        if (gCutscene_BeginLoad_Buffer_1[0] != 0) {
                            InputCutsceneActor *cs_player = Input_GetCutscenePlayer();
                            s32 trk_idx;

                            for (trk_idx = 0; trk_idx < 0x38; trk_idx++) {
                                InputCutsceneActor *actor = ctx->tracks[trk_idx].actor;

                                if (actor != NULL && actor->anim != NULL) {
                                    u8 action = actor->anim->action_type;

                                    if (action >= 0xB && action < 0x13) {
                                        actor->rot.z = 0.0f;
                                        actor->rot.x = 0.0f;
                                        Player_Respawn(cs_player, &actor->pos, &actor->rot);
                                    }
                                }
                            }
                        }
                        break;

                    case INPUT_CS_EVENT_SPAWN_GUARD_EFFECT:
                        if (gCutscene_BeginLoad_Buffer_1[0] != 0) {
                            Cutscene_SpawnTrackEffect((s32)((cmd_arg >> 8) & 0xFFU), 1, 4, 0);
                        }
                        break;

                    case INPUT_CS_EVENT_SPAWN_GUARD_ALT:
                        if (gCutscene_BeginLoad_Buffer_1[0] != 0) {
                            Cutscene_SpawnTrackEffect(2, 0xC, 0, 2);
                        }
                        break;

                    case INPUT_CS_EVENT_APPLY_ANIM_PROFILE: {
                        InputCutsceneActor *target_actor = ctx->tracks[cmd_arg >> 16].actor;

                        if (target_actor != NULL && target_actor->anim != NULL) {
                            u32 profile_id = Cutscene_GetStageStartId((cmd_arg >> 8) & 0xFFU);

                            Anim_SetActorAnimProfile(target_actor, (s8)profile_id);
                            if ((target_actor->anim->channel_flags & 0x10000U) != 0U) {
                                Anim_ReplayCurrentClip(target_actor);
                            }
                        }
                        break;
                    }

                    case INPUT_CS_EVENT_FAIL_OR_TRANSITION:
                        if (ctx->cutscene_id == 0x23) {
                            LevelLoader_RequestStageTransition(0x24);
                        } else {
                            Input_TriggerFailOutcome(8);
                        }
                        break;

                    case INPUT_CS_EVENT_COMPLETE_OBJECTIVE_A:
                        if (gCutscene_UpdatePlayback_Buffer_3[0] == 0) {
                            MissionState_CompleteObjective(0x1A);
                            if ((s8)gOvl_Difficulty[0] > 0 && (s8)gOvl_Difficulty[0] < 3) {
                                MissionState_CompleteObjective(0x17);
                            }
                            Player_ExecuteWeaponCommand(Input_GetCutscenePlayer(), 0, 4);
                        }
                        break;

                    case INPUT_CS_EVENT_SET_LOOK_TARGET:
                        ctx->tracks[(cmd_arg >> 8) & 0xFFU].look_target_track = (u8)(cmd_arg >> 16);
                        break;

                    case INPUT_CS_EVENT_CLEAR_LOOK_TARGET:
                        ctx->tracks[(cmd_arg >> 8) & 0xFFU].look_target_track = 0xFEU;
                        break;

                    case INPUT_CS_EVENT_COMPLETE_OBJECTIVE_B:
                        if (gCutscene_UpdatePlayback_Buffer_3[0] == 0) {
                            MissionState_CompleteObjective(2);
                        }
                        break;

                    case INPUT_CS_EVENT_COMPLETE_OBJECTIVES_C:
                        if (gCutscene_UpdatePlayback_Buffer_3[0] == 0) {
                            MissionState_CompleteObjective(0x17);
                            MissionState_CompleteObjective(1);
                            MissionState_CompleteObjective(0x18);
                        }
                        break;

                    case INPUT_CS_EVENT_ENABLE_TRACK_VFX:
                        ctx->tracks[(cmd_arg >> 8) & 0xFFU].vfx_active = 1;
                        *Input_GetVfxStepCounterPtr() = 0;
                        break;

                    case INPUT_CS_EVENT_DISABLE_TRACK_VFX:
                        ctx->tracks[(cmd_arg >> 8) & 0xFFU].vfx_active = 0;
                        break;

                    case INPUT_CS_EVENT_TRIGGER_FAIL_4:
                        Input_TriggerFailOutcome(4);
                        break;

                    case INPUT_CS_EVENT_DETONATE_CHARGE:
                        if (skip_flag == 0) {
                            InputCutsceneActor *charge_actor = ctx->tracks[10].actor;

                            Gadget_DetonateCharge(charge_actor, &charge_actor->pos.x);
                        }
                        break;

                    case INPUT_CS_EVENT_SPAWN_TRACK_VFX_ACTOR:
                        if (gCutscene_BeginLoad_Buffer_1[0] != 0) {
                            InputCutsceneVfxEntity *vfx = Input_SpawnTrackEffectActor((s32)((cmd_arg >> 8) & 0xFFU), 1, 4, 0);

                            if (vfx != NULL) {
                                InputCutsceneVfxTarget *target = vfx->target;

                                vfx->flags = 0x04000000U;
                                target->flags = (target->flags & 0xFFE1FFFFU) | 0x000E0000U;
                                target->pos = vfx->pos;
                                target->vel_x = 0;
                                target->vel_z = 0;
                                target->vel_y = 0x2A;
                            }
                        }
                        break;

                    case INPUT_CS_EVENT_SET_TRACK_MODEL: {
                        InputCutsceneActor *target_actor = ctx->tracks[(cmd_arg >> 8) & 0xFFU].actor;
                        u32 variant = cmd_arg >> 16;

                        if (variant == 0U) {
                            target_actor->anim->prop_model = (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry(0, 0xF7));
                        } else if (variant == 1U) {
                            target_actor->anim->prop_model = (OpaquePtr)(uintptr_t)(u32)(ModelAsset_GetEntry(1, 0xD5));
                        }
                        break;
                    }

                    case INPUT_CS_EVENT_SET_END_FLAG:
                        gCutscene_UpdatePlayback_Flag_3 = 1;
                        break;

                    default:
                        break;
                    }
                }
                break;
            }

            case INPUT_CS_CMD_WAIT_FRAMES:
                ctx->wait_frames = (s32)cmd_arg - 1;
                reading_stream = 0;
                break;

            case INPUT_CS_CMD_END_STREAM:
                ctx->active_flag = 0;
                reading_stream = 0;
                break;

            case INPUT_CS_CMD_NOP:
            default:
                break;
            }
        }
    } else {
        ctx->wait_frames -= 1;
    }

    for (i = 0; i < 0x38; i++) {
        InputCutsceneTrack *track = &ctx->tracks[i];
        f32 pos_t = (f32)track->pos_timer / (f32)track->pos_duration;

        if (i == 0x35) {
            if (track->prev_pos.x == 999.0f) {
                cam->pos.x = ((track->end_pos.x - track->start_pos.x) * pos_t) + track->start_pos.x;
                cam->pos.y = ((track->end_pos.y - track->start_pos.y) * pos_t) + track->start_pos.y;
                cam->pos.z = ((track->end_pos.z - track->start_pos.z) * pos_t) + track->start_pos.z;
            } else {
                Spline_EvaluateHermite(&track->start_pos, &track->end_pos, &track->prev_pos, &track->next_pos, pos_t, &cam->pos);
            }
            cam->retrack_timer = 0;
        } else if (i == 0x36) {
            Vec3f look_pt;
            Vec3f delta;
            Vec3f pitch_yaw;

            if (track->prev_pos.x == 999.0f) {
                look_pt.x = ((track->end_pos.x - track->start_pos.x) * pos_t) + track->start_pos.x;
                look_pt.y = ((track->end_pos.y - track->start_pos.y) * pos_t) + track->start_pos.y;
                look_pt.z = ((track->end_pos.z - track->start_pos.z) * pos_t) + track->start_pos.z;
            } else {
                Spline_EvaluateHermite(&track->start_pos, &track->end_pos, &track->prev_pos, &track->next_pos, pos_t, &look_pt);
            }
            delta.x = look_pt.x - cam->pos.x;
            delta.y = look_pt.y - cam->pos.y;
            delta.z = look_pt.z - cam->pos.z;
            Vec3_ToPitchYawRadians(&pitch_yaw, delta.x, delta.y, delta.z);
            cam->pitch = -pitch_yaw.x;
            cam->yaw = pitch_yaw.y;
            cam->roll = 3.1415927f;
            if (gCutscene_UpdatePlayback_Flag_1 != 0) {
                Camera_UpdateRoomTracking(cam);
                gCutscene_UpdatePlayback_Flag_1 = 0;
                CutsceneSpline_Spawn(0, 0);
            }
        } else if (i == 0x37) {
            Camera_SetAllFieldOfView(((track->end_pos.x - track->start_pos.x) * pos_t) + track->start_pos.x);
        } else if (i == 0x34) {
            if (skip_flag == 0) {
                Cutscene_UpdateCameraFade(0x34);
            }
        } else {
            InputCutsceneActor *actor = track->actor;

            if (actor != NULL) {
                f32 scale_t;
                f32 alpha_t;
                f32 rot_t;
                s32 rot_start;
                s32 rot_end;
                s32 rot_diff;

                if (track->prev_pos.x == 999.0f) {
                    Vec3f interp_pos;

                    interp_pos.x = ((track->end_pos.x - track->start_pos.x) * pos_t) + track->start_pos.x;
                    interp_pos.y = ((track->end_pos.y - track->start_pos.y) * pos_t) + track->start_pos.y;
                    interp_pos.z = ((track->end_pos.z - track->start_pos.z) * pos_t) + track->start_pos.z;
                    if (track->parent_track == 0xFF) {
                        if (actor->anim != NULL) {
                            actor->pos.x += interp_pos.x - track->curr_pos.x;
                            actor->pos.y += interp_pos.y - track->curr_pos.y;
                            actor->pos.z += interp_pos.z - track->curr_pos.z;
                            actor->anim->clip_distance_xz = Vec3_DistanceXZ(&interp_pos, &track->curr_pos);
                            track->curr_pos = interp_pos;
                            if (actor->model_wrapper != NULL) {
                                actor->anim->anim_bank_mode = actor->model_wrapper->meta->anim_bank_mode;
                                if (skip_flag == 0) {
                                    actor->anim->anim_flags |= 8U;
                                } else {
                                    actor->anim->anim_flags &= (u16)~8U;
                                }
                            }
                            if (track->look_target_track != 0xFF) {
                                Vec3f look_vec;
                                Vec3f *look_ptr = NULL;

                                if (track->look_target_track != 0xFE) {
                                    look_vec = ctx->tracks[track->look_target_track].actor->pos;
                                    look_vec.y += 0.5f;
                                    look_ptr = &look_vec;
                                }
                                Anim_UpdateActorBlendAndHeading(actor, look_ptr, 1, 0x40);
                                Anim_UpdateActorBlendAndHeading(actor, look_ptr, 0, 0xFA);
                            }
                        } else {
                            actor->pos = interp_pos;
                        }
                    } else {
                        track->curr_pos = interp_pos;
                        Cutscene_InterpolateTrackPose((s16)i);
                    }
                } else {
                    Spline_EvaluateHermite(&track->start_pos, &track->end_pos, &track->prev_pos, &track->next_pos, pos_t, &actor->pos);
                }
                actor->flags |= 1U;
                scale_t = (f32)track->scale_timer / (f32)track->scale_duration;
                actor->scale = ((track->end_scale - track->start_scale) * scale_t) + track->start_scale;
                if (track->scale_timer < track->scale_duration) {
                    track->scale_timer++;
                }
                alpha_t = (f32)track->alpha_timer / (f32)track->alpha_duration;
                actor->color_a = (u8)(s32)(((track->end_alpha - track->start_alpha) * alpha_t) + track->start_alpha);
                if (track->alpha_timer < track->alpha_duration) {
                    track->alpha_timer++;
                }
                rot_t = (f32)track->rot_timer / (f32)track->rot_duration;

                rot_start = (s32)track->start_rot.x;
                rot_end = (s32)track->end_rot.x;
                rot_diff = ((rot_end - rot_start) << 20) >> 20;
                actor->rot.x = (f32)rot_start + ((f32)rot_diff * rot_t);

                rot_start = (s32)track->start_rot.y;
                rot_end = (s32)track->end_rot.y;
                rot_diff = ((rot_end - rot_start) << 20) >> 20;
                actor->rot.y = (f32)rot_start + ((f32)rot_diff * rot_t);

                rot_start = (s32)track->start_rot.z;
                rot_end = (s32)track->end_rot.z;
                rot_diff = ((rot_end - rot_start) << 20) >> 20;
                actor->rot.z = (f32)rot_start + ((f32)rot_diff * rot_t);

                if (track->rot_timer < track->rot_duration) {
                    track->rot_timer++;
                }
                if (track->anim_clip_a >= 0) {
                    track->anim_clip_a++;
                    if (track->anim_clip_a > track->anim_clip_b) {
                        track->anim_clip_a = -1;
                    }
                }
                if (track->vfx_active != 0 && *Input_GetVfxStepCounterPtr() <= 0 && skip_flag == 0) {
                    Vec3f vfx_vel;
                    vfx_vel.x = 0.0f;
                    vfx_vel.y = 0.0f;
                    vfx_vel.z = 0.0f;
                    Vfx_SpawnBillboard(
                        (OpaquePtr)(uintptr_t)(u32)(actor->world_root),
                        &actor->pos.x,
                        &actor->rot,
                        &vfx_vel.x,
                        0.2f,
                        1.02f,
                        0,
                        0x1B,
                        0xFB,
                        0x001700D2U,
                        0x80808002U);
                }
            }
            if (track->loop_sfx_id != 0U) {
                Sfx_UpdateLooping3DSound(ctx->tracks[track->sound_track_ref].actor, &track->loop_handle);
            }
        }
        if (track->pos_timer < track->pos_duration) {
            track->pos_timer++;
        }
    }

    if (Input_GetLaserTarget() != NULL) {
        Ovl03_Mission_TickLaserBeam(Input_GetLaserTarget());
    }
    if (gCutscene_UpdatePlayback_Flag_2 != 0) {
        Cutscene_OffsetSubtitleActors();
    }
    {
        s8 *vfx_step = Input_GetVfxStepCounterPtr();
        s8 prev = *vfx_step;

        *vfx_step = (s8)(prev - 1);
        if (prev == 0) {
            *vfx_step = 7;
        }
    }
    if (gCutscene_UpdatePlayback_Flag_3 != 0) {
        gVfx_SpawnTracerSpark_State -= 3;
        if (gVfx_SpawnTracerSpark_State < 0) {
            gVfx_SpawnTracerSpark_State = 0;
        }
    }
    ctx->frame_count++;
    return ctx->active_flag;
}

void Cutscene_Tick(void) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    s32 active = 0;

    if (gCutscene_Tick_Buffer_1[0] != 0 && ctx->active_flag != 0) {
        if (gCutscene_UpdatePlayback_Buffer_1[0] != 0) {
            InputCutsceneTrack *fade_track = &ctx->tracks[0x34];

            Cutscene_UpdateCameraFade(0x34);
            if (fade_track->pos_timer < fade_track->pos_duration) {
                fade_track->pos_timer++;
            }
            gStage_ProfileSlotStats[0] = 1;
            {
                s8 prev_timer = (s8)gCutscene_Tick_Buffer_2[0];
                gCutscene_Tick_Buffer_2[0] = (u8)(prev_timer - 1);
                if (prev_timer > 0) {
                    active = 1;
                } else {
                    gStage_ProfileSlotStats[0] = 0;
                    gCutscene_Tick_Buffer_3[0] = 0;
                    gCutscene_Tick_Buffer_4[0] = 0;
                    gCutscene_Tick_Buffer_5[0] = 0;
                    if (gCutscene_UpdatePlayback_Buffer_1[0] != 2) {
                        while (Cutscene_ExecuteTimelineFrame(1) != 0) {
                        }
                    } else {
                        Player_HandleWeaponHit(Input_GetCutscenePlayer(), 2);
                    }
                }
            }
        } else if (Stats_GetCounterC(0, 0x23) != 0
            && ctx->cutscene_id != 7
            && ctx->cutscene_id != 0x19
            && ctx->cutscene_id != 0x32
            && ctx->cutscene_id != 0x23) {
            active = 1;
            Cutscene_AbortPlayback();
            Music_StopAmbientStream();
            Sfx_StopAllActiveVoices();
            CutsceneSpline_Destroy();
            gCutscene_UpdatePlayback_Buffer_1[0] = 1;
        } else {
            active = Cutscene_ExecuteTimelineFrame(0);
            Cutscene_CheckSkipOnAlert();
        }
    }
    if (active == 0) {
        u32 idx;

        for (idx = 0; idx < 0x38U; idx++) {
            InputCutsceneActor *actor = ctx->tracks[idx].actor;

            if (actor != NULL) {
                actor->state_flags |= 1U;
            }
        }
        GameMode_Set(0x10);
    }
}
