/* Modular unit level/title_actors: TitleMenuActor_Update, TitleMenuActor_Destroy, TitleMenuActor_Spawn and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void TitleMenuActor_Update(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    if (actor == NULL) {
        return;
    }
    switch ((StageOverlayActorType)actor->actor_type) {
    case STAGE_ACTOR_TYPE_PAUSE_OVERLAY_A:
    case STAGE_ACTOR_TYPE_PAUSE_OVERLAY_B:
        PauseOverlayActor_Update(actor->ext_data, actor);
        break;
    case STAGE_ACTOR_TYPE_TITLE_MENU:
        TitleMenuActor_UpdateState(actor->ext_data, actor);
        break;
    default:
        break;
    }
}

void TitleMenuActor_Destroy(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    if (actor == NULL) {
        return;
    }
    switch ((StageOverlayActorType)actor->actor_type) {
    case STAGE_ACTOR_TYPE_PAUSE_OVERLAY_A:
    case STAGE_ACTOR_TYPE_PAUSE_OVERLAY_B:
        PauseOverlayActor_FreeElements(actor->ext_data);
        break;
    case STAGE_ACTOR_TYPE_TITLE_MENU:
        TitleMenuActor_FreeOverlayArray(actor->ext_data);
        break;
    default:
        break;
    }
}

void *TitleMenuActor_Spawn(s16 menu_slot) {
    StageActorObject *actor;
    TitleMenuActorStateData *state;
    StageOverlayLayoutDesc *legal_desc;
    StageOverlayLayoutDesc *main_logos;
    StageOverlayLayoutDesc *extra_desc;
    StageOverlayLayoutDesc *working_desc;
    StageOverlayLayoutDesc *press_start_desc;
    StageOverlayLayoutDesc *sparkle_desc;
    StageOverlayLayoutDesc *backdrop_desc;
    StageOverlayLayoutDesc *copyright_desc;
    StageSparklePaletteEntry *palette;
    StageMenuOverlayNode *sparkle;
    StageActorObject *bond_actor;
    StageCameraRoomSlot **cam_slots;
    u8 *pixel_bytes;
    s32 i;
    s32 g_val;

    actor = (StageActorObject *)Actor_AllocAndInsertHead(0x48, 0, 0);
    if (actor == NULL) {
        return NULL;
    }
    actor->actor_type = (u16)STAGE_ACTOR_TYPE_TITLE_MENU;
    actor->state_code = (gTitleMenuActor_Spawn_Buffer[0] != 0) ? (s16)TITLE_MENU_STATE_ADVANCE_SPLASH : (s16)TITLE_MENU_STATE_FADE_IN;
    Audio_StopAll();
    Music_RestartCurrentTrack();
    VisualComponent_SetDepthLayer(actor, (s32)(u16)menu_slot);

    state = (TitleMenuActorStateData *)actor->ext_data;
    state->backdrop_overlay = NULL;
    state->bond_model_actor = NULL;
    state->unused_28 = NULL;
    state->title_logo_overlay = NULL;
    state->menu_slot = menu_slot;
    state->sparkle_emitter_overlay = NULL;
    state->sparkle_step_counter = 0U;
    state->sparkle_active_flag = 0U;
    state->legal_overlay = NULL;
    state->press_start_overlay = NULL;

    legal_desc = StageActors_GetTitleLegalDesc();
    legal_desc->menu_slot = menu_slot;
    state->press_start_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(legal_desc);

    main_logos = StageActors_GetTitleMainLogoDescs();
    extra_desc = StageActors_GetTitleExtraDesc();
    working_desc = StageActors_GetTitleWorkingLogoDesc();
    press_start_desc = StageActors_GetTitlePressStartDesc();

    extra_desc->menu_slot = menu_slot;
    *working_desc = main_logos[gTitleMenuActor_Spawn_Counter & 1U];
    working_desc->menu_slot = menu_slot;
    press_start_desc->menu_slot = menu_slot;
    gTitleMenuActor_Spawn_Counter++;

    state->title_logo_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(
        (gTitleMenuActor_Spawn_Buffer[0] != 0) ? press_start_desc : working_desc);

    sparkle_desc = StageActors_GetTitleSparkleDesc();
    sparkle_desc->menu_slot = menu_slot;
    state->sparkle_emitter_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(sparkle_desc);
    pixel_bytes = StageActors_GetStageOverlayPixelBytes(state->sparkle_emitter_overlay);
    if (pixel_bytes != NULL) {
        memset(pixel_bytes, 0,
            (size_t)state->sparkle_emitter_overlay->default_width *
            (size_t)StageMenuOverlay_GetSpriteHeight(state->sparkle_emitter_overlay));
    }

    palette = StageActors_GetSparklePalette();
    for (i = 0; i < 9; i++) {
        sparkle = (StageMenuOverlayNode *)OverlayElement_AllocAndInsert((s32)(u16)menu_slot);
        state->sparkle_overlays[i] = sparkle;
        if (sparkle != NULL) {
            sparkle->text_ptr = palette[i].bytes;
            sparkle->text_len = 0x0B;
            sparkle->style_flags = (sparkle->style_flags & ~0xFCU) | 0x14U;
            g_val = 0x100 - ((i * i) * 2);
            if (g_val < 0) {
                sparkle->color_rgba = 0x00800000;
            } else if (g_val < 0x100) {
                sparkle->color_rgba = (g_val << 8) | 0x00800000;
            } else {
                sparkle->color_rgba = 0x0080FF00;
            }
            sparkle->text_flags = 0x40U;
            sparkle->coord_x = 0xF0U;
            sparkle->coord_y = (s16)((i * 10) + 0x28);
        }
        StageActor_RandomizeFadeColor(palette[i].bytes, 0x0B);
    }

    backdrop_desc = StageActors_GetTitleBackdropDesc();
    backdrop_desc->menu_slot = menu_slot;
    state->backdrop_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(backdrop_desc);

    bond_actor = (StageActorObject *)Actor_AllocAndInsertHead(0, 0, 0);
    state->bond_model_actor = bond_actor;
    if (bond_actor != NULL) {
        bond_actor->actor_type = 0x1FU;
        bond_actor->state_code = 0;
        bond_actor->pos.x = 4.1f;
        bond_actor->pos.y = -3.5f;
        bond_actor->pos.z = -9.0f;
        bond_actor->rot.z = -284.44446f;
        bond_actor->color_r = 0U;
        bond_actor->color_g = 0U;
        bond_actor->color_b = 0U;
        bond_actor->scale = 0.95f;
        ModelAsset_AttachToActor(bond_actor, 2, 0x24);
        VisualComponent_SetDepthLayer(bond_actor, (s32)(u16)menu_slot);
        cam_slots = StageActors_GetCameraSlots();
        ListNode_InsertIntoRoomList(bond_actor, *cam_slots[(u16)menu_slot]->room_head);

        copyright_desc = StageActors_GetTitleCopyrightDesc();
        copyright_desc->menu_slot = menu_slot;
        state->legal_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(copyright_desc);
        TimeCounter_Init(StageActors_GetTitleIdleTimer(), 0x1E);
    }
    return actor;
}

void TitleMenuActor_FadeInOverlay(void *actor_state_ptr, void *actor_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    u8 alpha = StageMenuOverlay_GetAlphaByte(state->title_logo_overlay);
    s32 next_alpha;

    if (alpha < 0xFFU) {
        next_alpha = (s32)alpha + 0x10;
        if (next_alpha >= 0x100) {
            next_alpha = 0xFF;
        }
        StageMenuOverlay_SetAlphaByte(state->title_logo_overlay, (u8)next_alpha);
        StageMenuOverlay_SetAlphaByte(state->sparkle_emitter_overlay, (u8)next_alpha);
        return;
    }
    TwineStageActor_SetStateCode(actor_ptr, (s16)TITLE_MENU_STATE_TICK_INTRO_PROMPT);
}

void TitleMenuActor_TickIntroPrompt(void *actor_state_ptr, void *actor_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    StageOscillatorState *pulse = StageActors_GetPromptPulseState();
    StageMenuOverlayNode *intro_prompt;
    StageMenuOverlayNode *logo;
    u8 alpha;
    s32 next_alpha;

    intro_prompt = StageActors_GetIntroPromptOverlay();
    if (intro_prompt != NULL) {
        if (pulse->step == 0U) {
            alpha = StageMenuOverlay_GetAlphaByte(intro_prompt);
            next_alpha = (s32)alpha - 0x0A;
            if (next_alpha <= 0) {
                StageMenuOverlay_SetAlphaByte(intro_prompt, 0U);
                pulse->step = 1U;
            } else {
                StageMenuOverlay_SetAlphaByte(intro_prompt, (u8)next_alpha);
            }
        } else {
            alpha = StageMenuOverlay_GetAlphaByte(intro_prompt);
            next_alpha = (s32)alpha + 0x0A;
            if (next_alpha >= 0xFF) {
                StageMenuOverlay_SetAlphaByte(intro_prompt, 0xFFU);
                pulse->step = 0U;
            } else {
                StageMenuOverlay_SetAlphaByte(intro_prompt, (u8)next_alpha);
            }
        }
    }
    logo = state->title_logo_overlay;
    alpha = StageMenuOverlay_GetAlphaByte(logo);
    if (alpha != 0U) {
        next_alpha = (s32)alpha - 0x10;
        if (next_alpha < 0) {
            next_alpha = 0;
        }
        StageMenuOverlay_SetAlphaByte(logo, (u8)next_alpha);
        StageMenuOverlay_SetAlphaByte(state->sparkle_emitter_overlay, (u8)next_alpha);
        return;
    }
    TwineStageActor_SetStateCode(actor_ptr, (s16)TITLE_MENU_STATE_FADE_OUT_INTRO);
}

void TitleMenuActor_OpenMainMenu(void *actor_state_ptr, void *actor_ptr) {
    StageMenuController *ctrl = StageActors_GetMenuController();

    (void)actor_state_ptr;
    ctrl->page_table = StageActors_GetAltMenuPageTable();
    Stats_SetWeaponUsedFlag(0, 0x2A);
    Stats_SetWeaponUsedFlag(0, 0x24);
    Stats_SetWeaponUsedFlag(0, 0x23);
    StageMenu_ReplaceOverlaySlot(StageActors_CastSlotAddr(&ctrl->cursor_overlay), 0x26U, 0x24);
    TwineStageActor_SetStateCode(actor_ptr, 9);
    ctrl->scroll_anim_step = 0U;
    StageMenu_SetActivePage(STAGE_MAIN_PAGE_01,
        (s32)((u32)gMenu_OpenMainFrontend_State_5 & ~0xFFU),
        (u16)STAGE_MENU_STATE_PAK_CHECK);
    StageMenu_ClearAlphaAndFocus();
}

void TitleMenuActor_WaitReturnToTitle(void *actor_state_ptr, void *actor_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    (void)state;
    if ((StageMenu_IsAnyInputPressed(0x1024) & 0xFF) != 0) {
        if (actor->state_code != (s16)TITLE_MENU_STATE_START_MISSION) {
            gTitleMenuActor_Spawn_Buffer[0] = 1U;
            TwineStageActor_SetStateCode(actor, (s16)TITLE_MENU_STATE_OPEN_MAIN_MENU);
        }
    }
}

s32 TitleMenuActor_FadeOutOverlay(void *actor_state_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    StageMenuOverlayNode *logo = state->title_logo_overlay;
    StageMenuOverlayNode *sparkle0;
    s32 done = 1;
    s32 alpha;
    s32 next_alpha;
    s32 sparkle_alpha;
    s32 i;

    if (StageMenuOverlay_GetHeightByte(logo) != 0x1CU) {
        alpha = (s32)StageMenuOverlay_GetAlphaByte(logo);
        if (alpha != 0) {
            next_alpha = alpha - 0x20;
            if (next_alpha < 0) {
                next_alpha = 0;
            }
            StageMenuOverlay_SetAlphaByte(logo, (u8)next_alpha);
            done = 0;
        } else {
            OverlayElement_ApplyLayoutDesc(logo, StageActors_GetTitlePressStartDesc());
            done = 0;
        }
    } else {
        alpha = (s32)StageMenuOverlay_GetAlphaByte(logo);
        if (alpha != 0xFF) {
            next_alpha = alpha + 0x10;
            if (next_alpha >= 0x100) {
                next_alpha = 0xFF;
            }
            StageMenuOverlay_SetAlphaByte(logo, (u8)next_alpha);
            StageMenuOverlay_SetAlphaByte(state->press_start_overlay, (u8)next_alpha);
            StageMenuOverlay_SetAlphaByte(state->backdrop_overlay, (u8)next_alpha);
            state->bond_model_actor->color_r = (u8)next_alpha;
            state->bond_model_actor->color_g = (u8)next_alpha;
            state->bond_model_actor->color_b = (u8)next_alpha;
            if ((gTitleMenuActor_Spawn_Counter & 1U) != 0U) {
                StageMenuOverlay_SetAlphaByte(state->sparkle_emitter_overlay, (u8)(0xFF - next_alpha));
            } else {
                StageMenuOverlay_SetAlphaByte(state->sparkle_emitter_overlay, 0U);
            }
            sparkle0 = state->sparkle_overlays[0];
            sparkle_alpha = (s32)StageMenuOverlay_GetAlphaByte(sparkle0) + 8;
            if (sparkle_alpha >= 0x31) {
                sparkle_alpha = 0x30;
            }
            for (i = 0; i < 9; i++) {
                StageMenuOverlay_SetAlphaByte(state->sparkle_overlays[i], (u8)sparkle_alpha);
            }
            done = 0;
        } else {
            gTitleMenuActor_Spawn_Buffer[0] = 0U;
        }
    }
    return done;
}

s32 TitleMenuActor_FadeToBlack(void *actor_state_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    s32 alpha = (s32)StageMenuOverlay_GetAlphaByte(state->title_logo_overlay);
    s32 done = 1;
    s32 next_alpha;
    s32 model_col;
    s32 sparkle_alpha;
    s32 i;

    if (alpha != 0) {
        done = 0;
        next_alpha = alpha - 0x10;
        if (next_alpha < 0) {
            next_alpha = 0;
        }
        StageMenuOverlay_SetAlphaByte(state->title_logo_overlay, (u8)next_alpha);

        next_alpha = (s32)StageMenuOverlay_GetAlphaByte(state->press_start_overlay) - 0x10;
        if (next_alpha < 0) {
            next_alpha = 0;
        }
        StageMenuOverlay_SetAlphaByte(state->press_start_overlay, (u8)next_alpha);

        next_alpha = (s32)StageMenuOverlay_GetAlphaByte(state->backdrop_overlay) - 0x10;
        if (next_alpha < 0) {
            next_alpha = 0;
        }
        StageMenuOverlay_SetAlphaByte(state->backdrop_overlay, (u8)next_alpha);

        model_col = (s32)state->bond_model_actor->color_r - 0x10;
        if (model_col < 0) {
            model_col = 0;
        }
        state->bond_model_actor->color_r = (u8)model_col;
        state->bond_model_actor->color_g = (u8)model_col;
        state->bond_model_actor->color_b = (u8)model_col;

        sparkle_alpha = (s32)StageMenuOverlay_GetAlphaByte(state->sparkle_emitter_overlay) - 8;
        if (sparkle_alpha < 0) {
            sparkle_alpha = 0;
        } else if (sparkle_alpha >= 0x31) {
            sparkle_alpha = 0x30;
        }
        StageMenuOverlay_SetAlphaByte(state->sparkle_emitter_overlay, (u8)sparkle_alpha);

        sparkle_alpha = (s32)StageMenuOverlay_GetAlphaByte(state->sparkle_overlays[0]) - 8;
        if (sparkle_alpha < 0) {
            sparkle_alpha = 0;
        } else if (sparkle_alpha >= 0x31) {
            sparkle_alpha = 0x30;
        }
        for (i = 0; i < 9; i++) {
            StageMenuOverlay_SetAlphaByte(state->sparkle_overlays[i], (u8)sparkle_alpha);
        }
    }
    return done;
}

void TitleMenuActor_TickSparkleEffect(void *actor_state_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    StageMenuOverlayNode *emitter = state->sparkle_emitter_overlay;
    StageSparklePaletteEntry *palette = StageActors_GetSparklePalette();
    s32 i;

    if ((StageMenuOverlay_GetAlphaByte(emitter) != 0U) &&
        (gTitleMenuActor_Spawn_Buffer[0] == 0U) &&
        ((gTitleMenuActor_Spawn_Counter & 1U) != 0U)) {
        TitleMenuActor_SpawnSparkleStep(
            StageActors_GetStageOverlayPixelS8(emitter),
            &state->sparkle_step_counter,
            &state->sparkle_active_flag);
    }
    state->sparkle_step_counter++;
    if (state->sparkle_step_counter >= 0x38U) {
        state->sparkle_step_counter = 0U;
        state->sparkle_active_flag = (state->sparkle_active_flag == 0U) ? 1U : 0U;
    }
    if (gTitleMenuActor_TickSparkleEffect_Counter == 5U) {
        for (i = 0; i < 9; i++) {
            StageActor_RandomizeFadeColor(palette[i].bytes, 0x0B);
        }
        gTitleMenuActor_TickSparkleEffect_Counter = 0U;
    } else {
        gTitleMenuActor_TickSparkleEffect_Counter++;
    }
    if (state->bond_model_actor != NULL) {
        state->bond_model_actor->rot.y += 2.0f;
        if (state->bond_model_actor->rot.y > 4095.0f) {
            state->bond_model_actor->rot.y -= 4095.0f;
        }
    }
}

void TitleMenuActor_UpdateState(void *actor_state_ptr, void *actor_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)actor_state_ptr;
    StageActorObject *actor = (StageActorObject *)actor_ptr;
    StageOverlayLayoutDesc *main_logos;
    StageOverlayLayoutDesc *working_desc;

    TitleMenuActor_TickSparkleEffect(state);
    switch ((TitleMenuActorState)actor->state_code) {
    case TITLE_MENU_STATE_FADE_IN:
        TitleMenuActor_FadeInOverlay(state, actor);
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_FADE_OUT_TO_WAIT:
        if ((TitleMenuActor_FadeToBlack(state) & 0xFF) != 0) {
            TwineStageActor_SetStateCode(actor, (s16)TITLE_MENU_STATE_WAIT_A);
        }
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_WAIT_A:
    case TITLE_MENU_STATE_WAIT_B:
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_ENTER_FADE_OUT:
        TwineStageActor_SetStateCode(actor, (s16)TITLE_MENU_STATE_FADE_OUT_TO_WAIT);
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_ADVANCE_SPLASH:
        TitleMenuActor_FadeOutOverlay(state);
        if (gStageMenu_SetActivePage_Buffer[0] != 0U) {
            TimeCounter_AddTicks(StageActors_GetTitleIdleTimer(), 1);
        }
        if (Mission_GetDifficultyLevel() == 0) {
            TitleMenuActor_WaitReturnToTitle(state, actor);
        } else {
            TimeCounter_SetMinutesAndSeconds(StageActors_GetTitleIdleTimer(), 0, 0);
            TitleMenuActor_WaitReturnToTitle(state, actor);
        }
        break;
    case TITLE_MENU_STATE_TICK_INTRO_PROMPT:
        TitleMenuActor_TickIntroPrompt(state, actor);
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_FADE_OUT_INTRO:
        if ((TitleMenuActor_FadeOutOverlay(state) & 0xFF) != 0) {
            TwineStageActor_SetStateCode(actor, (s16)TITLE_MENU_STATE_ADVANCE_SPLASH);
        }
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_CYCLE_BANNER:
        if ((TitleMenuActor_FadeToBlack(state) & 0xFF) != 0) {
            gTitleMenuActor_Spawn_Counter++;
            main_logos = StageActors_GetTitleMainLogoDescs();
            working_desc = StageActors_GetTitleWorkingLogoDesc();
            *working_desc = main_logos[gTitleMenuActor_Spawn_Counter & 1U];
            gTitleMenuActor_Spawn_Counter++;
            OverlayElement_ApplyLayoutDesc(state->title_logo_overlay, working_desc);
            TwineStageActor_SetStateCode(actor, (s16)TITLE_MENU_STATE_FADE_IN);
        }
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_OPEN_MAIN_MENU:
        TitleMenuActor_OpenMainMenu(state, actor);
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_HOLD_AND_RESET:
        TitleMenuActor_FadeOutOverlay(state);
        TimeCounter_SetMinutesAndSeconds(StageActors_GetTitleIdleTimer(), 0, 0);
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    case TITLE_MENU_STATE_START_MISSION:
        if ((TitleMenuActor_FadeToBlack(state) & 0xFF) != 0) {
            TimeCounter_Reset(StageActors_GetMissionTimer());
            StageMenu_ExitToGameplay();
            gMath_DemoCycleState[0] = 2U;
            Demo_LoadRecordedBuffer();
            MissionState_InitLevel((s8)gMenu_UpdatePauseScreen_Buffer[0], (s32)gOvl_Difficulty[0]);
            return;
        }
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    default:
        TitleMenuActor_WaitReturnToTitle(state, actor);
        break;
    }
}

void TitleMenuActor_FreeOverlayArray(void *overlay_array_ptr) {
    TitleMenuActorStateData *state = (TitleMenuActorStateData *)overlay_array_ptr;
    s32 i;

    if (state->backdrop_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->backdrop_overlay);
    }
    if (state->bond_model_actor != NULL) {
        TwineListNode_UnlinkAndNotify(state->bond_model_actor);
    }
    if (state->title_logo_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->title_logo_overlay);
    }
    if (state->press_start_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->press_start_overlay);
    }
    if (state->sparkle_emitter_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->sparkle_emitter_overlay);
    }
    if (state->legal_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->legal_overlay);
    }
    for (i = 0; i < 9; i++) {
        if (state->sparkle_overlays[i] != NULL) {
            TwineListNode_UnlinkAndNotify(state->sparkle_overlays[i]);
        }
    }
}

void TitleMenuActor_SpawnSparkleStep(s8 *emitter_state, u16 *step_counter, u16 *active_flag) {
    StageMenuOverlayNode *emitter = StageActors_S8ToOverlayNode(emitter_state);
    u8 *pixels;
    s32 x;
    s32 y;
    s32 x_off;
    s32 y_off;
    s32 noise_val;
    s32 avg_val;
    s32 sum_val;
    f32 damped;

    if (emitter == NULL) {
        return;
    }
    pixels = StageActors_GetStageOverlayPixelBytes(emitter);
    gTitleMenuActor_SpawnSparkleStep_State_2 = (s32)emitter->default_width;
    gTitleMenuActor_SpawnSparkleStep_Counter_2 = 0;
    gTitleMenuActor_SpawnSparkleStep_State_3 = (s32)StageMenuOverlay_GetSpriteHeight(emitter);

    if (*step_counter != 0U) {
        do {
            if (*active_flag == 0U) {
                gTitleMenuActor_SpawnSparkleStep_State_1 = (gTitleMenuActor_SpawnSparkleStep_State_2 >> 2) +
                    (s32)(TwineRandom_Next() % (u32)(gTitleMenuActor_SpawnSparkleStep_State_2 >> 1));
            } else {
                gTitleMenuActor_SpawnSparkleStep_State_1 = (s32)*step_counter;
            }
            gTitleMenuActor_SpawnSparkleStep_Counter_1 = (s32)(TwineRandom_Next() & 3U) + 0x1C;
            noise_val = (s32)(TwineRandom_Next() % 255U) - 0x80;
            gTitleMenuActor_SpawnSparkleStep_State_6 = (u32)noise_val;
            avg_val = (noise_val + (s32)(s8)pixels[(gTitleMenuActor_SpawnSparkleStep_Counter_1 * gTitleMenuActor_SpawnSparkleStep_State_2) + gTitleMenuActor_SpawnSparkleStep_State_1]) >> 1;
            gTitleMenuActor_SpawnSparkleStep_State_6 = (u32)avg_val;
            pixels[(gTitleMenuActor_SpawnSparkleStep_Counter_1 * gTitleMenuActor_SpawnSparkleStep_State_2) + gTitleMenuActor_SpawnSparkleStep_State_1] = (u8)avg_val;
            gTitleMenuActor_SpawnSparkleStep_Counter_2++;
        } while (gTitleMenuActor_SpawnSparkleStep_Counter_2 < (s32)*step_counter);
    }

    for (gTitleMenuActor_SpawnSparkleStep_Counter_1 = 0; gTitleMenuActor_SpawnSparkleStep_Counter_1 < gTitleMenuActor_SpawnSparkleStep_State_3; gTitleMenuActor_SpawnSparkleStep_Counter_1++) {
        y = gTitleMenuActor_SpawnSparkleStep_Counter_1 + ((gTitleMenuActor_SpawnSparkleStep_Counter_1 >= 0x1D) ? -1 : 1);
        if (y < 0) {
            y = (y - 1) + gTitleMenuActor_SpawnSparkleStep_State_3;
        } else if (y >= gTitleMenuActor_SpawnSparkleStep_State_3) {
            y = (y + 1) - gTitleMenuActor_SpawnSparkleStep_State_3;
        }
        gTitleMenuActor_SpawnSparkleStep_State_4 = y;

        for (gTitleMenuActor_SpawnSparkleStep_State_1 = 0; gTitleMenuActor_SpawnSparkleStep_State_1 < gTitleMenuActor_SpawnSparkleStep_State_2; gTitleMenuActor_SpawnSparkleStep_State_1++) {
            x = gTitleMenuActor_SpawnSparkleStep_State_1 + ((gTitleMenuActor_SpawnSparkleStep_State_1 <= (gTitleMenuActor_SpawnSparkleStep_State_2 >> 1)) ? 1 : -1);
            if (x < 0) {
                x += gTitleMenuActor_SpawnSparkleStep_State_2;
            } else if (x > gTitleMenuActor_SpawnSparkleStep_State_2) {
                x -= gTitleMenuActor_SpawnSparkleStep_State_2;
            }
            gTitleMenuActor_SpawnSparkleStep_State_5 = x;

            y_off = gTitleMenuActor_SpawnSparkleStep_State_4 * gTitleMenuActor_SpawnSparkleStep_State_2;
            x_off = gTitleMenuActor_SpawnSparkleStep_Counter_1 * gTitleMenuActor_SpawnSparkleStep_State_2;
            sum_val = (s32)pixels[x + y_off] +
                (s32)pixels[x + x_off] +
                (s32)pixels[gTitleMenuActor_SpawnSparkleStep_State_1 + y_off] +
                (s32)pixels[gTitleMenuActor_SpawnSparkleStep_State_1 + x_off];
            gTitleMenuActor_SpawnSparkleStep_State_6 = (u32)sum_val;
            damped = (f32)sum_val * 0.24691357f;
            avg_val = (s32)((u32)damped & 0xFFU);
            gTitleMenuActor_SpawnSparkleStep_Counter_2 = avg_val;
            pixels[gTitleMenuActor_SpawnSparkleStep_State_1 + x_off] = (u8)avg_val;
        }
    }
}
