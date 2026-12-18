/* Modular unit overlays/ovl13_midnight_departure: Ovl13_Mission_UpdateDoorTrigger, Ovl13_Mission_TickStage, Ovl13_Mission_TriggerPipeBurst and helpers. */

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include "overlays/missions_late.h"

static Vec3f sSteamVentLeftOffset = { 1.28f, 1.08f, -0.59f };
static Vec3f sSteamVentRightOffset = { 1.28f, 1.08f, 0.59f };
static void Ovl13_Mission_UpdateSingleVent(OvlLateActor * controller, OvlTransform3x3 * mtx, Vec3f * local_offset, OvlLateActor ** vent_slot);
static void Ovl13_Mission_UpdateSteamVentsInternal(void * actor_ptr, void * matrix_ptr);

s32 Ovl13_Mission_UpdateDoorTrigger(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlActorExtData * ext = Ovl_ActorExt(self);
    s16 state = self->main_state;

    if ((self->state_flags & 0x1E2U) && (ext->guard_flags & 0x1000U)) {
        MissionState_CompleteObjective(0xD);
    }
    if ((state == OVL_LATE_STATE_TRIGGER_21) || (state == OVL_LATE_STATE_TRIGGER_26)) {
        MissionState_CompleteObjective(0xD);
    }
    return 0;
}

void Ovl13_Mission_TickStage(void) {
    OvlLateActor * player = Ovl_PlayerActor();
    s32 next_ticks;

    if ((player != NULL) && (gOvl13_TickStage_Buffer[0] != 0)) {
        if ((player->room != NULL) && ((player->room->meta->room_flags & 0xFFFF0U) == 0x300U)) {
            Ovl_CutscenePlayIntroFromMenu(0xD);
        }
    }
    if (gOvl04_TickStage_Buffer_3[0] != 0) {
        if (gOvl13_TickStage_Flag == 0) {
            gOvl13_TickStage_Flag = 1;
            Hud_ShowObjectiveStatus(NULL, &gOvl13_TickStage_HudObjectivePrompt, 1);
        }
        next_ticks = gOvl13_TickStage_State + 1;
        gOvl13_TickStage_State = next_ticks;
        if ((f32)(u32)next_ticks > 1800.0f) {
            MissionState_CompleteObjective(0xB);
            GameMode_Set(8);
        }
    }
    if (gGuardAI_SpawnGuard_Counter_2 == 0U) {
        gGuardAI_SpawnGuard_Counter_2 -= 1U;
        MissionState_CompleteObjective(3);
    }
}

s32 Ovl13_Mission_TriggerPipeBurst(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    s16 state = self->main_state;

    if ((state >= OVL_LATE_STATE_TRIGGER_21) && ((state <= OVL_LATE_STATE_TRIGGER_22) || (state == OVL_LATE_STATE_TRIGGER_26))) {
        gOvl13_TickStage_Buffer[0] = 0;
        MissionState_CompleteObjective(0xB);
        GameMode_Set(8);
    }
    return 0;
}

void Ovl13_Mission_InitSteamVents(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlValveControllerData * data = Ovl_ValveData(self);

    data->vent_a = Ovl_ActorFromVoid(GuardAI_SpawnGuard(&self->pos.x, &self->rot, NULL, 0, 0, 0x64, 0x64, 0x64, 0, 0, 0x6A, 0xA, 0x12, 0, 0, 0));
    data->vent_b = Ovl_ActorFromVoid(GuardAI_SpawnGuard(&self->pos.x, &self->rot, NULL, 0, 0, 0x64, 0x64, 0x64, 0, 0, 0x6A, 0xA, 0x12, 0, 0, 0));
}

static void Ovl13_Mission_UpdateSingleVent(OvlLateActor * controller, OvlTransform3x3 * mtx, Vec3f * local_offset, OvlLateActor ** vent_slot) {
    OvlLateActor * vent = *vent_slot;

    if (vent == NULL) {
        return;
    }

    switch (vent->main_state) {
    case OVL_LATE_STATE_TRIGGER_21:
    case OVL_LATE_STATE_TRIGGER_22:
    case OVL_LATE_STATE_TRIGGER_26:
        *vent_slot = NULL;
        break;
    case OVL_LATE_STATE_VENT_UPDATE_A:
    case OVL_LATE_STATE_VENT_UPDATE_B:
        Math_Matrix3x3TransformVec3(mtx, local_offset, &vent->pos);
        Vec3_Add(&controller->pos, &vent->pos, &vent->pos);
        vent->rot = controller->rot;
        vent->rot.y -= 1024.0f;
        ListNode_Unlink(vent);
        Ovl_InsertActorInRoom(vent, controller->room);
        break;
    default:
        break;
    }
}

static void Ovl13_Mission_UpdateSteamVentsInternal(void * actor_ptr, void * matrix_ptr) {
    OvlLateActor * actor = Ovl_ActorFromVoid(actor_ptr);
    OvlValveControllerData * data = Ovl_ValveData(actor);
    OvlTransform3x3 * mtx = Ovl_Matrix3x3(matrix_ptr);

    Ovl13_Mission_UpdateSingleVent(actor, mtx, &sSteamVentLeftOffset, &data->vent_a);
    Ovl13_Mission_UpdateSingleVent(actor, mtx, &sSteamVentRightOffset, &data->vent_b);
}

void Ovl13_Mission_UpdateSteamVents(void * actor, s32 active) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlTransform3x3 mtx;
    s16 angles[3];

    if (active != 0) {
        angles[0] = (s16)(s32)self->rot.x;
        angles[1] = (s16)(s32)self->rot.y;
        angles[2] = (s16)(s32)self->rot.z;
        Math_Matrix3x3FromEulerZYX(angles, &mtx);
        Ovl13_Mission_UpdateSteamVentsInternal(self, &mtx);
    }
}

void * Ovl13_Mission_SpawnValveController(void * pos, void * rot, s16 valve_id) {
    OvlSpawnPointDesc * desc = Ovl_SpawnDesc(pos);
    OvlLateActor * actor = Ovl_AllocActor(0x3C, NULL, NULL);
    OvlValveControllerData * data;
    OvlPathNode * first_node;

    if (actor != NULL) {
        data = Ovl_ValveData(actor);
        data->start_flag_idx = (u8)desc->param_2c;
        data->end_flag_idx = (u8)desc->param_38;
        if (desc->duration == 0) {
            desc->duration = 0xF0U;
        }
        data->spline.points = Ovl_PathNodes(rot);
        data->spline.point_count = valve_id;
        data->spline.point_index = 0;
        data->spline.progress = 0.0f;
        data->spline.speed = 0.01f;
        data->spline_step = 1.0f / (f32)desc->duration;
        data->loop_mode = (s8)desc->param_2e;
        Path_EvaluateSplinePoint(&data->spline, 0, 0.0f);

        actor->actor_type = OVL_LATE_TYPE_VALVE_CONTROLLER;
        actor->main_state = OVL_LATE_STATE_IDLE;
        actor->sub_state = 0;
        ModelAsset_AttachToActor(actor, (s32)desc->asset_entry, (s32)*desc->bank_ptr);

        first_node = data->spline.points;
        actor->prev_pos = first_node->pos;
        actor->pos = actor->prev_pos;
        actor->prev_rot = first_node->rot;
        actor->rot = actor->prev_rot;

        actor->render_flags |= 0x600U;
        actor->phys_flags |= 0x20000U;

        data->stream_sfx.sound_id = 0xC4U;
        data->stream_sfx.alpha = 0xFFU;
        data->stream_sfx.loop_param_c = 0U;
        data->stream_sfx.loop_param_a = 0U;
        data->stream_sfx.loop_param_b = 0U;
        data->stream_sfx.active = 1U;
        data->stream_sfx.volume = (f32)gOvl13_SpawnValveController_State_1;
        data->stream_sfx.voice_handle = -1;
        data->stream_sfx.ref_dist = 1000.0f;
        data->stream_sfx.max_dist = 1000.0f;
        data->stream_sfx.pitch = (f32)gOvl13_SpawnValveController_State_2;
    }
    return actor;
}

void Ovl13_Mission_TickValveStream(void * actor) {
    OvlLateActor * self = Ovl_ActorFromVoid(actor);
    OvlValveControllerData * data = Ovl_ValveData(self);
    u8 * mission_flags = Ovl_MissionFlags();
    OvlTransform3x3 mtx;
    s16 angles[3];

    if (self->main_state != OVL_LATE_STATE_IDLE) {
        angles[0] = (s16)(s32)self->rot.x;
        angles[1] = (s16)(s32)self->rot.y;
        angles[2] = (s16)(s32)self->rot.z;
        Math_Matrix3x3FromEulerZYX(angles, &mtx);
        Ovl13_Mission_UpdateSteamVentsInternal(self, &mtx);
        Sfx_UpdateLooping3DSound(self, &data->stream_sfx);
    }

    switch (self->main_state) {
    case OVL_LATE_STATE_IDLE:
        if ((data->start_flag_idx == 0) || (mission_flags[data->start_flag_idx] == 1)) {
            self->main_state = OVL_LATE_STATE_ACTIVE;
        }
        if (data->loop_mode == 1) {
            self->main_state = OVL_LATE_STATE_ACTIVE;
        }
        if (self->main_state == OVL_LATE_STATE_ACTIVE) {
            Ovl13_Mission_InitSteamVents(self);
            Ovl_AssignActorToDefaultRoom(self);
        }
        break;

    case OVL_LATE_STATE_ACTIVE:
        data->spline.progress += data->spline_step;
        Path_AdvanceEntityAlongSpline(self, &data->spline);
        if (data->spline.point_index == (data->spline.point_count - 4)) {
            if (data->loop_mode == OVL_LATE_STATE_ACTIVE) {
                data->spline.point_index = 0;
            } else {
                Sfx_StopLoopingChannel(&data->stream_sfx);
                self->main_state = OVL_LATE_STATE_EXIT;
            }
        }
        if ((data->vent_a == NULL) && (data->vent_b == NULL)) {
            data->spline_step = (f32)((f64)data->spline_step * 0.9);
            if (TwineRandom_Range(0x3CU) == 0U) {
                Sfx_StopLoopingChannel(&data->stream_sfx);
                Vfx_SpawnExplosion(self, &self->pos.x, 0.5f, 1);
                self->state_flags |= 1U;
            }
        }
        self->phys_flags |= 1U;
        break;

    default:
        break;
    }

    if ((self->health > 0.0f) && (self->state_flags & 2U)) {
        self->health -= 10.0f;
        if (self->health <= 0.0f) {
            if (data->vent_a != NULL) {
                self->health = -1.0f;
                Ovl_ActorExt(data->vent_a)->hit_origin = self->pos;
                data->vent_a->state_flags |= 2U;
            }
            if (data->vent_b != NULL) {
                self->health = -1.0f;
                Ovl_ActorExt(data->vent_b)->hit_origin = self->pos;
                data->vent_b->state_flags |= 2U;
            }
            Vfx_SpawnExplosion(self, &self->pos.x, 2.0f, 1);
            Surface_ApplyHitImpact(NULL, 250.0f, 15.0f, self, &self->pos, 0x20, NULL);
        }
    }
}
