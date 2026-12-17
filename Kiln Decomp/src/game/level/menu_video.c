/* Modular unit level/menu_video: Video_SetExpansionPakHiRes. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

s32 Video_SetExpansionPakHiRes(u8 enable_hires) {
    u32 *mode_words = StageMenu_GetHiResModeWords();
    s32 result = 1;

    gStage_LiveGameFlags[0] = enable_hires;
    if ((gVideo_ClearFramebuffers_Flag == 0) && (enable_hires != 0U)) {
        gStage_LiveGameFlags[0] = 0U;
        result = 0;
    }

    mode_words[0] = 0U;
    if (gStage_LiveGameFlags[0] == 0U) {
        mode_words[1] = 0U;
        mode_words[2] = 0U;
        mode_words[3] = 1U;
        mode_words[4] = 0U;
        mode_words[5] = 0U;
    } else {
        gHud_DrawSplitscreenBorders_Flag = 0;
        gRender_SetCycleType_Flag = 1;
        gVideo_SetExpansionPakHiRes_State_1 = 0;
        gVideo_SetExpansionPakHiRes_State_2 = 1;
        gVideo_SetExpansionPakHiRes_State_3 = 0;
    }

    Video_ResetDisplayAndBuffers();
    Hud_DrawRadarAndMarkers();
    mode_words[0] = 1U;
    StageMenu_ResetAudioAndFlags();
    return result;
}
