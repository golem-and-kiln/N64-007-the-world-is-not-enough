/* Modular unit ai/projectiles: Projectile_ResetTrackingSlots, Projectile_DetonateAllRemote, Projectile_DetonateByOwner and helpers. */

#include "game_api.h"
#include "ai/guard_ai_and_gadgets.h"

void Projectile_ResetTrackingSlots(void) {
    AiOverlayElem **slots = Ai_GetProjectileHudSlots();
    u32 idx;

    for (idx = 0U; idx < 4U; idx++) {
        slots[idx] = NULL;
    }
    gProjectile_UpdateRocket_State = -1;
}

void Projectile_DetonateAllRemote(void) {
    AiActor *cur = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead()));

    while (cur != NULL) {
        if (cur->type == AI_ACTOR_KIND_SUBTITLE) {
            cur->lifecycle_state = AI_ROCKET_EXPIRE;
        }
        cur = cur->list_next;
    }
    Music_StopAmbientStream();
}

void Projectile_DetonateByOwner(s32 owner_id) {
    AiActor *cur = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead()));

    while (cur != NULL) {
        if (cur->type == AI_ACTOR_KIND_SUBTITLE &&
            Ai_AsHudMessageData(cur->data)->style_param == owner_id) {
            cur->lifecycle_state = AI_ROCKET_EXPIRE;
            Music_StopAmbientStream();
        }
        cur = cur->list_next;
    }
}

void Projectile_UpdateRocket(void *projectile_entity) {
    AiActor *proj = Ai_AsActor(projectile_entity);
    AiHudMessageData *data = Ai_AsHudMessageData(proj->data);
    AiActor *tracked_target = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(data->style_param));

    if (tracked_target != NULL && tracked_target->type != 1) {
        data->style_param = 0;
    }
    proj->rot.y += data->fade_step;

    switch ((AiRocketState)proj->lifecycle_state) {
    case AI_ROCKET_FLYING:
        if (Ai_GetRadarTeamColor(data->player_idx, data->color_slot) == data->color_rgba) {
            AiOverlayElem *elem = data->overlay;
            if (data->world_pos.y != 65536.0f &&
                (2.0f * data->min_dist) < Vec3_DistanceXZ(&data->world_pos, &Ai_GetMainPlayerActor()->pos)) {
                AiActor *cur = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(Actor_GetListHead()));
                while (cur != NULL) {
                    if (cur->type == AI_ACTOR_KIND_SUBTITLE && Ai_AsHudMessageData(cur->data)->room_ptr == data->room_ptr) {
                        if (data->alignment_flag != 0U) {
                            MissionState_CompleteObjective((u32)data->alignment_flag);
                        }
                        if (data->priority > 0) {
                            Ai_GetMissionFlagTable()[data->priority & 0xFF] ^= 1U;
                        }
                        cur->lifecycle_state = AI_ROCKET_EXPIRE;
                    }
                    cur = cur->list_next;
                }
            } else {
                u32 *blink_colors = Ai_GetRocketHudBlinkColors();
                u32 *sfx_ids = Ai_GetRocketHudColors();
                AiOverlayElem **hud_slots = Ai_GetProjectileHudSlots();

                if (data->priority < 0) {
                    gProjectile_UpdateRocket_State = Music_PlayAmbientStream(data->priority & 0xFFFFFF, 0x64);
                }
                Ai_SetOverlayLayerMode(elem, 0U);
                if (data->color_slot == 3U) {
                    proj->lifecycle_state = AI_ROCKET_DETONATING;
                    elem->rgba_top = 0U;
                } else {
                    elem->rgba_top = blink_colors[data->color_slot] | 0xF0U;
                    proj->lifecycle_state = AI_ROCKET_ACTIVE;
                }
                proj->owner = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(data->model_entry));
                if (data->visibility_flag != 0U) {
                    *Ai_GetRocketStatusPalette() = (s16)data->player_idx;
                    if (hud_slots[data->color_slot] == NULL) {
                        hud_slots[data->color_slot] = Ai_AsOverlay(OverlayElement_CreateFromDesc(Ai_GetRocketHudDesc()));
                    }
                    if (hud_slots[data->color_slot] != NULL) {
                        AiOverlayElem *slot_elem = hud_slots[data->color_slot];
                        slot_elem->scale_y = 0x1CU;
                        slot_elem->pos_y = (s16)(elem->pos_y - 5);
                        slot_elem->rgba_top = 0x88U;
                        Ai_SetOverlayLayerMode(slot_elem, 0x10U);
                    }
                }
                if (data->alignment_flag != 0U) {
                    MissionState_CompleteObjective((u32)data->alignment_flag);
                }
                if (data->priority >= 0 && sfx_ids[data->color_slot] != 0U) {
                    Sfx_PlayUiSound((s32)sfx_ids[data->color_slot]);
                }
            }
        }
        break;

    case AI_ROCKET_DETONATING: {
        u32 *blink_colors = Ai_GetRocketHudBlinkColors();
        if ((proj->action_mode & 2) != 0 && data->block_input_flag != 0U) {
            data->overlay->rgba_top = blink_colors[data->color_slot] | 0x10U;
        } else {
            data->overlay->rgba_top = blink_colors[data->color_slot] | 0xF0U;
        }
        proj->action_mode += 1;
        if (proj->action_mode == 0xE) {
            proj->lifecycle_state = AI_ROCKET_ACTIVE;
        }
        break;
    }

    case AI_ROCKET_ACTIVE: {
        AiActor *owner = proj->owner;
        if (owner != NULL && owner->room != proj->room) {
            ListNode_Unlink(proj);
            ListNode_InsertIntoRoomList(proj, Ai_RoomAsActorSlotPtr(owner->room));
        }
        data->duration_ticks -= 1;
        if (data->duration_ticks < 0) {
            AiOverlayElem *elem = data->overlay;
            if (elem != NULL) {
                elem->rgba_top += 0xF7FFF7F0U;
                if ((elem->rgba_top & 0xFFU) == 0U) {
                    if (data->priority > 0) {
                        Ai_GetMissionFlagTable()[data->priority & 0xFF] ^= 1U;
                    }
                    proj->lifecycle_state = AI_ROCKET_EXPIRE;
                }
            }
        }
        {
            AiOverlayElem *slot_elem = Ai_GetProjectileHudSlots()[data->color_slot];
            if (slot_elem != NULL && data->overlay != NULL) {
                slot_elem->rgba_top = (data->overlay->rgba_top & 0xFEU) >> 1U;
            }
        }
        break;
    }

    case AI_ROCKET_EXPIRE: {
        AiOverlayElem **hud_slots = Ai_GetProjectileHudSlots();
        TwineListNode_UnlinkAndNotify(data->overlay);
        data->overlay = NULL;
        if ((data->render_flags & 1U) != 0U) {
            Ai_IncrementRadarCounter(data->player_idx, (s32)data->color_slot);
        }
        if (data->color_slot != 0U &&
            Ai_GetRadarTeamColor(data->player_idx, data->color_slot) == Ai_GetHudTeamColor(data->player_idx, data->color_slot)) {
            if (hud_slots[data->color_slot] != NULL) {
                TwineListNode_UnlinkAndNotify(hud_slots[data->color_slot]);
                hud_slots[data->color_slot] = NULL;
            }
        }
        proj->flags |= 1U;
        break;
    }

    default:
        break;
    }

    if ((proj->flags & 1U) == 0U && data->style_param != 0) {
        AiActor *target = Ai_AsActor((OpaquePtr)(uintptr_t)(u32)(data->style_param));
        target->flags |= 0x10000000U;
    }
}
