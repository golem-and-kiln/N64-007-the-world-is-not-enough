/* Modular unit math/hud: Hud_AllocFloatingIndicator, Hud_AddEnemyRadarBlip. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void *Hud_AllocFloatingIndicator(s16 icon_id, f32 scale, f32 duration) {
    TwineLoopSoundState *ind = (OpaquePtr)(uintptr_t)(u32)(Memory_AllocTagged(0x1C, 0x32));

    if (ind != NULL) {
        ind->max_volume = 0xFFU;
        ind->require_indoors_flag = 1U;
        ind->active_state = TWINE_LOOP_SFX_IDLE;
        ind->sfx_id = (u16)icon_id;
        ind->stop_flag_idx = 0U;
        ind->stop_flag_val = 0U;
        ind->inner_radius = scale;
        ind->outer_radius = duration;
        ind->voice_handle = -1;
        ind->current_volume = 1000.0f;
        ind->prev_distance = 1000.0f;
    }
    return ind;
}

void *Hud_AddEnemyRadarBlip(s32 slot_flags, void *actor) {
    TwineRadarBlipDesc *desc = actor;
    TwineUtilActor *blip_actor = Actor_AllocAndInsertHead(0x1C, slot_flags, 0);

    if (blip_actor != NULL) {
        TwineLoopSoundState *state = blip_actor->ext_data;
        f32 inner_r;

        if (desc->blip_kind == 1) {
            blip_actor->type_id = TWINE_UTIL_ACTOR_RADAR_F;
        } else if (desc->blip_kind == 2) {
            blip_actor->type_id = TWINE_UTIL_ACTOR_RADAR_57;
        } else if (desc->blip_kind == 0) {
            blip_actor->type_id = TWINE_UTIL_ACTOR_RADAR_E;
        }
        state->active_state = TWINE_LOOP_SFX_IDLE;
        state->sfx_id = desc->sfx_id;
        state->stop_flag_idx = (u8)desc->stop_flag_idx;
        state->stop_flag_val = (u8)desc->stop_flag_val;
        state->inner_radius = (f32)desc->inner_radius;
        state->outer_radius = (f32)desc->outer_radius;
        state->voice_handle = -1;
        state->max_volume = (u8)desc->max_volume;
        state->require_indoors_flag = (desc->indoors_flag != 0U) ? 0U : 1U;
        state->current_volume = 1000.0f;
        state->prev_distance = 1000.0f;
        if (state->max_volume == 0U) {
            state->max_volume = 0xFFU;
        }

        inner_r = state->inner_radius;
        if (inner_r == state->outer_radius) {
            f32 nudged = (f32)((f64)inner_r + 0.001);

            state->outer_radius = nudged;
            if (nudged == 0.0f) {
                state->outer_radius = 10.0f;
            }
        }
    }
    return blip_actor;
}
