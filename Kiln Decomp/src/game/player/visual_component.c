/* Modular unit player/visual_component: VisualComponent_SetDepthLayer, VisualComponent_SetBlendLayer. */

#include "game_api.h"
#include "player/player_and_weapons.h"

void VisualComponent_SetDepthLayer(void *visual, s16 layer_id) {
    PropActor *actor = visual;
    u32 base_flags = actor->render_flags & ~0xF0U;

    actor->render_flags = base_flags;
    switch ((VisualDepthLayer)layer_id) {
    case VISUAL_LAYER_PRIMARY:
        actor->render_flags = base_flags | 0x10U;
        break;
    case VISUAL_LAYER_SECONDARY:
        actor->render_flags = base_flags | 0x20U;
        break;
    case VISUAL_LAYER_TERTIARY:
        actor->render_flags = base_flags | 0x40U;
        break;
    case VISUAL_LAYER_QUATERNARY:
        actor->render_flags = base_flags | 0x80U;
        break;
    default:
        break;
    }
}

void VisualComponent_SetBlendLayer(void *visual, s32 layer_id) {
    PropActor *actor = visual;
    u32 base_flags = actor->render_flags & ~0xF0U;

    actor->render_flags = base_flags;
    switch ((VisualDepthLayer)layer_id) {
    case VISUAL_LAYER_PRIMARY:
        actor->render_flags = base_flags | 0xE0U;
        break;
    case VISUAL_LAYER_SECONDARY:
        actor->render_flags = base_flags | 0xD0U;
        break;
    case VISUAL_LAYER_TERTIARY:
        actor->render_flags = base_flags | 0xB0U;
        break;
    case VISUAL_LAYER_QUATERNARY:
        actor->render_flags = base_flags | 0x70U;
        break;
    default:
        break;
    }
}
