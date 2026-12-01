/* Modular unit ai/hud_radar_ops: Hud_DrawRadarAndMarkers, Hud_DrawSplitscreenBorders. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Hud_DrawRadarAndMarkers(void) {
    if (gOsTvType != 0) {
        /* debug sentinel check */
    }
    if (Ai_GetCamera(4) == NULL) {
        Camera_CreatePlayerSlot(4, Ai_GetWorldRootPtr());
    }
    Camera_SetViewportRect(Ai_GetCamera(4), 160.0f, 120.0f, 320.0f, 240.0f, Ai_F32ToPtr(0.0f), 0.0f);
    gAi_MaskCameraVisFlags[0] &= 0xEFU;
    gAi_ExplosionPlayerBits[0] &= 0xEFU;
    Ai_GetCamera(4)->cam_flags |= 0x100U;

    if (Ai_GetCamera(5) == NULL) {
        Camera_CreatePlayerSlot(5, Ai_GetWorldRootPtr());
    }
    Camera_SetViewportRect(Ai_GetCamera(5), 160.0f, 120.0f, 320.0f, 240.0f, Ai_F32ToPtr(0.0f), 0.0f);
    gAi_MaskCameraVisFlags[0] &= 0xDFU;
    gAi_ExplosionPlayerBits[0] &= 0xDFU;
    gRender_DrawFrameScene_Buffer_1[0] |= 0x20U;
    Ai_GetCamera(5)->cam_flags |= 0x100U;

    if (gStageMenu_BootConfig == 0) {
        if (Ai_GetCamera(0) == NULL) {
            Camera_CreatePlayerSlot(0, Ai_GetWorldRootPtr());
        }
        Camera_SetViewportRect(Ai_GetCamera(0), 160.0f, 120.0f, 320.0f, 240.0f, Ai_F32ToPtr(0.0f), 0.0f);
        Mission_SetPauseMode(1);
    } else {
        s32 slot_idx;
        for (slot_idx = 0; slot_idx < gHud_DrawRadarAndMarkers_State; slot_idx++) {
            if (Ai_GetCamera(slot_idx) == NULL) {
                u8 bit = (u8)(1U << (u32)slot_idx);
                Camera_CreatePlayerSlot((s16)slot_idx, Ai_GetWorldRootPtr());
                Camera_SetViewportRect(Ai_GetCamera(slot_idx), 160.0f, 120.0f, 320.0f, 240.0f, Ai_F32ToPtr(0.0f), 0.0f);
                if (slot_idx < gHud_QueueTextMessage_State_2) {
                    gAi_MaskCameraVisFlags[0] |= bit;
                } else {
                    if (gHud_QueueTextMessage_State_2 == 3 && slot_idx == 3) {
                        gAi_MaskCameraVisFlags[0] |= bit;
                    } else {
                        gAi_MaskCameraVisFlags[0] &= (u8)~bit;
                    }
                    gRender_DrawFrameScene_Buffer_1[0] &= (u8)~bit;
                    gAi_ExplosionPlayerBits[0] &= (u8)~bit;
                    Ai_GetCamera(slot_idx)->cam_flags |= 0x100U;
                }
            }
        }

        switch ((AiSplitScreenCount)gHud_QueueTextMessage_State_2) {
        case AI_SPLIT_1P:
            if (Ai_GetCamera(0) == NULL) {
                Camera_CreatePlayerSlot(0, Ai_GetWorldRootPtr());
            }
            Camera_SetViewportRect(Ai_GetCamera(0), 160.0f, 120.0f, 320.0f, 240.0f, Ai_F32ToPtr(0.0f), 0.0f);
            break;

        case AI_SPLIT_2P:
            if (Ai_GetCamera(0) == NULL) {
                Camera_CreatePlayerSlot(0, Ai_GetWorldRootPtr());
            }
            if (Ai_GetCamera(1) == NULL) {
                Camera_CreatePlayerSlot(1, Ai_GetWorldRootPtr());
            }
            if (gHud_QueueTextMessage_Buffer[0] == 1U) {
                Camera_SetViewportRect(Ai_GetCamera(0), 80.0f, 120.0f, 160.0f, 240.0f, Ai_F32ToPtr(1.0f), 1.0f);
                Camera_SetViewportRect(Ai_GetCamera(1), 240.0f, 120.0f, 160.0f, 240.0f, Ai_F32ToPtr(1.0f), 1.0f);
            } else {
                Camera_SetViewportRect(Ai_GetCamera(0), 160.0f, 60.0f, 320.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
                Camera_SetViewportRect(Ai_GetCamera(1), 160.0f, 180.0f, 320.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
            }
            Mission_SetPauseMode(0);
            break;

        case AI_SPLIT_3P:
        case AI_SPLIT_4P:
            if (Ai_GetCamera(0) == NULL) {
                Camera_CreatePlayerSlot(0, Ai_GetWorldRootPtr());
            }
            if (Ai_GetCamera(1) == NULL) {
                Camera_CreatePlayerSlot(1, Ai_GetWorldRootPtr());
            }
            if (Ai_GetCamera(2) == NULL) {
                Camera_CreatePlayerSlot(2, Ai_GetWorldRootPtr());
            }
            if (Ai_GetCamera(3) == NULL) {
                Camera_CreatePlayerSlot(3, Ai_GetWorldRootPtr());
            }
            Camera_SetViewportRect(Ai_GetCamera(0), 80.0f, 60.0f, 160.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
            Camera_SetViewportRect(Ai_GetCamera(1), 240.0f, 60.0f, 160.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
            Camera_SetViewportRect(Ai_GetCamera(2), 80.0f, 180.0f, 160.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
            Camera_SetViewportRect(Ai_GetCamera(3), 240.0f, 180.0f, 160.0f, 120.0f, Ai_F32ToPtr(1.0f), 1.0f);
            Mission_SetPauseMode(0);
            break;

        default:
            break;
        }
    }

    Ai_GetCamera(0)->cam_flags |= 0x40U;
    Ai_GetCamera(0)->radar_mode = 4U;
}

void Hud_DrawSplitscreenBorders(void) {
    f32 half_h = 120.0f;
    f32 full_h = 240.0f;

    if (gHud_DrawSplitscreenBorders_Flag != 0) {
        half_h = 240.0f;
        full_h = 480.0f;
    }

    if (gHud_QueueTextMessage_State_2 == AI_SPLIT_2P) {
        if (gHud_QueueTextMessage_Buffer[0] == 1U) {
            Hud_SetLetterboxOverlay(0x9F, 0, 3, (s8)(s32)full_h);
        } else {
            Hud_SetLetterboxOverlay(0, (s16)(s32)(half_h - 1.0f), (s16)320, 3);
        }
    } else if (gHud_QueueTextMessage_State_2 >= AI_SPLIT_2P && gHud_QueueTextMessage_State_2 <= AI_SPLIT_4P) {
        Hud_SetLetterboxOverlay(0x9F, 0, 3, (s8)(s32)full_h);
        Hud_SetLetterboxOverlay(0, (s16)(s32)(half_h - 1.0f), (s16)320, 3);
    }
}
