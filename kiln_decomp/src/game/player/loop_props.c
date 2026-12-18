/* Modular unit player/loop_props: LoopProp_Spawn, LoopProp_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *LoopProp_Spawn(void *pos, void *rot, s16 variant_id) {
    PropSpawnDesc *desc = pos;
    PropActor *actor = Actor_AllocAndInsertHead(0x34, 0, 0);

    if (actor != NULL) {
        LoopPropState *state = actor->extra_state;
        LoopPropPathEntry *path_entry;

        state->trigger_flag = (u8)desc->param_2C;
        state->trigger_actor_type = (u8)desc->param_38;
        if (desc->duration_ticks == 0U) {
            desc->duration_ticks = 0xF0U;
        }
        state->spline_points = rot;
        state->point_count = variant_id;
        state->current_point = 0;
        state->spline_t = 0.0f;
        state->spline_step_a = 0.01f;
        state->spline_speed = 1.0f / (f32)desc->duration_ticks;
        state->loop_enabled = (u8)desc->param_2E;
        state->pad_18 = 0U;
        state->remove_on_end = (u8)desc->param_32;
        state->sfx_volume = 0xFFU;
        state->loop_mode_a = 0U;
        state->loop_mode_b = 0U;
        state->active_flag = 1U;
        state->sfx_id = desc->param_30;
        state->volume = Player_GetLoopMinRange((s32)desc->param_30);
        state->sfx_handle = -1;
        state->min_range = 1000.0f;
        state->max_range = 1000.0f;
        state->pitch = Player_GetLoopMaxRange((s32)desc->param_30);
        Path_EvaluateSplinePoint(&state->spline_points, 0, 0.0f);
        actor->actor_type = PLAYER_ACTOR_TYPE_LOOP_PROP;
        actor->sub_state = LOOP_PROP_STATE_WAIT;
        actor->weapon_state = 0;
        ModelAsset_AttachToActor(actor, (s32)desc->model_id, (s32)(*desc->bank_id_ptr));
        path_entry = state->spline_points;
        actor->prev_pos = path_entry->pos;
        actor->pos = actor->prev_pos;
        actor->vel = path_entry->rot;
        actor->rot = actor->vel;
        actor->flags_5C |= 0x600U;
        actor->render_flags |= 0x20000U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 0U);
    }
    return actor;
}

void LoopProp_Update(void *entity) {
    PropActor *actor = entity;
    LoopPropState *state = actor->extra_state;
    u8 flag_idx;
    u8 active_flag_val;

    switch ((LoopPropStateMode)actor->sub_state) {
    case LOOP_PROP_STATE_WAIT:
        flag_idx = state->trigger_flag;
        if (flag_idx != 0U) {
            active_flag_val = Player_GetStageFlag(flag_idx);
        } else {
            if ((actor->state_flags & (u32)Actor_GetTypeMaskBit(state->trigger_actor_type)) != 0U) {
                actor->sub_state = LOOP_PROP_STATE_RUNNING;
            }
            active_flag_val = state->loop_enabled;
        }
        if (active_flag_val == 1U) {
            actor->sub_state = LOOP_PROP_STATE_RUNNING;
        }
        break;
    case LOOP_PROP_STATE_RUNNING:
        if (state->sfx_id != 0U) {
            Sfx_UpdateLooping3DSound(actor, state);
        }
        state->spline_t += state->spline_speed;
        Path_AdvanceEntityAlongSpline(actor, &state->spline_points);
        Player_NotifyRoomRadius(actor->room, 0, 0x01000000, &actor->pos, actor->prop_def->radius + 1.0f, (s32)actor->sub_state);
        if (state->current_point == (state->point_count - 4)) {
            if (state->loop_enabled == (u8)actor->sub_state) {
                state->current_point = 0;
            } else {
                actor->sub_state = LOOP_PROP_STATE_FINISHED;
            }
        }
        actor->render_flags |= 1U;
        break;
    case LOOP_PROP_STATE_FINISHED:
        if (state->remove_on_end != 0U) {
            if (state->sfx_id != 0U) {
                Sfx_StopLoopingChannel(state);
            }
            actor->state_flags |= 1U;
        }
        break;
    default:
        break;
    }
}
