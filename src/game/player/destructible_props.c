/* Modular unit player/destructible_props: Destructible_Spawn, Destructible_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *Destructible_Spawn(f32 *pos, void *rot, void *prop_def, void *room) {
    PropActor *actor = Actor_AllocAndInsertHead(0x50, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropModelDef *model_def = prop_def;
    PropSpawnDesc *desc = room;

    if (actor != NULL) {
        SwitchPropState *state = actor->extra_state;

        state->flags_4C &= ~0x40U;
        switch ((PropCategoryId)desc->model_info->prop_category) {
        case PROP_CATEGORY_DESTRUCTIBLE_A:
            actor->actor_type = PLAYER_ACTOR_TYPE_DESTRUCTIBLE_ALT;
            break;
        case PROP_CATEGORY_DESTRUCTIBLE_B:
            Player_SetGlobalSwitchRenderFlag(1U);
            actor->actor_type = PLAYER_ACTOR_TYPE_DESTRUCTIBLE_PROP;
            break;
        default:
            break;
        }
        if (model_def != NULL) {
            actor->prop_def = model_def;
            actor->anim_frame = model_def->default_frame;
            actor->radius = model_def->radius;
        }
        state->target_flag = desc->param_2C;
        state->sfx_or_cond_flag = desc->param_2E;
        state->trigger_mask = (u32)Actor_GetTypeMaskBit((u8)desc->param_34);
        actor->sub_state = 0;
        actor->weapon_state = 0;
        actor->flags_5C |= 0x600U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void Destructible_Update(void *entity) {
    PropActor *actor = entity;
    SwitchPropState *state = actor->extra_state;
    u16 flag_idx;

    if (state->toggle_model_flag == 1U) {
        u8 flag_val = Player_GetStageFlag(state->target_flag);

        if (flag_val < 2U) {
            ModelAsset_AttachToActor(actor, (s32)(state->base_model_id + flag_val), (s32)state->bank_id);
        }
    }
    if ((actor->state_flags & 0x100000U) != 0U) {
        actor->state_flags = 0U;
    }
    switch ((DestructibleStateMode)actor->sub_state) {
    case DESTRUCTIBLE_STATE_IDLE:
        if ((actor->state_flags & state->trigger_mask) != 0U) {
            actor->sub_state = DESTRUCTIBLE_STATE_TRIGGERED;
            flag_idx = state->target_flag;
            if (flag_idx != 0U) {
                Player_SetStageFlag(flag_idx, 2U);
            }
        }
        break;
    case DESTRUCTIBLE_STATE_TRIGGERED:
        flag_idx = state->target_flag;
        if (flag_idx != 0U) {
            Player_SetStageFlag(flag_idx, 1U);
        }
        if (state->sfx_or_cond_flag != 0U) {
            Player_PlaySfxAtVec3((s32)state->sfx_or_cond_flag, &actor->pos);
        }
        actor->sub_state = DESTRUCTIBLE_STATE_COOLDOWN;
        break;
    case DESTRUCTIBLE_STATE_COOLDOWN:
        flag_idx = state->target_flag;
        if (flag_idx != 0U) {
            Player_SetStageFlag(flag_idx, 0U);
        }
        if ((actor->state_flags & state->trigger_mask) == 0U) {
            actor->sub_state = DESTRUCTIBLE_STATE_IDLE;
        }
        break;
    default:
        break;
    }
    actor->state_flags &= 1U;
}
