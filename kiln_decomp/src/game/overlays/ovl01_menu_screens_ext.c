/* Modular unit overlays/ovl01_menu_screens_ext: Ovl01_Multiplayer_SpawnTeamBase, Ovl01_Multiplayer_TickUplinkTerminal, Ovl01_Multiplayer_SpawnUplinkTerminal and helpers. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

static const f64 sOvl01_HealthBarScale = 48.0;
f32 sOvl01_MapRadarSpan;

void *Ovl01_Multiplayer_SpawnTeamBase(void *pos, void *rot, s16 team_id) {
    Vec3f *spawn_pos;
    FrontendActor *base_actor;
    Vec3f **base_positions;
    s32 *drop_cooldowns;
    s32 *alarm_voices;
    FrontendOverlayLayoutDesc *base_descs;
    FrontendOverlayElement **flag_icons;
    FrontendActor **stand_actors;
    u16 idx;

    if ((u32)(gStage_ProfileDifficultyState[0] - 2) >= 2U) {
        return NULL;
    }

    spawn_pos = Frontend_AsVec3f(pos);
    base_actor = Frontend_AllocActorAt(spawn_pos, rot);
    idx = (u16)team_id;
    if (base_actor == NULL) {
        return NULL;
    }

    base_positions = Frontend_GetTeamBasePositions();
    drop_cooldowns = Frontend_GetTeamFlagDropCooldowns();
    alarm_voices = Frontend_GetTeamFlagAlarmVoices();
    base_descs = Frontend_GetTeamBaseIconDescs();
    flag_icons = Frontend_GetTeamFlagHudIcons();
    stand_actors = Frontend_GetTeamFlagStandActors();

    base_positions[idx] = &base_actor->pos;
    drop_cooldowns[idx] = 0;
    alarm_voices[idx] = 0;
    base_actor->type_id = FRONTEND_TARGET_TEAM_BASE;
    base_actor->sub_state = team_id;
    base_actor->scale = 1.0f;
    base_actor->render_flags &= ~0x200U;
    base_actor->flags |= 1U;

    if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CAPTURE_FLAG) {
        base_descs[idx].entry_index = 0xC;
        ModelAsset_AttachToActor(base_actor, (idx == 0) ? 7 : 8, 0xF4);
    } else {
        base_descs[idx].entry_index = 0x14;
        ModelAsset_AttachToActor(base_actor, 1, 0xF4);
        if (idx == 0) {
            base_actor->tint_b = 0xB4;
        } else {
            base_actor->tint_r = 0xB4;
        }
        base_actor->tint_g = 0xB4;
        base_actor->pos.y += 0.76f;
        base_actor->prev_pos.y += 0.76f;
    }

    WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), base_actor, 1);
    TwineVisualComponent_SetRenderFlags(base_actor);
    flag_icons[idx] = OverlayElement_CreateFromDesc(&base_descs[idx]);
    stand_actors[idx] = base_actor;
    return base_actor;
}

void Ovl01_Multiplayer_TickUplinkTerminal(void *terminal_actor) {
    FrontendActor *terminal;
    FrontendActor **stand_actors;
    FrontendActor **flag_carriers;
    FrontendOverlayElement **flag_icons;
    Vec3f *uplink_positions;
    u8 *flag_at_base;
    u8 *capture_counters;
    FrontendActor *enemy_flag;
    u8 enemy_team;

    terminal = Frontend_AsActor(terminal_actor);
    flag_at_base = Frontend_GetFlagAtBaseFlags();
    if ((gStage_ProfileDifficultyState[0] == FRONTEND_MODE_UPLINK) &&
        (flag_at_base[terminal->sub_state] == 0)) {
        return;
    }

    stand_actors = Frontend_GetTeamFlagStandActors();
    flag_carriers = Frontend_GetTeamFlagCarriers();
    flag_icons = Frontend_GetTeamFlagHudIcons();
    uplink_positions = Frontend_GetTeamUplinkBasePositions();
    capture_counters = Frontend_GetCaptureCounters();

    enemy_team = (u8)((terminal->sub_state & 0xFF) ^ 1);
    enemy_flag = stand_actors[enemy_team];
    if ((enemy_flag != NULL) && (Vec3_DistanceApprox(&enemy_flag->pos, &terminal->pos) < 2.0f)) {
        if (flag_carriers[enemy_team] != NULL) {
            s8 *team_str = Frontend_AsS8Ptr(Text_GetStringPtr((enemy_team == 0) ? 0x6F : 0x6E, NULL));
            s8 *verb_str = Frontend_AsS8Ptr(Text_GetStringPtr(0x28D, NULL));
            s32 color_code = (enemy_team == 0) ? 0xC : 5;
            sprintf(
                Frontend_AsCStr(gOvl01_Multiplayer_TickCaptureBase_Buffer),
                "\x05%c%s %s",
                color_code,
                Frontend_AsCStr(team_str),
                Frontend_AsCStr(verb_str)
            );
            Frontend_QueueHudMsg(0, gOvl01_Multiplayer_TickCaptureBase_Buffer, 6, 0x3C);
            Sfx_PlayUiSound(0x21A);
        }

        TimeCounter_SetMinutesAndSeconds(
            &capture_counters[terminal->sub_state * 8],
            (capture_counters[terminal->sub_state * 8] + 1) & 0xFF,
            0
        );
        enemy_flag->pos = uplink_positions[enemy_team];
        enemy_flag->prev_pos = uplink_positions[enemy_team];
        TwineVisualComponent_SetRenderFlags(enemy_flag);

        if ((flag_carriers[enemy_team] != NULL) && (flag_carriers[enemy_team]->ext_data != NULL)) {
            Frontend_AsPlayerData(flag_carriers[enemy_team]->ext_data)->mp_stats->score_kills += 10;
        }

        flag_carriers[enemy_team] = NULL;
        flag_icons[enemy_team]->render_flags = (flag_icons[enemy_team]->render_flags & ~0xFCU) | 0x1CU;
        terminal->xform.rot.x = 0.0f;
        terminal->xform.rot.y = 0.0f;
        terminal->xform.rot.z = 0.0f;
    }
}

void *Ovl01_Multiplayer_SpawnUplinkTerminal(void *pos, void *rot, s16 team_id) {
    Vec3f *spawn_pos;
    FrontendActor *terminal;
    FrontendActor **uplink_actors;
    FrontendActor **flag_carriers;
    Vec3f *uplink_positions;
    u8 *flag_at_base;
    u8 *capture_counters;
    s32 *alarm_voices;
    u16 idx;

    if ((u32)(gStage_ProfileDifficultyState[0] - 2) >= 2U) {
        return NULL;
    }

    spawn_pos = Frontend_AsVec3f(pos);
    terminal = Frontend_AllocActorAt(spawn_pos, rot);
    idx = (u16)team_id;
    if (terminal == NULL) {
        return NULL;
    }

    uplink_actors = Frontend_GetTeamUplinkActors();
    flag_carriers = Frontend_GetTeamFlagCarriers();
    uplink_positions = Frontend_GetTeamUplinkBasePositions();
    flag_at_base = Frontend_GetFlagAtBaseFlags();
    capture_counters = Frontend_GetCaptureCounters();
    alarm_voices = Frontend_GetTeamFlagAlarmVoices();

    ModelAsset_AttachToActor(terminal, 6, 0xF4);
    uplink_positions[idx] = *spawn_pos;
    terminal->type_id = FRONTEND_TARGET_UPLINK_TERM;
    terminal->sub_state = team_id;
    terminal->scale = 1.0f;
    uplink_actors[idx] = terminal;
    flag_at_base[idx] = 1;
    flag_carriers[idx] = NULL;
    TimeCounter_Init(&capture_counters[idx * 8], 0x1E);
    Sfx_StopVoiceAndUnregister(alarm_voices[idx]);
    alarm_voices[idx] = 0;
    terminal->render_flags &= ~0x200U;
    if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_UPLINK) {
        uplink_positions[idx].y += 0.76f;
    }
    WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), terminal, 1);
    if (idx == 0) {
        terminal->tint_b = 0xB4;
    } else {
        terminal->tint_r = 0xB4;
    }
    terminal->tint_g = 0xB4;
    return terminal;
}

void Ovl01_Multiplayer_ClearTeamSpawnRefs(void *actor) {
    FrontendActor *target;
    FrontendActor **flag_carriers;
    FrontendActor **stand_actors;
    FrontendOverlayElement **flag_icons;
    s32 *drop_cooldowns;
    s32 i;

    target = Frontend_AsActor(actor);
    flag_carriers = Frontend_GetTeamFlagCarriers();
    stand_actors = Frontend_GetTeamFlagStandActors();
    flag_icons = Frontend_GetTeamFlagHudIcons();
    drop_cooldowns = Frontend_GetTeamFlagDropCooldowns();

    for (i = 0; i < 2; i++) {
        if (target == flag_carriers[i]) {
            drop_cooldowns[i] = TwineTimeCounter_ToTotalTicks(&gStage_MissionTimer);
            flag_carriers[i] = NULL;
            TwineVisualComponent_SetRenderFlags(stand_actors[i]);
            flag_icons[i]->render_flags = (flag_icons[i]->render_flags & ~0xFCU) | 0x1CU;
        }
    }
}

void Ovl01_Multiplayer_UpdateScoreHud(void) {
    FrontendOverlayElement *elem;
    FrontendOverlayElement **top_slots;

    if ((TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerA) & 0xFFFF) == 0) {
        return;
    }
    elem = Frontend_AsOverlayElem(
        Ovl01_Multiplayer_CreateHudSprite(
            gMenu_RadarCoordX,
            gOvl01_Multiplayer_UpdateScoreHud_State_2,
            gOvl01_Multiplayer_UpdateScoreHud_Buffer,
            4
        )
    );
    if (elem != NULL) {
        top_slots = Frontend_GetHudTopTextSlots();
        elem->draw_flags = 0x21;
        elem->rgba_color = (u32)gOvl01_Multiplayer_UpdateScoreHud_State_1;
        TimeCounter_FormatString(&gStage_ProfileTimerA, gOvl01_Multiplayer_UpdateScoreHud_Buffer);
        elem->text_len = Frontend_Strlen(gOvl01_Multiplayer_UpdateScoreHud_Buffer);
        top_slots[0] = elem;
    }
}

void Ovl01_Multiplayer_InitMatchTimerHud(void) {
    FrontendOverlayElement *elem;
    FrontendOverlayElement **top_slots;

    TimeCounter_Init(&gOvl01_Multiplayer_HandlePlayerKill_Block, 0x1E);
    elem = Frontend_AsOverlayElem(
        Ovl01_Multiplayer_CreateHudSprite(
            gMenu_RadarCoordX,
            (u16)(gOvl01_Multiplayer_UpdateScoreHud_State_2 - 0xE),
            gOvl01_Multiplayer_InitMatchTimerHud_Buffer,
            4
        )
    );
    if (elem != NULL) {
        top_slots = Frontend_GetHudTopTextSlots();
        elem->draw_flags = 0x21;
        elem->rgba_color = (u32)gMenuPageGroup_Init_State;
        TimeCounter_FormatString(&gOvl01_Multiplayer_HandlePlayerKill_Block, gOvl01_Multiplayer_InitMatchTimerHud_Buffer);
        elem->text_len = Frontend_Strlen(gOvl01_Multiplayer_InitMatchTimerHud_Buffer);
        top_slots[1] = elem;
    }
}

void Ovl01_Multiplayer_TickMatchTimerHud(void) {
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement *timer_elem;
    s32 remaining_ticks;

    if (gGame_MainLoopTick_Buffer_3[0] == 0) {
        return;
    }

    top_slots = Frontend_GetHudTopTextSlots();
    timer_elem = top_slots[1];
    if (timer_elem == NULL) {
        return;
    }

    remaining_ticks = (s16)TwineTimeCounter_ToTotalTicks(&gOvl01_Multiplayer_HandlePlayerKill_Block);
    if (remaining_ticks > 0) {
        if ((TwineTimeCounter_ToTotalTicks(&gOvl01_Multiplayer_HandlePlayerKill_Block) < 6) && (gOvl01_Multiplayer_TickMatchTimerHud_Flag == 0)) {
            Sfx_PlayUiSound(0x123);
        }
        TimeCounter_AddTicks(&gOvl01_Multiplayer_HandlePlayerKill_Block, -1);
        timer_elem->render_flags = (timer_elem->render_flags & ~0xFCU) | 0x14U;
    } else {
        Ovl01_Multiplayer_ClearAllObjectives();
        timer_elem->render_flags = (timer_elem->render_flags & ~0xFCU) | 0x1CU;
    }
    TimeCounter_FormatString(&gOvl01_Multiplayer_HandlePlayerKill_Block, gOvl01_Multiplayer_InitMatchTimerHud_Buffer);
    timer_elem->text_len = Frontend_Strlen(gOvl01_Multiplayer_InitMatchTimerHud_Buffer);
}

void Ovl01_Multiplayer_TickCountdownClock(s16 delta_ticks) {
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement *clock_elem;
    s32 limit_ticks;

    if (gGame_MainLoopTick_Buffer_3[0] == 0) {
        return;
    }

    TimeCounter_AddTicks(&gStage_ProfileTimerB, delta_ticks);
    limit_ticks = TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerA) & 0xFFFF;
    if (limit_ticks == 0) {
        return;
    }

    if (gGame_MainLoopTick_Buffer_1[0] == 0) {
        u8 expired = ((s16)TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerB) < 1) ? 1 : 0;
        gGame_MainLoopTick_Buffer_1[0] = expired;
        if (expired != 0) {
            gMission_TriggerEndSequence_State = 0x1E;
        }
    }
    if ((TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerB) < 0xB) && (gMenu_UpdatePauseScreen_Flag == 0)) {
        Sfx_PlayUiSound(0x123);
    }

    top_slots = Frontend_GetHudTopTextSlots();
    clock_elem = top_slots[0];
    if (clock_elem != NULL) {
        clock_elem->rgba_color = (TwineTimeCounter_ToTotalTicks(&gStage_ProfileTimerB) < 0x3C)
                                     ? (u32)gMenu_DrawToggleRow_State_2
                                     : (u32)gOvl01_Multiplayer_UpdateScoreHud_State_1;
        TimeCounter_FormatString(&gStage_ProfileTimerB, gOvl01_Multiplayer_UpdateScoreHud_Buffer);
        clock_elem->text_len = Frontend_Strlen(gOvl01_Multiplayer_UpdateScoreHud_Buffer);
    }
}

void Ovl01_Multiplayer_RefreshPlayerColors(void) {
    FrontendMissionSlot *slots;
    FrontendOverlayElement **center_elems;
    FrontendOverlayLayoutDesc *banner_descs;
    s32 i;

    slots = Frontend_GetMissionSlots();
    center_elems = Frontend_GetPlayerRadarCenterElems();
    banner_descs = Frontend_GetBannerDescs();

    for (i = 0; i < gHud_QueueTextMessage_State_2; i++) {
        u8 mode = slots[i].radar_mode;
        if ((mode != 0) && ((mode < 4) || (mode == 5))) {
            banner_descs[6].slot_index = (s16)i;
            center_elems[i] = OverlayElement_CreateFromDesc(&banner_descs[6]);
        } else {
            center_elems[i] = NULL;
        }
    }
}

void Ovl01_Multiplayer_HideAllRadarBlips(void) {
    FrontendActor **player_actors;
    FrontendOverlayElement **center_elems;
    Vec3f *king_origin;
    s32 i;

    player_actors = Frontend_GetPlayerActors();
    center_elems = Frontend_GetPlayerRadarCenterElems();
    king_origin = Frontend_GetKingFlagOrigin();

    for (i = 0; i < gHud_QueueTextMessage_State_2; i++) {
        FrontendActor *player = player_actors[i];
        if ((player != NULL) && (player->ext_data != NULL)) {
            FrontendOverlayElement *elem = center_elems[i];
            if (elem != NULL) {
                Ovl01_Multiplayer_ProjectRadarBlip(elem, player, king_origin, i);
                elem->pos_x -= 4;
                elem->pos_y -= 4;
            }
        }
    }
}

void Ovl01_Multiplayer_InitRadarSprites(void) {
    FrontendOverlayLayoutDesc *status_descs;
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement **blip_grid;
    FrontendMissionSlot *slots;
    s32 vp;
    s32 idx;

    status_descs = Frontend_GetHudStatusDescs();
    top_slots = Frontend_GetHudTopTextSlots();
    blip_grid = Frontend_GetPlayerRadarCenterElems();
    slots = Frontend_GetMissionSlots();

    top_slots[3] = OverlayElement_CreateFromDesc(&status_descs[0]);
    top_slots[4] = OverlayElement_CreateFromDesc(&status_descs[1]);
    top_slots[5] = OverlayElement_CreateFromDesc(&status_descs[2]);

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        u8 mode = slots[vp].radar_mode;
        if ((mode != 0) && ((mode < 4) || (mode == 5))) {
            for (idx = 0; idx < 3; idx++) {
                FrontendOverlayElement *elem = OverlayElement_AllocAndInsert(vp);
                if (elem != NULL) {
                    TwineAnimObject_ApplyBankEntry(elem, 0x13, 0xF4);
                    elem->rgba_color = (u32)gMenu_OpenMainFrontend_State_1;
                    blip_grid[(idx * 4) + vp] = elem;
                }
            }
        } else {
            for (idx = 0; idx < 3; idx++) {
                blip_grid[(idx * 4) + vp] = NULL;
            }
        }
    }
}

void Ovl01_Multiplayer_UpdateBotRadarBlips(void) {
    FrontendOverlayElement **blip_grid;
    FrontendActor **player_actors;
    FrontendActor **crate_actors;
    Vec3f *crate_positions;
    s32 vp;
    s32 idx;

    blip_grid = Frontend_GetPlayerRadarCenterElems();
    player_actors = Frontend_GetPlayerActors();
    crate_actors = Frontend_GetObjectiveCrateActors();
    crate_positions = Frontend_GetObjectiveCratePositions();

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        for (idx = 0; idx < 3; idx++) {
            FrontendOverlayElement *elem = blip_grid[(idx * 4) + vp];
            if (elem != NULL) {
                Ovl01_Multiplayer_ProjectRadarBlip(elem, player_actors[vp], &crate_positions[idx], vp);
                switch ((FrontendRadarBlipOwner)crate_actors[idx]->owner_or_timer) {
                case FRONTEND_BLIP_TEAM_RED:
                    elem->rgba_color = (u32)gOvl01_Multiplayer_UpdateBotRadarBlips_State;
                    break;
                case FRONTEND_BLIP_TEAM_BLUE:
                    elem->rgba_color = (u32)gMenu_DrawToggleRow_State_1;
                    break;
                default:
                    elem->rgba_color = (u32)gMenu_OpenMainFrontend_State_1;
                    break;
                }
            }
        }
    }
}

void Ovl01_Multiplayer_UpdateFlagRadarBlips(void) {
    FrontendMissionSlot *slots;
    FrontendOverlayElement **blip_grid;
    s32 vp;
    s32 idx;

    slots = Frontend_GetMissionSlots();
    blip_grid = Frontend_GetPlayerRadarCenterElems();

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        u8 mode = slots[vp].radar_mode;
        if ((mode != 0) && ((mode < 4) || (mode == 5))) {
            u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)vp);
            u8 player_team = slots[remapped].team_or_ready;

            for (idx = 0; idx < 4; idx++) {
                if ((mode == 2) && (gMenu_EnterBriefingScreen_Buffer[0] == 1)) {
                    if ((idx & 1) == 0) {
                        if (player_team != 1) {
                            continue;
                        }
                    } else if (player_team != 0) {
                        continue;
                    }
                }
                if ((mode == 3) && (gMenu_EnterBriefingScreen_Buffer[0] == 1)) {
                    if ((idx & 1) != 0) {
                        if (player_team == 0) {
                            continue;
                        }
                    } else if (player_team == 1) {
                        continue;
                    }
                }

                {
                    FrontendOverlayElement *elem = OverlayElement_AllocAndInsert(vp);
                    if (elem != NULL) {
                        s32 sprite_id = (idx < 2) ? 0x13 : 0x12;
                        TwineAnimObject_ApplyBankEntry(elem, sprite_id, 0xF4);
                        elem->render_flags = (elem->render_flags & ~0xFCU) | 0x10U;
                        elem->rgba_color = ((idx & 1) == 0)
                                               ? (u32)gOvl01_Multiplayer_UpdateBotRadarBlips_State
                                               : (u32)gMenu_FormatObjectiveSummaryRow_State;
                        blip_grid[(idx * 4) + vp] = elem;
                    }
                }
            }
        } else {
            for (idx = 0; idx < 4; idx++) {
                blip_grid[(idx * 4) + vp] = NULL;
            }
        }
    }
}

void Ovl01_Multiplayer_UpdatePlayerRadarBlips(void) {
    FrontendOverlayElement **blip_grid;
    FrontendActor **player_actors;
    Vec3f **base_positions;
    Vec3f *uplink_positions;
    s32 vp;
    s32 idx;

    blip_grid = Frontend_GetPlayerRadarCenterElems();
    player_actors = Frontend_GetPlayerActors();
    base_positions = Frontend_GetTeamBasePositions();
    uplink_positions = Frontend_GetTeamUplinkBasePositions();

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        for (idx = 0; idx < 4; idx++) {
            FrontendOverlayElement *elem = blip_grid[(idx * 4) + vp];
            if (elem != NULL) {
                Vec3f *target_pos = (idx < 2) ? base_positions[idx] : &uplink_positions[idx - 2];
                Ovl01_Multiplayer_ProjectRadarBlip(elem, player_actors[vp], target_pos, vp);
            }
        }
    }
}

void Ovl01_Multiplayer_ComputeMapBounds(void) {
    FrontendCameraRoomSlot **camera_slots;
    FrontendActor *node;
    f32 min_x;
    f32 max_x;
    f32 min_z;
    f32 max_z;
    f32 span_x;
    f32 span_z;

    min_z = 99999.0f;
    max_z = -99999.0f;
    min_x = 99999.0f;
    max_x = -99999.0f;

    camera_slots = Frontend_GetCameraRoomSlots();
    for (node = *camera_slots[0]->room_actor_head; node != NULL; node = node->room_next) {
        if ((u16)node->flags == 0x46U) {
            FrontendRoomBounds *b = node->xform.bounds;
            if (b->max_x > max_x) {
                max_x = b->max_x;
            }
            if (b->max_z > max_z) {
                max_z = b->max_z;
            }
            if (b->min_x < min_x) {
                min_x = b->min_x;
            }
            if (b->min_z < min_z) {
                min_z = b->min_z;
            }
        }
    }

    span_x = max_x - min_x;
    span_z = max_z - min_z;
    sOvl01_MapRadarSpan = (span_z < span_x) ? span_x : span_z;
    sOvl01_MapRadarSpan *= 0.75f;
}

void Ovl01_Multiplayer_BroadcastKillMessage(s8 player_idx) {
    s8 msg_buf[0x40];
    FrontendMissionSlot *slots;
    u16 remapped;

    slots = Frontend_GetMissionSlots();
    remapped = (u16)TwineStageLookup_RemapIndex((u16)player_idx);
    sprintf(
        Frontend_AsCStr(msg_buf),
        "%s %s",
        Frontend_AsCStr(slots[remapped].label),
        Frontend_AsCStr(Text_GetStringPtr(0x28B, NULL))
    );
    Frontend_QueueHudMsg(0, msg_buf, 6, 0x3C);
}

void Ovl01_Multiplayer_UpdateTeamKillTracker(s16 player_idx) {
    FrontendPlayerData **player_data_table;
    FrontendMpPlayerStats *target_stats;
    FrontendOverlayElement **rank_elems;
    s16 *rank_timers;
    s16 *team_scores;
    s8 *rank_strings;
    u8 team_id;
    s32 i;
    s32 rank_place;
    u16 rank_str_id;

    if ((s32)player_idx >= gHud_QueueTextMessage_State_2) {
        return;
    }

    player_data_table = Frontend_GetPlayerDataTable();
    target_stats = player_data_table[player_idx]->mp_stats;
    team_id = target_stats->team_id;
    rank_elems = Frontend_GetRankElems();
    rank_timers = Frontend_GetRankTimers();
    team_scores = Frontend_GetTeamMatchScores();
    rank_strings = Frontend_GetRankStringsBase();

    if (team_id == 2) {
        s32 my_net = (s32)target_stats->score_kills - (s32)target_stats->score_deaths;
        rank_place = gHud_DrawRadarAndMarkers_State;
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            if (i != (s32)player_idx) {
                FrontendMpPlayerStats *other = player_data_table[i]->mp_stats;
                s32 other_net = (s32)other->score_kills - (s32)other->score_deaths;
                if (my_net >= other_net) {
                    rank_place -= 1;
                }
            }
        }
        switch ((FrontendRankPlacement)rank_place) {
        case FRONTEND_RANK_FIRST:
            rank_str_id = 0x2E5;
            break;
        case FRONTEND_RANK_SECOND:
            rank_str_id = 0x2E6;
            break;
        case FRONTEND_RANK_THIRD:
            rank_str_id = 0x2E7;
            break;
        case FRONTEND_RANK_FOURTH:
            rank_str_id = 0x2E8;
            break;
        default:
            rank_str_id = 0;
            break;
        }
        if (rank_str_id != 0) {
            sprintf(
                Frontend_AsCStr(&rank_strings[(s32)player_idx * 0xC]),
                "%s",
                Frontend_AsCStr(Text_GetStringPtr(rank_str_id, NULL))
            );
        }
        rank_elems[player_idx]->render_flags =
            (rank_elems[player_idx]->render_flags & ~0xFCU) | 0xCU;
        rank_elems[player_idx]->rgba_color = 0xFFFFFFFFU;
        rank_timers[player_idx] = 0x3C;
        return;
    }

    rank_str_id = (team_scores[team_id] >= team_scores[1 - (s32)team_id]) ? 0x2E5 : 0x2E6;
    sprintf(
        Frontend_AsCStr(&rank_strings[(s32)player_idx * 0xC]),
        "%s",
        Frontend_AsCStr(Text_GetStringPtr(rank_str_id, NULL))
    );
    rank_elems[player_idx]->render_flags =
        (rank_elems[player_idx]->render_flags & ~0xFCU) | 0xCU;
    rank_elems[player_idx]->rgba_color = (team_id == 0) ? 0xFF2020FFU : 0x2020FFFFU;
    rank_timers[player_idx] = 0x3C;
}

void Ovl01_Multiplayer_LayoutSplitscreenHud(void) {
    FrontendActor **player_actors;
    FrontendCameraRoomSlot **camera_slots;
    FrontendMissionSlot *slots;
    FrontendOverlayElement **radar_grid;
    FrontendOverlayElement **score_elems;
    FrontendOverlayElement **rank_elems;
    s16 *rank_timers;
    s8 *rank_strings;
    s8 *score_strings;
    s16 *radar_cx;
    s16 *radar_cy;
    f32 vp_half_w;
    f32 vp_half_h;
    s32 vp;
    s32 slot_idx;
    s32 other_idx;
    s16 margin_x;
    s16 margin_y;

    vp_half_w = 160.0f;
    vp_half_h = 120.0f;
    if (gHud_QueueTextMessage_State_2 == 2) {
        if (gHud_QueueTextMessage_Buffer[0] == 1) {
            vp_half_w = 80.0f;
        }
        vp_half_h = 60.0f;
    } else if ((gHud_QueueTextMessage_State_2 >= 2) && (gHud_QueueTextMessage_State_2 < 5)) {
        vp_half_w = 80.0f;
        vp_half_h = 60.0f;
    }

    Ovl01_Multiplayer_ComputeMapBounds();

    player_actors = Frontend_GetPlayerActors();
    camera_slots = Frontend_GetCameraRoomSlots();
    slots = Frontend_GetMissionSlots();
    radar_grid = Frontend_GetRadarBlipGrid();
    score_elems = Frontend_GetScoreTextElems();
    rank_elems = Frontend_GetRankElems();
    rank_timers = Frontend_GetRankTimers();
    rank_strings = Frontend_GetRankStringsBase();
    score_strings = Frontend_GetScoreStringsBase();
    radar_cx = Frontend_GetRadarViewportCenterX();
    radar_cy = Frontend_GetRadarViewportCenterY();

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        FrontendPlayerData *pdata;
        u8 radar_mode;
        FrontendOverlayElement *radar_bg;

        if (camera_slots[vp] == NULL) {
            continue;
        }

        pdata = Frontend_AsPlayerData(player_actors[vp]->ext_data);
        if (gHud_QueueTextMessage_State_2 == 2) {
            if (gHud_QueueTextMessage_Buffer[0] != 0) {
                margin_y = 4;
                margin_x = (vp != 0) ? -4 : 8;
            } else {
                margin_x = -4;
                margin_y = (vp != 0) ? -4 : 4;
            }
        } else if ((gHud_QueueTextMessage_State_2 >= 3) && (gHud_QueueTextMessage_State_2 < 5)) {
            margin_x = ((vp == 0) || (vp == 2)) ? 8 : -4;
            margin_y = (vp >= 2) ? -4 : 4;
        } else {
            margin_x = -4;
            margin_y = 4;
        }

        for (slot_idx = 0; slot_idx < 3; slot_idx++) {
            pdata->hud_elems[slot_idx] = NULL;
            if ((gHud_UpdatePlayerDisplay_Buffer[0] != 0) && (slot_idx == FRONTEND_HUD_SLOT_WEAPON)) {
                continue;
            }
            {
                FrontendOverlayElement *elem = OverlayElement_AllocAndInsert(pdata->player_slot);
                pdata->hud_elems[slot_idx] = elem;
                if (elem != NULL) {
                    s16 px = 0;
                    s16 py = 0;
                    u8 *state_out = NULL;
                    switch ((FrontendHudSlotIndex)slot_idx) {
                    case FRONTEND_HUD_SLOT_AMMO:
                        px = (s16)(((2.0f * vp_half_w) - 16.0f) + (f32)margin_x);
                        py = (s16)((2.0f * vp_half_h) - 34.0f);
                        state_out = pdata->hud_ammo_state;
                        break;
                    case FRONTEND_HUD_SLOT_WEAPON:
                        px = 0x16;
                        py = (s16)((2.0f * vp_half_h) - 34.0f);
                        state_out = pdata->hud_weapon_state;
                        break;
                    case FRONTEND_HUD_SLOT_FIREMODE:
                        px = (s16)(((2.0f * vp_half_w) - 16.0f) + (f32)margin_x);
                        py = (s16)((2.0f * vp_half_h) - 24.0f);
                        state_out = pdata->hud_firemode_state;
                        break;
                    default:
                        break;
                    }
                    Hud_InitOverlaySlot(elem, state_out, px, py, 0xA60, (s32)0xAAAA00FFU);
                }
            }
        }

        {
            s8 *score_str = &score_strings[vp * 0xC];
            FrontendOverlayElement *score_elem = Frontend_AsOverlayElem(
                Ovl01_Multiplayer_CreateHudSprite(0x18U, 0x1EU, score_str, (s8)vp)
            );
            score_elem->draw_flags = 0x20;
            sprintf(Frontend_AsCStr(score_str), "0");
            score_elem->text_len = 1;
            score_elems[vp] = score_elem;
        }

        {
            s8 *rank_str = &rank_strings[vp * 0xC];
            FrontendOverlayElement *rank_elem = Frontend_AsOverlayElem(
                Ovl01_Multiplayer_CreateHudSprite(
                    (u16)(u32)vp_half_w,
                    (u16)(u32)vp_half_h,
                    rank_str,
                    (s8)vp
                )
            );
            rank_elem->draw_flags |= 0x20;
            sprintf(Frontend_AsCStr(rank_str), "%s", Frontend_AsCStr(Text_GetStringPtr(0x2E5, NULL)));
            rank_elem->text_len = 3;
            rank_elem->render_flags = (rank_elem->render_flags & ~0xFCU) | 0x1CU;
            rank_elems[vp] = rank_elem;
            rank_timers[vp] = 0;
        }

        radar_mode = slots[vp].radar_mode;
        if (radar_mode == 0) {
            continue;
        }

        radar_bg = OverlayElement_AllocAndInsert(vp);
        if (radar_bg == NULL) {
            continue;
        }

        TwineAnimObject_ApplyBankEntry(radar_bg, 0x13, 0x2A);
        radar_bg->draw_flags = 2;
        radar_bg->pos_y = (u16)(margin_y + 0xC);
        radar_bg->render_flags = (radar_bg->render_flags & ~0xFCU) | 0x10U;
        radar_bg->pos_x = (u16)(gOvl01_Multiplayer_BuildRadarOverlay_State_1 + margin_x - 0x39);
        radar_bg->rgba_color = ((u32)gOvl01_Multiplayer_UpdateScoreHud_State_1 & ~0xFFU) | 0x88U;
        radar_cx[vp] = (s16)(gOvl01_Multiplayer_BuildRadarOverlay_State_1 + margin_x - 0x25);
        radar_cy[vp] = (s16)(margin_y + 0x20);
        radar_grid[vp] = radar_bg;

        for (other_idx = 0; other_idx < gHud_DrawRadarAndMarkers_State; other_idx++) {
            FrontendPlayerData *other_data = Frontend_AsPlayerData(player_actors[other_idx]->ext_data);
            if ((vp != other_idx) && (radar_mode != 5) &&
                ((gMenu_EnterBriefingScreen_Buffer[0] != 1) ||
                 (((radar_mode != 2) || (pdata->mp_stats->team_id == other_data->mp_stats->team_id)) &&
                  ((radar_mode != 3) || (pdata->mp_stats->team_id != other_data->mp_stats->team_id))))) {
                FrontendOverlayElement *dot = OverlayElement_AllocAndInsert(vp);
                if (dot != NULL) {
                    if (gMenu_EnterBriefingScreen_Buffer[0] != 0) {
                        dot->rgba_color = (other_data->mp_stats->team_id == 0)
                                              ? (u32)gOvl01_Multiplayer_UpdateBotRadarBlips_State
                                              : (u32)gMenu_FormatObjectiveSummaryRow_State;
                    } else {
                        dot->rgba_color = (u32)gMenu_OpenMainFrontend_State_1;
                    }
                    dot->render_flags = (dot->render_flags & ~0xFCU) | 0xCU;
                    TwineAnimObject_ApplyBankEntry(dot, 0x17, 0x1B);
                    radar_grid[(other_idx * 4) + 4 + vp] = dot;
                }
            }
        }
    }
}

void Ovl01_Multiplayer_UpdatePlayerHudOverlays(void) {
    static const u8 team_colors[2] = { 0xC, 5 };
    FrontendActor **player_actors;
    FrontendMissionSlot *slots;
    FrontendWeaponDef *weapon_defs;
    FrontendMpHudBlock *hud_blocks;
    FrontendOverlayElement **score_elems;
    FrontendOverlayElement **rank_elems;
    FrontendOverlayElement **radar_grid;
    s16 *rank_timers;
    s16 *team_scores;
    s8 *score_strings;
    s32 vp;
    s32 other_idx;

    player_actors = Frontend_GetPlayerActors();
    slots = Frontend_GetMissionSlots();
    weapon_defs = Frontend_GetWeaponDefs();
    hud_blocks = Frontend_GetMpHudBlocks();
    score_elems = Frontend_GetScoreTextElems();
    rank_elems = Frontend_GetRankElems();
    radar_grid = Frontend_GetRadarBlipGrid();
    rank_timers = Frontend_GetRankTimers();
    team_scores = Frontend_GetTeamMatchScores();
    score_strings = Frontend_GetScoreStringsBase();

    for (vp = 0; vp < gHud_QueueTextMessage_State_2; vp++) {
        FrontendActor *player = player_actors[vp];
        FrontendPlayerData *pdata;
        FrontendMpPlayerStats *stats;
        s8 *score_buf;
        s8 active_wpn;
        FrontendWeaponDef *wdef;
        f32 bar_val;

        if (player == NULL) {
            continue;
        }
        pdata = Frontend_AsPlayerData(player->ext_data);
        if (pdata == NULL) {
            continue;
        }

        stats = pdata->mp_stats;
        score_buf = &score_strings[vp * 0xC];
        if (stats->team_id == 2) {
            sprintf(
                Frontend_AsCStr(score_buf),
                "%d",
                (s32)stats->score_kills - (s32)stats->score_deaths
            );
        } else {
            sprintf(
                Frontend_AsCStr(score_buf),
                "%d %c%c%d",
                (s32)stats->score_kills - (s32)stats->score_deaths,
                5,
                team_colors[stats->team_id],
                (s32)team_scores[stats->team_id]
            );
        }

        if (score_elems[vp] != NULL) {
            score_elems[vp]->text_len = Frontend_Strlen(score_buf);
        }

        if ((rank_elems[vp] != NULL) && (rank_timers[vp] > 0)) {
            rank_timers[vp] -= 1;
            if (player->health <= 0.0f) {
                rank_timers[vp] = 0;
            }
            if (rank_timers[vp] < 0x20) {
                rank_elems[vp]->rgba_color =
                    (rank_elems[vp]->rgba_color & ~0xFFU) | ((u32)rank_timers[vp] * 8U);
            }
            if (rank_timers[vp] == 0) {
                rank_elems[vp]->render_flags = (rank_elems[vp]->render_flags & ~0xFCU) | 0x1CU;
            }
        }

        active_wpn = (player->anim_state != NULL) ? player->anim_state->active_weapon_id : 0;
        wdef = &weapon_defs[(s16)active_wpn];

        if (hud_blocks[pdata->player_slot].overlay_active != 0) {
            pdata->hud_elems[0]->rgba_color |= 0xFFU;
            pdata->hud_elems[2]->rgba_color |= 0xFFU;
        } else {
            pdata->hud_elems[0]->rgba_color &= ~0xFFU;
            pdata->hud_elems[2]->rgba_color &= ~0xFFU;
        }

        bar_val = (f32)(sOvl01_HealthBarScale / (2.0 * (f64)slots[vp].health_scale)) * player->health;
        pdata->health_bar_elem->meter_val = (u16)(u32)bar_val;
        pdata->armor_bar_elem->meter_val = (u16)(u32)(pdata->armor * 0.24f);
        if ((pdata->health_bar_elem->meter_val == 0) && (player->health > 0.0f)) {
            pdata->health_bar_elem->meter_val = 1;
        }

        if ((s16)active_wpn != 0) {
            s32 resolved_slot = (s16)Weapon_ResolveBaseId((s16)active_wpn);
            sprintf(
                Frontend_AsCStr(pdata->hud_elems[0]->text_ptr),
                "%d/%d",
                (u32)pdata->weapon_slots[resolved_slot].clip_ammo,
                (u32)pdata->ammo.ammo_counts[wdef->ammo_type]
            );
        } else {
            pdata->hud_elems[0]->text_ptr[0] = 0;
        }
        pdata->hud_elems[0]->text_len = Frontend_Strlen(pdata->hud_elems[0]->text_ptr);

        if (pdata->hud_elems[1] != NULL) {
            sprintf(
                Frontend_AsCStr(pdata->hud_elems[1]->text_ptr),
                "%s",
                Frontend_AsCStr(Text_GetStringPtr(((s32)active_wpn & 0xFFFF) | 0xA000, NULL))
            );
            pdata->hud_elems[1]->text_len = Frontend_Strlen(pdata->hud_elems[1]->text_ptr);
        }

        {
            u8 fire_mode = pdata->weapon_slots[(s16)active_wpn].fire_mode;
            sprintf(
                Frontend_AsCStr(pdata->hud_elems[2]->text_ptr),
                "%s",
                Frontend_AsCStr(Text_GetStringPtr(wdef->fire_mode_text_ids[fire_mode], NULL))
            );
            pdata->hud_elems[2]->text_len = Frontend_Strlen(pdata->hud_elems[2]->text_ptr);
        }

        if (slots[vp].radar_mode == 0) {
            continue;
        }

        for (other_idx = 0; other_idx < gHud_DrawRadarAndMarkers_State; other_idx++) {
            FrontendActor *other_actor = player_actors[other_idx];
            FrontendOverlayElement *dot;
            f32 dy_self;
            f32 dy_other;
            s32 icon_id;

            if ((other_actor == NULL) || (vp == other_idx)) {
                continue;
            }
            dot = radar_grid[(other_idx * 4) + 4 + vp];
            if (dot == NULL) {
                continue;
            }

            if ((u32)(other_actor->type_id - 2) < 2U) {
                dot->render_flags = (dot->render_flags & ~0xFCU) | 0xCU;
            } else {
                dot->render_flags = (dot->render_flags & ~0xFCU) | 0x1CU;
            }
            Ovl01_Multiplayer_ProjectRadarBlip(dot, player, &other_actor->pos, vp);

            dy_other = other_actor->pos.y;
            dy_self = player->pos.y;
            if (dy_self < (dy_other - 1.0f)) {
                icon_id = 0x17;
            } else if ((dy_other + 1.0f) < dy_self) {
                icon_id = 0x1A;
            } else {
                icon_id = 0x1B;
            }
            TwineAnimObject_ApplyBankEntry(dot, icon_id, 0x1B);

            if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CROWN_HOLD) {
                FrontendPlayerData *other_data = Frontend_AsPlayerData(other_actor->ext_data);
                dot->rgba_color = (other_data->mp_stats->crown_flag != 0)
                                      ? (u32)gMenuPageGroup_Init_State
                                      : (u32)gMenu_OpenMainFrontend_State_1;
            }
        }
    }
}

void *Ovl01_Multiplayer_CreateHudSprite(u16 pos_x, u16 pos_y, s8 *color_rgba, s8 slot_idx) {
    FrontendOverlayElement *elem;
    u32 align_mode;

    elem = OverlayElement_AllocAndInsert(slot_idx);
    if (elem != NULL) {
        align_mode = (slot_idx == 4) ? 5U : 3U;
        elem->pos_x = pos_x;
        elem->pos_y = pos_y;
        elem->render_flags = (elem->render_flags & ~0xFCU) | (align_mode * 4U);
        *color_rgba = 0;
        elem->text_ptr = color_rgba;
        elem->text_len = 0;
        elem->rgba_color = 0xFFFFFFFFU;
        elem->draw_flags |= 1U;
    }
    return elem;
}
