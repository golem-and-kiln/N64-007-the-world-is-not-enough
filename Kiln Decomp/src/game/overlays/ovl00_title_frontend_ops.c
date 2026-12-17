/* Modular unit overlays/ovl00_title_frontend_ops: Ovl00_Frontend_InitFrontendFlow. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

void Ovl00_Frontend_InitFrontendFlow(void) {
    FrontendMenuContext *menu_ctx;
    FrontendMenuPage *tabs_page;
    FrontendStageWidget *tab_obj_widget;
    FrontendStageWidget *tab_brief_widget;
    FrontendStageWidget *cursor_widget;
    FrontendRowPair *pairs;
    FrontendOverlayElement *left_elem;
    FrontendOverlayElement *right_elem;
    FrontendMissionStatsBlock *stats;
    u8 *stage_times;
    u8 *par_times;
    u8 *best_times;
    u16 *failed_ids;
    s32 row_idx;
    s32 level_idx;
    s32 diff;
    u16 pct;
    u8 entry_width;

    IndexedContainer_RefreshScroll(&gMenu_DossierContainer);
    tabs_page = Frontend_GetBriefingTabsPage();
    menu_ctx = Frontend_GetMenuContext();
    tab_obj_widget = StageLookup_FindEntry(tabs_page, 0xA4);
    tab_brief_widget = StageLookup_FindEntry(tabs_page, 0xA8);
    cursor_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x9E);
    (void)tab_obj_widget;
    if ((tab_brief_widget == NULL) || (cursor_widget == NULL)) {
        return;
    }

    if (cursor_widget->overlay != NULL) {
        cursor_widget->overlay->rgba_color =
            (cursor_widget->overlay->rgba_color & ~0xFFU) | menu_ctx->cursor_overlay->rgba_color;
    }
    StageMenu_PopulateOptionList(&gMenu_DossierContainer, 0, 0);

    if ((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
        gMenu_InitPauseStatusPanel_Counter += 1;
        if ((s16)gMenu_InitPauseStatusPanel_Counter >= 2) {
            gMenu_InitPauseStatusPanel_Counter = 0;
        }
    } else if ((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
        gMenu_InitPauseStatusPanel_Counter -= 1;
        if ((s16)gMenu_InitPauseStatusPanel_Counter < 0) {
            gMenu_InitPauseStatusPanel_Counter = 1;
        }
    } else if (gMenu_InitPauseStatusPanel_Flag != 1) {
        return;
    } else {
        gMenu_InitPauseStatusPanel_Flag = 0;
    }

    Sfx_PlayUiSound(0xED);
    cursor_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;
    tab_brief_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;
    IndexedContainer_Destroy(&gMenu_DossierContainer);
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x44, 0x46, 0xD6, 0x73);

    pairs = Frontend_GetBriefingRowPairs();
    row_idx = 0;
    if ((s16)gMenu_InitPauseStatusPanel_Counter == 0) {
        s32 obj_count;
        tab_brief_widget->overlay->rgba_color =
            ((u32)gOvl00_Frontend_InitFrontendFlow_State & ~0xFFU) | menu_ctx->text_alpha;
        StageMenu_UpdateCursorOverlay(cursor_widget->overlay, tab_brief_widget);
        obj_count = (s32)(MissionState_GetBriefingParam(0, 1) & 0xFFFF) + 1;
        for (row_idx = 1; row_idx < obj_count; row_idx++) {
            pairs[row_idx].left = NULL;
            pairs[row_idx].right = NULL;
            left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            pairs[row_idx].left = left_elem;
            if (left_elem != NULL) {
                right_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
                pairs[row_idx].right = right_elem;
                if (right_elem == NULL) {
                    TwineListNode_UnlinkAndNotify(left_elem);
                } else {
                    u16 obj_flag_id = (u16)MissionState_GetObjectiveFlags((s16)row_idx, 1);
                    s32 is_done = MissionState_IsObjectiveComplete((s16)row_idx, 1);
                    u16 obj_total;
                    u8 row_flag;
                    Frontend_OverlaySetText(left_elem, Text_GetStringPtr(obj_flag_id, NULL), 0x40);
                    Frontend_OverlaySetText(right_elem, Text_GetStringPtr((u16)is_done, NULL), 0x40);
                    left_elem->text_ptr[0] = 4;
                    left_elem->text_ptr[1] = 0x6A;
                    Font_GetOverlayElementTextWidth(left_elem);
                    obj_total = (u16)MissionState_GetBriefingParam(0, 1);
                    row_flag = (row_idx == (s32)obj_total) ? (u8)((obj_total + 1) & 0xFF) : (u8)((obj_total + 2) & 0xFF);
                    IndexedContainer_AddEntry(
                        &gMenu_DossierContainer,
                        &pairs[row_idx],
                        (s8)((row_idx - 1) & 0xFF),
                        (s8)row_flag
                    );
                }
            }
        }
    } else if ((s16)gMenu_InitPauseStatusPanel_Counter == 1) {
        tab_brief_widget->overlay->rgba_color =
            ((u32)gOvl00_Frontend_InitFrontendFlow_State & ~0xFFU) | menu_ctx->text_alpha;
        StageMenu_UpdateCursorOverlay(cursor_widget->overlay, tab_brief_widget);
        stage_times = Frontend_GetStageCompletionTimes();
        par_times = Frontend_GetParTimes();
        best_times = Frontend_GetBestLevelTimes();
        stats = Frontend_GetMissionStats();

        for (row_idx = 0; row_idx < 8; row_idx++) {
            pairs[row_idx].left = NULL;
            pairs[row_idx].right = NULL;
            left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            pairs[row_idx].left = left_elem;
            if (left_elem == NULL) {
                break;
            }
            right_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            pairs[row_idx].right = right_elem;
            if (right_elem == NULL) {
                TwineListNode_UnlinkAndNotify(left_elem);
                break;
            }

            right_elem->text_ptr = Text_GetStringPtr((u16)(row_idx + 0x4003), NULL);
            switch ((FrontendBriefingRowKind)row_idx) {
            case FRONTEND_ROW_DIFFICULTY:
                left_elem->text_ptr = Text_GetStringPtr(0x58, NULL);
                TimeCounter_FormatString(&gStage_MissionTimer, right_elem->text_ptr);
                break;
            case FRONTEND_ROW_TARGET_TIME:
                left_elem->text_ptr = Text_GetStringPtr(0x165, NULL);
                level_idx = StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF;
                diff = (s32)(MissionState_GetDifficulty() & 0xFFFF);
                TimeCounter_FormatString(
                    &stage_times[(level_idx * 0x18) + (diff * 8)],
                    right_elem->text_ptr
                );
                break;
            case FRONTEND_ROW_BEST_TIME:
                left_elem->text_ptr = Text_GetStringPtr(0x298, NULL);
                level_idx = StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF;
                diff = (s32)(MissionState_GetDifficulty() & 0xFFFF);
                if ((s16)TwineTimeCounter_ToTotalTicks(&best_times[(level_idx * 0x18) + (diff * 8)]) == 0) {
                    right_elem->text_ptr = Text_GetStringPtr(0x13, NULL);
                } else {
                    level_idx = StageLookup_RemapLevelId((s32)MissionState_GetMissionType()) & 0xFFFF;
                    diff = (s32)(MissionState_GetDifficulty() & 0xFFFF);
                    TimeCounter_FormatString(
                        &best_times[(level_idx * 0x18) + (diff * 8)],
                        right_elem->text_ptr
                    );
                }
                break;
            case FRONTEND_ROW_MISSION_STATUS:
                left_elem->text_ptr = Text_GetStringPtr(0x161, NULL);
                diff = (s32)(MissionState_GetDifficulty() & 0xFFFF);
                TimeCounter_FormatString(&par_times[diff * 8], right_elem->text_ptr);
                break;
            case FRONTEND_ROW_SHOTS_FIRED:
                left_elem->text_ptr = Text_GetStringPtr(0x166, NULL);
                sprintf(Frontend_AsCStr(right_elem->text_ptr), "%d", (u32)stats->shots.shots_parts.lo);
                break;
            case FRONTEND_ROW_ACCURACY:
                pct = 0;
                if ((stats->shots.shots_fired != 0) && (stats->shots_hit != 0)) {
                    f32 ratio = ((f32)stats->shots_hit / (f32)stats->shots.shots_fired) * 100.0f;
                    pct = (u16)(u32)ratio;
                }
                if (pct > 100U) {
                    pct = 100;
                }
                left_elem->text_ptr = Text_GetStringPtr(0x167, NULL);
                sprintf(Frontend_AsCStr(right_elem->text_ptr), "%d%%", (u32)pct);
                break;
            case FRONTEND_ROW_ENEMIES_KILLED:
                left_elem->text_ptr = Text_GetStringPtr(0x168, NULL);
                sprintf(Frontend_AsCStr(right_elem->text_ptr), "%d", (u32)stats->enemies_killed);
                break;
            case FRONTEND_ROW_CIVILIANS_HIT:
                left_elem->text_ptr = Text_GetStringPtr(0x169, NULL);
                sprintf(Frontend_AsCStr(right_elem->text_ptr), "%d", (u32)stats->civilians_hit);
                break;
            default:
                break;
            }

            left_elem->text_len = Frontend_Strlen(left_elem->text_ptr);
            left_elem->draw_flags = 0x40;
            right_elem->text_len = Frontend_Strlen(right_elem->text_ptr);
            right_elem->draw_flags = 0x240;
            entry_width = (u8)(Font_GetOverlayElementTextWidth(left_elem) & 0xFF);
            IndexedContainer_AddEntry(&gMenu_DossierContainer, &pairs[row_idx], -2, (s8)entry_width);
        }

        failed_ids = Frontend_GetFailedObjectiveIds();
        if ((failed_ids[0] != 0) || (failed_ids[1] != 0) || (failed_ids[2] != 0)) {
            pairs[row_idx].left = NULL;
            pairs[row_idx].right = NULL;
            left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            pairs[row_idx].left = left_elem;
            if (left_elem != NULL) {
                Frontend_OverlaySetText(left_elem, "", 0x40);
                IndexedContainer_AddEntry(&gMenu_DossierContainer, &pairs[row_idx], -0x80, 1);
                row_idx += 1;
            }
        }

        for (diff = 0; diff < 3; diff++) {
            if (failed_ids[diff] == 0) {
                break;
            }
            pairs[row_idx].left = NULL;
            pairs[row_idx].right = NULL;
            left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            pairs[row_idx].left = left_elem;
            if (left_elem == NULL) {
                break;
            }
            Frontend_OverlaySetText(left_elem, Text_GetStringPtr(failed_ids[diff], NULL), 0x40);
            entry_width = (u8)(Font_GetOverlayElementTextWidth(left_elem) & 0xFF);
            IndexedContainer_AddEntry(&gMenu_DossierContainer, &pairs[row_idx], -0x7F, (s8)entry_width);
            row_idx += 1;
        }
    }

    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_DossierContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_DossierContainer, 1);
}
