/* Modular unit level/cutscene_spline: CutsceneSpline_Spawn, CutsceneSpline_Update, CutsceneSpline_Destroy. */

#include "game_api.h"
#include "level/stage_actors.h"

void *CutsceneSpline_Spawn(s32 unused_arg, u16 mode_flags) {
    StageActorObject *actor;
    StageCameraRoomSlot **cam_slots;
    s32 room_idx = unused_arg & 0xFF;

    if (StageActors_GetCutsceneSplineActor() != NULL) {
        return NULL;
    }
    actor = (StageActorObject *)Actor_AllocAndInsertHead(0, 0, 0);
    StageActors_SetCutsceneSplineActor(actor);
    gCutsceneSpline_Spawn_State_2 = (u16)room_idx;
    StageActors_SetCutsceneSplineParam(0.0f);
    if (actor != NULL) {
        ModelAsset_AttachToActor(actor, 1, 0x2A);
        actor->move_flags = 1U;
        actor->actor_type = (u16)STAGE_ACTOR_TYPE_CUTSCENE_SPLINE;
        actor->alpha_byte = 0xFFU;
        actor->flags_58 |= 0x1000U;
        actor->pos.x = 0.015f;
        actor->pos.y = 0.02f;
        actor->pos.z = 0.1f;
        actor->rot.x = 0.0f;
        actor->rot.y = 0.0f;
        actor->rot.z = 0.1f;
        actor->scale = (mode_flags == 1U) ? 0.0171875f : 0.00078125f;
        VisualComponent_SetDepthLayer(actor, room_idx);
        cam_slots = StageActors_GetCameraSlots();
        ListNode_InsertIntoRoomList(actor, *cam_slots[room_idx]->room_head);
    }
    gCutsceneSpline_Spawn_State_1 = mode_flags;
    CutsceneSpline_Update(actor);
    CutsceneSpline_Update(StageActors_GetCutsceneSplineActor());
    CutsceneSpline_Update(StageActors_GetCutsceneSplineActor());
    CutsceneSpline_Update(StageActors_GetCutsceneSplineActor());
    return StageActors_GetCutsceneSplineActor();
}

void CutsceneSpline_Update(void *actor_ptr) {
    StageActorObject *actor = StageActors_GetCutsceneSplineActor();
    StageCameraRoomSlot **cam_slots;
    f32 *eval_val;
    f32 param;
    s32 done = 0;

    if (actor_ptr == NULL) {
        CutsceneSpline_Destroy();
        return;
    }
    if (actor == NULL) {
        return;
    }
    param = StageActors_GetCutsceneSplineParam();
    eval_val = (f32 *)SplinePath_EvaluateSegment(param, 0x0E, StageActors_GetCutsceneSplineControlPoints());
    ListNode_Unlink(actor);
    cam_slots = StageActors_GetCameraSlots();
    ListNode_InsertIntoRoomList(actor, *cam_slots[gCutsceneSpline_Spawn_State_2]->room_head);
    actor->flags_58 |= 0x1000U;
    actor->scale = *eval_val;

    switch ((CutsceneSplineDirection)gCutsceneSpline_Spawn_State_1) {
    case CUTSCENE_SPLINE_DIR_FORWARD:
        param += 0.02f;
        done = (param > 1.0f) ? 1 : 0;
        StageActors_SetCutsceneSplineParam(param);
        break;
    case CUTSCENE_SPLINE_DIR_REVERSE:
        param -= 0.02f;
        done = (param < 0.0f) ? 1 : 0;
        StageActors_SetCutsceneSplineParam(param);
        break;
    default:
        break;
    }
    if (done != 0) {
        CutsceneSpline_Destroy();
    }
}

void CutsceneSpline_Destroy(void) {
    StageActorObject *actor = StageActors_GetCutsceneSplineActor();
    StageActorObject *target = StageActors_GetCutsceneSplineTargetActor();

    if (actor != NULL) {
        actor->state_flags |= 1U;
    }
    StageActors_SetCutsceneSplineActor(NULL);
    if (target != NULL) {
        target->state_flags |= 1U;
    }
    StageActors_SetCutsceneSplineTargetActor(NULL);
}
