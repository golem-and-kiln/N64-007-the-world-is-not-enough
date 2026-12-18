/* Modular unit overlays/ovl01_menu_screens_core: Ovl01_Multiplayer_LinkNode, Ovl01_Multiplayer_UnlinkNode, Ovl01_Multiplayer_FindNavPath and helpers. */

#include "game_api.h"
#include "overlays/frontend_menus.h"

static const f32 sOvl01_TargetWeights[4][6] = {
    { 1.0f, 2.0f, 0.4f, 0.75f, 0.75f, 0.75f },
    { 2.0f, 0.5f, 0.5f, 1.0f,  1.0f,  1.0f  },
    { 1.0f, 2.0f, 0.1f, 0.4f,  0.4f,  0.4f  },
    { 0.33f, 2.0f, 0.4f, 0.8f, 0.8f,  0.8f  }
};
static const f32 sOvl01_BotStrafeSpeeds[6] = {
    0.1f, 0.5f, 0.75f, 1.0f, 1.75f, 2.5f
};
static u16 sOvl01_BotIdleCounters[4];
static FrontendActor *Frontend_SelectBotTargetImpl(FrontendActor *bot, u8 force_player_only);
static void Frontend_SteerBotImpl(FrontendActor *bot, Vec3f *target_pos, f32 *out_dist);

void Ovl01_Multiplayer_LinkNode(s32 *list_head, void *node) {
    FrontendNavNode *anchor;
    FrontendNavNode *item;

    anchor = Frontend_AsNavNode(list_head);
    item = Frontend_AsNavNode(node);
    anchor->next->prev = item;
    item->next = anchor->next;
    anchor->next = item;
    item->prev = anchor;
}

void Ovl01_Multiplayer_UnlinkNode(void *node) {
    FrontendNavNode *item;
    FrontendNavNode *next_node;
    FrontendNavNode *prev_node;

    item = Frontend_AsNavNode(node);
    next_node = item->next;
    prev_node = item->prev;
    item->next = NULL;
    item->prev = NULL;
    if (next_node != NULL) {
        next_node->prev = prev_node;
    }
    if (prev_node != NULL) {
        prev_node->next = next_node;
    }
}

void Ovl01_Multiplayer_FindNavPath(u32 start_node, u32 goal_node, void *out_waypoint, void *out_next) {
    FrontendNavNode *nodes;
    FrontendNavNode *best_node;
    FrontendNavNode *cursor;
    FrontendNavNode *goal_ptr;
    FrontendNavNode *start_ptr;
    FrontendNavNode *neighbor;
    Vec3f *wp_dst;
    Vec3f *next_dst;
    Vec3f *src_a;
    Vec3f *src_b;
    f32 best_cost;
    u32 i;
    s32 found_goal;

    nodes = Frontend_GetNavNodes();
    wp_dst = Frontend_AsVec3f(out_waypoint);
    next_dst = Frontend_AsVec3f(out_next);
    found_goal = 0;

    for (i = 0; i < gOvl01_Multiplayer_FindNavPath_Counter_1; i++) {
        nodes[i].prev = NULL;
        nodes[i].next = NULL;
        nodes[i].parent = NULL;
        nodes[i].path_cost = -1.0f;
    }

    if (start_node == goal_node) {
        *wp_dst = *nodes[start_node].pos;
        *next_dst = *nodes[start_node].pos;
        return;
    }

    gOvl01_Multiplayer_FindNavPath_Counter_2 = 1;
    gMenu_NavListAnchor = 0;
    start_ptr = &nodes[start_node];
    goal_ptr = &nodes[goal_node];
    Frontend_SetNavOpenHead(start_ptr);
    start_ptr->path_cost = 0.0f;

    while (!found_goal) {
        best_cost = 999999.0f;
        best_node = NULL;
        for (cursor = Frontend_GetNavOpenHead(); cursor != NULL; cursor = cursor->next) {
            if (cursor->path_cost < best_cost) {
                best_node = cursor;
                best_cost = cursor->path_cost;
            }
        }

        if (best_node == NULL) {
            *wp_dst = *start_ptr->pos;
            *next_dst = *start_ptr->pos;
            return;
        }

        if (best_node == goal_ptr) {
            found_goal = 1;
        } else {
            for (i = 0; i < 0x10U; i++) {
                neighbor = best_node->neighbors[i];
                if ((neighbor != NULL) && (neighbor->path_cost == -1.0f)) {
                    f32 edge_dist = Vec3_DistanceXZApprox(best_node->pos, neighbor->pos);
                    neighbor->path_cost = (f32)(s32)(best_node->path_cost + edge_dist);
                    neighbor->parent = best_node;
                    Ovl01_Multiplayer_LinkNode(Frontend_AsS32Ptr(Frontend_GetNavListAnchor()), neighbor);
                    gOvl01_Multiplayer_FindNavPath_Counter_2 += 1;
                }
            }
            Ovl01_Multiplayer_UnlinkNode(best_node);
            gOvl01_Multiplayer_FindNavPath_Counter_2 -= 1;
        }
    }

    src_b = best_node->pos;
    src_a = src_b;
    while (best_node != start_ptr) {
        best_node = best_node->parent;
        src_b = src_a;
        src_a = best_node->pos;
    }
    *wp_dst = *src_a;
    *next_dst = *src_b;
}

u32 Ovl01_Multiplayer_FindNearestNavNode(void *pos) {
    FrontendActor *actor;
    FrontendNavNode *nodes;
    Vec3f query_pos;
    f32 best_dist;
    f32 dist;
    u32 best_idx;
    u32 i;

    actor = Frontend_AsActor(pos);
    nodes = Frontend_GetNavNodes();
    best_dist = 65536.0f;
    best_idx = 0;

    for (i = 0; i < gOvl01_Multiplayer_FindNavPath_Counter_1; i++) {
        query_pos = actor->pos;
        if ((u32)(actor->type_id - 2) < 2U) {
            query_pos.y -= actor->anim_state->crouch_eye_offset;
        }
        dist = Vec3_DistanceApprox(&query_pos, nodes[i].pos);
        if (dist < best_dist) {
            best_dist = dist;
            best_idx = i;
        }
    }
    return best_idx;
}

void Ovl01_Multiplayer_BuildNavGraph(s16 node_count, s32 unused_flag) {
    FrontendNavHeader nav_hdr;
    FrontendNavStageRomEntry *stage_table;
    FrontendNavNode *nodes;
    Vec3f *node_positions;
    FrontendNavEdge *edges;
    s32 rom_base;
    s32 rom_offset;
    s32 total_nodes;
    s16 total_edges;
    s32 i;
    s32 slot;

    (void)unused_flag;
    gOvl01_Multiplayer_FindNavPath_Counter_1 = 0;
    rom_offset = 0;
    stage_table = Frontend_GetNavStageRomTable();
    for (i = 0; stage_table[i].stage_id != -1; i++) {
        if (stage_table[i].stage_id == node_count) {
            rom_offset = (s32)stage_table[i].rom_offset;
            break;
        }
    }

    rom_base = Frontend_GetNavRomBase();
    Frontend_DmaRead(&nav_hdr, rom_base + rom_offset, 0x10U);
    nodes = Frontend_MemAlloc(0xB000, 0x34);
    Frontend_SetNavNodes(nodes);
    node_positions = Frontend_MemAlloc((s32)nav_hdr.nodes_bytes, 0x34);
    edges = Frontend_MemAlloc((s32)nav_hdr.edges_bytes, 0x34);
    Frontend_DmaRead(node_positions, rom_base + (s32)nav_hdr.nodes_offset, nav_hdr.nodes_bytes);
    Frontend_DmaRead(edges, rom_base + (s32)nav_hdr.edges_offset, nav_hdr.edges_bytes);

    total_nodes = (s32)(nav_hdr.nodes_bytes / sizeof(Vec3f));
    total_edges = (s16)(nav_hdr.edges_bytes / 6U);

    for (i = 0; i < total_nodes; i++) {
        nodes[i].pos = &node_positions[i];
        for (slot = 0; slot < 0x10; slot++) {
            nodes[i].neighbors[slot] = NULL;
        }
        nodes[i].room_ptr = WorldRoom_FindContainingPoint(&nodes[i].pos->x);
        gOvl01_Multiplayer_FindNavPath_Counter_1 += 1;
    }

    for (i = 0; i < total_edges; i++) {
        s16 a = edges[i].node_a;
        s16 b = edges[i].node_b;
        for (slot = 0; slot < 0x10; slot++) {
            if (nodes[a].neighbors[slot] == NULL) {
                nodes[a].neighbors[slot] = &nodes[b];
                break;
            }
        }
        for (slot = 0; slot < 0x10; slot++) {
            if (nodes[b].neighbors[slot] == NULL) {
                nodes[b].neighbors[slot] = &nodes[a];
                break;
            }
        }
    }

    Memory_FreeTagged(edges, 0x34);
}

void Ovl01_Multiplayer_SetBotState(void *bot_actor, s16 state_code) {
    Frontend_AsActor(bot_actor)->sub_state = state_code;
}

static void Frontend_SteerBotImpl(FrontendActor *bot, Vec3f *target_pos, f32 *out_dist) {
    FrontendPlayerData *bot_data;
    FrontendMissionSlot *slots;
    FrontendBotPresetDef *presets;
    f32 step_dist;
    f32 max_speed;
    f32 remaining_dist;
    f32 dx;
    f32 dz;
    f32 target_yaw;
    f32 move_heading;
    f32 applied_speed;
    u16 remapped_slot;
    u16 skill_level;
    s16 move_clip_id;
    s16 idle_clip_id;

    bot_data = Frontend_AsPlayerData(bot->ext_data);
    step_dist = Vec3_DistanceXZApprox(&bot->pos, target_pos);
    if (step_dist < *out_dist) {
        *out_dist = step_dist;
    }

    slots = Frontend_GetMissionSlots();
    presets = Frontend_GetBotPresets();
    remapped_slot = (u16)TwineStageLookup_RemapIndex((u16)bot_data->player_slot);
    skill_level = (presets[slots[remapped_slot].item_id].flags >> 2) & 7U;
    switch ((FrontendBotSkillLevel)skill_level) {
    case FRONTEND_BOT_SKILL_ROOKIE:
    default:
        max_speed = 0.074f;
        move_clip_id = 0x15F;
        break;
    case FRONTEND_BOT_SKILL_AGENT:
        max_speed = 0.149f;
        move_clip_id = 0x165;
        break;
    case FRONTEND_BOT_SKILL_SECRET:
        max_speed = 0.16f;
        move_clip_id = 0x171;
        break;
    case FRONTEND_BOT_SKILL_00_AGENT:
        max_speed = 0.2f;
        move_clip_id = 0x171;
        break;
    case FRONTEND_BOT_SKILL_ELITE:
        max_speed = 0.23f;
        move_clip_id = 0x171;
        break;
    }

    bot_data->move_speed = max_speed;
    remaining_dist = *out_dist - max_speed;
    if ((remaining_dist < max_speed) || (bot->sub_state == FRONTEND_BOT_STATE_INTERACT)) {
        *out_dist = 0.0f;
        Anim_StartActorClip(bot, 0x14D);
        dx = target_pos->x - bot->pos.x;
        dz = target_pos->z - bot->pos.z;
        if ((dx == 0.0f) && (dz == 0.0f)) {
            target_yaw = bot->xform.rot.y;
        } else {
            target_yaw = Math_Atan2Fast(dx, dz) * 651.89862f;
        }
        GuardAI_TurnTowardYaw(bot, (s32)target_yaw, 0.2f);
        return;
    }

    *out_dist = remaining_dist;
    dx = target_pos->x - bot->pos.x;
    dz = target_pos->z - bot->pos.z;
    if ((dx == 0.0f) && (dz == 0.0f)) {
        target_yaw = bot->xform.rot.y;
    } else {
        target_yaw = Math_Atan2Fast(dx, dz) * 651.89862f;
    }
    GuardAI_TurnTowardYaw(bot, (s32)target_yaw, 0.2f);

    if (*out_dist != 0.0f) {
        bot_data->move_speed += (max_speed - bot_data->move_speed) * 0.1f;
    }

    applied_speed = bot_data->move_speed;
    move_heading = bot->xform.rot.y;
    if (bot->sub_state == FRONTEND_BOT_STATE_STRAFE_LEFT) {
        applied_speed = (f32)((f64)applied_speed * 0.75);
        move_heading += 1024.0f;
        idle_clip_id = 0x1A2;
    } else if (bot->sub_state == FRONTEND_BOT_STATE_STRAFE_RIGHT) {
        applied_speed = (f32)((f64)applied_speed * 0.75);
        move_heading -= 1024.0f;
        idle_clip_id = 0x1A8;
    } else {
        idle_clip_id = move_clip_id;
    }

    Anim_StartActorClip(bot, idle_clip_id);
    bot->pos.x += applied_speed * Math_CosBinaryAngle(move_heading);
    bot->pos.z += applied_speed * Math_SinBinaryAngle(move_heading);
    bot->anim_state->playback_speed = applied_speed;
    Math_Fabsf(max_speed);
}

void Ovl01_Multiplayer_SteerBotTowardTarget(void *bot_actor, void *target_pos, s32 move_flags) {
    Frontend_SteerBotImpl(
        Frontend_AsActor(bot_actor),
        Frontend_AsVec3f(target_pos),
        Frontend_S32ToFloatPtr(move_flags)
    );
}

s32 Ovl01_Multiplayer_CheckBotAmmoLow(void *bot_actor, void *target_actor) {
    FrontendPlayerData *bot_data;
    FrontendPlayerData *item_data;
    u16 item_type;
    u16 weapon_or_ammo;
    u8 ammo_type;

    bot_data = Frontend_AsPlayerData(bot_actor);
    if (bot_data->mp_stats->crown_flag == 7) {
        return 0;
    }

    item_data = Frontend_AsPlayerData(Frontend_AsActor(target_actor)->ext_data);
    item_type = item_data->target_type;
    if (item_type == 2) {
        weapon_or_ammo = item_data->target_weapon_id;
        return ((f32)bot_data->ammo.ammo_counts[weapon_or_ammo] <
                ((f32)Frontend_GetMaxAmmoByType(weapon_or_ammo) * 0.5f)) ? 1 : 0;
    }
    if (item_type == 0) {
        ammo_type = Frontend_GetWeaponAmmoType(item_data->target_weapon_id);
        return ((f32)bot_data->ammo.ammo_counts[ammo_type] <
                ((f32)Frontend_GetMaxAmmoByType(ammo_type) * 0.5f)) ? 1 : 0;
    }

    weapon_or_ammo = item_data->target_weapon_id;
    if ((s32)weapon_or_ammo >= 0x17) {
        if ((s32)weapon_or_ammo < 0x1A) {
            return 1;
        }
        if (weapon_or_ammo == 0x1A) {
            return (bot_data->armor < 75.0f) ? 1 : 0;
        }
    }
    return 0;
}

static FrontendActor *Frontend_SelectBotTargetImpl(FrontendActor *bot, u8 force_player_only) {
    FrontendPlayerData *bot_data;
    FrontendMissionSlot *slots;
    FrontendBotPresetDef *presets;
    FrontendActor **player_actors;
    FrontendPlayerData **player_data_table;
    FrontendCameraRoomSlot **camera_slots;
    FrontendActor **flag_carriers;
    u8 *flag_at_base;
    s16 *carried_slots;
    const f32 *weights;
    u8 ai_flags;
    s32 min_kills;
    s32 i;
    f32 best_score;
    FrontendActor *best_target;
    FrontendActor *fallback_target;
    FrontendActor *last_scanned;
    FrontendActor *candidate;
    Vec3f hit_dir;
    s32 look_yaw;

    bot_data = Frontend_AsPlayerData(bot->ext_data);
    slots = Frontend_GetMissionSlots();
    presets = Frontend_GetBotPresets();
    player_actors = Frontend_GetPlayerActors();
    player_data_table = Frontend_GetPlayerDataTable();
    camera_slots = Frontend_GetCameraRoomSlots();
    flag_carriers = Frontend_GetTeamFlagCarriers();
    flag_at_base = Frontend_GetFlagAtBaseFlags();
    carried_slots = Frontend_GetBotCarriedTargetSlot();

    {
        u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)bot_data->player_slot);
        s32 char_id = slots[remapped].item_id;
        u16 weight_idx = presets[char_id].flags & 3U;
        weights = sOvl01_TargetWeights[weight_idx];
        ai_flags = presets[char_id].ai_flags;
    }

    best_score = 65536.0f;
    best_target = NULL;
    fallback_target = NULL;
    last_scanned = NULL;
    min_kills = 0x270F;

    if ((ai_flags & 2U) != 0) {
        for (i = 0; i < gHud_DrawRadarAndMarkers_State; i++) {
            s32 k = (s32)player_data_table[i]->mp_stats->score_kills;
            if (k < min_kills) {
                min_kills = k;
            }
        }
        if (min_kills <= 0) {
            min_kills = 1;
        }
    }

    for (i = 0; i < 4; i++) {
        candidate = player_actors[i];
        if ((candidate == NULL) || (candidate == bot) || (candidate->health <= 0.0f) ||
            (candidate->type_id == 0x4D) || (candidate->type_id == 0x61)) {
            continue;
        }
        {
            FrontendPlayerData *cand_data = Frontend_AsPlayerData(candidate->ext_data);
            u8 my_team = bot_data->mp_stats->team_id;
            if ((my_team != 2) && (my_team == cand_data->mp_stats->team_id)) {
                continue;
            }
        }

        {
            f32 score = Vec3_DistanceXZApprox(&bot->pos, &candidate->pos) * weights[0];
            if ((u32)(gStage_ProfileDifficultyState[0] - 2) < 2U) {
                u8 my_team = bot_data->mp_stats->team_id;
                if (flag_carriers[my_team] == candidate) {
                    score *= 0.33333334f;
                }
            }
            if ((ai_flags & 4U) != 0) {
                score = (score * 0.01f) * candidate->health;
            }
            if ((ai_flags & 2U) != 0) {
                s32 cand_kills = (s32)player_data_table[i]->mp_stats->score_kills;
                if (cand_kills <= 0) {
                    cand_kills = 1;
                }
                score /= ((f32)cand_kills / (f32)min_kills);
            }
            if (((ai_flags & 8U) != 0) && (i == (s32)carried_slots[bot_data->player_slot])) {
                score *= 0.25f;
            }

            if (score < best_score) {
                best_score = score;
                fallback_target = candidate;
            }
            if ((score < 50.0f) &&
                ((score < 6.0f) || ((ai_flags & 1U) != 0) ||
                 (GuardAI_IsWithinLookCone(bot, &candidate->pos, &look_yaw, 1137.7778f) & 0xFF)) &&
                (Light_CollectAffectingLights(
                     &camera_slots[bot_data->player_slot]->room_query_ctx,
                     &candidate->pos,
                     bot->room_list_head,
                     &hit_dir,
                     NULL,
                     0,
                     0x20000,
                     1,
                     0
                 ) & 0xFF) &&
                (score < best_score)) {
                best_score = score;
                best_target = candidate;
            }
        }
    }

    if (bot->anim_state->active_weapon_id == 0) {
        best_score = 65536.0f;
        best_target = NULL;
        fallback_target = NULL;
        force_player_only = 1;
    }

    if ((best_target == NULL) && (force_player_only != 0)) {
        for (candidate = Frontend_GetActiveActorListHead(); candidate != NULL; candidate = candidate->room_next) {
            f32 weight = 1.0f;
            u8 eligible = 0;

            switch ((FrontendTargetActorType)candidate->type_id) {
            case FRONTEND_TARGET_WEAPON_PICKUP:
            case FRONTEND_TARGET_ARMOR_PICKUP:
                if (candidate->sub_state == 3) {
                    eligible = (u8)Ovl01_Multiplayer_CheckBotAmmoLow(bot_data, candidate);
                }
                weight = (bot->anim_state->active_weapon_id != 0) ? weights[1] : 0.01f;
                break;
            case FRONTEND_TARGET_FLAG_ITEM:
                eligible = (bot->sub_state != 7) ? 1 : 0;
                weight = weights[2];
                if (bot->anim_state->active_weapon_id == 0) {
                    eligible = 0;
                }
                break;
            case FRONTEND_TARGET_OBJ_CRATE:
                if (candidate->owner_or_timer != bot_data->mp_stats->team_id) {
                    eligible = 1;
                }
                weight = weights[3];
                break;
            case FRONTEND_TARGET_TEAM_BASE:
                if ((flag_carriers[candidate->sub_state] == NULL) &&
                    (flag_at_base[candidate->sub_state] == 0)) {
                    eligible = 1;
                }
                weight = weights[5];
                break;
            case FRONTEND_TARGET_UPLINK_TERM: {
                u8 my_team = bot_data->mp_stats->team_id;
                if (candidate->sub_state == (s16)my_team) {
                    if ((flag_carriers[1 - my_team] == bot) &&
                        (gStage_ProfileDifficultyState[0] == 3) &&
                        (flag_at_base[my_team] == 0)) {
                        s32 teammates = 0;
                        s32 p;
                        for (p = 0; p < gHud_DrawRadarAndMarkers_State; p++) {
                            if (slots[p].team_or_ready == my_team) {
                                teammates += 1;
                            }
                        }
                        if (teammates != 1) {
                            eligible = 0;
                        }
                    } else if (flag_carriers[1 - my_team] == bot) {
                        weight = 0.0f;
                        eligible = 1;
                    }
                } else if (flag_at_base[1 - my_team] != 0) {
                    weight = weights[4];
                    eligible = 1;
                }
                if (bot->sub_state == 7) {
                    eligible = 0;
                }
                break;
            }
            default:
                break;
            }

            if (eligible != 0) {
                f32 score = Vec3_DistanceXZApprox(&bot->pos, &candidate->pos) * weight;
                if (score < best_score) {
                    best_score = score;
                    best_target = candidate;
                }
            }
            last_scanned = candidate;
        }
    } else if ((best_target == NULL) && (force_player_only == 0)) {
        return bot_data->ai_target_actor;
    }

    if (best_target != NULL) {
        return best_target;
    }
    if (fallback_target != NULL) {
        return fallback_target;
    }
    return last_scanned;
}

void Ovl01_Multiplayer_SelectBotTarget(void *bot_actor, void *out_target) {
    (void)Frontend_SelectBotTargetImpl(
        Frontend_AsActor(bot_actor),
        (u8)((uintptr_t)out_target & 0xFFU)
    );
}

void Ovl01_Multiplayer_AdvanceBotWaypoint(void *bot_actor) {
    FrontendActor *bot;
    FrontendPlayerData *bot_data;
    u32 start_node;
    u32 goal_node;

    bot = Frontend_AsActor(bot_actor);
    bot_data = Frontend_AsPlayerData(bot->ext_data);
    start_node = Ovl01_Multiplayer_FindNearestNavNode(bot);
    goal_node = Ovl01_Multiplayer_FindNearestNavNode(bot_data->ai_target_actor);
    Ovl01_Multiplayer_FindNavPath(
        start_node,
        goal_node,
        &bot_data->nav_waypoint,
        &bot_data->nav_next_waypoint
    );
    bot_data->dist_to_waypoint = Vec3_DistanceXZApprox(&bot->pos, &bot_data->nav_waypoint);
    bot_data->dist_to_next_waypoint = Vec3_DistanceXZApprox(
        &bot_data->nav_waypoint,
        &bot_data->nav_next_waypoint
    );
    if (bot_data->dist_to_waypoint < 1.0f) {
        Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_NAV_TO_NEXT);
        Frontend_SteerBotImpl(bot, &bot_data->nav_next_waypoint, &bot_data->dist_to_next_waypoint);
    } else {
        Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_NAV_TO_WAYPOINT);
        Frontend_SteerBotImpl(bot, &bot_data->nav_waypoint, &bot_data->dist_to_waypoint);
    }
}

void Ovl01_Multiplayer_UpdateBotAi(void *bot_actor) {
    FrontendActor *bot;
    FrontendPlayerData *bot_data;
    FrontendMissionSlot *slots;
    FrontendBotPresetDef *presets;
    FrontendCameraRoomSlot **camera_slots;
    u8 *flag_at_base;
    u8 *hit_zone_mults;
    FrontendActor *target;
    FrontendActor *hit_actor;
    FrontendPlayerData *attacker_data;
    void **saved_room;
    Vec3f hit_dir;
    Vec3f ray_out[4];
    s32 look_yaw;
    s32 has_los;
    s32 char_id;
    u8 ai_flags;
    u8 burst_trigger;

    bot = Frontend_AsActor(bot_actor);
    bot_data = Frontend_AsPlayerData(bot->ext_data);
    saved_room = bot->room_list_head;
    slots = Frontend_GetMissionSlots();
    presets = Frontend_GetBotPresets();
    camera_slots = Frontend_GetCameraRoomSlots();
    flag_at_base = Frontend_GetFlagAtBaseFlags();
    hit_zone_mults = Frontend_GetHitZoneMultipliers();

    {
        u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)bot_data->player_slot);
        char_id = slots[remapped].item_id;
        ai_flags = presets[char_id].ai_flags;
    }

    if ((bot->health > 0.0f) && ((ai_flags & 0x10U) != 0)) {
        u8 base_hp_byte = (u8)(presets[char_id].flags >> 8);
        f32 max_hp = (f32)(base_hp_byte * 5);
        f32 reg_hp = bot->health + 0.5f;
        bot->health = (reg_hp > max_hp) ? max_hp : reg_hp;
    }

    bot->anim_state->playback_speed = 0.0f;

    if (bot->sub_state == FRONTEND_BOT_STATE_SEEK_TARGET) {
        target = bot_data->ai_target_actor;
        if (target == NULL) {
            bot_data->ai_target_actor = Frontend_SelectBotTargetImpl(bot, 1);
        } else {
            u8 force_retarget = 1;
            if (((target->type_id == FRONTEND_TARGET_ARMOR_PICKUP) ||
                 (target->type_id == FRONTEND_TARGET_WEAPON_PICKUP)) &&
                (Vec3_DistanceXZApprox(&bot->pos, &target->pos) > 2.0f)) {
                force_retarget = 0;
            }
            bot_data->ai_target_actor = Frontend_SelectBotTargetImpl(bot, force_retarget);
        }
    } else if ((bot->sub_state >= 0) &&
               ((bot->sub_state < 3) || (bot->sub_state == FRONTEND_BOT_STATE_INTERACT))) {
        bot_data->ai_target_actor = Frontend_SelectBotTargetImpl(bot, 1);
    }

    target = bot_data->ai_target_actor;
    if ((target != NULL) && (bot->sub_state != FRONTEND_BOT_STATE_DEAD)) {
        if ((target->type_id == 0x4D) || (target->type_id == 0x61)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
            bot_data->ai_target_actor = Frontend_SelectBotTargetImpl(bot, 1);
        } else if (target->type_id == FRONTEND_TARGET_FLAG_ITEM) {
            if (Vec3_DistanceXZApprox(&bot->pos, &target->pos) < 1.0f) {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_INTERACT);
            }
        } else if (target->type_id == FRONTEND_TARGET_UPLINK_TERM) {
            if ((gStage_ProfileDifficultyState[0] == 3) &&
                (target->sub_state == (s16)bot_data->mp_stats->team_id) &&
                (flag_at_base[target->sub_state] == 0) &&
                (Vec3_DistanceXZApprox(&bot->pos, &target->pos) < 2.0f)) {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_INTERACT);
            }
        }
    }

    Player_UpdateViewmodelEffects(bot);
    target = bot_data->ai_target_actor;
    has_los = 0;
    if (target != NULL) {
        if ((u32)(target->type_id - 2) < 2U) {
            f32 dist = Vec3_DistanceApprox(&bot->pos, &target->pos);
            if ((dist < 25.0f) &&
                ((dist < 6.0f) || ((ai_flags & 1U) != 0) ||
                 (GuardAI_IsWithinLookCone(bot, &target->pos, &look_yaw, 1137.7778f) & 0xFF)) &&
                (Light_CollectAffectingLights(
                     &camera_slots[bot_data->player_slot]->room_query_ctx,
                     &target->pos,
                     bot->room_list_head,
                     &hit_dir,
                     NULL,
                     0,
                     0x20000,
                     1,
                     0
                 ) & 0xFF)) {
                has_los = 1;
            }
        }
    } else {
        return;
    }

    Player_Update(bot);
    switch ((FrontendBotAiState)bot->sub_state) {
    case FRONTEND_BOT_STATE_IDLE:
        sOvl01_BotIdleCounters[bot_data->player_slot] = 0;
        bot_data->attack_cooldown = 0;
        Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_ROAM);
        break;
    case FRONTEND_BOT_STATE_ROAM:
    case FRONTEND_BOT_STATE_INTERACT:
        Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        break;
    case FRONTEND_BOT_STATE_SEEK_TARGET:
        if ((has_los & 0xFF) &&
            (Vec3_DistanceXZApprox(&bot->pos, &bot_data->ai_target_actor->pos) < 6.0f)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_CHECK);
        } else {
            Ovl01_Multiplayer_AdvanceBotWaypoint(bot);
        }
        break;
    case FRONTEND_BOT_STATE_RETREAT:
        sOvl01_BotIdleCounters[bot_data->player_slot] = 0;
        if ((TwineRandom_Range(100) < 0x21U) ||
            (((presets[char_id].flags >> 2) & 7U) < 2U)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_RETREAT);
        } else if (TwineRandom_Range(100) < 0x32U) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_LEFT);
        } else {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_RIGHT);
        }
        break;
    case FRONTEND_BOT_STATE_NAV_TO_WAYPOINT:
        if (has_los & 0xFF) {
            bot_data->nav_waypoint = bot_data->ai_target_actor->pos;
            bot_data->dist_to_waypoint =
                Vec3_DistanceXZApprox(&bot->pos, &bot_data->nav_waypoint) - 1.5f;
            if (Vec3_DistanceXZApprox(&bot->pos, &bot_data->ai_target_actor->pos) < 6.0f) {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_CHECK);
                break;
            }
        }
        if (bot_data->dist_to_waypoint > 0.0f) {
            Frontend_SteerBotImpl(bot, &bot_data->nav_waypoint, &bot_data->dist_to_waypoint);
        } else {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_NAV_TO_NEXT);
        }
        break;
    case FRONTEND_BOT_STATE_NAV_TO_NEXT:
        if ((has_los & 0xFF) &&
            (Vec3_DistanceXZApprox(&bot->pos, &bot_data->ai_target_actor->pos) < 6.0f)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_CHECK);
        } else if (bot_data->dist_to_next_waypoint > 0.0f) {
            Frontend_SteerBotImpl(bot, &bot_data->nav_next_waypoint, &bot_data->dist_to_next_waypoint);
        } else {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        }
        break;
    case FRONTEND_BOT_STATE_DEAD:
        if (bot_data->action_state == 3) {
            Player_HandleDeath(bot, 3);
        }
        break;
    case FRONTEND_BOT_STATE_STRAFE_CHECK:
        Frontend_SteerBotImpl(bot, &bot_data->ai_target_actor->pos, &bot_data->dist_to_waypoint);
        if ((gStage_ProfileDifficultyState[0] == 3) &&
            (flag_at_base[bot_data->mp_stats->team_id] == 1)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        } else if (bot->anim_state->active_weapon_id == 0) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        }
        break;
    case FRONTEND_BOT_STATE_STRAFE_LEFT:
    case FRONTEND_BOT_STATE_STRAFE_RIGHT:
        if (sOvl01_BotIdleCounters[bot_data->player_slot] >= 0x79U) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_CHECK);
        } else if (!(has_los & 0xFF)) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        } else if (bot->anim_state->active_weapon_id == 0) {
            Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_SEEK_TARGET);
        } else if (bot->sub_state == FRONTEND_BOT_STATE_STRAFE_LEFT) {
            Anim_StartActorClip(bot, 0x14D);
            GuardAI_TurnTowardPoint(bot, &bot_data->ai_target_actor->pos, 0.2f);
        } else {
            bot_data->dist_to_waypoint =
                Vec3_DistanceXZApprox(&bot->pos, &bot_data->ai_target_actor->pos) - 1.5f;
            Frontend_SteerBotImpl(bot, &bot_data->ai_target_actor->pos, &bot_data->dist_to_waypoint);
        }
        break;
    default:
        break;
    }

    Anim_AdvanceActorPose(bot);
    hit_actor = NULL;
    ray_out[0].x = 0.0f;
    ray_out[0].y = 0.0f;
    ray_out[0].z = 0.0f;
    ray_out[1].x = 0.0f;
    {
        s32 col_hit = 0;
        bot->owner_or_timer = 0;
        Frontend_StepBotCollision(
            saved_room,
            bot,
            0x10,
            &col_hit,
            &ray_out[0],
            &hit_actor,
            &ray_out[1],
            &ray_out[2]
        );
    }

    if ((bot->anim_state->anim_flags & 0x10U) != 0) {
        if (bot->sub_state == FRONTEND_BOT_STATE_STRAFE_LEFT) {
            sOvl01_BotIdleCounters[bot_data->player_slot] = 0;
            if (TwineRandom_Range(100) < 0x42U) {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_RIGHT);
            } else {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_RETREAT);
            }
        } else if (bot->sub_state == FRONTEND_BOT_STATE_STRAFE_RIGHT) {
            sOvl01_BotIdleCounters[bot_data->player_slot] = 0;
            if (TwineRandom_Range(100) < 0x42U) {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_STRAFE_LEFT);
            } else {
                Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_RETREAT);
            }
        }
    }

    if ((hit_actor != NULL) && (hit_actor->type_id == 0xB)) {
        u8 door_kind = ((FrontendMpHudBlock *)hit_actor->ext_data)->pad_03[0x47];
        if (((door_kind >= 4) && (door_kind < 6)) || ((door_kind >= 10) && (door_kind < 14))) {
            if (hit_actor->sub_state == 0) {
                if (hit_actor->room_list_head == bot->room_list_head) {
                    hit_actor->state_flags |= 8U;
                } else {
                    hit_actor->state_flags &= ~8U;
                }
                hit_actor->state_flags |= 0x100800U;
            }
        }
    }

    bot->flags |= 1U;
    if ((gMenu_EnterBriefingScreen_Buffer[0] != 0) && (gMenu_OpenPauseScreen_Buffer_2[0] == 0)) {
        s32 attacker_raw = Ovl01_Multiplayer_FindPlayerIndex(bot_data->last_attacker_id);
        attacker_data = Frontend_S32ToPlayerData(attacker_raw);
        if ((attacker_data != NULL) && (attacker_data != bot_data) &&
            (bot_data->mp_stats->team_id == attacker_data->mp_stats->team_id)) {
            bot->state_flags &= ~0x63U;
        }
    }

    if (bot_data->hurt_cooldown > 0) {
        bot_data->hurt_cooldown -= 1;
    }
    if ((bot->state_flags & 0x20U) != 0) {
        bot_data->hurt_cooldown = 0;
    }

    if ((bot->state_flags & 0x22U) != 0) {
        if (bot->sub_state != FRONTEND_BOT_STATE_DEAD) {
            u32 zone_idx = (bot_data->hit_zone_flags >> 12) & 0xFU;
            f32 dmg = bot_data->pending_damage * (f32)hit_zone_mults[zone_idx];
            if (bot_data->armor > 0.0f) {
                f32 rem_armor = bot_data->armor - dmg;
                if (rem_armor < 0.0f) {
                    bot_data->armor = 0.0f;
                    Frontend_SetPlayerItemFlag(bot_data, 0x1A, 1);
                    dmg = -rem_armor;
                } else {
                    bot_data->armor = rem_armor;
                    dmg = 0.0f;
                }
            }
            if ((dmg > 0.0f) && (bot_data->hurt_cooldown == 0)) {
                f32 new_hp = bot->health - dmg;
                s32 alive = (new_hp > 0.0f) ? 1 : 0;
                bot_data->hurt_cooldown = 5;
                if (alive != 0) {
                    bot->health = new_hp;
                }
                Sfx_PlayPlayerHurtLine(bot, 1, alive);
            }
            bot_data->pending_damage = 0.0f;

            if ((bot->state_flags & 0x40U) != 0) {
                s32 survived = (bot_data->pending_damage < bot->health) ? 1 : 0;
                Frontend_PlayBotSfxReload(bot, 1, survived);
            } else if ((bot->state_flags & 0x02U) != 0) {
                s32 survived = (bot_data->pending_damage < bot->health) ? 1 : 0;
                Frontend_PlayBotSfxDryFire(bot, 1, survived);
            }
        }
        bot->state_flags &= ~0x42U;
    }

    if ((bot->anim_state->anim_flags & 8U) != 0) {
        FrontendAlertStateNode *alert_a = Frontend_GetAlertStateA();
        FrontendAlertStateNode *alert_b = Frontend_GetAlertStateB();
        u8 instant_kill = (alert_a != NULL) ? (alert_a->instant_kill_bits >> 7) : 0;
        if ((alert_b != NULL) && ((alert_b->status_5C & 0x800000U) != 0)) {
            instant_kill = 1;
        }
        if (instant_kill != 0) {
            bot->health = 0.0f;
            bot->state_flags |= 0x40000000U;
            bot_data->hit_zone_flags = (bot_data->hit_zone_flags & 0xFFFF0FFFU) | 0x7000U;
            bot_data->death_pos = bot->pos;
            bot_data->pending_damage = 100.0f;
            bot_data->last_attacker_weapon = 0;
        }
    }

    if ((bot->health <= 0.0f) && (bot->type_id == 3) && (Player_HandleWeaponHit(bot, 3) & 0xFF)) {
        Ovl01_Multiplayer_SetBotState(bot, FRONTEND_BOT_STATE_DEAD);
    }

    target = bot_data->ai_target_actor;
    if ((bot->sub_state != FRONTEND_BOT_STATE_DEAD) && (has_los & 0xFF) &&
        ((u32)(target->type_id - 2) < 2U)) {
        f32 dist_xz = Vec3_DistanceXZApprox(&bot->pos, &target->pos);
        f32 dy = target->pos.y - bot->pos.y;
        f32 target_pitch;
        if (camera_slots[Frontend_AsPlayerData(target->ext_data)->player_slot]->crouch_offset > 0.0f) {
            dy -= 0.35f;
        }
        target_pitch = Math_Atan2Fast(dy, dist_xz) * 0.63661975f;
        bot_data->aim_pitch += (target_pitch - bot_data->aim_pitch) * 0.5f;
    } else {
        bot_data->aim_pitch *= 0.5f;
    }

    Player_UpdateCrosshairState(bot);
    bot_data->view_bob_x = 0;
    bot_data->view_bob_y = 0;
    Player_UpdateViewmodelIdleSway(bot);
    Hud_UpdatePlayerDisplay(bot);

    if (bot->sub_state == FRONTEND_BOT_STATE_DEAD) {
        return;
    }

    burst_trigger = (u8)((has_los & 0xFF) && ((s16)bot_data->combat_flags < 0));
    if (burst_trigger != 0) {
        s32 active_wpn = (s32)bot->anim_state->active_weapon_id;
        u32 base_chance;
        u32 rate_idx;
        u32 scaled_chance;

        if (active_wpn < 9) {
            base_chance = 0x28U;
        } else if (active_wpn < 0xC) {
            base_chance = 0x4BU;
        } else if (active_wpn < 0xD) {
            base_chance = 0x28U;
        } else if (active_wpn < 0x13) {
            base_chance = 0x4BU;
        } else {
            base_chance = 0x28U;
        }

        rate_idx = (presets[char_id].flags >> 5) & 7U;
        scaled_chance = (u32)((f32)base_chance * sOvl01_BotStrafeSpeeds[rate_idx]);
        burst_trigger = 0;
        if (TwineRandom_Range(100) < scaled_chance) {
            burst_trigger = (u8)((GuardAI_IsWithinLookCone(
                bot,
                &bot_data->ai_target_actor->pos,
                &look_yaw,
                170.66667f
            ) & 0xFF) != 0);
        }
    }

    Frontend_UpdateBotWeaponCombat(bot, (s8)burst_trigger);
    {
        s16 self_state = bot_data->self_actor->sub_state;
        if ((self_state == 0) || (self_state == 2) || (self_state == 4) || (self_state == 8)) {
            Ovl01_Multiplayer_SelectBotWeapon(bot);
        }
    }
    sOvl01_BotIdleCounters[bot_data->player_slot] += 1;
}
