/* Modular unit player/twine_visual_component: TwineVisualComponent_SetRenderFlags, TwineVisualComponent_ClearRenderFlags, TwineVisualComponent_ResetMotionMetrics. */

#include "game_api.h"
#include "player/player_and_weapons.h"

u32 TwineVisualComponent_SetRenderFlags(void *visual) {
    PropActor *actor = visual;
    u32 flags = actor->render_flags | 0xF0U;

    actor->render_flags = flags;
    return flags;
}

u32 TwineVisualComponent_ClearRenderFlags(void *visual) {
    PropActor *actor = visual;
    u32 flags = actor->render_flags & ~0xF0U;

    actor->render_flags = flags;
    return flags;
}

void *TwineVisualComponent_ResetMotionMetrics(void *visual) {
    TwineVisualComponent *comp = visual;
    TwineMotionMetrics *metrics = comp->motion_metrics;
    s32 i;

    for (i = 0; i < 6; i++) {
        metrics->primary_channels[i] = 0U;
    }
    for (i = 0; i < 3; i++) {
        metrics->secondary_channels[i] = 0U;
    }
    return metrics;
}
