/* Modular unit player/moving_props: MovingProp_Spawn, MovingProp_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *MovingProp_Spawn(f32 *pos, void *rot, void *vel, s32 axis_mask, s32 unused_arg, u8 flag_id) {
    PropActor *actor = Actor_AllocAndInsertHead(0x10, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    Vec3f *rot_vel = rot;
    PropModelDef *prop_def = vel;

    (void)unused_arg;
    if (actor != NULL) {
        MovingPropState *state = actor->extra_state;

        actor->actor_type = PLAYER_ACTOR_TYPE_MOVING_PROP;
        state->trigger_flag = flag_id;
        if ((axis_mask & 1) != 0) {
            state->rot_vel.x = rot_vel->x;
        } else {
            state->rot_vel.x = 0.0f;
        }
        if ((axis_mask & 2) == 0) {
            state->rot_vel.y = 0.0f;
        } else {
            state->rot_vel.y = rot_vel->y;
        }
        if ((axis_mask & 4) == 0) {
            state->rot_vel.z = 0.0f;
        } else {
            state->rot_vel.z = rot_vel->z;
        }
        if (prop_def != NULL) {
            actor->prop_def = prop_def;
            actor->anim_frame = prop_def->default_frame;
            actor->radius = prop_def->radius;
        }
        actor->flags_5C |= 0x600U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 0U);
    }
    return actor;
}

void MovingProp_Update(void *entity) {
    PropActor *actor = entity;
    MovingPropState *state = actor->extra_state;
    u8 flag_idx = state->trigger_flag;

    if ((flag_idx == 0U) || (Player_GetStageFlag(flag_idx) == state->required_flag_val)) {
        actor->rot.x += state->rot_vel.x;
        actor->rot.y += state->rot_vel.y;
        actor->rot.z += state->rot_vel.z;
    }
}
