/* Modular unit input/actor: Actor_UpdateGroundStepOffset, Actor_GetTypeMaskBit, Actor_GetListHead and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Actor_UpdateGroundStepOffset(void *actor) {
    InputCutsceneActor *cs_actor = actor;
    InputCutsceneAnimState *anim;

    Anim_AdvanceActorPose(actor);
    anim = cs_actor->anim;
    anim->step_height = cs_actor->pos.y - anim->clip_distance_xz;
}

s32 Actor_GetTypeMaskBit(u8 actor_type) {
    switch ((InputActorTypeCode)actor_type) {
    case INPUT_ACTOR_TYPE_GUARD:
        return 0x10;
    case INPUT_ACTOR_TYPE_PLAYER:
        return 0x200;
    case INPUT_ACTOR_TYPE_RESERVED_4:
        return 0x22;
    case INPUT_ACTOR_TYPE_RESERVED_5:
        return 0x32;
    case INPUT_ACTOR_TYPE_RESERVED_8:
        return 0x800;
    case INPUT_ACTOR_TYPE_RESERVED_16:
        return 0;
    case INPUT_ACTOR_TYPE_RESERVED_32:
        return 0x08000000;
    default:
        return 0x210;
    }
}

s32 Actor_GetListHead(void) {
    return gCore_ActiveActorListHead;
}

void Actor_DestroyAll(void) {
    Projectile_ResetTrackingSlots();
    gCore_ActiveActorListHead = 0;
    gActor_DestroyAll_State = 0;
    gActor_DestroyAll_Counter = 0;
}

void Actor_UnloadAllModels(void) {
    WorldRoom_LinkDoorActors(NULL, (OpaquePtr)(uintptr_t)(u32)(gCore_ActiveActorListHead));
}
