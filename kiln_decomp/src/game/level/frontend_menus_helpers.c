/* Modular unit level/frontend_menus_helpers: Menu_BuildCreditsTextBuffer, Menu_UpdateCreditsList, Menu_CloseCreditsList and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void *Menu_BuildCreditsTextBuffer(void) {
    StagePlayerConfigSlot *player_slots = StageMenu_GetPlayerConfigSlots();
    StagePlayerBodySlot **active_players = StageMenu_GetActivePlayerActors();
    s16 *player_scores = StageMenu_GetMpPlayerScores();
    s16 *team_scores = StageMenu_GetMpTeamScores();
    char *out_buf;
    s16 best_score;
    s32 winner_idx = 0;
    s32 tie_count;
    s32 i;

    if (gGame_MainLoopTick_Buffer_1[0] == 0U) {
        return Text_GetStringPtr(3, NULL);
    }

    best_score = -0x270F;
    out_buf = Text_GetStringPtr(0x4000, NULL);
    if (gMenu_EnterBriefingScreen_Buffer[0] != 0U) {
        if (team_scores[1] < team_scores[0]) {
            sprintf(out_buf, kStr_s_s_2AB4, Text_GetStringPtr(0x6E, NULL), Text_GetStringPtr(0xEE, NULL));
            return out_buf;
        }
        if (team_scores[0] < team_scores[1]) {
            sprintf(out_buf, kStr_s_s_2AB4, Text_GetStringPtr(0x6F, NULL), Text_GetStringPtr(0xEE, NULL));
            return out_buf;
        }
        sprintf(out_buf, kStr_s_2ABC, Text_GetStringPtr(0xEF, NULL));
        return out_buf;
    }

    tie_count = 0;
    if (gStage_ProfileDifficultyState[0] == 8U) {
        s32 eliminated_count = 0;

        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            StagePlayerBodySlot *actor = active_players[i];

            if ((actor != NULL) && (actor->player_ext->stats->eliminated_flag != 0U)) {
                eliminated_count += 1;
            } else {
                winner_idx = (s32)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);
            }
        }
        best_score = -0x63;
        if (eliminated_count != (gHud_DrawRadarAndMarkers_State - 1)) {
            winner_idx = 0;
            for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                s32 remapped = (s32)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

                if (best_score < player_scores[remapped]) {
                    best_score = player_scores[remapped];
                    winner_idx = remapped;
                }
            }
            tie_count = -1;
            for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
                s32 remapped = (s32)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

                if (player_scores[remapped] == player_scores[winner_idx]) {
                    tie_count += 1;
                }
            }
        }
    } else {
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            s32 remapped = (s32)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

            if (best_score < player_scores[remapped]) {
                best_score = player_scores[remapped];
                winner_idx = remapped;
            }
        }
        tie_count = -1;
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            s32 remapped = (s32)(TwineStageLookup_RemapIndex((u16)i) & 0xFFFFU);

            if (player_scores[remapped] == player_scores[winner_idx]) {
                tie_count += 1;
            }
        }
    }

    if (tie_count <= 0) {
        sprintf(out_buf, kStr_s_s_2AB4, player_slots[winner_idx].player_name, Text_GetStringPtr(0xEE, NULL));
        return out_buf;
    }
    sprintf(out_buf, kStr_s_2ABC, Text_GetStringPtr(0xEF, NULL));
    return out_buf;
}

void Menu_UpdateCreditsList(void) {
    IndexedContainer_RefreshScroll(&gMenu_OpenMissionBriefing_Block_2);
    StageMenu_PopulateOptionList(&gMenu_OpenMissionBriefing_Block_2, 0, 0);
}

void Menu_CloseCreditsList(void) {
    IndexedContainer_Destroy(&gMenu_OpenMissionBriefing_Block_2);
}

void Menu_SetSplitWidgetFocus(u16 active_widget, u16 inactive_widget, void *unused_a, void *unused_b, u16 focus_state, u16 blur_state) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuWidget *first_widget = StageMenu_U16ArgToWidget(active_widget);
    StageMenuWidget *second_widget = StageMenu_U16ArgToWidget(inactive_widget);
    StageMenuWidget *prev_widget = unused_a;
    StageMenuWidget *next_widget = unused_b;

    Menu_SetWidgetFocusState(first_widget, 0U);
    Menu_SetWidgetFocusState(second_widget, 0U);
    if (first_widget == menu_ctx->active_widget) {
        Menu_SetWidgetFocusState(first_widget, 9U);
    }

    if ((first_widget != NULL) && (prev_widget != NULL) && (next_widget != NULL)) {
        if (blur_state != 0U) {
            prev_widget->nav_right = (s8)StageLookup_HasEntry(menu_ctx->current_page, (s32)focus_state);
            next_widget->nav_left = (s8)StageLookup_HasEntry(menu_ctx->current_page, (s32)focus_state);
        } else {
            prev_widget->nav_down = (s8)StageLookup_HasEntry(menu_ctx->current_page, (s32)focus_state);
            next_widget->nav_up = (s8)StageLookup_HasEntry(menu_ctx->current_page, (s32)focus_state);
        }
    }
}

void Menu_SetWidgetFocusWithLabel(void *unused_a, u16 widget, void *unused_b, void *unused_c, u16 unused_d, u16 focus_state) {
    StageMenuWidget *src_widget = unused_a;
    StageMenuWidget *target_widget = StageMenu_U16ArgToWidget(widget);
    StageMenuWidget *prev_widget = unused_b;
    StageMenuWidget *next_widget = unused_c;

    Menu_SetWidgetFocusState(src_widget, focus_state);
    Menu_SetWidgetFocusState(target_widget, focus_state);
    if (target_widget != NULL) {
        StageMenu_FormatEntryText(target_widget, StageMenu_StrArg(kStr_s_2AF0), (s32)(uintptr_t)(Text_GetStringPtr(0x13, NULL)), 0);
    }

    if ((src_widget != NULL) && (prev_widget != NULL) && (next_widget != NULL)) {
        if (unused_d != 0U) {
            prev_widget->nav_right = src_widget->nav_right;
            next_widget->nav_left = src_widget->nav_left;
        } else {
            prev_widget->nav_down = src_widget->nav_down;
            next_widget->nav_up = src_widget->nav_up;
        }
    }
}

void Menu_SetWidgetFocusState(void *widget, u16 focus_state) {
    StageMenuWidget *w = widget;
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    s32 *palette = StageMenu_GetPaletteColors();

    if (w != NULL) {
        StageTableOverlayNode *overlay = w->overlay;
        u16 updated_flags = (u16)((w->flags & 0xFFF0U) | focus_state);

        w->flags = updated_flags;
        if (overlay != NULL) {
            if (focus_state == 0U) {
                overlay->color_rgba = ((updated_flags & 0x80U) != 0U) ? gMenu_OpenMainFrontend_State_5 : gMenu_OpenMainFrontend_State_7;
            } else {
                StageMenu_OverlaySetColorWithAlpha(overlay, palette[focus_state & 0xFU], menu_ctx->text_alpha);
            }
        }
    }
}
