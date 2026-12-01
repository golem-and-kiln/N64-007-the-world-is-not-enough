/* Modular unit core/actor_lists: Actor_AllocAndInsertHead, Actor_AllocAndInsertTail, Actor_DestroyAndFree and helpers. */

#include "game_api.h"
#include "core/lists_and_pools.h"

void *Actor_AllocAndInsertHead(s32 extra_size, s32 pos_ptr, s32 room_ptr) {
    u32 alloc_addr = Memory_AllocTagged(extra_size + 0x84, 0xB);
    TwineActor *actor = (OpaquePtr)(uintptr_t)(u32)((s32)alloc_addr);

    if (actor != NULL) {
        Actor_InitBaseFields(actor);
        if (pos_ptr == 0) {
            Vec3_Zero(&actor->pos);
            Vec3_Zero(&actor->prev_pos);
        } else {
            Vec3_CopyToTwo((OpaquePtr)(uintptr_t)(u32)(pos_ptr), &actor->pos, &actor->prev_pos);
        }
        if (room_ptr == 0) {
            Vec3_Zero(&actor->rot);
            Vec3_Zero(&actor->prev_rot);
        } else {
            Vec3_CopyToTwo((OpaquePtr)(uintptr_t)(u32)(room_ptr), &actor->rot, &actor->prev_rot);
        }
        actor->ext_data = &actor[1];
        ListNode_PushNextOffset10(&gActor_AllocAndInsertHead_Block, actor);
        gActor_DestroyAll_Counter += 1;
        return actor;
    }
    return NULL;
}

void *Actor_AllocAndInsertTail(s32 extra_size, s32 pos_ptr, s32 room_ptr) {
    u32 alloc_addr = Memory_AllocTagged(extra_size + 0x84, 0xB);
    TwineActor *actor = (OpaquePtr)(uintptr_t)(u32)((s32)alloc_addr);

    if (actor != NULL) {
        Actor_InitBaseFields(actor);
        if (pos_ptr == 0) {
            Vec3_Zero(&actor->pos);
            Vec3_Zero(&actor->prev_pos);
        } else {
            Vec3_CopyToTwo((OpaquePtr)(uintptr_t)(u32)(pos_ptr), &actor->pos, &actor->prev_pos);
        }
        if (room_ptr == 0) {
            Vec3_Zero(&actor->rot);
            Vec3_Zero(&actor->prev_rot);
        } else {
            Vec3_CopyToTwo((OpaquePtr)(uintptr_t)(u32)(room_ptr), &actor->rot, &actor->prev_rot);
        }
        actor->ext_data = &actor[1];
        ListNode_AppendOffset10(&gActor_AllocAndInsertHead_Block, actor);
        gActor_DestroyAll_Counter += 1;
        return actor;
    }
    return NULL;
}

void Actor_DestroyAndFree(void *actor) {
    TwineActor *actor_obj = actor;
    TwineActor *prev_global;
    TwineActor *next_global;

    actor_obj->type_id = TWINE_ACTOR_TYPE_PROP;
    Anim_FreeActorState(actor_obj);
    gActor_DestroyAll_Counter -= 1;
    ListNode_Unlink(actor_obj);
    prev_global = actor_obj->global_prev;
    next_global = actor_obj->global_next;
    if (prev_global != NULL) {
        prev_global->global_next = next_global;
    }
    if (next_global != NULL) {
        next_global->global_prev = prev_global;
    }
    actor_obj->global_prev = NULL;
    actor_obj->global_next = NULL;
    Memory_FreeTagged(actor_obj, 0xB);
}

void Actor_InitBaseFields(void *actor) {
    TwineActor *actor_obj = actor;

    if (actor_obj != NULL) {
        actor_obj->flags = 0xF0U;
        actor_obj->tint_b = 0xFFU;
        actor_obj->tint_g = 0xFFU;
        actor_obj->tint_r = 0xFFU;
        actor_obj->tint_a = 0xFFU;
        actor_obj->child_next = NULL;
        actor_obj->child_prev = NULL;
        actor_obj->room_next = NULL;
        actor_obj->room_prev = NULL;
        actor_obj->global_next = NULL;
        actor_obj->global_prev = NULL;
        actor_obj->model_handle = 0;
        actor_obj->state_flags = 0U;
        actor_obj->render_flags = 0U;
        actor_obj->owner = NULL;
        actor_obj->sub_state = 0;
        actor_obj->anim_state = NULL;
        actor_obj->type_id = TWINE_ACTOR_TYPE_NONE;
        actor_obj->draw_layer = 0xB;
        actor_obj->room_head = NULL;
        actor_obj->extra_flags = 0;
        actor_obj->scale = 1.0f;
    }
}

void Actor_UpdateRoomMembership(void *actor) {
    TwineActor *actor_obj = actor;
    Vec3f *pos_ptr = &actor_obj->pos;
    TwineCollisionHit *hit = Collision_StepRoomAndMesh(actor_obj->room_head, &actor_obj->prev_pos, pos_ptr, NULL);
    s32 sync_prev = FALSE;

    if (hit != NULL) {
        TwineRoomActorList *new_room;

        if (hit->hit_flags & 0x1000U) {
            Actor_NotifyRadius(Core_RoomActorsArg(actor_obj->room_head), 2, 0x20000, pos_ptr, 0.0f, 1);
            Decal_SpawnImpactEffect(hit, pos_ptr, (s32)(uintptr_t)(actor_obj->room_head));
        }
        if ((actor_obj->type_id == TWINE_ACTOR_TYPE_PLAYER) &&
            ((hit->gate_id == 0U) || (*(&gAi_MissionFlagTable + hit->gate_id) != 0U))) {
            if (hit->alert_id != 0U) {
                *(&gAi_MissionFlagTable + hit->alert_id) = 1U;
            }
        }
        new_room = hit->target_room_actors;
        ListNode_Unlink(actor_obj);
        ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(new_room));
        actor_obj->room_head = new_room;
        actor_obj->state_flags |= 0x400U;
        sync_prev = TRUE;
    } else {
        TwineRoomActorList *cur_room = actor_obj->room_head;

        if (cur_room == NULL) {
            if ((actor_obj->type_id == TWINE_ACTOR_TYPE_PROP) || (actor_obj->type_id == TWINE_ACTOR_TYPE_EFFECT)) {
                WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U);
            }
        } else if ((s8)WorldRoom_ContainsPoint((f32 *)pos_ptr, cur_room) == 0) {
            ListNode_Unlink(actor_obj);
            switch ((TwineActorType)actor_obj->type_id) {
            case TWINE_ACTOR_TYPE_RESERVED_6:
            case TWINE_ACTOR_TYPE_RESERVED_7:
                break;
            case TWINE_ACTOR_TYPE_GUARD:
            case TWINE_ACTOR_TYPE_SCRIPTED_GUARD:
                if (!(actor_obj->flags & 0x80000U)) {
                    actor_obj->pos = actor_obj->prev_pos;
                    actor_obj->rot = actor_obj->prev_rot;
                    ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                } else if ((s8)WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U) == 0) {
                    ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                } else {
                    sync_prev = TRUE;
                }
                break;
            case TWINE_ACTOR_TYPE_PLAYER:
            case TWINE_ACTOR_TYPE_PARTNER:
            case TWINE_ACTOR_TYPE_MP_PLAYER:
            case TWINE_ACTOR_TYPE_CUTSCENE_PLAYER:
                if (actor_obj->flags & 0x80000U) {
                    if ((s8)WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U) == 0) {
                        ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                    } else {
                        sync_prev = TRUE;
                    }
                } else {
                    actor_obj->pos = actor_obj->prev_pos;
                    actor_obj->rot = actor_obj->prev_rot;
                    if ((s8)WorldRoom_ContainsPoint((f32 *)pos_ptr, cur_room) != 0) {
                        ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                    } else {
                        WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U);
                    }
                }
                break;
            case TWINE_ACTOR_TYPE_PROJECTILE:
                if ((s8)WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U) == 0) {
                    actor_obj->pos = actor_obj->prev_pos;
                    actor_obj->rot = actor_obj->prev_rot;
                    ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                } else {
                    sync_prev = TRUE;
                }
                break;
            default:
                if ((s8)WorldRoom_AssignActorToRoom(Core_GetDefaultRoomList(), actor_obj, 0U) == 0) {
                    ListNode_InsertIntoRoomList(actor_obj, Core_RoomActorsArg(cur_room));
                } else {
                    sync_prev = TRUE;
                }
                break;
            }
        } else {
            sync_prev = TRUE;
        }
    }

    if (sync_prev) {
        actor_obj->prev_pos = actor_obj->pos;
        actor_obj->prev_rot = actor_obj->rot;
    }
    actor_obj->flags &= ~1U;
}

void Actor_MarkTypeForRemoval(s32 actor_type) {
    TwineActor *cur = Core_GetActiveActorListHead();

    while (cur != NULL) {
        if ((s32)cur->type_id == actor_type) {
            cur->state_flags |= 1U;
        }
        cur = cur->global_next;
    }
}

void Actor_UpdateAll(s32 paused_flag) {
    TwineActor *cur;
    TwineCameraRoomSlot **camera_slots;
    s32 cam_idx;

    gGuardAI_Update_Flag = (s8)paused_flag;
    Player_CheckAllDeadInGameplay();

    if ((gStage_ProfileSlotStats[0] == 0U) &&
        (gAnim_InitActorRig_Buffer[0] == 0U) &&
        (gGame_MainLoopTick_Buffer_5[0] != 0)) {
        TimeCounter_AddTicks(&gStage_MissionTimer, 1);
    }

    if (gActor_UpdateAll_Flag == 0) {
        GuardAI_ResetCombatCounters();
        cur = Core_GetActiveActorListHead();
        if (gStage_ProfileSlotStats[0] == 0U) {
            s32 is_mp = (gAnim_InitActorRig_Buffer[0] != 0U);

            while (cur != NULL) {
                TwineActorUpdateFn update_fn = Core_GetActorUpdateFn(cur->type_id, is_mp);

                if (update_fn != NULL) {
                    if (cur->flags & 1U) {
                        Actor_UpdateRoomMembership(cur);
                    } else {
                        cur->prev_pos = cur->pos;
                        cur->prev_rot = cur->rot;
                    }
                    update_fn(cur);
                }
                cur = cur->global_next;
            }

            if (gAnim_InitActorRig_Buffer[0] == 0U) {
                TwineActor **players = Core_GetPlayerActorTable();
                TwineActor *primary_player = players[0];

                if ((primary_player != NULL) &&
                    ((primary_player->sub_state >= 4) || (primary_player->sub_state < 2))) {
                    switch ((TwineStageId)gAi_ApplyCollisionStep_State) {
                    case TWINE_STAGE_COURIER:
                        /* Courier (ovl03) has no per-frame tick entry in the stage tick dispatch table. */
                        break;
                    case TWINE_STAGE_KING_RANSOM:
                        Ovl05_Mission_TickStage();
                        break;
                    case TWINE_STAGE_THAMES_CHASE:
                        Ovl02_Mission_TickStage();
                        break;
                    case TWINE_STAGE_UNDERGROUND_LAIR:
                        Ovl13_Mission_TickStage();
                        break;
                    case TWINE_STAGE_COLD_RECEPTION:
                        Ovl06_Mission_TickStage();
                        break;
                    case TWINE_STAGE_NIGHT_WATCH:
                        Ovl04_Mission_TickStage();
                        break;
                    case TWINE_STAGE_MASQUERADE:
                        Ovl12_Mission_TickStage();
                        break;
                    case TWINE_STAGE_CITY_OF_WALKWAYS_1:
                        Ovl09_Mission_TickStage();
                        break;
                    case TWINE_STAGE_CITY_OF_WALKWAYS_2:
                        Ovl07_Mission_TickStage();
                        break;
                    case TWINE_STAGE_TURNCOAT:
                        Ovl08_Mission_TickStage();
                        break;
                    case TWINE_STAGE_FALLING_OUT:
                        Ovl14_Mission_TickStage();
                        break;
                    case TWINE_STAGE_MIDNIGHT_DEPARTURE:
                        Ovl15_Mission_TickStage();
                        break;
                    case TWINE_STAGE_MELTDOWN:
                        Ovl11_Mission_TickStage();
                        break;
                    case TWINE_STAGE_A_NEW_DAY:
                        Ovl10_Mission_TickStage();
                        break;
                    default:
                        break;
                    }
                }
            }
        } else {
            while (cur != NULL) {
                switch ((TwineActorType)cur->type_id) {
                case TWINE_ACTOR_TYPE_PLAYER:
                case TWINE_ACTOR_TYPE_MP_PLAYER:
                    Player_UpdatePhysicsAndCamera(cur);
                    break;
                case TWINE_ACTOR_TYPE_STAGE_MENU:
                    StageMenu_Tick(cur);
                    break;
                case TWINE_ACTOR_TYPE_DOOR:
                case TWINE_ACTOR_TYPE_ITEM_PICKUP:
                case TWINE_ACTOR_TYPE_PROP:
                case TWINE_ACTOR_TYPE_PROJECTILE:
                case TWINE_ACTOR_TYPE_VEHICLE:
                case TWINE_ACTOR_TYPE_HOMING_MISSILE:
                case TWINE_ACTOR_TYPE_EFFECT:
                case TWINE_ACTOR_TYPE_SCRIPTED_GUARD:
                case TWINE_ACTOR_TYPE_TURRET:
                case TWINE_ACTOR_TYPE_CUTSCENE_PLAYER:
                    break;
                default:
                    if ((cur->type_id >= 0x37U) && (cur->type_id < 0x3AU)) {
                        TitleMenuActor_Update(cur);
                    }
                    break;
                }
                cur = cur->global_next;
            }
        }
    }

    camera_slots = Core_GetCameraSlots();
    for (cam_idx = 0; cam_idx < 6; cam_idx += 1) {
        TwineCameraRoomSlot *cam = camera_slots[cam_idx];

        if ((cam != NULL) && (cam->disable_tracking == 0)) {
            Camera_UpdateRoomTracking(cam);
        }
    }

    cur = Core_GetActiveActorListHead();
    while (cur != NULL) {
        TwineActor *next_actor = cur->global_next;

        if (cur->state_flags & 1U) {
            TwineActor *child = cur->child_next;

            while (child != NULL) {
                TwineActor *next_child = child->child_next;

                Particle_FreeNode(child);
                child = next_child;
            }
            Actor_DestroyAndFree(cur);
        } else if ((cur->type_id == TWINE_ACTOR_TYPE_VEHICLE) || (cur->type_id == TWINE_ACTOR_TYPE_TURRET)) {
            TwineActor *owner = cur->owner;

            if (owner != NULL) {
                TwineRoomActorList *target_room = NULL;
                s32 move_room = FALSE;

                if (cur->flags & 0x1000U) {
                    u16 owner_type = owner->type_id;

                    if ((owner_type == TWINE_ACTOR_TYPE_MP_PLAYER) ||
                        (owner_type == TWINE_ACTOR_TYPE_CUTSCENE_PLAYER) ||
                        ((u32)(owner_type - 2U) < 2U)) {
                        TwinePlayerExt *player_ext = owner->ext_data;
                        TwineCameraRoomSlot *slot = camera_slots[player_ext->player_index];

                        if ((slot != NULL) && (slot->room_actors != NULL)) {
                            target_room = slot->room_actors;
                            move_room = TRUE;
                        }
                    }
                } else {
                    target_room = owner->room_head;
                    if (target_room != cur->room_head) {
                        move_room = TRUE;
                    }
                }

                if (move_room) {
                    ListNode_Unlink(cur);
                    ListNode_InsertIntoRoomList(cur, Core_RoomActorsArg(target_room));
                }
            }
        }
        cur = next_actor;
    }

    if ((gStageMenu_BootConfig != 0) && (gActor_UpdateAll_Buffer[0] != 0)) {
        Ovl01_Multiplayer_TickMatchHudFrame();
    }
}

void Actor_ClearPickupReadyFlags(void) {
    TwineActor *cur = Core_GetActiveActorListHead();

    while (cur != NULL) {
        cur->flags &= ~4U;
        cur = cur->global_next;
    }
}

void Actor_NotifyRadius(void **room_actors, s32 event_type, s32 flags, void *origin, f32 radius, s32 sender) {
    TwineRoomActorList *start_room = (TwineRoomActorList *)room_actors;
    TwineRoomActorList *cur_room = start_room;
    Vec3f *origin_pos = origin;

    if (cur_room != NULL) {
        TwineRoomPortal *portal = cur_room->room_info->portals;

        do {
            TwineActor *actor = cur_room->head;

            while (actor != NULL) {
                switch ((TwineActorType)actor->type_id) {
                case TWINE_ACTOR_TYPE_NONE:
                    break;
                case TWINE_ACTOR_TYPE_PICKUP:
                case TWINE_ACTOR_TYPE_DOOR:
                case TWINE_ACTOR_TYPE_SCRIPTED_GUARD:
                case TWINE_ACTOR_TYPE_PROJECTILE:
                default:
                    if ((radius == 0.0f) || (Vec3_DistanceApprox(origin_pos, &actor->pos) < radius)) {
                        if (((actor->type_id == TWINE_ACTOR_TYPE_GUARD) ||
                             (actor->type_id == TWINE_ACTOR_TYPE_SCRIPTED_GUARD)) &&
                            (!(actor->state_flags & (u32)event_type))) {
                            TwineGuardExt *guard_ext = actor->ext_data;
                            u32 new_flags = actor->state_flags | (u32)flags;

                            if (cur_room == start_room) {
                                new_flags |= 0x1000U;
                            } else {
                                new_flags |= 0x2000U;
                            }
                            actor->state_flags = new_flags;
                            guard_ext->alert_pos = *origin_pos;
                        } else if ((u32)(actor->type_id - 2U) < 2U) {
                            if (!(actor->state_flags & (u32)event_type)) {
                                TwinePlayerExt *player_ext = actor->ext_data;

                                actor->state_flags |= (u32)flags;
                                player_ext->alert_pos = *origin_pos;
                            }
                        } else if ((s8)sender == 0) {
                            actor->state_flags |= (u32)flags;
                        }
                    }
                    break;
                }
                actor = actor->room_next;
            }

            cur_room = NULL;
            if (portal != NULL) {
                cur_room = portal->room_actors;
                portal = portal->next;
            }
        } while (cur_room != NULL);
    }
}

void *Actor_FindNearestInRadius(void *origin, f32 max_dist, s32 type_mask) {
    TwineRoomActorList *start_room = origin;
    TwineRoomActorList *cur_room = start_room;

    if (cur_room != NULL) {
        TwineRoomPortal *portal = cur_room->room_info->portals;

        do {
            TwineActor *actor = cur_room->head;

            while (actor != NULL) {
                if (actor->type_id == TWINE_ACTOR_TYPE_PICKUP) {
                    TwinePickupExt *pickup_ext = actor->ext_data;

                    switch ((TwinePickupKind)pickup_ext->pickup_kind) {
                    case TWINE_PICKUP_KIND_AMMO:
                    case TWINE_PICKUP_KIND_ARMOR:
                    case TWINE_PICKUP_KIND_KEYCARD:
                    case TWINE_PICKUP_KIND_WEAPON:
                    case TWINE_PICKUP_KIND_GADGET:
                    case TWINE_PICKUP_KIND_OBJECTIVE_ITEM:
                    case TWINE_PICKUP_KIND_HEALTH:
                    case TWINE_PICKUP_KIND_BRIEFCASE:
                        if ((pickup_ext->collected_flag == 0U) &&
                            (actor->sub_state != 4) &&
                            ((max_dist == 0.0f) || (Vec3_DistanceApprox(origin, &actor->pos) < max_dist))) {
                            u32 new_flags = actor->state_flags | (u32)type_mask;

                            if (cur_room == actor->room_head) {
                                new_flags |= 8U;
                            }
                            actor->state_flags = new_flags;
                        }
                        break;
                    default:
                        break;
                    }
                }
                actor = actor->room_next;
            }

            if (portal != NULL) {
                cur_room = portal->room_actors;
                portal = portal->next;
            } else {
                cur_room = NULL;
            }
        } while (cur_room != NULL);
    }
    return NULL;
}

void Actor_SetTypeFlagInRoom(void **room_actors, s32 actor_type, s32 flag_bit, void *unused_ptr) {
    TwineRoomActorList *room = (TwineRoomActorList *)room_actors;
    Vec3f *origin_pos = unused_ptr;

    if (room != NULL) {
        TwineActor *actor = room->head;

        while (actor != NULL) {
            u32 new_flags = actor->state_flags | (u32)flag_bit;

            actor->state_flags = new_flags;
            if (((actor->type_id == TWINE_ACTOR_TYPE_GUARD) ||
                 (actor->type_id == TWINE_ACTOR_TYPE_SCRIPTED_GUARD)) &&
                (!(new_flags & (u32)actor_type))) {
                TwineGuardExt *guard_ext = actor->ext_data;

                guard_ext->alert_pos = *origin_pos;
            }
            if (((u32)(actor->type_id - 2U) < 2U) && (!(actor->state_flags & (u32)actor_type))) {
                TwinePlayerExt *player_ext = actor->ext_data;

                player_ext->alert_pos = *origin_pos;
            }
            actor = actor->room_next;
        }
    }
}

void Actor_BroadcastFlagToNearbyRooms(void *room, void **room_list, s32 actor_type, s32 flag_bit) {
    TwineRoomActorList *room_queue[128];
    TwineRoomActorList *start_room = (TwineRoomActorList *)room_list;
    s32 broadcast_flags = actor_type;
    u32 queue_count = 0U;
    u32 queue_start = 0U;

    gCamera_RenderSceneForViewport_Counter += 1U;
    if (start_room != NULL) {
        TwineRoomPortal *portal;
        u32 hop1_end;
        u32 idx;

        if (flag_bit == 0) {
            broadcast_flags &= 0xFFFCFFFF;
        }
        Actor_SetTypeFlagInRoom(Core_RoomActorsArg(start_room), 2, broadcast_flags | 0x1000, room);
        start_room->room_info->visit_stamp = gCamera_RenderSceneForViewport_Counter;

        if (flag_bit == 1) {
            broadcast_flags &= 0xFFFCFFFF;
        }
        portal = start_room->room_info->portals;
        while (portal != NULL) {
            TwineRoomActorList *adj_room = portal->room_actors;
            TwineRoomInfo *adj_info = adj_room->room_info;

            if (adj_info->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                adj_info->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                Actor_SetTypeFlagInRoom(Core_RoomActorsArg(adj_room), 2, broadcast_flags | 0x2000, room);
                room_queue[queue_count] = adj_room;
                queue_count += 1U;
            }
            portal = portal->next;
        }

        if (flag_bit == 2) {
            broadcast_flags &= 0xFFFCFFFF;
        }
        hop1_end = queue_count;
        for (idx = 0U; idx < hop1_end; idx += 1U) {
            TwineRoomPortal *sub_portal = room_queue[idx]->room_info->portals;

            while (sub_portal != NULL) {
                TwineRoomActorList *hop2_room = sub_portal->room_actors;
                TwineRoomInfo *hop2_info = hop2_room->room_info;

                if (hop2_info->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                    hop2_info->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                    Actor_SetTypeFlagInRoom(Core_RoomActorsArg(hop2_room), 2, broadcast_flags | 0x4000, room);
                    room_queue[queue_count] = hop2_room;
                    queue_count += 1U;
                }
                sub_portal = sub_portal->next;
            }
        }
        queue_start = hop1_end;

        if (flag_bit == 3) {
            broadcast_flags &= 0xFFFCFFFF;
        }
        for (idx = queue_start; idx < queue_count; idx += 1U) {
            TwineRoomPortal *sub_portal = room_queue[idx]->room_info->portals;

            while (sub_portal != NULL) {
                TwineRoomActorList *hop3_room = sub_portal->room_actors;
                TwineRoomInfo *hop3_info = hop3_room->room_info;

                if (hop3_info->visit_stamp != gCamera_RenderSceneForViewport_Counter) {
                    hop3_info->visit_stamp = gCamera_RenderSceneForViewport_Counter;
                    Actor_SetTypeFlagInRoom(Core_RoomActorsArg(hop3_room), 2, broadcast_flags | 0x8000, room);
                }
                sub_portal = sub_portal->next;
            }
        }
    }
}

void Actor_AdjustTintColor(void *actor, s32 dr, s32 dg, s32 db) {
    TwineActor *actor_obj = actor;
    s32 r = (s32)actor_obj->tint_r + dr;
    s32 g = (s32)actor_obj->tint_g + dg;
    s32 b = (s32)actor_obj->tint_b + db;

    if (r < 0) {
        r = 0;
    } else if (r >= 0x100) {
        r = 0xFF;
    }
    if (g < 0) {
        g = 0;
    } else if (g >= 0x100) {
        g = 0xFF;
    }
    if (b < 0) {
        b = 0;
    } else if (b >= 0x100) {
        b = 0xFF;
    }

    actor_obj->tint_r = (u8)r;
    actor_obj->tint_g = (u8)g;
    actor_obj->tint_b = (u8)b;
}

void Actor_AlertNearbyGuards(void *origin_actor, f32 radius, f32 alert_level) {
    TwineActor *src_actor = origin_actor;
    TwineActor *cur = src_actor->room_head->head;

    while (cur != NULL) {
        if ((cur->room_head == src_actor->room_head) &&
            (Vec3_DistanceApprox(&src_actor->pos, &cur->pos) < radius)) {
            if ((u32)(cur->type_id - 2U) < 2U) {
                TwinePlayerExt *player_ext = cur->ext_data;

                cur->state_flags |= 0x40000000U;
                player_ext->alert_flags = (player_ext->alert_flags & 0xFFFF0FFFU) | 0x7000U;
                player_ext->alert_pos = src_actor->pos;
                player_ext->alert_level = alert_level;
                player_ext->alert_timer = 0;
            }
            if ((cur->type_id == TWINE_ACTOR_TYPE_GUARD) && (cur->sub_state != 0x27)) {
                TwineGuardExt *guard_ext = cur->ext_data;

                cur->state_flags |= 0x40000000U;
                guard_ext->ai_flags = (guard_ext->ai_flags & 0xFFE1FFFFU) | 0xE0000U;
                guard_ext->alert_pos = src_actor->pos;
                guard_ext->alert_level = alert_level;
                guard_ext->alert_timer = 0;
            }
        }
        cur = cur->room_next;
    }
}
