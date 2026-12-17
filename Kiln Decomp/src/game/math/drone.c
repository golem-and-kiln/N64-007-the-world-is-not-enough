/* Modular unit math/drone: Drone_Spawn, Drone_Update. */

#include "game_api.h"
#include "math/math_and_gfx_util.h"

void *Drone_Spawn(void *pos, void *rot, void *vel, void *room, s32 model_id) {
    Vec3f *pos_v = pos;
    Vec3f *rot_v = rot;
    TwineDroneTemplate *tpl = vel;
    TwineSplineHead *spline = room;
    TwineUtilActor *drone = Actor_AllocAndInsertHead(0x4C, 0, 0);

    if (drone != NULL) {
        TwineDroneExt *ext = drone->ext_data;
        u32 idx;

        ext->trigger_flag_a = (u8)tpl->trigger_flag_a;
        ext->trigger_val_a = (u8)tpl->trigger_val_a;
        ext->trigger_flag_b = (u8)tpl->trigger_flag_b;
        ext->trigger_val_b = (u8)tpl->trigger_val_b;
        ext->active_seg_trigger = (u8)tpl->active_seg_trigger;
        ext->active_flag_b = (u8)tpl->active_flag_b;
        ext->spline_path = room;
        ext->wait_bit_idx = (u8)tpl->wait_bit_idx;
        ext->start_flag_idx = (u8)tpl->start_flag_idx;

        if (spline != NULL) {
            ext->spline_total_segs = (s16)model_id;
            ext->spline_cur_seg = 0;
            ext->spline_t = 0.0f;
            ext->spline_speed = 0.01f;
            Path_EvaluateSplinePoint(&ext->spline_path, 1, 3.0f);
            drone->prev_pos = spline->start_pos;
            drone->pos = spline->start_pos;
            drone->prev_rot = spline->start_rot;
        } else {
            drone->prev_pos = *pos_v;
            drone->pos = *pos_v;
            drone->prev_rot = *rot_v;
        }

        drone->rot = drone->prev_rot;
        drone->type_id = TWINE_UTIL_ACTOR_DRONE;
        drone->state = TWINE_DRONE_STATE_WAIT_TRIGGER;
        drone->timer = 0;

        ModelAsset_AttachToActor(drone, tpl->model_id, (s32)*tpl->bank_id_ptr);
        drone->model_flags |= 0x600U;
        drone->state_flags |= 0x20000U;

        for (idx = 0U; idx < TWINE_NUM_DRONE_ROTORS; idx++) {
            TwineUtilActor *rotor = Actor_AllocAndInsertHead(0, 0, 0);

            ext->rotor_actors[idx] = rotor;
            if (rotor != NULL) {
                rotor->owner = drone;
                rotor->type_id = TWINE_UTIL_ACTOR_ROTOR;
                rotor->model_flags |= 0x600U;
                ModelAsset_AttachToActor(rotor, 3, (s32)*tpl->bank_id_ptr);
            }
        }

        Turret_UpdateTracking(drone);
        ext->sound.sfx_id = 0x1EFU;
        ext->sound.max_volume = 0xFFU;
        ext->sound.active_state = TWINE_LOOP_SFX_IDLE;
        ext->sound.stop_flag_idx = 0U;
        ext->sound.stop_flag_val = 0U;
        ext->sound.require_indoors_flag = 1U;
        ext->sound.inner_radius = (f32)gDrone_Spawn_State_1;
        ext->sound.voice_handle = -1;
        ext->sound.current_volume = 1000.0f;
        ext->sound.prev_distance = 1000.0f;
        ext->sound.outer_radius = (f32)gDrone_Spawn_State_2;
    }
    return drone;
}

void Drone_Update(void *drone_entity) {
    TwineUtilActor *drone = drone_entity;
    TwineDroneExt *ext = drone->ext_data;
    u8 *mission_flags = MathUtil_GetMissionFlags();

    switch ((TwineDroneState)drone->state) {
    case TWINE_DRONE_STATE_WAIT_TRIGGER:
        if (ext->trigger_flag_a != 0U) {
            if ((mission_flags[ext->trigger_flag_a] == ext->trigger_val_a) &&
                (ext->trigger_flag_b != 0U) &&
                (mission_flags[ext->trigger_flag_b] == ext->trigger_val_b)) {
                drone->state = TWINE_DRONE_STATE_WAIT_FLAG;
                WorldRoom_AssignActorToRoom(MathUtil_GetDefaultRoomList(), drone, 1U);
            }
            return;
        }
        WorldRoom_AssignActorToRoom(MathUtil_GetDefaultRoomList(), drone, 1U);
        if (ext->spline_path == NULL) {
            Turret_UpdateTracking(drone);
            drone->state = TWINE_DRONE_STATE_DONE;
            return;
        }
        drone->state = TWINE_DRONE_STATE_WAIT_FLAG;
        break;

    case TWINE_DRONE_STATE_WAIT_FLAG:
        if (ext->wait_bit_idx != 0U) {
            if ((drone->flags & (u32)Actor_GetTypeMaskBit(ext->wait_bit_idx)) == 0U) {
                drone->timer = 0;
                return;
            }
            drone->timer++;
            if ((f32)drone->timer > 150.0f) {
                drone->state = TWINE_DRONE_STATE_FLY_PATH;
            }
        } else {
            drone->state = TWINE_DRONE_STATE_FLY_PATH;
        }
        break;

    case TWINE_DRONE_STATE_FLY_PATH:
        if (ext->start_flag_idx != 0U) {
            mission_flags[ext->start_flag_idx] = 1U;
        }
        ext->spline_t += 0.033333335f;
        Sfx_UpdateLooping3DSound(drone, &ext->sound);
        Path_AdvanceEntityAlongSpline(drone, &ext->spline_path);
        if (ext->spline_cur_seg == (s16)ext->active_seg_trigger) {
            if (ext->active_flag_b != 0U) {
                mission_flags[ext->active_flag_b] = 1U;
            }
        }
        if (ext->spline_cur_seg == (ext->spline_total_segs - 4)) {
            Sfx_StopLoopingChannel(&ext->sound);
            drone->state = TWINE_DRONE_STATE_DONE;
        }
        Actor_NotifyRadius(drone->room_head, 0, 0x01200000, &drone->pos, 0.0f, 0);
        drone->state_flags |= 1U;
        Turret_UpdateTracking(drone);
        break;

    case TWINE_DRONE_STATE_DONE:
    default:
        break;
    }
}
