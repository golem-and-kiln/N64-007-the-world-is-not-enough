/* Modular unit overlays/ovl01_menu_screens_helpers: Ovl01_Multiplayer_BuildRadarOverlay, Ovl01_Multiplayer_TickMatchHudFrame, Ovl01_Multiplayer_ResetHudElementSlots and helpers. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

void Ovl01_Multiplayer_BuildRadarOverlay(void) {
    s16 *radar_x;
    s16 *radar_y;
    FrontendOverlayElement **radar_grid;
    FrontendOverlayElement **top_slots;
    FrontendOverlayLayoutDesc *banner_descs;
    s16 anchor_y;
    u16 vp_width;
    s32 i;
    s32 j;

    gOvl01_Multiplayer_UpdateScoreHud_State_2 = (gHud_QueueTextMessage_State_2 == 1) ? 0xCA : 0x76;
    anchor_y = (s16)gOvl01_Multiplayer_UpdateScoreHud_State_2;

    radar_x = Frontend_GetRadarCoordX();
    radar_y = Frontend_GetRadarCoordY();
    radar_x[0] = 0x64;
    radar_x[1] = 0x82;
    radar_x[2] = 0xBE;
    radar_x[3] = 0xDC;
    gOvl01_Multiplayer_BuildRadarOverlay_State_2 = 0x78;
    radar_y[0] = anchor_y;
    radar_y[1] = anchor_y;
    radar_y[2] = anchor_y;
    radar_y[3] = anchor_y;

    if (gHud_QueueTextMessage_State_2 == 1) {
        vp_width = 0x140;
        gOvl01_Multiplayer_BuildRadarOverlay_State_1 = vp_width;
    } else if (gHud_QueueTextMessage_State_2 == 2) {
        if (gHud_QueueTextMessage_Buffer[0] == 1) {
            s16 base_x = (s16)gMenu_RadarCoordX;
            gOvl01_Multiplayer_BuildRadarOverlay_State_1 = 0xA0;
            gOvl01_Multiplayer_BuildRadarOverlay_State_2 = 0xF0;
            radar_y[0] = (s16)(anchor_y - 0x16);
            radar_y[1] = (s16)(anchor_y - 0xB);
            radar_y[2] = (s16)(anchor_y + 0xB);
            radar_y[3] = (s16)(anchor_y + 0x16);
            radar_x[0] = base_x;
            radar_x[1] = base_x;
            radar_x[2] = base_x;
            radar_x[3] = base_x;
        } else {
            gOvl01_Multiplayer_BuildRadarOverlay_State_1 = 0x140;
        }
    } else {
        vp_width = 0xA0;
        gOvl01_Multiplayer_BuildRadarOverlay_State_1 = vp_width;
    }

    radar_grid = Frontend_GetRadarBlipGrid();
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            radar_grid[(i * 4) + j] = NULL;
        }
    }

    top_slots = Frontend_GetHudTopTextSlots();
    for (i = 0; i < 6; i++) {
        top_slots[i] = NULL;
    }

    banner_descs = Frontend_GetBannerDescs();
    switch ((FrontendMatchMode)gStage_ProfileDifficultyState[0]) {
    case FRONTEND_MODE_CAPTURE_FLAG:
    case FRONTEND_MODE_UPLINK:
        Ovl01_Multiplayer_UpdateFlagRadarBlips();
        break;
    case FRONTEND_MODE_KING_OF_HILL:
    case FRONTEND_MODE_GOLDEN_GUN:
        Ovl01_Multiplayer_RefreshPlayerColors();
        break;
    case FRONTEND_MODE_KING_CHALLENGE:
        Ovl01_Multiplayer_InitRadarSprites();
        break;
    case FRONTEND_MODE_CROWN_HOLD:
        for (i = 0; i < 3; i++) {
            top_slots[3 + i] = OverlayElement_CreateFromDesc(&banner_descs[i]);
        }
        Ovl01_Multiplayer_InitMatchTimerHud();
        break;
    case FRONTEND_MODE_LAST_AGENT:
    default:
        break;
    }

    Ovl01_Multiplayer_UpdateScoreHud();
    Ovl01_Multiplayer_LayoutSplitscreenHud();
}

void Ovl01_Multiplayer_TickMatchHudFrame(void) {
    u8 mode;
    s32 is_non_deathmatch;

    gOvl01_Multiplayer_BuildRadarOverlay_State_2 = 0x78;
    if (gHud_QueueTextMessage_State_2 >= 3) {
        gOvl01_Multiplayer_BuildRadarOverlay_State_1 = 0xA0;
    } else if (gHud_QueueTextMessage_Buffer[0] == 1) {
        gOvl01_Multiplayer_BuildRadarOverlay_State_1 = 0xA0;
        gOvl01_Multiplayer_BuildRadarOverlay_State_2 = 0xF0;
    } else {
        gOvl01_Multiplayer_BuildRadarOverlay_State_1 = 0x140;
    }

    if (gStage_ProfileSlotStats[0] == 0) {
        Ovl01_Multiplayer_TickCountdownClock(-1);
        if (gStage_ProfileSlotStats[0] == 0) {
            Ovl01_Multiplayer_TickMatchTimerHud();
        }
    }

    mode = gStage_ProfileDifficultyState[0];
    if ((mode >= 4) && (mode < 6)) {
        Ovl01_Multiplayer_HideAllRadarBlips();
    }
    is_non_deathmatch = (mode < 2) ? 1 : 0;
    if (is_non_deathmatch == 0) {
        if (mode >= 4) {
            if (mode == FRONTEND_MODE_KING_CHALLENGE) {
                Ovl01_Multiplayer_UpdateBotRadarBlips();
            }
        } else {
            Ovl01_Multiplayer_UpdatePlayerRadarBlips();
        }
    }

    Ovl01_Multiplayer_UpdatePlayerHudOverlays();

    if (((gStageMenu_BootConfig != 0) && (gGame_MainLoopTick_Buffer_1[0] != 0)) ||
        (Ovl01_Multiplayer_CheckMatchEndConditions() & 0xFFFF)) {
        gMission_TriggerEndSequence_State -= 1;
        if (gMission_TriggerEndSequence_State <= 0) {
            if (gMission_TriggerEndSequence_State == 0) {
                s32 i;
                Ovl01_Multiplayer_FreeHudElementSlots();
                for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                    gStage_ProfileSlotStats[0] = 1;
                    Mission_TriggerEndSequence(i & 0xFF);
                }
            } else {
                gMission_TriggerEndSequence_State = -1;
            }
        }
    }
}

void Ovl01_Multiplayer_ResetHudElementSlots(void) {
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement **radar_grid;
    s32 i;
    s32 j;

    gMission_TriggerEndSequence_State = 0;
    top_slots = Frontend_GetHudTopTextSlots();
    for (i = 0; i < 6; i++) {
        top_slots[i] = NULL;
    }

    radar_grid = Frontend_GetRadarBlipGrid();
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            radar_grid[(i * 4) + j] = NULL;
        }
    }
}

void Ovl01_Multiplayer_FreeHudElementSlots(void) {
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement **radar_grid;
    s32 i;
    s32 j;

    top_slots = Frontend_GetHudTopTextSlots();
    for (i = 0; i < 6; i++) {
        TwineListNode_UnlinkAndNotify(top_slots[i]);
    }

    radar_grid = Frontend_GetRadarBlipGrid();
    for (i = 0; i < 9; i++) {
        for (j = 0; j < 4; j++) {
            TwineListNode_UnlinkAndNotify(radar_grid[(i * 4) + j]);
        }
    }

    Ovl01_Multiplayer_ResetHudElementSlots();
}

void Ovl01_Multiplayer_ProjectRadarBlip(void *blip_elem, void *viewer_actor, void *target_pos, s32 viewport_idx) {
    FrontendOverlayElement *blip;
    FrontendActor *viewer;
    Vec3f *target;
    s16 *radar_cx;
    s16 *radar_cy;
    f32 dx;
    f32 dz;
    f32 radius;

    blip = Frontend_AsOverlayElem(blip_elem);
    viewer = Frontend_AsActor(viewer_actor);
    target = Frontend_AsVec3f(target_pos);
    radar_cx = Frontend_GetRadarViewportCenterX();
    radar_cy = Frontend_GetRadarViewportCenterY();

    dx = viewer->pos.x - target->x;
    dz = viewer->pos.z - target->z;
    radius = (Vec2_LengthApprox(dx, dz) / sOvl01_MapRadarSpan) * 20.0f;
    blip->pos_x = (u16)radar_cx[viewport_idx];
    blip->pos_y = (u16)radar_cy[viewport_idx];

    if ((f64)radius > 0.0) {
        f32 rel_angle;
        if (radius > 20.0f) {
            radius = 20.0f;
        }
        rel_angle = (f32)Angle_Diff12Bit(
            (s32)(Math_Atan2Fast(dx, dz) * 651.8986f),
            (s32)viewer->xform.rot.y
        );
        blip->pos_x = (u16)(s32)((f32)blip->pos_x + (-radius * Math_CosBinaryAngle(rel_angle)));
        blip->pos_y = (u16)(s32)((f32)blip->pos_y + (radius * Math_SinBinaryAngle(rel_angle)));
    }
}
