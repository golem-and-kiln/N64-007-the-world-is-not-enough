/* Modular unit level/moving_platforms: Platform_SnapToWaypoint, Platform_SetupSegmentMotion, Platform_SpawnMoverActor and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

static void Platform_DoorSwitchUpdate(
    WorldActor * mover_actor,
    PlatformState * mover,
    s32 is_variant_b,
    u8 elevator_mode
);
static void Platform_QueueLockedMessage(WorldActor * mover_actor, PlatformState * mover);
static void Platform_TimedTriggerUpdate(WorldActor * mover_actor, PlatformState * mover);

void Platform_SnapToWaypoint(s32 waypoint_index, void * actor) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;
    PlatformWaypoint * wp = &mover->waypoints[waypoint_index];

    mover_actor->pos = wp->pos;
    mover_actor->rot = wp->rot;
}

void Platform_SetupSegmentMotion(void * waypoint, f32 duration, void * actor) {
    PlatformWaypoint * wp = waypoint;
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;
    f32 inv_scale = 0.0027777778f;
    Vec3f target_rot;

    if (duration == 0.0f) {
        duration = 240.0f;
    }

    target_rot.x = wp->rot.x * inv_scale;
    target_rot.y = wp->rot.y * inv_scale;
    target_rot.z = wp->rot.z * inv_scale;

    mover->step_vel.x = (wp->pos.x - mover_actor->pos.x) / duration;
    mover->step_vel.y = (wp->pos.y - mover_actor->pos.y) / duration;
    mover->step_vel.z = (wp->pos.z - mover_actor->pos.z) / duration;

    mover->step_rot_vel.x = (f32)Angle_Diff12Bit((s32)mover_actor->rot.x, (s32)target_rot.x) / duration;
    mover->step_rot_vel.y = (f32)Angle_Diff12Bit((s32)mover_actor->rot.y, (s32)target_rot.y) / duration;
    mover->step_rot_vel.z = (f32)Angle_Diff12Bit((s32)mover_actor->rot.z, (s32)target_rot.z) / duration;
    mover->duration = duration;
    mover->phase = duration;
}

void * Platform_SpawnMoverActor(
    s32 room_id,
    s32 spawn_flag,
    void * parent,
    void * prop_def,
    void * waypoints,
    s32 waypoint_count,
    u16 mover_flags
) {
    WorldActor * actor = Actor_AllocAndInsertHead(0x50, 0, 0);
    MoverPropDef * def = prop_def;
    PlatformWaypoint * wp = waypoints;
    PlatformState * mover;
    s16 text_id;

    (void)spawn_flag;
    (void)parent;

    if (actor == NULL) {
        return NULL;
    }

    mover = actor->extra_state;
    ModelAsset_AttachToActor(actor, (s32)def->model_id, (s32)def->bank_desc->bank_id);
    mover->fade_flags_4F &= (u8)(~0x40U);
    if ((def->flags_3C & 0x200000U) != 0U) {
        mover->fade_flags_4F |= 0x40U;
    }
    mover->saved_byte_7E = actor->byte_7E;
    actor->actor_type = 0xB;
    mover->trigger_start = def->trigger_start;
    mover->trigger_activated = (u16)def->trigger_activated;
    mover->trigger_done = def->trigger_done;
    mover->open_sfx_or_trigger = def->open_sfx_or_trigger;
    mover->wait_ticks_or_trigger = def->wait_ticks_or_trigger;
    mover->close_sfx_id = def->close_sfx_id;
    mover->interact_mask = def->interact_mask;
    mover->lock_trigger_id = def->lock_trigger_id;
    actor->sub_state = 0;
    mover->phase = 0.0f;
    mover->waypoints = wp;
    mover->move_duration = mover_flags;
    mover->current_waypoint = 0;
    mover->max_waypoint_index = (s8)(waypoint_count - 1);
    mover->behavior_mode = (u8)room_id;
    mover->step_rot_vel.z = 0.0f;
    mover->step_rot_vel.y = 0.0f;
    mover->step_rot_vel.x = 0.0f;
    mover->step_vel.z = 0.0f;
    mover->step_vel.y = 0.0f;
    mover->step_vel.x = 0.0f;

    if (wp != NULL) {
        actor->pos = wp->pos;
        actor->rot.x = wp->rot.x * 0.0027777778f;
        actor->rot.y = wp->rot.y * 0.0027777778f;
        actor->rot.z = wp->rot.z * 0.0027777778f;
    }

    actor->prev_pos = actor->pos;
    actor->vel = actor->rot;
    mover->reverse_flag = 0;
    mover->hud_or_sfx_handle = NULL;
    actor->state_flags |= 0x600U;
    actor->flags_58 |= 0x20000U;

    switch ((MoverPropSubTypeOffset)def->model_desc->mover_subtype) {
        case MOVER_SUBTYPE_GATE_A:
        case MOVER_SUBTYPE_GATE_B:
            text_id = 0x196;
            break;
        case MOVER_SUBTYPE_HATCH_A:
        case MOVER_SUBTYPE_HATCH_B:
            text_id = 0x197;
            break;
        case MOVER_SUBTYPE_DOOR_A:
        case MOVER_SUBTYPE_DOOR_B:
        case MOVER_SUBTYPE_DOOR_C:
        case MOVER_SUBTYPE_DOOR_D:
            text_id = 0x164;
            break;
        case MOVER_SUBTYPE_ELEVATOR_A:
        case MOVER_SUBTYPE_ELEVATOR_B:
            text_id = 0x198;
            break;
        case MOVER_SUBTYPE_AIRLOCK_A:
        case MOVER_SUBTYPE_AIRLOCK_B:
        case MOVER_SUBTYPE_AIRLOCK_C:
        case MOVER_SUBTYPE_AIRLOCK_D:
            text_id = 0x1AC;
            break;
        default:
            text_id = -1;
            break;
    }

    mover->text_id = text_id;
    WorldRoom_AssignActorToRoom(Level_GetDefaultWorldRoom()->actors_head, actor, 0U);
    return actor;
}

void Platform_StepLinearMotion(void * actor) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;

    mover_actor->pos.x += mover->step_vel.x;
    mover_actor->pos.y += mover->step_vel.y;
    mover_actor->pos.z += mover->step_vel.z;
    mover_actor->rot.x += mover->step_rot_vel.x;
    mover_actor->rot.y += mover->step_rot_vel.y;
    mover_actor->rot.z += mover->step_rot_vel.z;
}

void Platform_StepSineMotion(void * actor) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;
    f32 weight = Math_CosRadians((mover->phase / mover->duration) * 3.14159274f);

    mover_actor->pos.x += weight * mover->step_vel.x;
    mover_actor->pos.y += weight * mover->step_vel.y;
    mover_actor->pos.z += weight * mover->step_vel.z;
    mover_actor->rot.x += weight * mover->step_rot_vel.x;
    mover_actor->rot.y += weight * mover->step_rot_vel.y;
    mover_actor->rot.z += weight * mover->step_rot_vel.z;
}

s32 Platform_AdvanceLinearWaypoint(void * actor, u32 reverse_flag) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;
    PlatformWaypoint * wp = mover->waypoints;
    s32 dir = (s32)reverse_flag;
    s32 wrapped = 0;

    if (wp != NULL) {
        mover->phase -= 1.0f;
        if (mover->phase <= 0.0f) {
            mover->current_waypoint = (s8)((s32)mover->current_waypoint + dir);
            if ((dir < 0) && (mover->current_waypoint < 0)) {
                mover->current_waypoint = 0;
                wrapped = 1;
            }
            if ((dir > 0) && (mover->max_waypoint_index < mover->current_waypoint)) {
                mover->current_waypoint = mover->max_waypoint_index;
                wrapped = 1;
            }
            Platform_SetupSegmentMotion(&wp[mover->current_waypoint], (f32)mover->move_duration, mover_actor);
        }
        Platform_StepLinearMotion(mover_actor);
    }

    return wrapped;
}

s32 Platform_AdvanceSmoothWaypoint(void * actor, s32 step_dir, s32 duration, s32 reverse_flag) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;
    s32 wrapped = 0;

    mover->phase -= 1.0f;
    if (duration == 0) {
        duration = 0xF0;
    }

    if (mover->phase <= 0.0f) {
        PlatformWaypoint * wp = mover->waypoints;
        if (wp != NULL) {
            mover->current_waypoint = (s8)((s32)mover->current_waypoint + step_dir);
            if ((step_dir < 0) && (mover->current_waypoint < 0)) {
                mover->current_waypoint = 0;
                wrapped = 1;
            }
            if ((step_dir > 0) && (mover->max_waypoint_index < mover->current_waypoint)) {
                mover->current_waypoint = mover->max_waypoint_index;
                wrapped = 1;
            }
            Platform_SetupSegmentMotion(&wp[mover->current_waypoint], 1.0f, mover_actor);
            if (reverse_flag != 0) {
                mover->step_vel.x = -mover->step_vel.x;
                mover->step_vel.y = -mover->step_vel.y;
                mover->step_vel.z = -mover->step_vel.z;
                mover->step_rot_vel.x = -mover->step_rot_vel.x;
                mover->step_rot_vel.y = -mover->step_rot_vel.y;
                mover->step_rot_vel.z = -mover->step_rot_vel.z;
            }
            {
                f32 fdur = (f32)duration;
                f32 scale = 1.57079637f / fdur;
                mover->phase = fdur;
                mover->duration = fdur;
                mover->step_vel.x *= scale;
                mover->step_vel.y *= scale;
                mover->step_vel.z *= scale;
                mover->step_rot_vel.x *= scale;
                mover->step_rot_vel.y *= scale;
                mover->step_rot_vel.z *= scale;
            }
        }
    }

    Platform_StepSineMotion(mover_actor);
    return wrapped;
}

static void Platform_QueueLockedMessage(WorldActor * mover_actor, PlatformState * mover) {
    u8 * msg_text = Text_GetStringPtr((s32)(u16)mover->text_id, NULL);
    void * sfx_pos = &mover_actor->pos;
    Hud_QueueTextMessage(0, Level_GetCameraSlots()[0], msg_text, -1, -1, 1, 0, 0, 5, 0, 0x3C);
    Sfx_PlayAtPosById(9, sfx_pos);
}

static void Platform_DoorSwitchUpdate(
    WorldActor * mover_actor,
    PlatformState * mover,
    s32 is_variant_b,
    u8 elevator_mode
) {
    switch ((MoverDoorState)mover_actor->sub_state) {
        case MOVER_DOOR_STATE_IDLE_CLOSED: {
            u32 mask;

            if (mover->open_sfx_or_trigger != 0U) {
                Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 0U;
            }
            if (mover->trigger_activated != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_activated] = 1U;
            }
            if ((mover->trigger_start != 0U) && (Level_GetLevelTriggerFlags()[mover->trigger_start] == 1U)) {
                if (mover->trigger_activated != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_activated] = 0U;
                }
                if (mover->trigger_start != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_start] = 1U;
                }
                if (mover->open_sfx_or_trigger != 0U) {
                    Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 2U;
                }
                mover_actor->sub_state = MOVER_DOOR_STATE_OPENING_A;
                mover->phase = 0.0f;
                break;
            }

            mask = (u32)Actor_GetTypeMaskBit((u8)mover->interact_mask);
            if (((mover_actor->state_flags & mask) == 0U) ||
                ((is_variant_b != 0) && ((mover_actor->state_flags & 0x200000U) != 0U))) {
                mover_actor->sub_state = MOVER_DOOR_STATE_CHECK_LOCK;
            }
            break;
        }
        case MOVER_DOOR_STATE_CHECK_LOCK: {
            u32 mask;
            s32 triggered = (mover->trigger_start != 0U) && (Level_GetLevelTriggerFlags()[mover->trigger_start] == 1U);

            if (!triggered) {
                mask = (u32)Actor_GetTypeMaskBit((u8)mover->interact_mask);
                if (is_variant_b != 0) {
                    mask |= 0x200000U;
                }
                triggered = (mover_actor->state_flags & mask) != 0U;
            }

            if (triggered) {
                if (mover->trigger_activated != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_activated] = 0U;
                }
                if (mover->trigger_start != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_start] = 1U;
                }
                if (mover->open_sfx_or_trigger != 0U) {
                    Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 2U;
                }
                mover_actor->sub_state = MOVER_DOOR_STATE_OPENING_A;
                mover->phase = 0.0f;
            }
            break;
        }
        case MOVER_DOOR_STATE_OPENING_A:
            if ((mover->wait_ticks_or_trigger == 0U) || (Level_GetLevelTriggerFlags()[mover->wait_ticks_or_trigger] == 0U)) {
                mover_actor->sub_state = MOVER_DOOR_STATE_OPENING_B;
                if (mover->close_sfx_id != 0U) {
                    void * sfx_pos = &mover_actor->pos;
                    mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->close_sfx_id, sfx_pos);
                }
            }
            break;
        case MOVER_DOOR_STATE_OPENING_B: {
            void * room_head = mover_actor->room;
            Actor_NotifyRadius(
                room_head,
                0,
                0x1000000,
                &mover_actor->pos,
                mover_actor->prop_def->radius + 1.0f,
                0);
            if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                mover_actor->sub_state = MOVER_DOOR_STATE_HOLD_OPEN;
            }
            break;
        }
        case MOVER_DOOR_STATE_HOLD_OPEN:
            mover_actor->sub_state = MOVER_DOOR_STATE_WAIT_TRIGGER;
            if (mover->trigger_done != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_done] = 1U;
            }
            mover->phase = 300.0f;
            if (mover->close_sfx_id != 0U) {
                Sfx_StopVoiceAndUnregister(mover->loop_sfx_handle);
            }
            break;
        case MOVER_DOOR_STATE_WAIT_TRIGGER: {
            s32 should_close = 0;

            if (mover->open_sfx_or_trigger != 0U) {
                Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 1U;
            }
            if (mover->trigger_done != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_done] = 1U;
            }

            if ((mover->trigger_start != 0U) && (Level_GetLevelTriggerFlags()[mover->trigger_start] == 0U)) {
                should_close = 1;
            } else if (mover->behavior_mode == elevator_mode) {
                mover->phase -= 1.0f;
                if (mover->phase <= 0.0f) {
                    should_close = 1;
                }
            }

            if (should_close) {
                if (mover->trigger_done != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_done] = 0U;
                }
                if (mover->trigger_start != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_start] = 0U;
                }
                if (mover->open_sfx_or_trigger != 0U) {
                    Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 2U;
                }
                mover_actor->sub_state = MOVER_DOOR_STATE_CLOSING_B;
                mover->phase = 0.0f;
                break;
            }

            if ((mover_actor->state_flags & (u32)Actor_GetTypeMaskBit((u8)mover->interact_mask)) == 0U) {
                mover_actor->sub_state = MOVER_DOOR_STATE_CLOSING_A;
            }
            break;
        }
        case MOVER_DOOR_STATE_CLOSING_A: {
            s32 should_close = (mover->trigger_start != 0U) && (Level_GetLevelTriggerFlags()[mover->trigger_start] == 0U);

            if (!should_close) {
                if (mover->behavior_mode == elevator_mode) {
                    mover->phase -= 1.0f;
                    if (mover->phase <= 0.0f) {
                        should_close = 1;
                    }
                }
            }
            if (!should_close) {
                should_close = (mover_actor->state_flags & (u32)Actor_GetTypeMaskBit((u8)mover->interact_mask)) != 0U;
            }

            if (should_close) {
                if (mover->trigger_done != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_done] = 0U;
                }
                if (mover->trigger_start != 0U) {
                    Level_GetLevelTriggerFlags()[mover->trigger_start] = 0U;
                }
                if (mover->open_sfx_or_trigger != 0U) {
                    Level_GetLevelTriggerFlags()[mover->open_sfx_or_trigger] = 2U;
                }
                mover_actor->sub_state = MOVER_DOOR_STATE_CLOSING_B;
                mover->phase = 0.0f;
            }
            break;
        }
        case MOVER_DOOR_STATE_CLOSING_B:
            if ((mover->wait_ticks_or_trigger == 0U) || (Level_GetLevelTriggerFlags()[mover->wait_ticks_or_trigger] == 0U)) {
                mover_actor->sub_state = MOVER_DOOR_STATE_HOLD_CLOSED_DELAY;
                if (mover->close_sfx_id != 0U) {
                    void * sfx_pos = &mover_actor->pos;
                    mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->close_sfx_id, sfx_pos);
                }
            }
            break;
        case MOVER_DOOR_STATE_HOLD_CLOSED_DELAY: {
            void * room_head = mover_actor->room;
            Actor_NotifyRadius(
                room_head,
                0,
                0x1000000,
                &mover_actor->pos,
                mover_actor->prop_def->radius + 1.0f,
                0);
            if (Platform_AdvanceLinearWaypoint(mover_actor, (u32)(-1)) != 0) {
                mover_actor->sub_state = MOVER_DOOR_STATE_UNLOCKED_HOLD;
            }
            break;
        }
        case MOVER_DOOR_STATE_UNLOCKED_HOLD:
            mover_actor->sub_state = MOVER_DOOR_STATE_IDLE_CLOSED;
            if (mover->trigger_activated != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_activated] = 1U;
            }
            if (mover->close_sfx_id != 0U) {
                Sfx_StopVoiceAndUnregister(mover->loop_sfx_handle);
            }
            break;
        default:
            break;
    }
}

static void Platform_TimedTriggerUpdate(WorldActor * mover_actor, PlatformState * mover) {
    switch ((MoverTriggerState)mover_actor->sub_state) {
        case MOVER_TRIG_STATE_WAIT_START:
            if ((mover->lock_trigger_id != 0U) && (Level_GetLevelTriggerFlags()[mover->lock_trigger_id] != 0U)) {
                break;
            }
            if (mover->trigger_start != 0U) {
                if (Level_GetLevelTriggerFlags()[mover->trigger_start] == mover->trigger_activated) {
                    mover->active_duration = (s16)mover->move_duration;
                    if (mover->open_sfx_or_trigger != 0U) {
                        void * sfx_pos = &mover_actor->pos;
                        mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->open_sfx_or_trigger, sfx_pos);
                    }
                    mover_actor->sub_state = MOVER_TRIG_STATE_ADVANCING;
                    mover->phase = 0.0f;
                } else if (((mover_actor->state_flags & 0x100800U) == 0x800U) && (mover->text_id != -1)) {
                    Platform_QueueLockedMessage(mover_actor, mover);
                }
            } else if ((mover_actor->state_flags & 0x100800U) != 0U) {
                u8 mode = mover->behavior_mode;
                if (((u32)(mode - 10U) < 2U) || ((u32)(mode - 12U) < 2U)) {
                    mover->reverse_flag = ((mover_actor->state_flags & 0x8U) != 0U) ? 0 : 1;
                } else {
                    mover->reverse_flag = ((mover_actor->state_flags & 0x8U) != 0U) ? 1 : 0;
                }
                mover->active_duration = 0x14;
                if (mover->open_sfx_or_trigger != 0U) {
                    void * sfx_pos = &mover_actor->pos;
                    mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->open_sfx_or_trigger, sfx_pos);
                }
                mover_actor->sub_state = MOVER_TRIG_STATE_ADVANCING;
                mover->phase = 0.0f;
            }
            break;
        case MOVER_TRIG_STATE_ADVANCING: {
            void * room_head = mover_actor->room;
            s32 dur = (s32)(f32)mover->active_duration;
            Actor_NotifyRadius(
                room_head,
                0,
                0x1000000,
                &mover_actor->pos,
                mover_actor->prop_def->radius + 1.0f,
                0);
            if (Platform_AdvanceSmoothWaypoint(mover_actor, 1, dur, (s32)mover->reverse_flag) != 0) {
                mover_actor->sub_state = MOVER_TRIG_STATE_HOLD_OPEN;
            }
            break;
        }
        case MOVER_TRIG_STATE_HOLD_OPEN:
            mover_actor->sub_state = MOVER_TRIG_STATE_RETURNING;
            mover->phase = 900.0f;
            if (mover->open_sfx_or_trigger != 0U) {
                Sfx_StopVoiceAndUnregister(mover->loop_sfx_handle);
            }
            if (mover->wait_ticks_or_trigger != 0U) {
                void * sfx_pos = &mover_actor->pos;
                mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->wait_ticks_or_trigger, sfx_pos);
            }
            break;
        case MOVER_TRIG_STATE_RETURNING:
            if (mover->trigger_done != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_done] = 1U;
            }
            mover_actor->sub_state = MOVER_TRIG_STATE_DONE;
            break;
        case MOVER_TRIG_STATE_DONE:
            if ((mover->lock_trigger_id != 0U) && (Level_GetLevelTriggerFlags()[mover->lock_trigger_id] != 0U)) {
                break;
            }
            if (mover->trigger_start != 0U) {
                if (Level_GetLevelTriggerFlags()[mover->trigger_start] != mover->trigger_activated) {
                    mover->active_duration = (s16)mover->move_duration;
                    if (mover->close_sfx_id != 0U) {
                        void * sfx_pos = &mover_actor->pos;
                        mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->close_sfx_id, sfx_pos);
                    }
                    mover_actor->sub_state = MOVER_TRIG_STATE_WAIT_CLOSE;
                    mover->phase = 0.0f;
                }
            } else if ((mover_actor->state_flags & 0x800U) != 0U) {
                mover->active_duration = 0x14;
                if (mover->close_sfx_id != 0U) {
                    void * sfx_pos = &mover_actor->pos;
                    mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->close_sfx_id, sfx_pos);
                }
                mover_actor->sub_state = MOVER_TRIG_STATE_WAIT_CLOSE;
                mover->phase = 0.0f;
            } else {
                mover->phase -= 1.0f;
                if (mover->phase <= 0.0f) {
                    mover->phase = 0.0f;
                    mover->active_duration = 0x14;
                    if (mover->close_sfx_id != 0U) {
                        void * sfx_pos = &mover_actor->pos;
                        mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->close_sfx_id, sfx_pos);
                    }
                    mover_actor->sub_state = MOVER_TRIG_STATE_WAIT_CLOSE;
                }
            }
            break;
        case MOVER_TRIG_STATE_WAIT_CLOSE: {
            void * room_head = mover_actor->room;
            s32 dur = (s32)(f32)mover->active_duration;
            Actor_NotifyRadius(
                room_head,
                0,
                0x1000000,
                &mover_actor->pos,
                mover_actor->prop_def->radius + 1.0f,
                0);
            if (Platform_AdvanceSmoothWaypoint(mover_actor, -1, dur, 0) != 0) {
                mover_actor->sub_state = MOVER_TRIG_STATE_CLOSING;
            }
            break;
        }
        case MOVER_TRIG_STATE_CLOSING:
            mover_actor->sub_state = MOVER_TRIG_STATE_RESET_OR_HOLD;
            if (mover->close_sfx_id != 0U) {
                Sfx_StopVoiceAndUnregister(mover->loop_sfx_handle);
            }
            if (mover->interact_mask != 0U) {
                void * sfx_pos = &mover_actor->pos;
                mover->loop_sfx_handle = Sfx_PlayAtPosById(mover->interact_mask, sfx_pos);
            }
            break;
        case MOVER_TRIG_STATE_RESET_OR_HOLD:
            if (mover->trigger_done != 0U) {
                Level_GetLevelTriggerFlags()[mover->trigger_done] = 0U;
            }
            mover_actor->sub_state = MOVER_TRIG_STATE_WAIT_START;
            break;
        default:
            break;
    }
}

void Platform_Update(void * actor) {
    WorldActor * mover_actor = actor;
    PlatformState * mover = mover_actor->extra_state;

    if (gAnim_InitActorRig_Buffer[0] == 1U) {
        if ((mover->fade_flags_4F & 0x40U) != 0U) {
            mover_actor->byte_7E = 0xBU;
        }
    } else if ((mover->fade_flags_4F & 0x40U) != 0U) {
        mover_actor->byte_7E = mover->saved_byte_7E;
    }

    switch ((MoverBehaviorMode)mover->behavior_mode) {
        case MOVER_MODE_LINEAR_PINGPONG:
            if (mover_actor->sub_state == 0) {
                if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                    mover->phase = 0.0f;
                    mover_actor->sub_state = 0;
                }
            } else if (mover_actor->sub_state == 1) {
                if (Platform_AdvanceLinearWaypoint(mover_actor, (u32)(-1)) != 0) {
                    mover->phase = 0.0f;
                    mover_actor->sub_state = 0;
                }
            }
            break;
        case MOVER_MODE_SMOOTH_PINGPONG:
            if (mover_actor->sub_state == 0) {
                if (Platform_AdvanceSmoothWaypoint(mover_actor, 1, (s32)mover->move_duration, 0) != 0) {
                    mover->phase = 0.0f;
                    mover_actor->sub_state = 0;
                }
            } else if (mover_actor->sub_state == 1) {
                if (Platform_AdvanceSmoothWaypoint(mover_actor, -1, (s32)mover->move_duration, 0) != 0) {
                    mover->phase = 0.0f;
                    mover_actor->sub_state = 0;
                }
            }
            break;
        case MOVER_MODE_DOOR_SWITCH_A:
        case MOVER_MODE_ELEVATOR_SWITCH_A:
            Platform_DoorSwitchUpdate(mover_actor, mover, 0, MOVER_MODE_ELEVATOR_SWITCH_A);
            break;
        case MOVER_MODE_DOOR_SWITCH_B:
        case MOVER_MODE_ELEVATOR_SWITCH_B:
            Platform_DoorSwitchUpdate(mover_actor, mover, 1, MOVER_MODE_ELEVATOR_SWITCH_B);
            break;
        case MOVER_MODE_TIMED_TRIGGER_4:
        case MOVER_MODE_TIMED_TRIGGER_5:
        case MOVER_MODE_TIMED_TRIGGER_10:
        case MOVER_MODE_TIMED_TRIGGER_11:
        case MOVER_MODE_TIMED_TRIGGER_12:
        case MOVER_MODE_TIMED_TRIGGER_13:
        case MOVER_MODE_TIMED_TRIGGER_16:
        case MOVER_MODE_TIMED_TRIGGER_17:
            Platform_TimedTriggerUpdate(mover_actor, mover);
            break;
        case MOVER_MODE_ONEWAY_TRIGGERED:
            switch ((MoverOnewayState)mover_actor->sub_state) {
                case MOVER_ONEWAY_ALLOC:
                    mover->hud_or_sfx_handle = Hud_AllocFloatingIndicator(
                        (s16)mover->trigger_start,
                        (f32)mover->trigger_activated,
                        (f32)mover->trigger_done);
                    mover_actor->sub_state = MOVER_ONEWAY_ROLL_DELAY;
                    break;
                case MOVER_ONEWAY_ROLL_DELAY:
                    mover->wait_ticks_or_trigger = (u16)((s32)TwineRandom_Range(0x1EU) * (s32)mover->open_sfx_or_trigger);
                    mover_actor->sub_state = MOVER_ONEWAY_WAIT_DELAY;
                    break;
                case MOVER_ONEWAY_WAIT_DELAY:
                    if (mover->wait_ticks_or_trigger == 0U) {
                        mover_actor->sub_state = MOVER_ONEWAY_MOVE;
                    }
                    mover->wait_ticks_or_trigger -= 1U;
                    break;
                case MOVER_ONEWAY_MOVE: {
                    Vec3f delta;
                    delta.x = mover_actor->pos.x - mover_actor->prev_pos.x;
                    delta.y = mover_actor->pos.y - mover_actor->prev_pos.y;
                    delta.z = mover_actor->pos.z - mover_actor->prev_pos.z;
                    if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                        mover->current_waypoint = 0;
                        mover->phase = 0.0f;
                        Platform_SnapToWaypoint(0, mover_actor);
                        mover_actor->prev_pos.x = mover_actor->pos.x + delta.x;
                        mover_actor->prev_pos.y = mover_actor->pos.y + delta.y;
                        mover_actor->prev_pos.z = mover_actor->pos.z + delta.z;
                        if (mover->open_sfx_or_trigger != 0U) {
                            mover_actor->sub_state = MOVER_ONEWAY_ROLL_DELAY;
                        }
                    }
                    Sfx_UpdateLooping3DSound(mover_actor, mover->hud_or_sfx_handle);
                    mover_actor->flags_58 |= 0x1U;
                    break;
                }
                default:
                    mover_actor->flags_58 |= 0x1U;
                    break;
            }
            break;
        case MOVER_MODE_SMOOTH_LOOP:
            if (mover_actor->sub_state == 0) {
                mover_actor->sub_state = 1;
                mover->current_waypoint = 0;
                mover->phase = 0.0f;
                Platform_SnapToWaypoint((s32)mover->current_waypoint, mover_actor);
            }
            if ((mover_actor->sub_state == 0) || (mover_actor->sub_state == 1)) {
                if (Platform_AdvanceSmoothWaypoint(mover_actor, 1, (s32)mover->move_duration, 0) != 0) {
                    mover_actor->sub_state = 0;
                }
            }
            mover_actor->flags_58 |= 0x1U;
            break;
        case MOVER_MODE_IDLE_NOOP:
            break;
        case MOVER_MODE_OSCILLATING: {
            u16 tick = (u16)(mover_actor->homing_locked + 1);
            f32 sum_a;
            f32 sum_b;
            f32 sum_c;
            u32 phase_a;
            u32 phase_b;
            u32 phase_c;

            mover_actor->homing_locked = (s16)tick;
            sum_a = (f32)tick + mover_actor->pos.x + mover_actor->pos.z;
            phase_a = (u32)sum_a;
            mover_actor->pos.y += (f32)Level_GetPlatformSineLut()[((phase_a / 3U) & 0x7FU)] * 7.8125e-06f;

            sum_b = (f32)(u16)mover_actor->homing_locked + mover_actor->pos.x + mover_actor->pos.z;
            phase_b = (u32)sum_b;
            mover_actor->rot.z += (f32)Level_GetPlatformSineLut()[((phase_b >> 2) & 0x7FU)] * 0.0015625f;

            sum_c = (f32)(u16)mover_actor->homing_locked + mover_actor->pos.x + mover_actor->pos.z;
            phase_c = (u32)sum_c;
            mover_actor->rot.x += (f32)Level_GetPlatformSineLut()[((phase_c >> 1) & 0x7FU)] * 0.0015625f;

            if ((mover_actor->sub_state == 0) && (mover->waypoints != NULL)) {
                if ((mover->trigger_start == 0U) || (Level_GetLevelTriggerFlags()[mover->trigger_start] != 0U)) {
                    mover_actor->flags_58 |= 0x1U;
                    if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                        mover->phase = 0.0f;
                        mover_actor->sub_state = 1;
                    }
                }
            }
            break;
        }
        case MOVER_MODE_ACTIVE_NOTIFY:
            if ((mover_actor->sub_state == 0) && ((mover_actor->state_flags & 0x100010U) == 0x10U) && (mover->max_waypoint_index > 0)) {
                void * room_head = mover_actor->room;
                Actor_NotifyRadius(
                    room_head,
                    0,
                    0x1000000,
                    &mover_actor->pos,
                    mover_actor->prop_def->radius + 1.0f,
                    0);
                if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                    if (mover->trigger_start != 0U) {
                        Level_GetLevelTriggerFlags()[mover->trigger_start] = 1U;
                    }
                    mover_actor->sub_state = 1;
                }
            }
            mover_actor->flags_58 |= 0x1U;
            break;
        case MOVER_MODE_FLAG_WAIT_UNLINK:
            if (mover_actor->sub_state == 0) {
                ListNode_Unlink(mover_actor);
                mover_actor->sub_state = 1;
            } else {
                if ((mover_actor->sub_state == 1) && (mover->trigger_start != 0U) && (Level_GetLevelTriggerFlags()[mover->trigger_start] != 0U)) {
                    mover_actor->sub_state = 2;
                    WorldRoom_AssignActorToRoom(Level_GetDefaultWorldRoom()->actors_head, mover_actor, 0U);
                }
                if (mover_actor->sub_state == 2) {
                    Level_SetActiveMoverActor(mover_actor);
                    if (Platform_AdvanceLinearWaypoint(mover_actor, 1U) != 0) {
                        Level_SetActiveMoverActor(NULL);
                        if (mover->trigger_activated != 0U) {
                            Level_GetLevelTriggerFlags()[mover->trigger_activated] = 1U;
                        }
                        mover_actor->sub_state = 3;
                    }
                    mover_actor->flags_58 |= 0x1U;
                }
            }
            break;
        case MOVER_MODE_LOCKED_MESSAGE:
            if ((mover_actor->state_flags & 0x100800U) == 0x800U) {
                u8 * msg_text = Text_GetStringPtr(mover->text_id, NULL);
                void * sfx_pos = &mover_actor->pos;
                Hud_QueueTextMessage(0, Level_GetCameraSlots()[0], msg_text, -1, -1, 1, 0, 0, 5, 0, 0x3C);
                Sfx_PlayAtPosById(9, sfx_pos);
            }
            break;
        default:
            break;
    }

    mover_actor->state_flags &= 0x1U;
}
