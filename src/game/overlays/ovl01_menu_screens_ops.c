/* Modular unit overlays/ovl01_menu_screens_ops: Ovl01_Multiplayer_SelectBotWeapon, Ovl01_Multiplayer_SpawnFlagItem, Ovl01_Multiplayer_TickCaptureZone and helpers. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

void Ovl01_Multiplayer_SelectBotWeapon(void *bot_actor) {
    FrontendActor *bot;
    FrontendPlayerData *bot_data;
    FrontendMissionSlot *slots;
    FrontendBotPresetDef *presets;
    u8 **priority_tables;
    u8 *prio_list;
    u8 chosen_weapon;
    s32 i;

    bot = Frontend_AsActor(bot_actor);
    bot_data = Frontend_AsPlayerData(bot->ext_data);
    slots = Frontend_GetMissionSlots();
    presets = Frontend_GetBotPresets();
    priority_tables = Frontend_GetBotWeaponPriorityTables();

    {
        u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)bot_data->player_slot);
        u8 table_idx = presets[slots[remapped].item_id].weapon_table_idx;
        prio_list = priority_tables[table_idx];
    }

    chosen_weapon = 0xFFU;
    for (i = 0; i < 0x3B; i++) {
        u8 candidate_wpn = prio_list[i];
        u16 base_slot = Frontend_GetWeaponBaseSlot(candidate_wpn);
        if ((bot_data->weapon_slots[base_slot].owned != 0) &&
            ((Weapon_HasAmmoAvailable(bot_data, (s16)candidate_wpn) & 0xFF) != 0)) {
            chosen_weapon = candidate_wpn;
            break;
        }
    }

    if ((chosen_weapon != 0xFFU) && ((u8)bot->anim_state->active_weapon_id != chosen_weapon)) {
        Player_ExecuteWeaponCommand(bot, 0, (s8)chosen_weapon);
    }
}

void *Ovl01_Multiplayer_SpawnFlagItem(void *pos, void *rot, s32 team_id) {
    Vec3f *spawn_pos;
    FrontendActor *flag_actor;
    Vec3f *king_origin;

    if ((u32)(gStage_ProfileDifficultyState[0] - 4) >= 2U) {
        return NULL;
    }

    spawn_pos = Frontend_AsVec3f(pos);
    flag_actor = Frontend_AllocActorAt(spawn_pos, rot);
    king_origin = Frontend_GetKingFlagOrigin();
    *king_origin = *spawn_pos;

    if (flag_actor != NULL) {
        ModelAsset_AttachToActor(flag_actor, 0, 0xF4);
        flag_actor->type_id = FRONTEND_TARGET_FLAG_ITEM;
        flag_actor->draw_layer = 3;
        flag_actor->alpha_or_layer = 0x80;
        flag_actor->tint_r = 0;
        flag_actor->tint_g = 0;
        flag_actor->tint_b = 0;
        flag_actor->scale = (f32)(team_id & 0xFFFF);
        flag_actor->sub_state = 0;
        flag_actor->render_flags &= ~0x200U;
        WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), flag_actor, 1);
    }
    return flag_actor;
}

void Ovl01_Multiplayer_TickCaptureZone(void *zone_actor) {
    FrontendActor *zone;
    FrontendActor **player_actors;
    s32 i;

    zone = Frontend_AsActor(zone_actor);
    player_actors = Frontend_GetPlayerActors();
    zone->owner_or_timer += 1;

    for (i = 0; i < 4; i++) {
        FrontendActor *player = player_actors[i];
        if (player != NULL) {
            if (((u32)((u16)player->sub_state - 2U) >= 2U) &&
                (player->sub_state != 6) &&
                (player->room_list_head == zone->room_list_head)) {
                FrontendPlayerData *pdata = Frontend_AsPlayerData(player->ext_data);
                f32 dist = Vec3_DistanceApprox(&player->pos, &zone->pos);
                if ((pdata != NULL) && (pdata->mp_stats != NULL) &&
                    (dist < zone->scale) &&
                    (zone->owner_or_timer == ((zone->owner_or_timer / 150) * 150))) {
                    pdata->mp_stats->score_kills += 1;
                }
            }
        }
    }
}

void Ovl01_Multiplayer_SetCaptureZoneOwner(u16 team_flags, u8 owner_id, void *zone_actor) {
    FrontendActor *zone;
    FrontendActor *prop_actor;
    FrontendOverlayElement **top_slots;
    FrontendOverlayElement *crate_hud;
    u8 r;
    u8 g;
    u8 b;

    zone = Frontend_AsActor(zone_actor);
    if ((s32)owner_id == (s32)zone->owner_or_timer) {
        return;
    }

    if (owner_id == 0) {
        r = 0xFF;
        g = 0x40;
        b = 0x40;
    } else if (owner_id == 1) {
        r = 0x40;
        g = 0x40;
        b = 0xFF;
    } else {
        r = 0x40;
        g = 0xFF;
        b = 0xFF;
    }

    zone->owner_or_timer = (s16)owner_id;
    zone->tint_r = r;
    zone->tint_g = g;
    zone->tint_b = b;

    prop_actor = Frontend_AsActor(zone->ext_data);
    if (prop_actor != NULL) {
        prop_actor->sub_state = 0x400;
        prop_actor->tint_r = r;
        prop_actor->tint_g = g;
        prop_actor->tint_b = b;
    }

    Sfx_PlayUiSound(0x226);
    Sfx_PlayUiSound(0x21A);
    top_slots = Frontend_GetHudTopTextSlots();
    crate_hud = top_slots[3 + (s32)team_flags];
    if (crate_hud != NULL) {
        crate_hud->rgba_color = ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | 0xFFU;
    }
}

void Ovl01_Multiplayer_TickFlagStand(void *flag_actor) {
    FrontendActor *crate;
    FrontendActor *prop_actor;
    FrontendActor **player_actors;
    s32 *alert_handles;
    u8 *crate_timers;
    s32 i;

    crate = Frontend_AsActor(flag_actor);
    if (crate == NULL) {
        return;
    }

    prop_actor = Frontend_AsActor(crate->ext_data);
    if (prop_actor != NULL) {
        if ((prop_actor->sub_state - 8) > 0) {
            prop_actor->sub_state -= 8;
            prop_actor->xform.rot.y += 8.0f;
            return;
        }
        alert_handles = Frontend_GetObjectiveAlertSfxHandles();
        if (alert_handles[crate->sub_state] >= 0) {
            alert_handles[crate->sub_state] = -1;
        }
    }

    player_actors = Frontend_GetPlayerActors();
    for (i = 0; i < 4; i++) {
        FrontendActor *player = player_actors[i];
        if ((player != NULL) && (player->sub_state != 2) &&
            (Vec3_DistanceApprox(&player->pos, &crate->pos) < 2.5f)) {
            FrontendPlayerData *pdata = Frontend_AsPlayerData(player->ext_data);
            Ovl01_Multiplayer_SetCaptureZoneOwner((u16)crate->sub_state, pdata->mp_stats->team_id, crate);
        }
    }

    if (crate->owner_or_timer < 2) {
        crate_timers = Frontend_GetCaptureCounters();
        TimeCounter_AddTicks(&crate_timers[crate->owner_or_timer * 8], 1);
    }
}

void *Ovl01_Multiplayer_SpawnObjectiveCrate(void *pos, void *rot, s32 crate_type) {
    Vec3f *spawn_pos;
    FrontendActor *crate_actor;
    FrontendActor *prop_actor;
    FrontendActor **crate_actors;
    Vec3f *crate_positions;
    u8 *crate_timers;
    s16 crate_idx;
    s32 model_id;

    if (gStage_ProfileDifficultyState[0] != FRONTEND_MODE_KING_CHALLENGE) {
        return NULL;
    }

    crate_timers = Frontend_GetCaptureCounters();
    TimeCounter_Init(&crate_timers[0], 0x1E);
    TimeCounter_Init(&crate_timers[8], 0x1E);

    spawn_pos = Frontend_AsVec3f(pos);
    crate_actor = Frontend_AllocActorAt(spawn_pos, rot);
    crate_idx = (s16)(crate_type - 1);
    if (crate_actor == NULL) {
        return NULL;
    }

    crate_actors = Frontend_GetObjectiveCrateActors();
    crate_actors[(u16)crate_idx] = crate_actor;
    if ((u16)crate_idx == 0) {
        model_id = 3;
    } else if ((u16)crate_idx == 1) {
        model_id = 4;
    } else {
        model_id = 5;
    }

    ModelAsset_AttachToActor(crate_actor, model_id, 0xF4);
    crate_actor->type_id = FRONTEND_TARGET_OBJ_CRATE;
    crate_actor->sub_state = crate_idx;
    crate_actor->owner_or_timer = 2;
    crate_actor->scale = 1.0f;
    crate_actor->render_flags &= ~0x200U;
    WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), crate_actor, 1);

    prop_actor = Frontend_AllocActorAt(spawn_pos, rot);
    if (prop_actor != NULL) {
        ModelAsset_AttachToActor(prop_actor, 2, 0xF4);
        prop_actor->sub_state = crate_idx;
        prop_actor->owner_or_timer = 2;
        prop_actor->render_flags &= ~0x200U;
        Ovl01_Multiplayer_SetCaptureZoneOwner((u16)crate_idx, 2U, crate_actor);
        crate_positions = Frontend_GetObjectiveCratePositions();
        crate_positions[(u16)crate_idx] = *spawn_pos;
        crate_actor->ext_data = prop_actor;
        prop_actor->type_id = 0x1F;
        prop_actor->scale = 1.0f;
        WorldRoom_AssignActorToRoom(*Frontend_GetRoomSlotHead(), prop_actor, 1);
    }

    return crate_actor;
}

u32 Ovl01_Multiplayer_CheckMatchEndConditions(void) {
    FrontendActor **player_actors;
    u8 *crate_timers;
    s16 *team_scores_out;
    s16 team_net_scores[2];
    s32 max_net_score;
    s32 alive_count;
    s32 ranked_alive_count;
    s32 i;

    max_net_score = 0;
    alive_count = 0;
    ranked_alive_count = 0;
    team_net_scores[0] = 0;
    team_net_scores[1] = 0;
    crate_timers = Frontend_GetCaptureCounters();
    player_actors = Frontend_GetPlayerActors();

    switch ((FrontendMatchMode)gStage_ProfileDifficultyState[0]) {
    case FRONTEND_MODE_KING_CHALLENGE:
        if (gMenu_OpenPauseScreen_Flag == 0) {
            gGame_MainLoopTick_Buffer_1[0] = 0;
        }
        for (i = 0; i < 2; i++) {
            s32 ticks = (s16)TwineTimeCounter_ToTotalTicks(&crate_timers[i * 8]);
            team_net_scores[i] = (s16)(ticks / 5);
        }
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *player = player_actors[i];
            if (player != NULL) {
                FrontendMpPlayerStats *stats = Frontend_AsPlayerData(player->ext_data)->mp_stats;
                team_net_scores[stats->team_id] += (s16)((s32)stats->score_kills - (s32)stats->score_deaths);
            }
        }
        if (gMenu_OpenPauseScreen_Flag != 0) {
            for (i = 0; i < 2; i++) {
                if ((s32)team_net_scores[i] >= gMenu_OpenPauseScreen_Flag) {
                    gMission_TriggerEndSequence_State = 0x5A;
                    gGame_MainLoopTick_Buffer_1[0] = 1;
                }
            }
        }
        break;

    case FRONTEND_MODE_LAST_AGENT:
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *player = player_actors[i];
            if (player != NULL) {
                FrontendMpPlayerStats *stats = Frontend_AsPlayerData(player->ext_data)->mp_stats;
                if (stats->lives_or_tags == 0) {
                    alive_count += 1;
                    if (i < gGame_MainLoopTick_State_5) {
                        ranked_alive_count += 1;
                    }
                }
            }
        }
        if (ranked_alive_count >= gGame_MainLoopTick_State_5) {
            Ovl01_Multiplayer_AssignKingTarget();
            if (ranked_alive_count >= gGame_MainLoopTick_State_5) {
                gMission_TriggerEndSequence_State = 0x5A;
                gGame_MainLoopTick_Buffer_1[0] = 1;
                break;
            }
        }
        if (alive_count >= (gHud_DrawRadarAndMarkers_State - 1)) {
            gMission_TriggerEndSequence_State = 0x5A;
            gGame_MainLoopTick_Buffer_1[0] = 1;
        }
        break;

    case FRONTEND_MODE_DEATHMATCH:
    case FRONTEND_MODE_CAPTURE_FLAG:
    case FRONTEND_MODE_UPLINK:
    case FRONTEND_MODE_GOLDEN_GUN:
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *player = player_actors[i];
            if (player != NULL) {
                FrontendMpPlayerStats *stats = Frontend_AsPlayerData(player->ext_data)->mp_stats;
                team_net_scores[stats->team_id] += (s16)((s32)stats->score_kills - (s32)stats->score_deaths);
            }
        }
        if (gMenu_OpenPauseScreen_Flag != 0) {
            for (i = 0; i < 2; i++) {
                if ((s32)team_net_scores[i] >= gMenu_OpenPauseScreen_Flag) {
                    gMission_TriggerEndSequence_State = 0x5A;
                    gGame_MainLoopTick_Buffer_1[0] = 1;
                }
            }
        }
        break;

    case FRONTEND_MODE_CROWN_HOLD:
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *player = player_actors[i];
            if (player != NULL) {
                FrontendMpPlayerStats *stats = Frontend_AsPlayerData(player->ext_data)->mp_stats;
                if (stats->lives_or_tags != 0) {
                    alive_count += 1;
                    if (i < gGame_MainLoopTick_State_5) {
                        ranked_alive_count += 1;
                    }
                }
            }
        }
        if (ranked_alive_count >= gGame_MainLoopTick_State_5) {
            Ovl01_Multiplayer_AssignKingTarget();
            if (ranked_alive_count >= gGame_MainLoopTick_State_5) {
                gMission_TriggerEndSequence_State = 0x5A;
                gGame_MainLoopTick_Buffer_1[0] = 1;
                break;
            }
        }
        if (alive_count >= (gHud_DrawRadarAndMarkers_State - 1)) {
            gMission_TriggerEndSequence_State = 0x5A;
            gGame_MainLoopTick_Buffer_1[0] = 1;
        }
        break;

    case FRONTEND_MODE_KING_OF_HILL:
    default:
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *player = player_actors[i];
            if (player != NULL) {
                FrontendMpPlayerStats *stats = Frontend_AsPlayerData(player->ext_data)->mp_stats;
                s32 net = (s32)stats->score_kills - (s32)stats->score_deaths;
                if (net > max_net_score) {
                    max_net_score = net;
                }
            }
        }
        if ((gMenu_OpenPauseScreen_Flag != 0) && (max_net_score >= gMenu_OpenPauseScreen_Flag)) {
            gMission_TriggerEndSequence_State = 0x5A;
            gGame_MainLoopTick_Buffer_1[0] = 1;
        }
        break;
    }

    team_scores_out = Frontend_GetTeamMatchScores();
    for (i = 0; i < 2; i++) {
        team_scores_out[i] = team_net_scores[i];
    }

    return (u32)gGame_MainLoopTick_Buffer_1[0];
}

void Ovl01_Multiplayer_AssignKingTarget(void) {
    FrontendPlayerData **player_data_table;
    FrontendActor **player_actors;
    FrontendMissionOutcomeState *outcome;
    s16 king_slot;
    s16 i;
    s16 j;

    player_data_table = Frontend_GetPlayerDataTable();
    player_actors = Frontend_GetPlayerActors();
    outcome = Frontend_GetOutcomeState();
    king_slot = -1;

    if ((outcome->mode == FRONTEND_MODE_CROWN_HOLD) && (gHud_DrawRadarAndMarkers_State > 0)) {
        for (i = 0; i < outcome->king_target_limit; i++) {
            FrontendPlayerData *pdata = player_data_table[i];
            if ((pdata != NULL) && (pdata->mp_stats->crown_flag == 7)) {
                king_slot = i;
                for (j = 0; j < outcome->king_target_limit; j++) {
                    if ((j != i) && (player_data_table[j] != NULL) &&
                        (player_data_table[j]->mp_stats->lives_or_tags == 0)) {
                        pdata->mp_stats->score_kills += 1;
                    }
                }
                break;
            }
        }
    }

    if (king_slot == -1) {
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            FrontendActor *actor = player_actors[i];
            if ((actor != NULL) && (actor->sub_state < 2) && (actor->sub_state != 6)) {
                king_slot = i;
                break;
            }
        }
    }

    if (king_slot != -1) {
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            if (i != king_slot) {
                FrontendActor *actor = player_actors[i];
                if (actor != NULL) {
                    actor->sub_state = (actor->type_id != 2) ? 6 : 2;
                }
            }
        }
    }

    if (king_slot < 0) {
        gMission_TriggerEndSequence_State = 0;
    }
}

void Ovl01_Multiplayer_ClearAllObjectives(void) {
    FrontendActor **player_actors;
    s32 i;

    player_actors = Frontend_GetPlayerActors();
    for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
        FrontendActor *actor = player_actors[i];
        if (actor != NULL) {
            FrontendPlayerData *pdata = Frontend_AsPlayerData(actor->ext_data);
            if ((pdata != NULL) && (pdata->mp_stats != NULL) &&
                (pdata->mp_stats->crown_flag == 7)) {
                Ovl01_Multiplayer_HandlePlayerKill(actor, pdata, NULL);
                return;
            }
        }
    }
}

void Ovl01_Multiplayer_HandleFlagPickup(void *flag_actor) {
    FrontendActor *victim;
    FrontendPlayerData *victim_data;
    FrontendPlayerData *killer_data;
    s16 *carried_slots;

    victim = Frontend_AsActor(flag_actor);
    victim_data = Frontend_AsPlayerData(victim->ext_data);
    killer_data = Frontend_S32ToPlayerData(Ovl01_Multiplayer_FindPlayerIndex(victim_data->owner_id));
    carried_slots = Frontend_GetBotCarriedTargetSlot();

    if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_LAST_AGENT) {
        if (victim_data->mp_stats->lives_or_tags != 0) {
            victim_data->mp_stats->score_kills -= 1;
            victim_data->mp_stats->lives_or_tags -= 1;
            if (victim_data->mp_stats->score_kills == 0) {
                Ovl01_Multiplayer_BroadcastKillMessage(victim_data->player_slot);
            }
        }
    } else if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CROWN_HOLD) {
        if ((victim_data->last_attacker_weapon == 0x26) &&
            (killer_data != NULL) && (killer_data->mp_stats->crown_flag == 7)) {
            victim_data->mp_stats->lives_or_tags = 1;
            killer_data->mp_stats->score_kills += 1;
        }
        Ovl01_Multiplayer_HandlePlayerKill(victim, victim_data, killer_data);
    } else {
        if ((u32)(gStage_ProfileDifficultyState[0] - 2) < 2U) {
            Ovl01_Multiplayer_ClearTeamSpawnRefs(victim);
        }
        if ((killer_data == NULL) || (killer_data == victim_data)) {
            victim_data->mp_stats->score_deaths += 1;
        } else if (gMenu_EnterBriefingScreen_Buffer[0] != 0) {
            if (killer_data->mp_stats->team_id == victim_data->mp_stats->team_id) {
                if (gMenu_OpenPauseScreen_Buffer_2[0] != 0) {
                    killer_data->mp_stats->score_deaths += 1;
                }
            } else {
                killer_data->mp_stats->score_kills += 1;
            }
        } else {
            killer_data->mp_stats->score_kills += 1;
        }
    }

    if (victim_data != NULL) {
        if (killer_data != NULL) {
            carried_slots[victim_data->player_slot] = (s16)killer_data->player_slot;
        } else {
            carried_slots[victim_data->player_slot] = -1;
        }
        victim_data->owner_id = 0;
    }
}

void Ovl01_Multiplayer_AwardCapturePoints(void *scorer_actor, void *target_actor) {
    FrontendPlayerData *target_data;
    FrontendWeaponDef *weapon_defs;
    FrontendWeaponDef *def;
    s32 weapon_id;
    s32 bonus_preset;
    u16 base_slot;
    s32 resolved_slot;

    if (gStageMenu_BootConfig == 0) {
        return;
    }

    target_data = Frontend_AsPlayerData(target_actor);
    weapon_id = 0;
    bonus_preset = 0;

    switch ((FrontendWeaponBonusPreset)gMenu_EnterDifficultySelect_TextPrompt[0]) {
    case FRONTEND_BONUS_SLOT_B:
        weapon_id = 5;
        Frontend_SetPlayerItemFlag(target_data, 0x15, 1);
        break;
    case FRONTEND_BONUS_SLOT_C:
        weapon_id = 6;
        bonus_preset = 0x1A;
        break;
    case FRONTEND_BONUS_SLOT_D:
        weapon_id = 0xF;
        bonus_preset = 0x1A;
        break;
    case FRONTEND_BONUS_SLOT_A:
    case FRONTEND_BONUS_SLOT_E:
        weapon_id = 4;
        break;
    case FRONTEND_BONUS_SLOT_F:
        weapon_id = 0x16;
        break;
    case FRONTEND_BONUS_SLOT_G:
        weapon_id = 0x18;
        bonus_preset = 0x1A;
        break;
    case FRONTEND_BONUS_SLOT_H:
        weapon_id = 1;
        break;
    case FRONTEND_BONUS_SLOT_I:
        weapon_id = 0x14;
        break;
    case FRONTEND_BONUS_SLOT_J:
        weapon_id = 5;
        bonus_preset = 0x1A;
        break;
    default:
        break;
    }

    weapon_defs = Frontend_GetWeaponDefs();
    def = &weapon_defs[weapon_id];
    base_slot = def->base_slot;
    target_data->weapon_slots[base_slot].owned = 1;
    target_data->weapon_slots[base_slot].weapon_delta = (u8)(weapon_id - (s32)base_slot);
    resolved_slot = Weapon_ResolveBaseId((s16)weapon_id);
    target_data->weapon_slots[(s16)resolved_slot].clip_ammo = def->clip_size;
    if (gMenu_EnterDifficultySelect_TextPrompt[0] != 3) {
        target_data->ammo.ammo_counts[def->ammo_type] = (u16)(def->clip_size * 2U);
    }

    if (bonus_preset != 0) {
        FrontendBonusApplyFn fn = Frontend_GetWeaponBonusCallback(bonus_preset);
        if (fn != NULL) {
            fn(scorer_actor);
        }
    }
    Player_ExecuteWeaponCommand(scorer_actor, 0, (s8)weapon_id);
}

void Ovl01_Multiplayer_HandlePlayerKill(void *killer_actor, void *victim_actor, void *weapon_info) {
    FrontendActor *killer;
    FrontendPlayerData *victim_data;
    FrontendPlayerData *other_data;
    FrontendOverlayElement **top_slots;
    FrontendActor **player_actors;
    FrontendMissionOutcomeState *outcome;
    s32 i;
    s32 can_transfer;

    killer = Frontend_AsActor(killer_actor);
    victim_data = Frontend_AsPlayerData(victim_actor);
    other_data = Frontend_AsPlayerData(weapon_info);
    top_slots = Frontend_GetHudTopTextSlots();
    player_actors = Frontend_GetPlayerActors();

    if (victim_data->mp_stats->crown_flag == 7) {
        TimeCounter_SetMinutesAndSeconds(&gOvl01_Multiplayer_HandlePlayerKill_Block, 0, 0);
        if (killer->anim_state->active_weapon_id == 0x26) {
            Player_ExecuteWeaponCommand(killer, 0, victim_data->saved_weapon_id);
        }
        victim_data->match_won_flag = 0;
        victim_data->ammo.bonus.flag_bonus_timer = 0;
        outcome = Frontend_GetOutcomeState();
        outcome->mode = 0;
        victim_data->mp_stats->crown_flag = 0;
        top_slots[3]->render_flags = (top_slots[3]->render_flags & ~0xFCU) | 0x1CU;
        top_slots[4]->render_flags = (top_slots[4]->render_flags & ~0xFCU) | 0x1CU;
        top_slots[5]->render_flags = (top_slots[5]->render_flags & ~0xFCU) | 0x1CU;

        for (i = 0; i < (s32)gPickup_Update_Buffer[0x11]; i++) {
            FrontendActor *p_actor = player_actors[i];
            if ((p_actor != NULL) && (p_actor->ext_data != NULL)) {
                Frontend_AsPlayerData(p_actor->ext_data)->mp_stats->lives_or_tags = 0;
            }
        }
        return;
    }

    can_transfer = 0;
    if ((other_data != NULL) && (other_data != victim_data) &&
        (player_actors[other_data->player_slot]->health > 0.0f)) {
        can_transfer = (other_data->mp_stats->crown_flag != 7) ? 1 : 0;
    }

    if ((victim_data->mp_stats->crown_flag & FRONTEND_BANNER_PRIMARY) != 0) {
        top_slots[3]->render_flags = (top_slots[3]->render_flags & ~0xFCU) | 0x1CU;
        if (can_transfer != 0) {
            Ovl01_Multiplayer_ShowStatusBanner(other_data, FRONTEND_BANNER_PRIMARY);
        }
    }
    if ((victim_data->mp_stats->crown_flag & FRONTEND_BANNER_SECONDARY) != 0) {
        top_slots[4]->render_flags = (top_slots[4]->render_flags & ~0xFCU) | 0x1CU;
        if (can_transfer != 0) {
            Ovl01_Multiplayer_ShowStatusBanner(other_data, FRONTEND_BANNER_SECONDARY);
        }
    }
    if ((victim_data->mp_stats->crown_flag & FRONTEND_BANNER_TERTIARY) != 0) {
        top_slots[5]->render_flags = (top_slots[5]->render_flags & ~0xFCU) | 0x1CU;
        if (can_transfer != 0) {
            Ovl01_Multiplayer_ShowStatusBanner(other_data, FRONTEND_BANNER_TERTIARY);
        }
    }
    if ((can_transfer != 0) && (other_data->mp_stats->crown_flag == 7)) {
        Ovl01_Multiplayer_HandleFlagReturn(other_data);
    }
    victim_data->mp_stats->crown_flag = 0;
}

void Ovl01_Multiplayer_HandleFlagReturn(void *player_actor) {
    FrontendPlayerData *pdata;
    FrontendActor **player_actors;
    FrontendCameraRoomSlot **camera_slots;
    FrontendActor *actor;
    s32 mins;
    s8 secs;

    pdata = Frontend_AsPlayerData(player_actor);
    player_actors = Frontend_GetPlayerActors();
    camera_slots = Frontend_GetCameraRoomSlots();
    actor = player_actors[pdata->player_slot];

    Sfx_PlayUiSound(0x224);
    secs = 0;
    switch ((FrontendCrownTimerTier)gHud_DrawRadarAndMarkers_State) {
    case FRONTEND_CROWN_3_PLAYERS:
        mins = 1;
        break;
    case FRONTEND_CROWN_4_PLAYERS:
        mins = 2;
        break;
    case FRONTEND_CROWN_5_PLAYERS:
        mins = 3;
        break;
    case FRONTEND_CROWN_6_PLAYERS:
        mins = 3;
        secs = 0x1E;
        break;
    case FRONTEND_CROWN_7_PLAYERS:
        mins = 4;
        break;
    case FRONTEND_CROWN_8_PLAYERS:
        mins = 4;
        secs = 0x1E;
        break;
    default:
        mins = 5;
        break;
    }

    TimeCounter_SetMinutesAndSeconds(&gOvl01_Multiplayer_HandlePlayerKill_Block, mins, secs);
    pdata->match_won_flag = 1;
    gHud_QueueTextMessage_Counter += 1;
    Hud_QueueTextMessage(
        0,
        camera_slots[pdata->room_slot],
        Text_GetStringPtr(0x6026, NULL),
        -1,
        -1,
        1,
        0,
        0,
        0,
        0,
        0
    );
    pdata->ammo.bonus.flag_bonus_timer = 0x1F4;
    pdata->hand_item_state = 5;
    Player_ExecuteWeaponCommand(actor, 0, 0x26);
}

void Ovl01_Multiplayer_InitPlayerState(void *player_actor, s32 player_idx) {
    FrontendPlayerData *pdata;
    FrontendMpPlayerStats *stats;
    FrontendMissionSlot *slots;

    pdata = Frontend_AsPlayerData(player_actor);
    stats = Frontend_MemAlloc(0x14, 0x2C);
    pdata->mp_stats = stats;
    stats->score_kills = 0;
    TimeCounter_Init(stats, 0x1E);
    pdata->mp_stats->score_deaths = 0;
    gStage_ProfileSlotStats[0] = 0;
    pdata->mp_stats->crown_flag = 0;
    pdata->mp_stats->counter_state = 0;
    pdata->mp_stats->lives_or_tags = 0;
    if (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_LAST_AGENT) {
        pdata->mp_stats->lives_or_tags = (u8)gMenu_OpenPauseScreen_Flag;
        pdata->mp_stats->score_kills = (u16)gMenu_OpenPauseScreen_Flag;
    }
    if (gMenu_EnterBriefingScreen_Buffer[0] != 0) {
        u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)(player_idx & 0xFF));
        slots = Frontend_GetMissionSlots();
        pdata->mp_stats->team_id = slots[remapped].team_or_ready;
    } else {
        pdata->mp_stats->team_id = 2U;
    }
}

void Ovl01_Multiplayer_GetSplitscreenCenter(s16 *out_x, s8 *out_y) {
    if (gHud_QueueTextMessage_State_2 < 0) {
        *out_x = 0x50;
        *out_y = 0x3C;
    } else if (gHud_QueueTextMessage_State_2 < 2) {
        *out_x = 0xA0;
        *out_y = 0x78;
    } else if (gHud_QueueTextMessage_State_2 == 2) {
        if (gHud_QueueTextMessage_Buffer[0] != 0) {
            *out_x = 0x50;
            *out_y = 0x78;
        } else {
            *out_x = 0xA0;
            *out_y = 0x3C;
        }
    } else {
        *out_x = 0x50;
        *out_y = 0x3C;
    }
}

s32 Ovl01_Multiplayer_FindPlayerIndex(s32 player_id) {
    FrontendActor **player_actors;
    s32 i;

    player_actors = Frontend_GetPlayerActors();
    for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
        FrontendActor *actor = player_actors[i];
        if (actor != NULL) {
            FrontendPlayerData *pdata = Frontend_AsPlayerData(actor->ext_data);
            if ((pdata != NULL) && (((u32)player_id & 0x1E000U) == (pdata->entity_flags & 0x1E000U))) {
                return (s32)(uintptr_t)(pdata);
            }
        }
    }
    return 0;
}

void Ovl01_Multiplayer_ShowStatusBanner(void *player_actor, s32 banner_type) {
    FrontendPlayerData *pdata;
    FrontendOverlayElement **top_slots;
    FrontendCameraRoomSlot **camera_slots;
    FrontendOverlayLayoutDesc *banner_descs;
    FrontendOverlayElement *banner_elem;
    s16 *owner_slot_ptr;

    pdata = Frontend_AsPlayerData(player_actor);
    top_slots = Frontend_GetHudTopTextSlots();
    camera_slots = Frontend_GetCameraRoomSlots();
    banner_descs = Frontend_GetBannerDescs();

    Sfx_PlayUiSound(0x223);
    switch ((FrontendStatusBannerFlag)(banner_type & 0xFFFF)) {
    case FRONTEND_BANNER_PRIMARY:
        pdata->mp_stats->crown_flag |= FRONTEND_BANNER_PRIMARY;
        banner_elem = top_slots[3];
        owner_slot_ptr = &banner_descs[0].slot_index;
        break;
    case FRONTEND_BANNER_SECONDARY:
        pdata->mp_stats->crown_flag |= FRONTEND_BANNER_SECONDARY;
        banner_elem = top_slots[4];
        owner_slot_ptr = &banner_descs[1].slot_index;
        break;
    default:
        pdata->mp_stats->crown_flag |= FRONTEND_BANNER_TERTIARY;
        banner_elem = top_slots[5];
        owner_slot_ptr = &banner_descs[2].slot_index;
        break;
    }

    ListNode_InsertSortedByPtr(
        banner_elem,
        camera_slots[*owner_slot_ptr],
        camera_slots[pdata->player_slot]
    );
    *owner_slot_ptr = (s16)(u8)pdata->player_slot;
    banner_elem->render_flags = (banner_elem->render_flags & ~0xFCU) | 0xCU;
}

void Ovl01_Multiplayer_TickCaptureBase(void *base_actor) {
    FrontendActor *base;
    FrontendActor **flag_carriers;
    FrontendActor **player_actors;
    FrontendActor **uplink_actors;
    FrontendActor **stand_actors;
    FrontendOverlayElement **flag_icons;
    FrontendOverlayLayoutDesc *base_descs;
    FrontendCameraRoomSlot **camera_slots;
    Vec3f *uplink_positions;
    u8 *flag_at_base;
    s32 *drop_cooldowns;
    s32 *alarm_voices;
    FrontendActor *carrier;
    u8 team_id;
    s32 i;

    base = Frontend_AsActor(base_actor);
    team_id = (u8)(base->sub_state & 0xFF);
    base->flags |= 1U;

    flag_carriers = Frontend_GetTeamFlagCarriers();
    player_actors = Frontend_GetPlayerActors();
    uplink_actors = Frontend_GetTeamUplinkActors();
    stand_actors = Frontend_GetTeamFlagStandActors();
    flag_icons = Frontend_GetTeamFlagHudIcons();
    base_descs = Frontend_GetTeamBaseIconDescs();
    camera_slots = Frontend_GetCameraRoomSlots();
    uplink_positions = Frontend_GetTeamUplinkBasePositions();
    flag_at_base = Frontend_GetFlagAtBaseFlags();
    drop_cooldowns = Frontend_GetTeamFlagDropCooldowns();
    alarm_voices = Frontend_GetTeamFlagAlarmVoices();

    carrier = flag_carriers[team_id];
    if (carrier != NULL) {
        if (carrier->health > 0.0f) {
            base->pos = carrier->anim_state->skeleton->world_pos;
            base->xform.rot = carrier->xform.rot;
            if (gStage_ProfileDifficultyState[0] != FRONTEND_MODE_UPLINK) {
                base->xform.rot.y += 1024.0f;
            }
            ListNode_Unlink(base);
            ListNode_InsertIntoRoomList(base, carrier->room_list_head);
        }
        return;
    }

    for (i = 0; i < 4; i++) {
        FrontendActor *player = player_actors[i];
        FrontendPlayerData *pdata;
        if ((player == NULL) || (player->type_id == 0x4D) || (player->type_id == 0x61)) {
            continue;
        }
        if (!(Vec3_DistanceApprox(&player->pos, &base->pos) < 2.0f)) {
            continue;
        }

        pdata = Frontend_AsPlayerData(player->ext_data);
        if ((pdata != NULL) && (pdata->mp_stats->team_id == team_id)) {
            if (flag_at_base[team_id] == 0) {
                s8 *team_str = Frontend_AsS8Ptr(Text_GetStringPtr((team_id != 0) ? 0x6F : 0x6E, NULL));
                s8 *verb_str = Frontend_AsS8Ptr(Text_GetStringPtr(0x28E, NULL));
                s8 *noun_str = Frontend_AsS8Ptr(Text_GetStringPtr(
                    (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CAPTURE_FLAG) ? 0x28F : 0x290,
                    NULL
                ));
                s32 color_code = (team_id == 0) ? 0xC : 5;
                sprintf(
                    Frontend_AsCStr(gOvl01_Multiplayer_TickCaptureBase_Buffer),
                    "\x05%c%s %s %s",
                    color_code,
                    Frontend_AsCStr(team_str),
                    Frontend_AsCStr(verb_str),
                    Frontend_AsCStr(noun_str)
                );
                Sfx_PlayUiSound(0x219);
                Frontend_QueueHudMsg(0, gOvl01_Multiplayer_TickCaptureBase_Buffer, 6, 0x3C);

                flag_at_base[team_id] = 1;
                base->prev_pos = uplink_positions[team_id];
                base->pos = base->prev_pos;
                Sfx_StopVoiceAndUnregister(alarm_voices[team_id]);
                alarm_voices[team_id] = 0;
                ListNode_Unlink(base);
                ListNode_InsertIntoRoomList(base, uplink_actors[team_id]->room_list_head);
                base->xform.rot.x = 0.0f;
                base->xform.rot.y = 0.0f;
                base->xform.rot.z = 0.0f;
                TwineVisualComponent_SetRenderFlags(stand_actors[team_id]);
                flag_icons[team_id]->render_flags = (flag_icons[team_id]->render_flags & ~0xFCU) | 0x1CU;
                return;
            }
            continue;
        }

        {
            s8 *enemy_str = Frontend_AsS8Ptr(Text_GetStringPtr((team_id == 0) ? 0x6F : 0x6E, NULL));
            s8 *verb_str = Frontend_AsS8Ptr(Text_GetStringPtr(0x28C, NULL));
            s8 *team_str = Frontend_AsS8Ptr(Text_GetStringPtr((team_id != 0) ? 0x6F : 0x6E, NULL));
            s8 *noun_str = Frontend_AsS8Ptr(Text_GetStringPtr(
                (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CAPTURE_FLAG) ? 0x28F : 0x290,
                NULL
            ));
            s32 color_a = (team_id == 0) ? 5 : 0xC;
            s32 color_b = (team_id == 0) ? 0xC : 5;
            sprintf(
                Frontend_AsCStr(gOvl01_Multiplayer_TickCaptureBase_Buffer),
                "\x05%c%s %s \x05%c%s %s",
                color_a,
                Frontend_AsCStr(enemy_str),
                Frontend_AsCStr(verb_str),
                color_b,
                Frontend_AsCStr(team_str),
                Frontend_AsCStr(noun_str)
            );
            Frontend_QueueHudMsg(0, gOvl01_Multiplayer_TickCaptureBase_Buffer, 6, 0x3C);
            Sfx_PlayUiSound(0x21E);
            alarm_voices[team_id] = 0x21E;
            flag_at_base[team_id] = 0;
            flag_carriers[team_id] = player;
            VisualComponent_SetBlendLayer(base, i);
            flag_icons[team_id]->render_flags = (flag_icons[team_id]->render_flags & ~0xFCU) | 0x10U;
            ListNode_InsertSortedByPtr(
                flag_icons[team_id],
                camera_slots[base_descs[team_id].slot_index],
                camera_slots[pdata->player_slot]
            );
            base_descs[team_id].slot_index = (s16)(u8)pdata->player_slot;
            return;
        }
    }

    if ((flag_carriers[team_id] == NULL) && (flag_at_base[team_id] == 0) &&
        ((u32)(TwineTimeCounter_ToTotalTicks(&gStage_MissionTimer) - drop_cooldowns[team_id]) >= 0xAU)) {
        s8 *team_str = Frontend_AsS8Ptr(Text_GetStringPtr((team_id != 0) ? 0x6F : 0x6E, NULL));
        s8 *verb_str = Frontend_AsS8Ptr(Text_GetStringPtr(
            (gStage_ProfileDifficultyState[0] == FRONTEND_MODE_CAPTURE_FLAG) ? 0x28F : 0x290,
            NULL
        ));
        s8 *noun_str = Frontend_AsS8Ptr(Text_GetStringPtr(0x291, NULL));
        s32 color_code = (team_id == 0) ? 0xC : 5;
        sprintf(
            Frontend_AsCStr(gOvl01_Multiplayer_TickCaptureBase_Buffer),
            "\x05%c%s %s %s",
            color_code,
            Frontend_AsCStr(team_str),
            Frontend_AsCStr(verb_str),
            Frontend_AsCStr(noun_str)
        );
        Frontend_QueueHudMsg(0, gOvl01_Multiplayer_TickCaptureBase_Buffer, 6, 0x3C);

        base->pos = uplink_positions[team_id];
        base->prev_pos = uplink_positions[team_id];
        flag_at_base[team_id] = 1;
        flag_carriers[team_id] = NULL;
        Sfx_StopVoiceAndUnregister(alarm_voices[team_id]);
        alarm_voices[team_id] = 0;
        ListNode_Unlink(base);
        ListNode_InsertIntoRoomList(base, uplink_actors[team_id]->room_list_head);
        TwineVisualComponent_SetRenderFlags(stand_actors[team_id]);
    }
}
