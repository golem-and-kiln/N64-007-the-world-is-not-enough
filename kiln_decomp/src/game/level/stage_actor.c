/* Modular unit level/stage_actor: StageActor_NoOp, StageActor_RandomizeFadeColor, StageActor_GetStateCodeOrDefault and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

void StageActor_NoOp(void) {
}

void StageActor_RandomizeFadeColor(void *color_out_ptr, s32 palette_id) {
    u8 *color_out = StageActors_ToHudTextPtr(color_out_ptr);
    s32 i;
    s32 len = palette_id & 0xFFFF;
    u32 rnd;
    u32 mod_val;

    color_out[0] = 0x30U;
    color_out[1] = 0x30U;
    color_out[2] = 0x30U;
    i = (s32)(TwineRandom_Next() & 1U);
    while (i < (len - 3)) {
        rnd = TwineRandom_Next();
        mod_val = rnd - ((u32)(StageActors_MulU32High(rnd, 0x80808081U) >> 7) * 0xFFU);
        color_out[i + 1] = 0x30U;
        color_out[i + 2] = 0x30U;
        color_out[i] = (mod_val >= 0x80U) ? 0x37U : 0x32U;
        i += 3;
    }
    color_out[len - 1] = 0U;
}

u32 StageActor_GetStateCodeOrDefault(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    if (actor == NULL) {
        return 0xFFFFFFFFU;
    }
    return (u32)(s32)actor->state_code;
}

void StageActor_SetPrimaryOverlayAlpha(void *actor_ptr, s32 alpha) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;
    TitleMenuActorStateData *state;
    StageMenuOverlayNode *overlay;

    if ((actor != NULL) && (actor->ext_data != NULL)) {
        state = (TitleMenuActorStateData *)actor->ext_data;
        overlay = state->sparkle_overlays[0];
        if (overlay != NULL) {
            StageMenuOverlay_SetAlphaByte(overlay, (u8)alpha);
        }
    }
}

void *StageActor_SpawnTriggerZone(s32 spawn_flag, void *room, void *bounds_pos_ptr, void *trigger_def_ptr) {
    TriggerZonePropDef *prop_def = (TriggerZonePropDef *)bounds_pos_ptr;
    TriggerZoneTemplate *tmpl = (TriggerZoneTemplate *)trigger_def_ptr;
    StageActorObject *actor;
    TriggerZoneData *zone;

    actor = (StageActorObject *)Actor_AllocAndInsertHead(8, spawn_flag, (s32)(uintptr_t)room);
    if (actor != NULL) {
        zone = (TriggerZoneData *)actor->ext_data;
        actor->actor_type = (u16)STAGE_ACTOR_TYPE_TRIGGER_ZONE;
        if (prop_def != NULL) {
            actor->prop_def = prop_def;
            actor->move_flags = prop_def->sub_flags;
            actor->radius = prop_def->radius;
        }
        actor->duration_ticks = 0;
        actor->state_code = 0;
        actor->flags_5C |= 0x600U;
        zone->sweep_timer = 0x28U;
        zone->active_flag_idx = (u8)tmpl->active_flag_idx;
        zone->gate_expected_val = (u8)tmpl->gate_expected_val;
        zone->gate_flag_idx = (u8)tmpl->gate_flag_idx;
        zone->triggered_flag_idx = (u8)tmpl->triggered_flag_idx;
        zone->proximity_timer = 0U;
        WorldRoom_AssignActorToRoom(StageActors_GetDefaultWorldRoomList(), actor, 1);
    }
    return actor;
}

void StageActor_CheckPlayerProximityTrigger(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;
    StageActorObject *player = StageActors_GetPrimaryPlayerActor();
    TriggerZoneData *zone = (TriggerZoneData *)actor->ext_data;
    Vec3f probe_pos;
    Vec3f light_dir;

    if ((actor->state_flags & 0x3000U) != 0U) {
        actor->state_flags &= ~0x3000U;
        if (Vec3_DistanceApprox(&actor->pos, &player->pos) < 10.0f) {
            probe_pos.x = actor->pos.x;
            probe_pos.y = actor->pos.y - 1.0f;
            probe_pos.z = actor->pos.z;
            if (Math_Fabsf((f32)Angle_Diff12Bit(
                    (s32)(Math_Atan2Fast(actor->pos.x - player->pos.x, actor->pos.z - player->pos.z) * 651.8986f),
                    (s32)actor->rot.y)) < 500.0f) {
                if ((Light_CollectAffectingLights(
                        &probe_pos, &player->pos, actor->room_or_visual, &light_dir,
                        NULL, 0, 0, 1, 0) & 0xFF) != 0) {
                    if ((f64)zone->proximity_timer < 1.0) {
                        if (actor->actor_type == (u16)STAGE_ACTOR_TYPE_TRIGGER_ZONE) {
                            zone->proximity_timer++;
                        }
                    } else {
                        if (actor->duration_ticks == 0) {
                            Sfx_PlayAtPosById(0x10E, StageActors_ToU16PosPtr(&actor->pos));
                        }
                        actor->duration_ticks = 1;
                    }
                    return;
                }
            }
        }
    }
    zone->proximity_timer = 0U;
}

void StageActor_UpdateTriggerZone(void *actor_ptr) {
    StageActorObject *actor = (StageActorObject *)actor_ptr;
    TriggerZoneData *zone = (TriggerZoneData *)actor->ext_data;
    u8 *trigger_flags = StageActors_GetTriggerFlagArray();
    s32 step_ok;

    if ((actor->state_flags & 2U) != 0U) {
        actor->state_flags &= ~2U;
        Vfx_SpawnExplosion(actor, &actor->pos.x, 0.1f, 1);
        Actor_BroadcastFlagToNearbyRooms(&actor->pos, StageActors_ToVoidRoomListPtr(actor->room_or_visual), 0x10000, 2);
        actor->state_flags |= 1U;
        if (zone->gate_flag_idx != 0U) {
            if ((zone->gate_expected_val == trigger_flags[zone->gate_flag_idx]) &&
                (zone->triggered_flag_idx != 0U)) {
                trigger_flags[zone->triggered_flag_idx] = 1U;
            }
        }
    }

    if ((zone->gate_flag_idx == 0U) || (zone->gate_expected_val == trigger_flags[zone->gate_flag_idx])) {
        switch ((TriggerZoneState)actor->state_code) {
        case TRIGGER_ZONE_SWEEP_CW:
        case TRIGGER_ZONE_HOLD_CW:
            if (zone->proximity_timer == 0U) {
                if (actor->state_code == (s16)TRIGGER_ZONE_SWEEP_CW) {
                    actor->rot.y += 9.0f;
                }
                zone->sweep_timer--;
            }
            if (zone->sweep_timer == 0U) {
                actor->state_code++;
                if (actor->state_code != (s16)TRIGGER_ZONE_HOLD_CW) {
                    zone->sweep_timer = 0x50U;
                } else {
                    zone->sweep_timer = 0x0AU;
                    Sfx_PlayAtPosById(0x10F, StageActors_ToU16PosPtr(&actor->pos));
                }
            }
            StageActor_CheckPlayerProximityTrigger(actor);
            break;
        case TRIGGER_ZONE_SWEEP_CCW:
        case TRIGGER_ZONE_HOLD_CCW:
            if (zone->proximity_timer == 0U) {
                if (actor->state_code == (s16)TRIGGER_ZONE_SWEEP_CCW) {
                    actor->rot.y -= 9.0f;
                }
                zone->sweep_timer--;
            }
            if (zone->sweep_timer == 0U) {
                zone->sweep_timer = 0U;
                actor->state_code = (s16)(((u16)actor->state_code + 1U) & 3U);
                if (actor->state_code == (s16)TRIGGER_ZONE_HOLD_CCW) {
                    zone->sweep_timer = 0x0AU;
                    Sfx_PlayAtPosById(0x10F, StageActors_ToU16PosPtr(&actor->pos));
                } else {
                    zone->sweep_timer = 0x50U;
                }
            }
            StageActor_CheckPlayerProximityTrigger(actor);
            break;
        default:
            break;
        }

        step_ok = 0;
        if (actor->duration_ticks > 0) {
            if (actor->actor_type == (u16)STAGE_ACTOR_TYPE_TRIGGER_ZONE) {
                actor->duration_ticks++;
                if (actor->duration_ticks >= 0x385) {
                    actor->duration_ticks = 0;
                }
            }
            if (zone->active_flag_idx != 0U) {
                trigger_flags[zone->active_flag_idx] = 1U;
            }
            step_ok = 1;
        }
        if ((step_ok == 0) && (zone->active_flag_idx != 0U)) {
            trigger_flags[zone->active_flag_idx] = 0U;
        }
        return;
    }

    if (zone->active_flag_idx != 0U) {
        trigger_flags[zone->active_flag_idx] = 0U;
    }
}
