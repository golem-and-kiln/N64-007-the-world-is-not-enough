/* Modular unit level/prop_effects: PropEffect_SpawnFadeController, PropEffect_TickFadeOut, PropEffect_SpawnDebrisShard and helpers. */

#include "game_api.h"
#include "level/portal_and_collision.h"

void * PropEffect_SpawnFadeController(void * target_actor) {
    WorldActor * target = target_actor;
    WorldActor * ctrl = Actor_AllocAndInsertHead(4, 0, 0);

    if (ctrl != NULL) {
        FadeControllerState * state = ctrl->extra_state;
        ctrl->actor_type = 0x23;
        state->target_actor = target;
        target->flags_58 &= ~0x1C1U;
    }

    return ctrl;
}

void PropEffect_TickFadeOut(void * actor) {
    WorldActor * fade_actor = actor;
    FadeControllerState * state = fade_actor->extra_state;
    WorldActor * target = state->target_actor;
    WorldVisual * visual = target->visual;
    VisualTintNode * tint_node = visual->tint_nodes;

    if (visual->tint_r >= 0x11U) {
        visual->tint_r -= 0xFU;
    }
    if (target->visual->tint_g >= 0x11U) {
        target->visual->tint_g -= 0xFU;
    }
    if (target->visual->tint_b >= 0x11U) {
        target->visual->tint_b -= 0xFU;
    }

    while (tint_node != NULL) {
        tint_node->color_r = target->visual->tint_r;
        tint_node->color_g = target->visual->tint_r;
        tint_node->color_b = target->visual->tint_r;
        tint_node = tint_node->next;
    }

    visual = target->visual;
    if ((visual->tint_r | visual->tint_g | visual->tint_b) < 0x10U) {
        fade_actor->state_flags |= 0x1U;
    }
}

void PropEffect_SpawnDebrisShard(void * source_actor, void * vel) {
    WorldActor * shard = Actor_AllocAndInsertHead(0x20, 0, 0);
    WorldActor * src = source_actor;
    f32 * in_vel = vel;
    ActorPoseState * src_pose;
    DebrisShardState * state;
    s8 player_slot;
    s8 bounds_idx;
    PropModelBoundsEntry * bounds_entry;
    Vec3f axis_x = { 1.0f, 0.0f, 0.0f };
    Vec3f axis_y = { 0.0f, 1.0f, 0.0f };
    Vec3f axis_z = { 0.0f, 0.0f, 1.0f };
    Vec3f base_vel;
    Vec3f scaled_x;
    Vec3f scaled_y;
    Vec3f scaled_z;
    f32 pitch_deg;
    f32 yaw_deg;
    f32 cy;
    f32 sy;
    f32 cp;
    f32 sp;
    Matrix3x3 cam_mtx;
    Matrix3x3 pose_mtx;
    s16 pose_angles[3];
    Vec3f shard_delta;

    if (shard == NULL) {
        return;
    }

    src_pose = src->extra_state;
    state = shard->extra_state;
    player_slot = src_pose->player_slot_182;
    bounds_idx = src->visual_bounds->bounds_index;
    base_vel.x = in_vel[0];
    base_vel.y = in_vel[1];
    base_vel.z = in_vel[2];
    shard->owner_actor = src;
    bounds_entry = &Level_GetPropModelBoundsTable()[bounds_idx];

    if (Level_GetCameraSlots()[player_slot] != NULL) {
        pitch_deg = -(Level_GetCameraSlots()[player_slot]->rot_rad.x * 651.8986206f);
        yaw_deg = Level_GetCameraSlots()[player_slot]->rot_rad.y * 651.8986206f;
    } else {
        pitch_deg = 0.0f;
        yaw_deg = 0.0f;
    }

    sp = Math_SinBinaryAngle(yaw_deg);
    cp = Math_CosBinaryAngle(yaw_deg);
    sy = Math_SinBinaryAngle(pitch_deg);
    cy = Math_CosBinaryAngle(pitch_deg);

    cam_mtx.m[0][0] = sp;
    cam_mtx.m[0][1] = -(sy * cp);
    cam_mtx.m[0][2] = cp * cy;
    cam_mtx.m[1][0] = 0.0f;
    cam_mtx.m[1][1] = cy;
    cam_mtx.m[1][2] = sy;
    cam_mtx.m[2][0] = -cp;
    cam_mtx.m[2][1] = -(sy * sp);
    cam_mtx.m[2][2] = sp * cy;

    base_vel.x = -base_vel.x;
    base_vel.y = -base_vel.y;
    Math_Matrix3x3TransformVec3InPlace(&cam_mtx, &base_vel);

    if (Level_GetCameraSlots()[player_slot] != NULL) {
        base_vel.x += Level_GetCameraSlots()[player_slot]->pos.x;
        base_vel.y += Level_GetCameraSlots()[player_slot]->pos.y;
        base_vel.z += Level_GetCameraSlots()[player_slot]->pos.z;
    }

    shard->actor_type = 0x27;
    pose_angles[0] = (s16)src_pose->actor_A8->rot.x;
    pose_angles[1] = (s16)src_pose->actor_A8->rot.y;
    pose_angles[2] = (s16)src_pose->actor_A8->rot.z;
    Math_Matrix3x3FromEulerZYX(pose_angles, &pose_mtx);

    Math_Matrix3x3TransformVec3InPlace(&pose_mtx, &axis_x);
    Math_Matrix3x3TransformVec3InPlace(&pose_mtx, &axis_y);
    Math_Matrix3x3TransformVec3InPlace(&pose_mtx, &axis_z);
    Math_Matrix3x3TransformVec3InPlace(&cam_mtx, &axis_x);
    Math_Matrix3x3TransformVec3InPlace(&cam_mtx, &axis_y);
    Math_Matrix3x3TransformVec3InPlace(&cam_mtx, &axis_z);

    Vec3_Scale(&axis_x, bounds_entry->max_extents.x, &scaled_x);
    Vec3_Scale(&axis_y, bounds_entry->max_extents.y, &scaled_y);
    Vec3_Scale(&axis_z, bounds_entry->max_extents.z, &scaled_z);

    state->vel.x = 0.0f;
    state->vel.y = 0.0f;
    state->vel.z = 0.0f;
    Vec3_Add(&scaled_x, &state->vel, &state->vel);
    Vec3_Add(&scaled_y, &state->vel, &state->vel);
    Vec3_Add(&scaled_z, &state->vel, &state->vel);

    state->angular_vel.x = Random_Float(64.0f);
    state->angular_vel.y = Random_Float(64.0f);
    state->angular_vel.z = Random_Float(64.0f);
    state->vel.x += src->pos.x - src->prev_pos.x;
    state->vel.y += src->pos.y - src->prev_pos.y;
    state->vel.z += src->pos.z - src->prev_pos.z;

    Vec3_Scale(&axis_x, bounds_entry->min_extents.x, &scaled_x);
    Vec3_Scale(&axis_y, bounds_entry->min_extents.y, &scaled_y);
    Vec3_Scale(&axis_z, bounds_entry->min_extents.z, &scaled_z);

    shard_delta.x = 0.0f;
    shard_delta.y = 0.0f;
    shard_delta.z = 0.0f;
    Vec3_Add(&scaled_x, &base_vel, &base_vel);
    Vec3_Add(&scaled_y, &base_vel, &base_vel);
    Vec3_Add(&scaled_z, &base_vel, &base_vel);
    Vec3_CopyToTwo(&base_vel, &shard->pos, &shard->prev_pos);

    Vec3_Add(&base_vel, &axis_x, &axis_x);
    Vec3_Add(&base_vel, &axis_y, &axis_y);
    Vec3_Add(&base_vel, &axis_z, &axis_z);

    shard->rot.x = -pitch_deg;
    shard->rot.y = yaw_deg;
    shard->rot.z = 0.0f;
    shard->sub_state = 0;

    if (bounds_entry->shard_kind == 0x14U) {
        ModelAsset_AttachToActor(shard, 0xE, 0x1B);
    } else {
        ModelAsset_AttachToActor(shard, 0xD, 0x1B);
    }

    {
        void * room_head = src->room;
        ListNode_InsertIntoRoomList(shard, room_head);
    }
    shard->height = 0.0625f;
    state->life_ticks = 0x1E;
    state->floor_y = src->pos.y - src->visual_bounds->ground_offset;
    shard->sub_state = 0;
}

void PropEffect_UpdateDebrisShard(void * actor) {
    WorldActor * shard = actor;
    DebrisShardState * state = shard->extra_state;

    if ((shard->sub_state >= 0) && (shard->sub_state < 2)) {
        shard->pos.x += state->vel.x;
        shard->pos.y += state->vel.y;
        shard->pos.z += state->vel.z;
        Vec3_Add(&state->angular_vel, &shard->rot, &shard->rot);
        state->vel.y -= 0.01088889f;
    }

    if (shard->pos.y < state->floor_y) {
        if (shard->sub_state == 0) {
            void * sfx_pos = &shard->pos;
            shard->pos.y = state->floor_y;
            state->vel.x = Random_FloatSigned(0.1f, 0.05f);
            state->vel.z = Random_FloatSigned(0.1f, 0.05f);
            state->vel.y *= -0.5f;
            Sfx_PlayGlassShatter(sfx_pos);
        }
        shard->sub_state += 1;
    }

    if (state->life_ticks > 0) {
        state->life_ticks -= 1;
    } else {
        shard->state_flags |= 0x1U;
    }
}
