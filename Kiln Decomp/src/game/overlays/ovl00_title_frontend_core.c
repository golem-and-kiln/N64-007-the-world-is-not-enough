/* Modular unit overlays/ovl00_title_frontend_core: Ovl00_Frontend_InitMainScreen, Ovl00_Frontend_InitCharacterSelectScreen, Ovl00_Frontend_CloseScreen and helpers. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

static void Frontend_SetupBackdropModel(FrontendActor *actor, s32 preset_slot, s32 variant_idx);

static void Frontend_SetupBackdropModel(FrontendActor *actor, s32 preset_slot, s32 variant_idx) {
    u16 *bank_entry;
    s16 *preload_slots;
    s32 char_id;

    char_id = WeaponRegistry_GetIdBySlot(preset_slot);
    WeaponRegistry_UnloadUnusedModels();
    bank_entry = Frontend_GetWeaponBankEntry(char_id);
    preload_slots = Frontend_GetStageSelectWeaponSlots();
    gFrontend_SetupBackdropModel_Block = -1;
    gFrontend_SetupBackdropModel_Buffer[0] = 1;
    gCore_StageSelectWeaponSlots = (u16)bank_entry[0];
    ModelAsset_PreloadBankList(preload_slots);
    gFrontend_SetupBackdropModel_Buffer[0] = 0;
    Anim_InitActorRig(actor, char_id, 0, variant_idx);
    Anim_StartActorClip(actor, 0x14D);
    actor->anim_state->playback_speed = 0.05f;
}

void Ovl00_Frontend_InitMainScreen(void) {
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *main_widget;
    FrontendMissionSlot *slots;
    FrontendRowPair *row_pairs;
    FrontendOverlayElement *left_elem;
    FrontendOverlayElement *right_elem;
    FrontendActor *backdrop_actor;
    s32 slot_idx;
    u16 remapped_slot;
    s32 text_id;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1;
    menu_ctx = Frontend_GetMenuContext();
    main_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
    if (main_widget == NULL) {
        return;
    }

    main_widget->on_update = Ovl00_Frontend_TickMainScreen;
    IndexedContainer_Init(
        &gMenu_MissionListContainer,
        &gOvl00_Frontend_InitMainScreen_Block,
        0x1D4,
        9,
        0x24,
        0xB4,
        0x37,
        0xE,
        1,
        Menu_FormatOptionToggleRow,
        Menu_FreeTwoColumnRow
    );
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x23, 0x2E, 0x7F, 0x89);

    slots = Frontend_GetMissionSlots();
    row_pairs = Frontend_GetFrontendRowPairs();
    for (slot_idx = 0; slot_idx < gHud_DrawRadarAndMarkers_State; slot_idx++) {
        row_pairs[slot_idx].left = NULL;
        row_pairs[slot_idx].right = NULL;
        left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
        row_pairs[slot_idx].left = left_elem;
        if (left_elem != NULL) {
            right_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            row_pairs[slot_idx].right = right_elem;
            if (right_elem == NULL) {
                TwineListNode_UnlinkAndNotify(left_elem);
                row_pairs[slot_idx].left = NULL;
                row_pairs[slot_idx].right = NULL;
            } else {
                remapped_slot = (u16)TwineStageLookup_RemapIndex((u16)slot_idx);
                Frontend_OverlaySetText(left_elem, slots[remapped_slot].label, 0x40);
                text_id = (slots[remapped_slot].team_or_ready == 0) ? 0x6E : 0x6F;
                Frontend_OverlaySetText(right_elem, Text_GetStringPtr(text_id, NULL), 0x240);
                IndexedContainer_AddEntry(
                    &gMenu_MissionListContainer,
                    &row_pairs[slot_idx],
                    (s8)(remapped_slot & 0xFF),
                    1
                );
            }
        }
    }

    OverlayText_InitSlot(gMenu_OpenMainFrontend_Buffer_1[0]);
    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_MissionListContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_MissionListContainer, 1);
    IndexedContainer_RefreshScroll(&gMenu_MissionListContainer);

    backdrop_actor = Frontend_GetBackdropActor();
    if (backdrop_actor == NULL) {
        backdrop_actor = Frontend_AllocActor();
        Frontend_SetBackdropActor(backdrop_actor);
    }
    if (backdrop_actor != NULL) {
        backdrop_actor->type_id = 0x1F;
        backdrop_actor->flags |= 0x400;
        backdrop_actor->draw_layer = 1;
        backdrop_actor->sub_state = 0;
        backdrop_actor->scale = 1.05f;
        backdrop_actor->tint_r = 0xFF;
        backdrop_actor->tint_g = 0xFF;
        backdrop_actor->tint_b = 0xFF;
        backdrop_actor->pos.x = 1.05f;
        backdrop_actor->pos.y = 0.15f;
        backdrop_actor->pos.z = -3.0f;
        WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), backdrop_actor, 1);
        Frontend_SetupBackdropModel(backdrop_actor, slots[0].item_id, slots[0].variant_idx);
    }
}

void Ovl00_Frontend_InitCharacterSelectScreen(void) {
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *main_widget;
    FrontendStageWidget *name_widget;
    FrontendStageWidget *status_widget;
    FrontendMissionSlot *slots;
    FrontendRowPair *row_pairs;
    FrontendOverlayElement *left_elem;
    FrontendOverlayElement *right_elem;
    FrontendActor *backdrop_actor;
    s32 slot_idx;
    u16 remapped_slot;
    s32 text_id;

    gMenu_OpenMainFrontend_Buffer_2[0] = 1;
    menu_ctx = Frontend_GetMenuContext();
    main_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
    name_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    status_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4001);
    if ((main_widget == NULL) || (name_widget == NULL) || (status_widget == NULL)) {
        return;
    }

    menu_ctx->current_page->page_mode = (gMenu_EnterBriefingScreen_Buffer[0] != 0) ? 0x17 : 0xC;
    main_widget->on_update = Ovl00_Frontend_TickCharacterSelect;
    IndexedContainer_Init(
        &gMenu_MissionListContainer,
        &gOvl00_Frontend_InitMainScreen_Block,
        0x1D4,
        9,
        0x24,
        0xB4,
        0x37,
        0xE,
        1,
        Menu_FormatObjectiveSummaryRow,
        Menu_FreeTwoColumnRow
    );
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x23, 0x2E, 0x7F, 0x89);
    gMenu_UpdateMissionSelect_Buffer[0] = 0;

    slots = Frontend_GetMissionSlots();
    row_pairs = Frontend_GetFrontendRowPairs();
    for (slot_idx = 0; slot_idx < gHud_DrawRadarAndMarkers_State; slot_idx++) {
        row_pairs[slot_idx].left = NULL;
        row_pairs[slot_idx].right = NULL;
        left_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
        row_pairs[slot_idx].left = left_elem;
        if (left_elem != NULL) {
            right_elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            row_pairs[slot_idx].right = right_elem;
            if (right_elem == NULL) {
                TwineListNode_UnlinkAndNotify(left_elem);
                row_pairs[slot_idx].left = NULL;
                row_pairs[slot_idx].right = NULL;
            } else {
                remapped_slot = (u16)TwineStageLookup_RemapIndex((u16)slot_idx);
                Frontend_OverlaySetText(left_elem, slots[remapped_slot].label, 0x40);
                Frontend_OverlaySetText(
                    right_elem,
                    Text_GetStringPtr((u16)Menu_GetObjectiveStatusTextId(remapped_slot), NULL),
                    0x240
                );
                IndexedContainer_AddEntry(
                    &gMenu_MissionListContainer,
                    &row_pairs[slot_idx],
                    (s8)(remapped_slot & 0xFF),
                    1
                );
            }
        }
    }

    OverlayText_InitSlot(gMenu_OpenMainFrontend_Buffer_1[0]);
    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_MissionListContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_MissionListContainer, 1);
    IndexedContainer_RefreshScroll(&gMenu_MissionListContainer);

    slot_idx = gMenu_UpdateMissionSelect_Buffer[0];
    Frontend_StageFormatText(name_widget, "%s", Frontend_GetWeaponDisplayNameText(slots[slot_idx].item_id));
    text_id = (WeaponRegistry_HasFlagBit7(slots[slot_idx].item_id) & 0xFF) ? 0x15C : 0x15B;
    Frontend_StageFormatText(status_widget, "[%s]", Text_GetStringPtr(text_id, NULL));

    backdrop_actor = Frontend_GetBackdropActor();
    if (backdrop_actor == NULL) {
        backdrop_actor = Frontend_AllocActor();
        Frontend_SetBackdropActor(backdrop_actor);
    }
    if (backdrop_actor != NULL) {
        backdrop_actor->type_id = 0x1F;
        backdrop_actor->flags |= 0x400;
        backdrop_actor->draw_layer = 1;
        backdrop_actor->sub_state = 0;
        backdrop_actor->scale = 1.05f;
        backdrop_actor->tint_r = 0xFF;
        backdrop_actor->tint_g = 0xFF;
        backdrop_actor->tint_b = 0xFF;
        backdrop_actor->pos.x = 1.05f;
        backdrop_actor->pos.y = 0.15f;
        backdrop_actor->pos.z = -3.0f;
        WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), backdrop_actor, 1);
        Frontend_SetupBackdropModel(backdrop_actor, slots[0].item_id, slots[0].variant_idx);
    }
}

void Ovl00_Frontend_CloseScreen(void) {
    FrontendActor *backdrop_actor;

    IndexedContainer_Destroy(&gMenu_MissionListContainer);
    backdrop_actor = Frontend_GetBackdropActor();
    if (backdrop_actor != NULL) {
        backdrop_actor->state_flags |= 1;
        Frontend_SetBackdropActor(NULL);
    }
    OverlayText_FreeSlot();
}

void Ovl00_Frontend_UpdateScreenTransition(void) {
    FrontendActor *backdrop_actor;

    IndexedContainer_RefreshScroll(&gMenu_MissionListContainer);
    backdrop_actor = Frontend_GetBackdropActor();
    if (backdrop_actor != NULL) {
        Anim_AdvanceActorPose(backdrop_actor);
        backdrop_actor->xform.rot.y += 10.0f;
        backdrop_actor->pos.x = 1.05f;
        backdrop_actor->pos.y = 0.15f;
        backdrop_actor->pos.z = -3.0f;
        backdrop_actor->scale = 1.05f;
        if ((backdrop_actor->anim_state->status_flags & 0x10) != 0) {
            TwineSessionRecord_ResetAndUpdate(backdrop_actor);
        }
    }
}

void Ovl00_Frontend_TickMainScreen(void) {
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *main_widget;
    FrontendMenuListItem *selected_item;
    FrontendOverlayElement *status_elem;
    FrontendMissionSlot *slots;
    FrontendActor *backdrop_actor;
    s32 text_id;
    u8 slot_idx;

    StageMenu_HandleNavigationInput();
    menu_ctx = Frontend_GetMenuContext();
    if (menu_ctx->locked_flag != 0) {
        return;
    }

    if ((StageMenu_IsAnyInputPressed(0x23) & 0xFF) || (StageMenu_IsAnyInputPressed(0x2A) & 0xFF)) {
        main_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
        if (Menu_CountCompletedObjectives() & 0xFF) {
            Menu_CloseStageSelectList();
            if (main_widget != NULL) {
                if (Menu_AreAllObjectivesComplete() & 0xFF) {
                    main_widget->on_update = Menu_UpdatePauseScreen;
                    main_widget->param = 1;
                } else {
                    main_widget->on_update = StageMenu_StepSelection;
                    main_widget->param = 0x18;
                }
                menu_ctx->confirm_flag = 1;
                menu_ctx->refresh_flag = 1;
            }
        } else {
            gPak_MapPfsError_State = 0x10B;
            TwineStageActor_SetStateCodeWithBackup(Frontend_GetPauseMenuActor(), 0x18);
        }
        return;
    }

    slots = Frontend_GetMissionSlots();
    selected_item = Frontend_AsMenuListItem(TwineIndexedContainer_GetSelectedElement(&gMenu_MissionListContainer));
    if (((StageMenu_IsAnyInputHeld(0x20) & 0xFF) || (StageMenu_IsAnyInputHeld(0x21) & 0xFF)) &&
        (selected_item != NULL) && (menu_ctx->repeat_dir != 0)) {
        slot_idx = selected_item->entry_tag;
        slots[slot_idx].team_or_ready ^= 1;
        if ((selected_item->pair != NULL) && (selected_item->pair->right != NULL)) {
            status_elem = selected_item->pair->right;
            text_id = (slots[slot_idx].team_or_ready == 0) ? 0x6E : 0x6F;
            status_elem->text_ptr = Text_GetStringPtr(text_id, NULL);
            status_elem->text_len = Frontend_Strlen(status_elem->text_ptr);
        }
    }

    if (StageMenu_PopulateOptionList(&gMenu_MissionListContainer, 0, 0) & 0xFFFF) {
        selected_item = Frontend_AsMenuListItem(TwineIndexedContainer_GetSelectedElement(&gMenu_MissionListContainer));
        if (selected_item != NULL) {
            backdrop_actor = Frontend_GetBackdropActor();
            slot_idx = selected_item->entry_tag;
            Frontend_SetupBackdropModel(backdrop_actor, slots[slot_idx].item_id, slots[slot_idx].variant_idx);
        }
    }
}

void Ovl00_Frontend_TickCharacterSelect(void) {
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *name_widget;
    FrontendStageWidget *status_widget;
    FrontendStageWidget *main_widget;
    FrontendMenuListItem *selected_item;
    FrontendOverlayElement *status_elem;
    FrontendMissionSlot *slots;
    FrontendActor *backdrop_actor;
    s32 step_dir;
    s32 next_item_id;
    s32 text_id;
    u8 slot_idx;

    StageMenu_HandleNavigationInput();
    menu_ctx = Frontend_GetMenuContext();
    if (menu_ctx->locked_flag != 0) {
        return;
    }

    name_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4000);
    status_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x4001);
    if ((StageMenu_IsAnyInputPressed(0x23) & 0xFF) || (StageMenu_IsAnyInputPressed(0x2A) & 0xFF)) {
        main_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
        if (Menu_AreAllObjectivesComplete() & 0xFF) {
            Menu_CloseStageSelectList();
            main_widget->on_update = Menu_UpdatePauseScreen;
            main_widget->param = 1;
            menu_ctx->confirm_flag = 1;
            menu_ctx->refresh_flag = 1;
        } else {
            gPak_MapPfsError_State = 0x10C;
            TwineStageActor_SetStateCodeWithBackup(Frontend_GetPauseMenuActor(), 0x18);
        }
        return;
    }

    slots = Frontend_GetMissionSlots();
    selected_item = Frontend_AsMenuListItem(TwineIndexedContainer_GetSelectedElement(&gMenu_MissionListContainer));
    if (((StageMenu_IsAnyInputHeld(0x20) & 0xFF) || (StageMenu_IsAnyInputHeld(0x21) & 0xFF)) &&
        (selected_item != NULL) && (menu_ctx->repeat_dir != 0)) {
        slot_idx = selected_item->entry_tag;
        slots[slot_idx].variant_idx = 0;
        if (!(StageMenu_IsAnyInputHeld(0x20) & 0xFF)) {
            step_dir = 1;
            slots[slot_idx].item_id += 1;
        } else {
            step_dir = -1;
            slots[slot_idx].item_id -= 1;
        }
        next_item_id = slots[slot_idx].item_id;
        slots[slot_idx].item_id = WeaponRegistry_ClampAndValidateIndex(next_item_id, step_dir);

        backdrop_actor = Frontend_GetBackdropActor();
        Frontend_SetupBackdropModel(backdrop_actor, slots[slot_idx].item_id, slots[slot_idx].variant_idx);

        Frontend_StageFormatText(name_widget, "%s", Frontend_GetWeaponDisplayNameText(slots[slot_idx].item_id));
        text_id = (WeaponRegistry_HasFlagBit7(slots[slot_idx].item_id) & 0xFF) ? 0x15C : 0x15B;
        Frontend_StageFormatText(status_widget, "[%s]", Text_GetStringPtr(text_id, NULL));

        if ((selected_item->pair != NULL) && (selected_item->pair->right != NULL)) {
            status_elem = selected_item->pair->right;
            status_elem->text_ptr = Text_GetStringPtr((u16)Menu_GetObjectiveStatusTextId(slot_idx), NULL);
            status_elem->text_len = Frontend_Strlen(status_elem->text_ptr);
        }
    }

    if (StageMenu_PopulateOptionList(&gMenu_MissionListContainer, 0, 0) & 0xFFFF) {
        selected_item = Frontend_AsMenuListItem(TwineIndexedContainer_GetSelectedElement(&gMenu_MissionListContainer));
        if (selected_item != NULL) {
            backdrop_actor = Frontend_GetBackdropActor();
            slot_idx = selected_item->entry_tag;
            Frontend_SetupBackdropModel(backdrop_actor, slots[slot_idx].item_id, slots[slot_idx].variant_idx);
            Frontend_StageFormatText(name_widget, "%s", Frontend_GetWeaponDisplayNameText(slots[slot_idx].item_id));
            text_id = (WeaponRegistry_HasFlagBit7(slots[slot_idx].item_id) & 0xFF) ? 0x15C : 0x15B;
            Frontend_StageFormatText(status_widget, "[%s]", Text_GetStringPtr(text_id, NULL));
        }
    }
}

void Ovl00_Frontend_InitMissionBriefPanel(void) {
    FrontendMenuPage *brief_page;
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *title_widget;
    FrontendStageWidget *tab_brief_widget;
    FrontendStageWidget *main_widget;
    FrontendStageWidget *action_widget;
    u32 mission_type;
    s32 accent_color;

    brief_page = Frontend_GetPrimaryMenuPage();
    menu_ctx = Frontend_GetMenuContext();
    title_widget = StageLookup_FindEntry(brief_page, 0x4000);
    tab_brief_widget = StageLookup_FindEntry(brief_page, 0xA8);
    main_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
    action_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x2AD);
    gMenu_InitPauseStatusPanel_Buffer[0] = 0;
    if (action_widget == NULL) {
        action_widget = StageLookup_FindEntry(menu_ctx->current_page, 3);
    }

    IndexedContainer_Init(
        &gMenu_BriefingContainer,
        &gMenu_OpenPauseRoot_Block_2,
        0x1A4,
        9,
        0x45,
        0xB4,
        0x4A,
        0xE,
        0,
        Menu_SetupTwoColumnRow,
        Menu_FreeRowPair
    );
    gMenu_MissionStats = 0;
    gSaveData_ResetPlayerProfile_State_8 = 0;
    gSaveData_ResetPlayerProfile_Counter = 0;
    gGuardAI_StepMainState_Counter_2 = 0;
    gSaveData_ResetPlayerProfile_State_9 = 0;

    if ((title_widget != NULL) && (tab_brief_widget != NULL) && (action_widget != NULL) && (main_widget != NULL)) {
        MissionState_InitLevel(gMenu_UpdatePauseScreen_Buffer[0], gOvl_Difficulty[0]);
        Frontend_StageFormatText(title_widget, "%s", Text_GetStringPtr((u16)MissionState_GetStageId(), NULL));
        mission_type = MissionState_GetMissionType();
        if ((mission_type == FRONTEND_MISSION_SOLAR_PLANT) ||
            (mission_type == FRONTEND_MISSION_FLASHBACK) ||
            (mission_type == FRONTEND_MISSION_SUBMARINE) ||
            (mission_type == FRONTEND_MISSION_SILO)) {
            accent_color = 0x210000;
        } else {
            accent_color = 0x1F0000;
        }
        tab_brief_widget->display_color = accent_color | 0x24;
        gMenu_InitPauseStatusPanel_Counter = 0;
        gMenu_InitPauseStatusPanel_Flag = 1;
        if (MissionState_GetActiveFlags() != 0) {
            action_widget->widget_id = 0x2AD;
            main_widget->nav_up = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0x2AD);
        } else {
            action_widget->widget_id = 3;
            main_widget->nav_up = (u8)StageLookup_HasEntry(menu_ctx->current_page, 0xC);
        }
    }
}

void Ovl00_Frontend_ClearObjectiveList(void) {
    u8 *obj_str;
    s32 obj_idx;
    s32 obj_limit;

    IndexedContainer_Destroy(&gMenu_BriefingContainer);
    IndexedContainer_Destroy(&gMenu_DossierContainer);
    obj_limit = (s32)(MissionState_GetBriefingParam(0, 0) & 0xFFFF) + 1;
    for (obj_idx = 1; obj_idx < obj_limit; obj_idx++) {
        obj_str = Text_GetStringPtr((u16)MissionState_GetObjectiveFlags((s16)obj_idx, 0), NULL);
        if (obj_str != NULL) {
            obj_str[0] = 6;
            obj_str[1] = 0x7D;
        }
    }
}

void Ovl00_Frontend_BuildMissionSelectMenu(void) {
    FrontendMenuPage *brief_page;
    FrontendMenuContext *menu_ctx;
    FrontendActor *pause_actor;
    FrontendStageWidget *subtitle_widget;
    FrontendStageWidget *tab_obj_widget;
    FrontendStageWidget *tab_brief_widget;
    FrontendStageWidget *tab_qbranch_widget;
    FrontendStageWidget *tab_dossier_widget;
    FrontendStageWidget *cursor_widget;
    FrontendStageWidget *active_tab_widget;
    FrontendOverlayElement **row_elems;
    FrontendOverlayElement *elem;
    FrontendIndexedContainer *container;
    FrontendObjectiveTextDesc *obj_desc;
    s32 tab_changed;
    s32 section_idx;
    s32 subtitle_str_id;
    s32 row_idx;
    s32 line_sum;
    s32 filler_count;
    s32 i;
    u8 elem_width;

    subtitle_str_id = 3;
    section_idx = 0;
    IndexedContainer_RefreshScroll(&gMenu_BriefingContainer);

    brief_page = Frontend_GetPrimaryMenuPage();
    menu_ctx = Frontend_GetMenuContext();
    pause_actor = Frontend_GetPauseMenuActor();
    subtitle_widget = StageLookup_FindEntry(brief_page, 0x4001);
    tab_obj_widget = StageLookup_FindEntry(brief_page, 0xA4);
    tab_brief_widget = StageLookup_FindEntry(brief_page, 0xA8);
    tab_qbranch_widget = StageLookup_FindEntry(brief_page, 0xA9);
    tab_dossier_widget = StageLookup_FindEntry(brief_page, 0xAA);
    cursor_widget = StageLookup_FindEntry(brief_page, 0x9E);

    if ((tab_obj_widget == NULL) || (tab_brief_widget == NULL) || (tab_qbranch_widget == NULL) ||
        (tab_dossier_widget == NULL) || (cursor_widget == NULL) || (subtitle_widget == NULL)) {
        return;
    }

    if (cursor_widget->overlay != NULL) {
        cursor_widget->overlay->rgba_color =
            (cursor_widget->overlay->rgba_color & ~0xFFU) | menu_ctx->cursor_overlay->rgba_color;
    }
    if ((pause_actor->sub_state == 0xA) && (StageMenu_IsAnyInputHeld(0x23) & 0xFF)) {
        menu_ctx->locked_flag = 1;
        menu_ctx->active_widget = StageLookup_FindEntry(menu_ctx->current_page, 0xC);
        menu_ctx->confirm_flag = 1;
        return;
    }

    StageMenu_PopulateOptionList(&gMenu_BriefingContainer, 0, 0);
    tab_changed = 0;
    if ((StageMenu_IsAnyInputHeld(0x1F) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
        gMenu_InitPauseStatusPanel_Counter += 1;
        if ((s16)gMenu_InitPauseStatusPanel_Counter >= 4) {
            gMenu_InitPauseStatusPanel_Counter = 0;
        }
        tab_changed = 1;
    } else if ((StageMenu_IsAnyInputHeld(0x1E) & 0xFF) && (menu_ctx->repeat_dir != 0)) {
        gMenu_InitPauseStatusPanel_Counter -= 1;
        if ((s16)gMenu_InitPauseStatusPanel_Counter < 0) {
            gMenu_InitPauseStatusPanel_Counter = 3;
        }
        tab_changed = 1;
    } else if (gMenu_InitPauseStatusPanel_Flag == 1) {
        gMenu_InitPauseStatusPanel_Flag = 0;
        tab_changed = 1;
    }

    if (!tab_changed) {
        return;
    }

    Sfx_PlayUiSound(0xED);
    IndexedContainer_Destroy(&gMenu_BriefingContainer);
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x44, 0x46, 0xD6, 0x81);
    tab_brief_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;
    tab_obj_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;
    tab_qbranch_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;
    tab_dossier_widget->overlay->rgba_color =
        ((u32)gMenu_OpenMainFrontend_State_1 & ~0xFFU) | menu_ctx->text_alpha;

    switch ((FrontendBriefingTab)(s16)gMenu_InitPauseStatusPanel_Counter) {
    case FRONTEND_TAB_OBJECTIVES:
        subtitle_str_id = 0x108;
        active_tab_widget = tab_obj_widget;
        section_idx = 0;
        break;
    case FRONTEND_TAB_BRIEFING:
        subtitle_str_id = 0x109;
        active_tab_widget = tab_brief_widget;
        section_idx = 1;
        break;
    case FRONTEND_TAB_Q_BRANCH:
        subtitle_str_id = 0x10A;
        active_tab_widget = tab_dossier_widget;
        section_idx = 3;
        break;
    case FRONTEND_TAB_DOSSIER:
        subtitle_str_id = 0x10B;
        active_tab_widget = tab_qbranch_widget;
        section_idx = 2;
        break;
    default:
        active_tab_widget = NULL;
        break;
    }

    if (active_tab_widget != NULL) {
        active_tab_widget->overlay->rgba_color =
            ((u32)gOvl00_Frontend_InitFrontendFlow_State & ~0xFFU) | menu_ctx->text_alpha;
    }
    StageMenu_UpdateCursorOverlay(cursor_widget->overlay, active_tab_widget);
    Frontend_StageFormatText(subtitle_widget, "%s", Text_GetStringPtr(subtitle_str_id, NULL));

    row_elems = Frontend_GetBriefingRowElems();
    row_idx = 1;
    while (row_idx < (s32)(MissionState_GetBriefingParam(section_idx, 1) & 0xFFFF) + 1) {
        obj_desc = MissionState_GetObjectiveText(section_idx, (s16)row_idx);
        elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
        row_elems[row_idx] = elem;
        if (elem != NULL) {
            elem->text_ptr = Frontend_AsS8Ptr(obj_desc->text_ptr);
            if ((section_idx == 0) && (obj_desc != NULL)) {
                obj_desc->text_ptr[0] = 4;
                obj_desc->text_ptr[1] = 0x69;
            }
            Frontend_OverlaySetText(elem, obj_desc->text_ptr, 0x40);
            elem->text_len = (u16)obj_desc->text_len;
            elem_width = (u8)(Font_GetOverlayElementTextWidth(elem) & 0xFF);
            IndexedContainer_AddEntry(&gMenu_BriefingContainer, elem, (s8)((row_idx - 1) & 0xFF), (s8)elem_width);
        }
        row_idx += 1;
    }

    if (((s16)gMenu_InitPauseStatusPanel_Counter == 0) && (MissionState_GetActiveFlags() != 0)) {
        container = Frontend_GetBriefingContainer();
        line_sum = 0;
        for (i = 0; i < (s32)gOvl00_Frontend_BuildMissionSelectMenu_State; i++) {
            line_sum += container->items[i].line_count;
        }
        filler_count = 7 - line_sum;
        for (i = 0; i < filler_count; i++) {
            elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
            row_elems[row_idx] = elem;
            if (elem != NULL) {
                Frontend_OverlaySetText(elem, Text_GetStringPtr(3, NULL), 0x40);
                elem->text_len = 0;
                IndexedContainer_AddEntry(&gMenu_BriefingContainer, elem, (s8)((row_idx - 1) & 0xFF), 1);
                row_idx += 1;
            }
        }
        elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
        row_elems[row_idx] = elem;
        if (elem != NULL) {
            Frontend_OverlaySetText(elem, Text_GetStringPtr(0x2AC, NULL), 0x40);
            elem->text_len = Frontend_Strlen(Text_GetStringPtr(0x2AC, NULL));
            elem_width = (u8)(Font_GetOverlayElementTextWidth(elem) & 0xFF);
            IndexedContainer_AddEntry(&gMenu_BriefingContainer, elem, -1, (s8)elem_width);
        }
    }

    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_BriefingContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_BriefingContainer, 1);
}

void Ovl00_Frontend_ApplySelectedMission(void) {
    FrontendMenuContext *menu_ctx;
    FrontendMenuPage *current_page;
    FrontendStageWidget *widgets;
    FrontendStageWidget *title_widget;
    s32 selected_level;
    s32 max_mission_idx;
    s32 next_mission_idx;
    u16 active_count;
    u16 idx;

    gMenu_InitPauseStatusPanel_Buffer[0] = 1;
    selected_level = Frontend_GetSelectedMissionLevelId();
    max_mission_idx = StageLookup_RemapLevelId((s32)MissionState_GetMissionType());
    next_mission_idx = StageLookup_RemapLevelId(selected_level);
    if ((u32)(next_mission_idx & 0xFFFF) < (u32)((max_mission_idx + 1) & 0xFFFF)) {
        next_mission_idx = StageLookup_RemapLevelId(selected_level);
    } else {
        next_mission_idx = (max_mission_idx + 1) & 0xFFFF;
    }

    menu_ctx = Frontend_GetMenuContext();
    current_page = menu_ctx->current_page;
    current_page->active_slot = (u8)(next_mission_idx & 0xFF);
    title_widget = StageLookup_FindEntry(current_page, 0x4000);

    if (gMenu_LaunchSelectedStage_Buffer[0] != 0) {
        active_count = 0xD;
    } else {
        switch ((FrontendMissionType)selected_level) {
        case FRONTEND_MISSION_COURIER:
            active_count = 6;
            break;
        case FRONTEND_MISSION_THAMES_CHASE:
            active_count = 0;
            break;
        case FRONTEND_MISSION_SUBWAY:
            active_count = 7;
            break;
        case FRONTEND_MISSION_SOLAR_PLANT:
            active_count = 11;
            break;
        case FRONTEND_MISSION_AIRCRAFT:
            active_count = 1;
            break;
        case FRONTEND_MISSION_VALENTINE:
            active_count = 4;
            break;
        case FRONTEND_MISSION_FLASHBACK:
            active_count = 10;
            break;
        case FRONTEND_MISSION_BUNKER:
            active_count = 12;
            break;
        case FRONTEND_MISSION_CITY_STREETS:
            active_count = 13;
            break;
        case FRONTEND_MISSION_SKI_RESORT:
            active_count = 3;
            break;
        case FRONTEND_MISSION_NIGHT_CLUB:
            active_count = 5;
            break;
        case FRONTEND_MISSION_SUBMARINE:
            active_count = 9;
            break;
        case FRONTEND_MISSION_SILO:
            active_count = 8;
            break;
        default:
            active_count = 2;
            break;
        }
    }

    widgets = current_page->widgets;
    for (idx = 0; idx < 0xE; idx++) {
        widgets[idx].flags &= 0xFF7F;
        widgets[idx].flags &= 0xFFF0;
        if (idx <= active_count) {
            widgets[idx].flags |= 1;
            widgets[idx].flags |= 0x80;
        } else {
            widgets[idx].flags |= 5;
        }

        if ((idx != 0) && ((idx % 5) == 0)) {
            widgets[idx].nav_up = (u8)idx;
        } else {
            widgets[idx].nav_up = (idx == 1) ? 0 : (u8)(idx - 1);
        }

        if (idx == 0) {
            widgets[idx].nav_up = 0;
        } else {
            widgets[idx].nav_up = (u8)(idx - 1);
        }

        if (idx < active_count) {
            widgets[idx].nav_down = (u8)(idx + 1);
        } else {
            widgets[idx].nav_down = (u8)idx;
        }

        widgets[idx].nav_left = (u8)idx;
        widgets[idx].nav_right = (u8)idx;
    }

    if (title_widget != NULL) {
        Frontend_StageFormatText(
            title_widget,
            "%s",
            Text_GetStringPtr(widgets[current_page->active_slot].widget_id, NULL)
        );
    }
}

void Ovl00_Frontend_DrawOptionRow(void *row_item, s32 row_index, s32 is_selected) {
    FrontendMenuListItem *item;
    FrontendOverlayElement *elem;
    FrontendMenuContext *menu_ctx;
    s32 row_color;
    u32 align_mode;

    item = Frontend_AsMenuListItem(row_item);
    elem = Frontend_AsOverlayElem(item->pair);
    if (elem == NULL) {
        return;
    }

    elem->pos_x = (u16)item->pos_x;
    elem->pos_y = (u16)item->pos_y;
    menu_ctx = Frontend_GetMenuContext();
    row_color = (is_selected & 0xFF) ? gMenuPageGroup_Init_State : gMenu_SetupTwoColumnRow_State;
    elem->rgba_color = ((u32)row_color & ~0xFFU) | menu_ctx->text_alpha;
    if (is_selected & 0xFF) {
        gOvl00_Frontend_DrawOptionRow_Buffer[0] = item->entry_tag;
    }
    align_mode = ((row_index & 0xFF) == 0) ? 7U : 3U;
    elem->render_flags = (elem->render_flags & ~0xFCU) | (align_mode * 4U);
    if (elem->text_len == 0) {
        elem->text_ptr = Frontend_AsS8Ptr("");
        elem->text_len = Frontend_Strlen("");
    }
    OverlayElement_SetPairBlendMode(3);
}

void Ovl00_Frontend_InitOptionsListWidget(void) {
    FrontendOverlayElement **row_elems;
    FrontendOverlayElement *elem;
    s32 row_idx;

    IndexedContainer_Init(
        &gMenu_OptionsContainer,
        &gOvl00_Frontend_InitOptionsListWidget_Block,
        0x270,
        0xA,
        0x42,
        0xB4,
        0x38,
        0xE,
        1,
        Ovl00_Frontend_DrawOptionRow,
        Menu_FreeRowPair
    );
    OverlayElement_SetupSecondary(gMenu_OpenMainFrontend_Buffer_1[0], 0x36, 0x2C, 0xC8, 0x98);
    row_elems = Frontend_GetOptionsRowElems();
    for (row_idx = 0; row_idx < 0x34; row_idx++) {
        elem = OverlayElement_AllocAndInsert(gMenu_OpenMainFrontend_Buffer_1[0]);
        row_elems[row_idx] = elem;
        if (elem != NULL) {
            Frontend_OverlaySetText(elem, Text_GetStringPtr(3, NULL), 0x40);
            elem->text_len = 0;
        }
        IndexedContainer_AddEntry(&gMenu_OptionsContainer, elem, (s8)(row_idx & 0xFF), 1);
    }
    TwineOverlayElement_SetupPrimary(gMenu_OpenMainFrontend_Buffer_1[0]);
    IndexedContainer_SetSelectedIndex(&gMenu_OptionsContainer, 0);
    IndexedContainer_SetScrollOffset(&gMenu_OptionsContainer, 1);
    IndexedContainer_RefreshScroll(&gMenu_OptionsContainer);
}

void Ovl00_Frontend_TickOptionsListWidget(void) {
    IndexedContainer_RefreshScroll(&gMenu_OptionsContainer);
    StageMenu_PopulateOptionList(&gMenu_OptionsContainer, 2, 0);
}

void Ovl00_Frontend_CloseOptionsListWidget(void) {
    IndexedContainer_Destroy(&gMenu_OptionsContainer);
}

void Ovl00_Frontend_SyncPlayerPreview(void) {
    FrontendMenuContext *menu_ctx;

    menu_ctx = Frontend_GetMenuContext();
    if (gMenu_OpenOptionsAudio_Flag != 0) {
        Ovl00_Frontend_RefreshGadgetSummary();
        gMenu_OpenOptionsAudio_Flag = 0;
        gOvl00_Frontend_SyncPlayerPreview_State = gVideo_ApplyBrightnessGamma_Buffer[0];
    }
    if ((gVideo_ApplyBrightnessGamma_Buffer[0] != gOvl00_Frontend_SyncPlayerPreview_State) || (menu_ctx->locked_flag != 0)) {
        Ovl00_Frontend_RefreshGadgetSummary();
        gOvl00_Frontend_SyncPlayerPreview_State = gVideo_ApplyBrightnessGamma_Buffer[0];
    }
}

void Ovl00_Frontend_RefreshGadgetSummary(void) {
    FrontendMenuContext *menu_ctx;
    FrontendStageWidget *gadget_widget;
    u8 *palette_bytes;
    u16 *palette_words;
    s32 alpha_bit;
    s32 i;

    menu_ctx = Frontend_GetMenuContext();
    gadget_widget = StageLookup_FindEntry(menu_ctx->current_page, 0x11D);
    if (gadget_widget == NULL) {
        return;
    }

    alpha_bit = (menu_ctx->active_widget->widget_id == 0x20) ? 1 : 0;
    palette_bytes = Frontend_GetWeaponPaletteBytes();
    palette_words = gadget_widget->overlay->palette_words;
    for (i = 0; i < 0x100; i++) {
        s32 base = i * 3;
        palette_words[i] = (u16)(alpha_bit | Video_ApplyBrightnessGamma(
            palette_bytes[base],
            palette_bytes[base + 1],
            palette_bytes[base + 2]
        ));
    }
}

void Ovl00_Frontend_OpenMultiplayerSetup(void) {
    FrontendMenuContext *menu_ctx;
    FrontendActor *pause_actor;
    s32 next_page_id;

    menu_ctx = Frontend_GetMenuContext();
    pause_actor = Frontend_GetPauseMenuActor();
    menu_ctx->active_widget->state_flags |= 0x10;
    if (menu_ctx->confirm_flag == 1) {
        menu_ctx->confirm_flag = 0;
        if (MissionState_IsSpecialObjectiveReady() & 0xFFFF) {
            menu_ctx->confirm_flag = 1;
            if ((pause_actor != NULL) && (pause_actor->sub_state != 0xF)) {
                if (pause_actor->sub_state != 0xE) {
                    pause_actor->sub_state = 0xE;
                }
            } else {
                gStage_ProfileSlotStats[0] = 0;
                gCutscene_Tick_Buffer_3[0] = 0;
                gCutscene_Tick_Buffer_4[0] = 0;
                gCutscene_Tick_Buffer_5[0] = 0;
                Frontend_StartCutsceneWithId(0x23U);
                gTitleMenuActor_Spawn_Buffer[0] = 0x1F;
            }
        } else {
            StageMenu_SetElementsAlpha(0xFF);
            next_page_id = menu_ctx->active_widget->param;
            if (next_page_id != 0) {
                StageMenu_SetActivePage(
                    (u16)(next_page_id & 0xFF),
                    gMenu_OpenMainFrontend_State_5,
                    (u16)pause_actor->sub_state
                );
            }
        }
    } else {
        StageMenu_HandleNavigationInput();
    }
}

void Ovl00_Frontend_TickMultiplayerSetup(void) {
    FrontendMenuContext *menu_ctx;

    StageMenu_HandleNavigationInput();
    menu_ctx = Frontend_GetMenuContext();
    if ((menu_ctx != NULL) && (menu_ctx->confirm_flag != 0)) {
        if (gOvl00_Frontend_TickMultiplayerSetup_Flag != 1) {
            gGame_MainLoopTick_Buffer_4[0] = 0x24;
            gMenu_UpdatePauseScreen_Buffer[0] = 0x24;
            if (gAnim_InitActorRig_Buffer[0] == 0) {
                gOvl00_Frontend_TickMultiplayerSetup_Flag = 1;
                StageMenu_ExitToGameplay();
                gStage_ProfileSlotStats[0] = 0;
                gCutscene_Tick_Buffer_3[0] = 0;
                gCutscene_Tick_Buffer_4[0] = 0;
                gCutscene_Tick_Buffer_5[0] = 0;
                Frontend_StartCutsceneWithId(gOvl00_Frontend_DrawOptionRow_Buffer[0]);
            }
        }
    } else {
        gOvl00_Frontend_TickMultiplayerSetup_Flag = 0;
    }
}
