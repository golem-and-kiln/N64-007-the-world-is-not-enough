/* Modular unit player/anim_props: AnimProp_Spawn, AnimProp_TriggerAnim, AnimProp_Update. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void *AnimProp_Spawn(f32 *pos, void *rot, void *anim_def, s16 entity_type) {
    PropActor *actor = Actor_AllocAndInsertHead(8, (s32)(uintptr_t)(pos), (s32)(uintptr_t)(rot));
    PropSpawnDesc *desc = anim_def;

    if (actor != NULL) {
        AnimPropState *state = actor->extra_state;
        u32 packed;

        actor->actor_type = (u16)entity_type;
        packed = (state->packed_model_bank & 0xFFFFFU) | ((u32)(*desc->bank_id_ptr) << 20);
        state->packed_model_bank = (packed & 0xFFF0000FU) | ((u32)desc->model_id << 4);
        state->trigger_flag = (u8)desc->param_2C;
        state->base_variant = (u8)desc->param_2E;
        ModelAsset_AttachToActor(actor, (s32)desc->model_id, (s32)(*desc->bank_id_ptr));
        actor->sub_state = 0;
        actor->flags_5C |= 0x600U;
        WorldRoom_AssignActorToRoom(Player_GetBootRoomList(), actor, 1U);
    }
    return actor;
}

void AnimProp_TriggerAnim(void *entity) {
    PropActor *actor = entity;
    AnimPropState *state = actor->extra_state;
    u32 packed = state->packed_model_bank;
    s16 variant_offset = (s16)(state->base_variant ^ (Player_GetStageFlag(state->trigger_flag) & 1U));

    ModelAsset_AttachToActor(actor, (s32)(((packed >> 4) & 0xFFFFU) + (u32)(u16)variant_offset), (s32)(s16)(packed >> 20));
}

void AnimProp_Update(void *entity) {
    PropActor *actor = entity;
    AnimPropState *state = actor->extra_state;
    u32 packed;
    u8 flag_idx;

    switch ((AnimPropStateMode)actor->sub_state) {
    case ANIM_PROP_STATE_IDLE:
        if (TwineRandom_Range(0x78U) == 0U) {
            actor->sub_state = ANIM_PROP_STATE_ACTIVE;
        }
        if (TwineRandom_Range(0x3CU) == 0U) {
            flag_idx = state->trigger_flag;
            if (flag_idx != 0U) {
                Player_SetStageFlag(flag_idx, 0U);
            }
            packed = state->packed_model_bank;
            ModelAsset_AttachToActor(actor, (s32)(((packed >> 4) & 0xFFFFU) + 1U), (s32)(s16)(packed >> 20));
            actor->sub_state = ANIM_PROP_STATE_FLASH_A;
        }
        break;
    case ANIM_PROP_STATE_FLASH_A:
        if (TwineRandom_Range(7U) == 0U) {
            flag_idx = state->trigger_flag;
            if (flag_idx != 0U) {
                Player_SetStageFlag(flag_idx, 1U);
            }
            packed = state->packed_model_bank;
            ModelAsset_AttachToActor(actor, (s32)((packed >> 4) & 0xFFFFU), (s32)(s16)(packed >> 20));
            actor->sub_state = ANIM_PROP_STATE_IDLE;
        }
        break;
    case ANIM_PROP_STATE_ACTIVE:
        if (TwineRandom_Range(7U) != 0U) {
            flag_idx = state->trigger_flag;
            if (flag_idx != 0U) {
                Player_SetStageFlag(flag_idx, 0U);
            }
            packed = state->packed_model_bank;
            ModelAsset_AttachToActor(actor, (s32)(((packed >> 4) & 0xFFFFU) + 1U), (s32)(s16)(packed >> 20));
            actor->sub_state = ANIM_PROP_STATE_FLASH_B;
        }
        if (TwineRandom_Range(5U) == 0U) {
            actor->sub_state = ANIM_PROP_STATE_IDLE;
        }
        break;
    case ANIM_PROP_STATE_FLASH_B:
        flag_idx = state->trigger_flag;
        if (flag_idx != 0U) {
            Player_SetStageFlag(flag_idx, 1U);
        }
        packed = state->packed_model_bank;
        ModelAsset_AttachToActor(actor, (s32)((packed >> 4) & 0xFFFFU), (s32)(s16)(packed >> 20));
        actor->sub_state = ANIM_PROP_STATE_ACTIVE;
        break;
    default:
        break;
    }
}
