/* Modular unit input/cutscene_playback_core: Cutscene_GetStageStartId, Cutscene_BeginLoad, Cutscene_PlayIntro and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

static void Input_PlayIntroCutscene(s8 cutscene_type);

u32 Cutscene_GetStageStartId(s32 stage_idx) {
    const u8 *stage_starts = Input_GetCutsceneStageStartTable();
    return stage_starts[stage_idx];
}

s32 Cutscene_BeginLoad(s8 cutscene_type, s8 submode) {
    Input_SetCutsceneTriggerActor(NULL);
    Rumble_StopAll();
    gCutscene_BeginLoad_Buffer_2[0] = (u8)cutscene_type;
    gCutscene_BeginLoad_Buffer_1[0] = submode;
    return 1;
}

static void Input_PlayIntroCutscene(s8 cutscene_type) {
    if (Cutscene_BeginLoad(cutscene_type, 0) != 0) {
        GameMode_Set(5);
    }
}

void Cutscene_PlayIntro(void) {
    Input_PlayIntroCutscene(0);
}

void Cutscene_PlayIntroFromMenu(void) {
    gGame_MainLoopTick_Buffer_5[0] = 0;
    if (Cutscene_BeginLoad(0, 1) != 0) {
        GameMode_SetWithSubmode(0xC, 5);
    }
}

void Cutscene_PlayOutro(void) {
    if (Cutscene_BeginLoad(1, 0) != 0) {
        GameMode_Set(6);
    }
}

void Cutscene_PlayOutroFromMenu(void) {
    gGame_MainLoopTick_Buffer_5[0] = 0;
    if (Cutscene_BeginLoad(1, 1) != 0) {
        GameMode_SetWithSubmode(0xC, 6);
    }
}

void Cutscene_FinishAndReturnToGame(void) {
    gGame_MainLoopTick_Buffer_5[0] = 1;
    gCutscene_UpdatePlayback_Buffer_1[0] = 0;
    gAnim_InitActorRig_Buffer[0] = 0;
    Camera_SetAllFieldOfView(60.0f);
    if (gCutscene_BeginLoad_Buffer_1[0] == 0) {
        if (gCutscene_UpdatePlayback_Buffer_2[0] == 0) {
            LevelLoader_RequestStageTransition((s8)gMenu_UpdatePauseScreen_Buffer[0]);
        }
    } else {
        Sfx_StopAllEmitterLoops();
    }
    if (gGame_MainLoopTick_Flag != 0) {
        GameMode_Set(4);
        return;
    }
    if (gCutscene_BeginLoad_Buffer_1[0] == 0) {
        GameMode_Set(1);
        return;
    }
    GameMode_SetWithSubmode(0xD, 1);
}

void Cutscene_CleanupAndUnload(void) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneActor *main_player = Input_GetMainPlayer();
    s16 cutscene_id = ctx->cutscene_id;
    s16 next_cutscene = -1;

    if (gCutscene_BeginLoad_Buffer_1[0] != 0) {
        Memory_FreeTagged(Input_GetCutsceneCamera(), 0xE);
        Input_SetCutsceneCamera(NULL);
        Memory_FreeTagged(ctx->stream_buf, 0x33);
        Memory_FreeTagged(ctx, 0x33);
        Cutscene_UpdateDialogueOverlays(1);
    }
    gAi_ExplosionPlayerBits[0] |= 1U;
    gRender_DrawFrameScene_Buffer_1[0] |= 1U;
    main_player->body_flags &= ~0x100U;
    Anim_SelectInterpolatorMode(0);
    Input_SetCutsceneCtx(NULL);
    if (cutscene_id == 0x26) {
        InputCutsceneActor *cs_player = Input_GetCutscenePlayer();

        if (cs_player != NULL) {
            Player_ClearInventory(cs_player);
        }
        next_cutscene = 0x1C;
    } else if (cutscene_id == 0x20) {
        next_cutscene = 0x1C;
    }
    if (cutscene_id == 0x1C) {
        next_cutscene = 0x1D;
    }
    if (cutscene_id == 0xA) {
        next_cutscene = 0xB;
    }
    if (cutscene_id == 0x11) {
        next_cutscene = 0x13;
    }
    if (cutscene_id == 5) {
        next_cutscene = 0x33;
    }
    if (gCutscene_UpdatePlayback_Buffer_3[0] != 0 && gCutscene_UpdatePlayback_Buffer_1[0] == 0) {
        Input_PlayIntroCutscene((s8)cutscene_id);
        return;
    }
    if (next_cutscene >= 0) {
        if (gCutscene_UpdatePlayback_Buffer_1[0] == 0) {
            Input_PlayIntroCutscene((s8)next_cutscene);
            return;
        }
        if (next_cutscene != 0x13) {
            Input_TriggerFailOutcome(8);
        }
    }
    Cutscene_FinishAndReturnToGame();
}

void Cutscene_AbortPlayback(void) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneTrack *fade_track = &ctx->tracks[0x34];
    Vec3f end_fade = fade_track->end_pos;

    gCutscene_Tick_Buffer_2[0] = 0x17;
    fade_track->pos_duration = 0xF;
    fade_track->end_pos.x = 0.0f;
    fade_track->end_pos.y = 0.0f;
    fade_track->end_pos.z = 0.0f;
    fade_track->pos_timer = 0;
    fade_track->start_pos = end_fade;
    gStage_ProfileSlotStats[0] = 1;
}

void Cutscene_ResetActorPose(void) {
    TwineSessionRecord_ResetAndUpdate(NULL);
}

void Cutscene_UpdateCameraFade(s32 track_idx) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneTrack *track = &ctx->tracks[track_idx];
    InputCutsceneCamera *cam = Input_GetCutsceneCamera();
    f32 start_fade = track->start_pos.x;
    f32 t = (f32)track->pos_timer / (f32)track->pos_duration;
    f32 fade_val = ((track->end_pos.x - start_fade) * t) + start_fade;

    if (fade_val < 0.0f) {
        fade_val = 0.0f;
    } else if (fade_val > 1.0f) {
        fade_val = 1.0f;
    }
    cam->fade_alpha = fade_val;
}

void *Input_SpawnTrackEffectActor(s32 track_idx, s32 effect_id, s32 scale, s32 flags) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneActor *actor = ctx->tracks[track_idx].actor;
    u8 action_type = actor->anim->action_type;
    s32 hearing_pct = (action_type == 0x33) ? 3 : 0;

    return GuardAI_SpawnGuard(
        &actor->pos.x,
        &actor->rot,
        NULL,
        0,
        0,
        0x64,
        0x64,
        0x64,
        effect_id,
        0,
        (s32)action_type,
        scale,
        hearing_pct,
        0,
        flags,
        0);
}

void Cutscene_SpawnTrackEffect(s32 track_idx, s32 effect_id, s32 scale, s32 flags) {
    (void)Input_SpawnTrackEffectActor(track_idx, effect_id, scale, flags);
}

s32 Cutscene_LoadStageSequence(s32 stage_idx, s32 cutscene_kind, s32 actor_slot, s32 flags) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    s16 *bank_list = Input_GetCutsceneBankList();
    const InputCutsceneStageMeta *stage_meta = Input_GetCutsceneStageMetaTable();
    const InputCutscenePropEntry *prop_table = Input_GetCutscenePropTable();
    u32 *pc = ctx->stream_pc;
    s32 bank_count = 0;
    s32 keep_going = 1;

    (void)stage_idx;
    (void)cutscene_kind;
    (void)actor_slot;
    (void)flags;

    gCutscene_UpdatePlayback_State = -1;
    while (keep_going != 0) {
        u32 cmd_word = *pc++;
        s32 cmd_arg = (s32)cmd_word >> 8;
        InputCutsceneOpcode opcode = (InputCutsceneOpcode)(cmd_word & 0x3FU);
        s32 bank_id = -1;
        s32 step_words = 0;

        switch (opcode) {
        case INPUT_CS_CMD_SET_STAGE:
            bank_id = *(const u16 *)(OpaquePtr)(uintptr_t)(u32)((s32)pc[0]);
            gCutscene_UpdatePlayback_State = (s16)bank_id;
            step_words = 1;
            break;

        case INPUT_CS_CMD_CAMERA_FOV_INIT:
        case INPUT_CS_CMD_CAMERA_FOV_LERP:
        case INPUT_CS_CMD_SET_TRACK_ANIM:
        case INPUT_CS_CMD_SET_TRACK_SCALE:
        case INPUT_CS_CMD_SET_TRACK_ALPHA:
        case INPUT_CS_CMD_TRACK_SOUND_OR_VFX:
            step_words = 1;
            break;

        case INPUT_CS_CMD_CAMERA_FADE:
            step_words = 2;
            break;

        case INPUT_CS_CMD_CAMERA_POS:
        case INPUT_CS_CMD_CAMERA_POS_STEP:
        case INPUT_CS_CMD_CAMERA_TRACK_RESET:
        case INPUT_CS_CMD_CAMERA_TARGET_POS:
        case INPUT_CS_CMD_CAMERA_TARGET_STEP:
        case INPUT_CS_CMD_CAMERA_TRACK_ADVANCE:
        case INPUT_CS_CMD_MOVE_TRACK_TO:
        case INPUT_CS_CMD_ROTATE_TRACK_TO:
        case INPUT_CS_CMD_MOVE_TRACK_POS:
        case INPUT_CS_CMD_ROTATE_TRACK_EULER:
        case INPUT_CS_CMD_ADVANCE_TRACK_POS:
            step_words = 3;
            break;

        case INPUT_CS_CMD_SET_TRACK_POSE:
            step_words = 6;
            break;

        case INPUT_CS_CMD_SPAWN_ACTOR_A:
        case INPUT_CS_CMD_SPAWN_ACTOR_B:
            bank_id = *(const u16 *)(OpaquePtr)(uintptr_t)(u32)((s32)pc[0]);
            step_words = 7;
            break;

        case INPUT_CS_CMD_PROP_A:
        case INPUT_CS_CMD_PROP_B:
        case INPUT_CS_CMD_PROP_C:
            bank_id = *prop_table[pc[0] & 0xFFU].model_id_ptr;
            step_words = 7;
            break;

        case INPUT_CS_CMD_SKIP_12_A:
        case INPUT_CS_CMD_SKIP_12_B:
        case INPUT_CS_CMD_SKIP_12_C:
            step_words = 12;
            break;

        case INPUT_CS_CMD_SPECIAL_EVENT:
            if ((cmd_arg & 0xFF) == INPUT_CS_EVENT_APPLY_ANIM_PROFILE) {
                u32 profile_stage = Cutscene_GetStageStartId((cmd_arg >> 8) & 0xFF);
                bank_id = stage_meta[profile_stage].bank_id;
            }
            break;

        case INPUT_CS_CMD_END_STREAM:
            keep_going = 0;
            break;

        case INPUT_CS_CMD_HUD_REMAINING_SEC:
        case INPUT_CS_CMD_STOP_TRACK_SOUND:
        case INPUT_CS_CMD_HUD_OBJECTIVE_TIMER:
        case INPUT_CS_CMD_RESTART_MUSIC:
        case INPUT_CS_CMD_STOP_MUSIC:
        case INPUT_CS_CMD_WAIT_FRAMES:
        case INPUT_CS_CMD_NOP:
        default:
            break;
        }
        if (bank_id >= 0) {
            bank_list[bank_count++] = (s16)bank_id;
        }
        pc += step_words;
    }
    bank_list[bank_count] = -1;
    return 0;
}

void Cutscene_UpdateDialogueOverlays(s32 step_arg) {
    InputCutsceneActor *actor = (OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead());

    while (actor != NULL) {
        switch ((InputCutsceneActorType)actor->actor_type) {
        case INPUT_CS_ACTOR_PLAYER:
        case INPUT_CS_ACTOR_MP_PLAYER:
        case INPUT_CS_ACTOR_SCRIPTED_GUARD:
        case INPUT_CS_ACTOR_GUARD:
            if (step_arg != 0) {
                if (actor->actor_type == INPUT_CS_ACTOR_PLAYER || actor->actor_type == INPUT_CS_ACTOR_MP_PLAYER) {
                    VisualComponent_SetBlendLayer(actor, actor->guard_info->blend_layer);
                } else {
                    TwineVisualComponent_SetRenderFlags(actor);
                }
            } else {
                TwineVisualComponent_ClearRenderFlags(actor);
            }
            break;
        default:
            break;
        }
        actor = actor->next;
    }
}

s32 Cutscene_UpdatePlayback(void) {
    u8 cutscene_type = gCutscene_BeginLoad_Buffer_2[0];
    s8 submode = gCutscene_BeginLoad_Buffer_1[0];
    const u32 *rom_offsets = Input_GetCutsceneRomOffsets();
    InputCutsceneContext *ctx;
    InputCutsceneActor *main_player;
    InputCutsceneActor *trigger_actor;
    InputCutsceneCamera *cam;
    s32 i;

    gCutscene_UpdatePlayback_Buffer_3[0] = (gMenu_UpdatePauseScreen_Buffer[0] == 0x24 && gTitleMenuActor_Spawn_Buffer[0] != 0x1F) ? 1U : 0U;
    Scheduler_FlushTaskQueue();
    if (submode == 0) {
        Audio_StopAll();
        LevelLoader_SetStageAndReset(gCutscene_UpdatePlayback_State);
    } else {
        Music_StopAmbientStream();
        Sfx_StopAllActiveVoices();
    }
    ctx = (OpaquePtr)(uintptr_t)(u32)((s32)Memory_AllocTagged(0x2E74, 0x33));
    Input_SetCutsceneCtx(ctx);
    memset(ctx, 0, 0x2E74);
    ctx->cutscene_id = (s16)cutscene_type;
    ctx->stream_buf = (OpaquePtr)(uintptr_t)(u32)((s32)Memory_AllocTagged(0x8000, 0x33));
    ctx->stream_pc = ctx->stream_buf;
    Dma_RomReadAligned(
        (s32)(uintptr_t)(ctx->stream_buf),
        (s32)(rom_offsets[cutscene_type] + Input_GetCutsceneDataRomBase()),
        0x8000);
    for (i = 0; i < 0x38; i++) {
        InputCutsceneTrack *track = &ctx->tracks[i];

        track->vfx_active = 0;
        track->pos_timer = 1;
        track->pos_duration = 1;
        track->rot_timer = 1;
        track->rot_duration = 1;
        track->scale_timer = 1;
        track->scale_duration = 1;
        track->start_scale = 1.0f;
        track->end_scale = 1.0f;
        track->alpha_timer = 1;
        track->alpha_duration = 1;
        track->start_alpha = 255.0f;
        track->end_alpha = 255.0f;
        track->anim_clip_a = -1;
        track->look_target_track = 0xFF;
        track->prev_pos.x = 999.0f;
        track->parent_track = 0xFF;
        track->voice_handle = -1;
        track->wheel_spin_angle = 0;
        track->loop_sfx_id = 0;
    }
    Input_SetLaserTarget(NULL);
    gCutscene_UpdatePlayback_Flag_2 = 0;
    Cutscene_LoadStageSequence(0, 1, 0x38, -1);
    gAnim_InitActorRig_Buffer[0] = 1;
    main_player = Input_GetMainPlayer();
    if (submode == 0) {
        LevelLoader_BeginStageLoad(gCutscene_UpdatePlayback_State);
        ModelAsset_PreloadBankList(Input_GetCutsceneBankList());
        LevelLoader_FinalizeWorldLink();
        LevelLoader_LoadStageGeometry(main_player->world_root, gCutscene_UpdatePlayback_State);
        LevelLoader_ActivateWorld();
    } else {
        ModelAsset_PreloadBankList(Input_GetCutsceneBankList());
        Cutscene_UpdateDialogueOverlays(0);
    }
    Camera_CreatePlayerSlot(2, (OpaquePtr)(uintptr_t)(u32)(gAi_WorldRootPtr));
    Camera_InitStruct((OpaquePtr)(&gAi_MainHudCam));
    cam = Input_GetCutsceneCamera();
    Camera_SetViewportRect(cam, 160.0f, 120.0f, 320.0f, 180.0f, NULL, 0.0f);
    cam->flags |= 0x10U;
    gAi_ExplosionPlayerBits[0] = (gAi_ExplosionPlayerBits[0] | 4U) & 0xFEU;
    gRender_DrawFrameScene_Buffer_1[0] = (gRender_DrawFrameScene_Buffer_1[0] | 4U) & 0xFEU;
    ctx->tracks[0x34].start_pos.x = 0.0f;
    ctx->tracks[0x34].end_pos.x = 0.0f;
    Cutscene_UpdateCameraFade(0x34);
    gCutscene_Tick_Buffer_1[0] = 1;
    gCutscene_UpdatePlayback_Buffer_1[0] = 0;
    gCutscene_UpdatePlayback_Flag_1 = 0;
    gCutscene_UpdatePlayback_Buffer_2[0] = 0;
    gCutscene_UpdatePlayback_Flag_3 = 0;
    ctx->active_flag = 1;
    Anim_SelectInterpolatorMode(1);
    trigger_actor = Input_GetCutsceneTriggerActor();
    if (trigger_actor != NULL) {
        Input_SetCutsceneTriggerActor(NULL);
        trigger_actor->state_flags |= 1U;
    }
    Cutscene_Tick();
    main_player = Input_GetMainPlayer();
    main_player->body_flags |= 0x40U;
    main_player->pose_mode = 7;
    main_player->body_flags |= 0x100U;
    return 1;
}

void Cutscene_ResetTrackTransform(s32 track_idx, u32 duration_packed) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneTrack *track = &ctx->tracks[track_idx];
    InputCutsceneActor *actor = track->actor;

    track->pos_timer = 0;
    track->pos_duration = (s16)(duration_packed >> 8);
    if (actor != NULL) {
        actor->pos = track->end_pos;
    }
    track->prev_pos.x = Input_ReadStreamF32(&ctx->stream_pc);
    track->prev_pos.y = Input_ReadStreamF32(&ctx->stream_pc);
    track->prev_pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
    track->start_pos.x = Input_ReadStreamF32(&ctx->stream_pc);
    track->start_pos.y = Input_ReadStreamF32(&ctx->stream_pc);
    track->start_pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
    track->end_pos.x = Input_ReadStreamF32(&ctx->stream_pc);
    track->end_pos.y = Input_ReadStreamF32(&ctx->stream_pc);
    track->end_pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
    track->next_pos.x = Input_ReadStreamF32(&ctx->stream_pc);
    track->next_pos.y = Input_ReadStreamF32(&ctx->stream_pc);
    track->next_pos.z = -Input_ReadStreamF32(&ctx->stream_pc);
}

void Cutscene_AdvanceTrackCommand(s32 track_idx, u32 duration_packed) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneTrack *track = &ctx->tracks[track_idx];
    Vec3f new_next;

    track->pos_timer = 0;
    track->pos_duration = (s16)(duration_packed >> 8);
    new_next.x = Input_ReadStreamF32(&ctx->stream_pc);
    new_next.y = Input_ReadStreamF32(&ctx->stream_pc);
    new_next.z = -Input_ReadStreamF32(&ctx->stream_pc);
    track->prev_pos = track->start_pos;
    track->start_pos = track->end_pos;
    track->end_pos = track->next_pos;
    track->next_pos = new_next;
}

void Cutscene_InterpolateTrackPose(s16 track_idx) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneTrack *track = &ctx->tracks[track_idx];
    u8 parent_idx = track->parent_track;

    if (parent_idx != 0xFF) {
        InputCutsceneTrack *parent_track = &ctx->tracks[parent_idx];
        InputCutsceneActor *actor = track->actor;
        InputCutsceneActor *parent_actor = parent_track->actor;
        s16 angles[3];
        Vec3f local_pos;
        Vec3f world_pos;

        if (parent_track->parent_track == 0xFF) {
            angles[0] = (s16)(s32)parent_actor->rot.x;
            angles[1] = (s16)(s32)parent_actor->rot.y;
            angles[2] = (s16)(s32)parent_actor->rot.z;
            Math_Matrix3x3FromEulerZYX(angles, parent_track->parent_matrix);
        }
        local_pos = track->curr_pos;
        Math_Matrix3x3TransformVec3(parent_track->parent_matrix, &local_pos, &world_pos);
        world_pos.x += parent_actor->pos.x;
        world_pos.y += parent_actor->pos.y;
        world_pos.z += parent_actor->pos.z;
        actor->pos = world_pos;
        if (actor->model != NULL) {
            u32 packed_id = actor->model->packed_type_id;
            u32 part_a = (packed_id >> 4) & 0xFFFFU;
            u32 part_b = packed_id >> 20;

            if ((part_b == 0x11CU && part_a == 0x1AU)
                || (part_b == 0x98U && part_a == 3U)
                || (part_b == 0xB1U && part_a == 2U)) {
                f32 dist = Vec3_DistanceApprox(&actor->pos, &actor->prev_pos);

                while (dist > 2.7017698f) {
                    dist -= 2.7017698f;
                }
                track->wheel_spin_angle = (s16)(s32)((f32)track->wheel_spin_angle + ((dist / 2.7017698f) * 4096.0f));
            }
        }
        angles[0] = (s16)(s32)actor->rot.x;
        angles[1] = (s16)(s32)actor->rot.y;
        angles[2] = (s16)(s32)(actor->rot.z + (f32)track->wheel_spin_angle);
        Math_Matrix3x3FromEulerYXZ(angles, track->parent_matrix);
        Math_Matrix3x3MultiplyInPlace(parent_track->parent_matrix, track->parent_matrix);
        actor->track_index = track_idx;
        actor->flags |= 0x40000U;
    }
}

void *Cutscene_GetTrackTransform(void *actor) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneActor *cs_actor = actor;

    return ctx->tracks[cs_actor->track_index].parent_matrix;
}

void Cutscene_InitSubtitleActors(s32 unused_param) {
    InputCutsceneSubtitle *sub_a = Particle_AllocNode();
    InputCutsceneSubtitle *sub_b;
    void *target = (OpaquePtr)(uintptr_t)(u32)(unused_param);

    Input_SetSubtitleActorA(sub_a);
    ModelAsset_SetVisualEntry(sub_a, 0, 0x167);
    sub_a->offset.x = 0.0f;
    sub_a->offset.y = 0.0f;
    sub_a->offset.z = 0.0f;
    ListNode_InsertBeforeOffset8(sub_a, target);

    sub_b = Particle_AllocNode();
    Input_SetSubtitleActorB(sub_b);
    ModelAsset_SetVisualEntry(sub_b, 2, 0x167);
    sub_b->offset.x = 8.1f;
    sub_b->offset.y = 1.67f;
    sub_b->offset.z = -0.35f;
    ListNode_InsertBeforeOffset8(sub_b, target);
}

void Cutscene_OffsetSubtitleActors(void) {
    InputCutsceneSubtitle *sub_a = Input_GetSubtitleActorA();
    InputCutsceneSubtitle *sub_b = Input_GetSubtitleActorB();

    sub_a->pos_x += 800.0f;
    sub_b->pos_y += 800.0f;
}

void Cutscene_CheckSkipOnAlert(void) {
    InputCutsceneContext *ctx = Input_GetCutsceneCtx();
    InputCutsceneActor *guard = Input_GetAlertGuard();
    InputCutsceneActor *cs_player = Input_GetCutscenePlayer();

    if (ctx->cutscene_id == 7 && guard != NULL && guard->guard_info->alert_state == 0x13) {
        if (ctx->tracks[4].actor->pos.z < guard->pos.z) {
            cs_player->alpha_scale = -1.0f;
            Cutscene_AbortPlayback();
            gCutscene_UpdatePlayback_Buffer_1[0] = 2;
        }
    }
}

void Input_TriggerFailOutcome(s32 outcome_code) {
    MissionState_EndLevel(outcome_code);
    gCutscene_UpdatePlayback_Buffer_2[0] = 1;
    gMenu_UpdatePauseScreen_Buffer[0] = 0x24;
}

void Cutscene_TriggerFailState(void) {
    Input_TriggerFailOutcome(0);
}
