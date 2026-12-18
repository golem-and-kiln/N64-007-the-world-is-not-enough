/* Modular unit player/switch_props: SwitchProp_Spawn, SwitchProp_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *SwitchProp_Spawn(f32 *pos, void *rot, void *prop_def, void *room) {
    PropActor *actor = Actor_AllocAndInsertHead(0x50, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropSpawnDesc *desc = prop_def;
    Vec3f *waypoint_pos = room;

    if (actor != NULL) {
        SwitchPropState *state = actor->extra_state;
        u16 model_id;
        s16 bank_id;

        state->flags_4C &= ~0x40U;
        switch ((PropCategoryId)desc->model_info->prop_category) {
        case PROP_CATEGORY_SWITCH_DEFAULT:
            actor->actor_type = PLAYER_ACTOR_TYPE_SWITCH_DEFAULT;
            break;
        case PROP_CATEGORY_SWITCH_CONSOLE:
            actor->actor_type = PLAYER_ACTOR_TYPE_SWITCH_CONSOLE;
            break;
        case PROP_CATEGORY_SWITCH_ALT_A:
            Player_SetGlobalSwitchRenderFlag(1U);
            actor->actor_type = PLAYER_ACTOR_TYPE_SWITCH_ALT_A;
            break;
        case PROP_CATEGORY_SWITCH_ALT_B:
            Player_SetGlobalSwitchRenderFlag(1U);
            actor->actor_type = PLAYER_ACTOR_TYPE_SWITCH_ALT_B;
            break;
        default:
            break;
        }
        state->target_flag = desc->param_2C;
        state->sfx_id = desc->param_2E;
        state->trigger_mask = (u32)Actor_GetTypeMaskBit((u8)desc->param_34);
        state->sfx_or_cond_flag = desc->param_36;
        state->cond_flag_val = desc->param_38;
        state->toggle_model_flag = desc->param_30;
        state->base_model_id = desc->model_id;
        state->blink_counter = 0U;
        state->bank_id = (u16)(*desc->bank_id_ptr);
        if (state->toggle_model_flag == 1U) {
            bank_id = (s16)state->bank_id;
            model_id = (u16)(state->base_model_id + Player_GetStageFlag(state->target_flag));
        } else {
            model_id = desc->model_id;
            bank_id = *desc->bank_id_ptr;
        }
        ModelAsset_AttachToActor(actor, (s32)model_id, (s32)bank_id);
        if (desc->param_40 == 0U) {
            state->flags_4C |= 0x80U;
        } else {
            state->flags_4C &= ~0x80U;
        }
        Player_SetStageFlag(state->target_flag, (u8)desc->param_32);
        state->waypoint_data = waypoint_pos;
        state->hold_timer = desc->duration_ticks;
        if (state->hold_timer == 0U) {
            state->hold_timer = 0x3CU;
        }
        state->active_flag_4B = 0U;
        SwitchProp_SetHitCount(state, (u8)(desc->hit_count_raw - 1U));
        state->move_speed = 1.0f;
        if (waypoint_pos != NULL) {
            actor->pos = waypoint_pos[0];
            actor->rot.x = (f32)((f64)waypoint_pos[1].x * kConstFloat_Global_4170);
            actor->rot.y = (f32)((f64)waypoint_pos[1].y * kConstFloat_Global_4170);
            actor->rot.z = (f32)((f64)waypoint_pos[1].z * kConstFloat_Global_4170);
        }
        actor->prev_pos = actor->pos;
        actor->vel = actor->rot;
        actor->sub_state = SWITCH_STATE_WAIT_PRESS;
        actor->weapon_state = 0;
        actor->flags_5C |= 0x600U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void SwitchProp_Update(void *entity) {
    PropActor *actor = entity;
    SwitchPropState *state = actor->extra_state;

    if (state->toggle_model_flag == 1U) {
        u8 flag_val = Player_GetStageFlag(state->target_flag);

        if (flag_val < 2U) {
            ModelAsset_AttachToActor(actor, (s32)(state->base_model_id + flag_val), (s32)state->bank_id);
        }
    }
    if ((actor->state_flags & 0x100000U) != 0U) {
        actor->state_flags = 0U;
    }
    if ((gOvl_Difficulty[0] == 0U) && (Player_GetPrimaryActor() != NULL) && ((state->flags_4C & 0x80U) != 0U) && ((actor->render_flags & 4U) != 0U)) {
        PropActor *primary_player = Player_GetPrimaryActor();

        if (Vec3_DistanceApprox(&actor->pos, &primary_player->pos) < 4.0f) {
            if ((state->trigger_mask & 0x08000802U) != 0U) {
                u16 blink;
                u8 tint;

                state->blink_counter += 1U;
                blink = state->blink_counter;
                tint = ((blink & 0x10U) != 0U) ? 0xFFU : 0xBFU;
                actor->color_r = tint;
                actor->color_g = tint;
                actor->color_b = tint;
            } else {
                actor->color_b = 0xFFU;
                actor->color_g = 0xFFU;
                actor->color_r = 0xFFU;
            }
        }
    }

    switch ((SwitchPropStateMode)actor->sub_state) {
    case SWITCH_STATE_WAIT_PRESS:
        if ((actor->state_flags & state->trigger_mask) != 0U) {
            if ((state->sfx_or_cond_flag == 0U) || (Player_GetStageFlag(state->sfx_or_cond_flag) == state->cond_flag_val)) {
                if (state->target_flag != 0U) {
                    Player_SetStageFlag(state->target_flag, (u8)(Player_GetStageFlag(state->target_flag) ^ 1U));
                }
                if (state->sfx_id != 0U) {
                    Player_PlaySfxAtVec3((s32)state->sfx_id, &actor->pos);
                }
                actor->sub_state = SWITCH_STATE_WAIT_RELEASE;
            }
        }
        break;
    case SWITCH_STATE_WAIT_RELEASE:
        if ((actor->state_flags & state->trigger_mask) == 0U) {
            actor->sub_state = SWITCH_STATE_ADVANCE_ON;
        }
        break;
    case SWITCH_STATE_ADVANCE_ON:
        if (state->waypoint_data != NULL) {
            Player_NotifyRoomRadius(actor->room, 0, 0x01000000, &actor->pos, actor->prop_def->radius + 1.0f, 0);
            if ((Platform_AdvanceLinearWaypoint(actor, 1U) & 0xFF) != 0) {
                state->move_speed = 1.0f;
                actor->sub_state = SWITCH_STATE_WAIT_RESET;
            }
        } else {
            actor->sub_state = SWITCH_STATE_WAIT_RESET;
        }
        break;
    case SWITCH_STATE_WAIT_RESET:
        if ((actor->state_flags & state->trigger_mask) != 0U) {
            if ((state->sfx_or_cond_flag == 0U) || (Player_GetStageFlag(state->sfx_or_cond_flag) == state->cond_flag_val)) {
                if ((actor->actor_type != PLAYER_ACTOR_TYPE_SWITCH_CONSOLE) && (actor->actor_type != PLAYER_ACTOR_TYPE_SWITCH_ALT_B)) {
                    if (state->target_flag != 0U) {
                        actor->sub_state = SWITCH_STATE_WAIT_RESET_RELEASE;
                    }
                    Player_SetStageFlag(state->target_flag, (u8)(Player_GetStageFlag(state->target_flag) ^ 1U));
                    if (state->sfx_id != 0U) {
                        Player_PlaySfxAtVec3((s32)state->sfx_id, &actor->pos);
                    }
                }
            }
        }
        break;
    case SWITCH_STATE_WAIT_RESET_RELEASE:
        if ((actor->state_flags & state->trigger_mask) == 0U) {
            actor->sub_state = SWITCH_STATE_ADVANCE_OFF;
        }
        break;
    case SWITCH_STATE_ADVANCE_OFF:
        if (state->waypoint_data != NULL) {
            Player_NotifyRoomRadius(actor->room, 0, 0x01000000, &actor->pos, actor->prop_def->radius + 1.0f, 0);
            if ((Platform_AdvanceLinearWaypoint(actor, 0xFFFFFFFFU) & 0xFF) != 0) {
                state->move_speed = 1.0f;
                actor->sub_state = SWITCH_STATE_WAIT_PRESS;
            }
        } else {
            actor->sub_state = SWITCH_STATE_WAIT_PRESS;
        }
        break;
    default:
        break;
    }
    actor->state_flags &= 1U;
}
