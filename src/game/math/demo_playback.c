/* Modular unit math/demo_playback: Demo_RecordInputFrame, Demo_PlaybackInputFrame, Demo_StopPlayback and helpers. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void Demo_RecordInputFrame(void) {
    TwineDemoInputFrame *frames = MathUtil_GetDemoBuffer();
    s32 frame_idx = gDemo_RecordInputFrame_State;
    TwineDemoInputFrame *slot = &frames[frame_idx];

    slot->buttons_a = gInput_ContPrevButtons;
    slot->buttons_b = gInput_ContPressedButtons;
    slot->stick_x = gInput_ContStickX;
    slot->frame_a = gGame_ResetFrameTimer_Block_1;
    slot->frame_b = gGame_ResetFrameTimer_Block_2;
    slot->stick_y = gInput_ContStickY;

    frame_idx++;
    gDemo_RecordInputFrame_State = frame_idx;
    if (frame_idx >= TWINE_DEMO_MAX_FRAMES) {
        MathUtil_SetDemoMode(TWINE_DEMO_MODE_OFF);
    }
}

void Demo_PlaybackInputFrame(void) {
    TwineDemoInputFrame *frames = MathUtil_GetDemoBuffer();
    TwineDemoInputFrame *slot;
    TwineDemoOverlayElem *overlay;
    s32 next_frame;
    s32 pulse;

    if (((gInput_ContPrevButtons & 0x1000U) != 0U) && (gDemo_PlaybackInputFrame_State == -1)) {
        gDemo_PlaybackInputFrame_State = 0xF;
    }

    slot = &frames[gDemo_RecordInputFrame_State];
    gInput_ContPrevButtons = slot->buttons_a;
    gInput_ContPressedButtons = slot->buttons_b;
    gInput_ContStickX = slot->stick_x;
    gInput_ContStickY = slot->stick_y;
    next_frame = gDemo_RecordInputFrame_State + 1;
    gDemo_RecordInputFrame_State = next_frame;
    gGame_ResetFrameTimer_Block_1 = slot->frame_a;
    gGame_ResetFrameTimer_Block_2 = slot->frame_b;

    if ((next_frame >= TWINE_DEMO_FADE_START) && (gDemo_PlaybackInputFrame_State == -1)) {
        gDemo_PlaybackInputFrame_State = 0xF;
    }
    if (gDemo_PlaybackInputFrame_State != -1) {
        TwineLevelFadeState *fade = MathUtil_GetLevelFadeState();

        fade->fade_alpha = (f32)(gDemo_PlaybackInputFrame_State - 6) * 0.1f;
        gDemo_PlaybackInputFrame_State--;
        if (fade->fade_alpha < 0.0f) {
            fade->fade_alpha = 0.0f;
        }
    }
    if (gDemo_PlaybackInputFrame_State == 0) {
        GameMode_Set(0x11U);
    }

    pulse = gDemo_RecordInputFrame_State & 0x3F;
    if (pulse >= 0x20) {
        pulse = 0x3F - pulse;
    }
    overlay = MathUtil_GetDemoOverlayElem();
    overlay->color_word = (overlay->color_word & ~0xFFU) | (u32)(pulse << 3);
}

void Demo_StopPlayback(void) {
    MathUtil_SetDemoMode(TWINE_DEMO_MODE_OFF);
    SaveData_RestoreConfigBlock();
    Sfx_StopAllActiveVoices();
    Music_StopAmbientStream();
    MissionState_EndLevel(7);
    GameMode_Set(4U);
}

void Demo_StartRecording(void) {
    MathUtil_SetDemoBufferToDefault();
    MathUtil_SetDemoMode(TWINE_DEMO_MODE_RECORD);
    gGame_ResetFrameTimer_Block_1 = 0;
    gGame_ResetFrameTimer_Block_2 = 0;
    gDemo_RecordInputFrame_State = 0;
    gDemo_PlaybackInputFrame_State = -1;
    Random_ResetSeed();
    SaveData_ResetMultiplayerProfile();
    MathUtil_SetDemoCycleState(2U);
}

void Demo_StartPlayback(void) {
    TwineDemoOverlayElem *overlay;
    TwineCameraListener **cameras = MathUtil_GetCameraListeners();
    void *text_ptr;
    f32 cam_val;

    MathUtil_SetDemoBufferToDefault();
    MathUtil_SetDemoMode(TWINE_DEMO_MODE_PLAYBACK);
    gGame_ResetFrameTimer_Block_1 = 0;
    gGame_ResetFrameTimer_Block_2 = 0;
    gDemo_RecordInputFrame_State = 0;
    gDemo_PlaybackInputFrame_State = -1;
    Random_ResetSeed();

    overlay = OverlayElement_AllocAndInsert(4);
    MathUtil_SetDemoOverlayElem(overlay);
    text_ptr = Text_GetStringPtr(0xD, NULL);
    overlay->text_ptr = (s32)(uintptr_t)(text_ptr);
    overlay->text_len = (s16)strlen(text_ptr);
    cam_val = cameras[0]->fov_or_fade;
    overlay->coord_x = (s16)(u32)cam_val;
    overlay->coord_y = 0xB4;
    overlay->text_flags = 0x21U;
    overlay->color_word = 0xFFFF00FFU;

    SaveData_BackupConfigBlock();
    SaveData_ResetMultiplayerProfile();
    Hud_DrawRadarAndMarkers();
    MathUtil_SetDemoCycleState(0U);
}

void Demo_LoadRecordedBuffer(void) {
    Random_ResetSeed();
    if (MathUtil_GetDemoCycleState() == 2U) {
        u8 cycle = MathUtil_GetDemoStageCounter();
        u8 stage_pick = (u8)((cycle % 3U) & 0xFFU);
        s32 rom_addr;

        if (stage_pick == 1U) {
            LevelLoader_RequestStageTransition(TWINE_UTIL_STAGE_MASQUERADE);
            rom_addr = MathUtil_RomSymAsS32(&gRom_DemoBufferSecondaryStart);
        } else if (stage_pick == 2U) {
            LevelLoader_RequestStageTransition(TWINE_UTIL_STAGE_COURIER);
            rom_addr = MathUtil_RomSymAsS32(&gRom_DemoBufferTertiaryStart);
        } else {
            LevelLoader_RequestStageTransition(TWINE_UTIL_STAGE_FALLING_OUT);
            rom_addr = MathUtil_RomSymAsS32(&gRom_DemoBufferPrimaryStart);
        }
        Dma_RomReadSync(MathUtil_ByteOffsetVoidPtr(&gMath_DemoBufferToDefault, 0U), rom_addr, 0x3840U);
        MathUtil_SetDemoStageCounter((u8)(cycle + 1U));
    }
}
