/* Modular unit level/pause_overlay_actor: PauseOverlayActor_FadeIn, PauseOverlayActor_FadeOut, PauseOverlayActor_Spawn and helpers. */

#include "game_api.h"
#include "level/stage_actors.h"

s32 PauseOverlayActor_FadeIn(void *actor_state_ptr) {
    PauseOverlayActorStateData *state = (PauseOverlayActorStateData *)actor_state_ptr;
    StageMenuOverlayNode *bg = state->bg_overlay;
    StageMenuOverlayNode *panel0 = state->panel_overlays[0];
    s32 done = 1;
    u32 rgba;
    s32 r;
    s32 g;
    s32 b;
    s32 c;
    u32 packed;

    if (bg != NULL) {
        rgba = (u32)bg->color_rgba;
        if (((rgba >> 16) & 0xFFU) != 0x6BU) {
            r = (s32)((rgba >> 24) & 0xFFU) + 0x10;
            if (r >= 0x25) {
                r = 0x24;
            }
            g = (s32)((rgba >> 16) & 0xFFU) + 0x10;
            if (g >= 0x6C) {
                g = 0x6B;
            }
            b = (s32)((rgba >> 8) & 0xFFU) + 0x10;
            if (b >= 0x61) {
                b = 0x60;
            }
            done = 0;
            StageActors_SetStageOverlayRgba(bg,
                ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (rgba & 0xFFU));
        }
    }
    if (panel0 != NULL) {
        rgba = (u32)panel0->color_rgba;
        c = (s32)((rgba >> 24) & 0xFFU);
        if (c != 0xFF) {
            c += 0x10;
            if (c >= 0x100) {
                c = 0xFF;
            }
            packed = ((u32)c << 24) | ((u32)c << 16) | ((u32)c << 8) | 0xFFU;
            StageActors_SetStageOverlayRgba(state->panel_overlays[0], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[1], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[2], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[3], packed);
            done = 0;
        }
    }
    return done;
}

s32 PauseOverlayActor_FadeOut(void *actor_state_ptr) {
    PauseOverlayActorStateData *state = (PauseOverlayActorStateData *)actor_state_ptr;
    StageMenuOverlayNode *bg = state->bg_overlay;
    StageMenuOverlayNode *header = state->header_overlay;
    StageMenuOverlayNode *panel0 = state->panel_overlays[0];
    s32 done = 1;
    u32 rgba;
    s32 r;
    s32 g;
    s32 b;
    s32 c;
    u32 packed;

    if (bg != NULL) {
        rgba = (u32)bg->color_rgba;
        if (((rgba >> 16) & 0xFFU) != 0U) {
            r = (s32)((rgba >> 24) & 0xFFU) - 0x20;
            if (r < 0) {
                r = 0;
            } else if (r >= 0x25) {
                r = 0x24;
            }
            g = (s32)((rgba >> 16) & 0xFFU) - 0x20;
            if (g < 0) {
                g = 0;
            } else if (g >= 0x6C) {
                g = 0x6B;
            }
            b = (s32)((rgba >> 8) & 0xFFU) - 0x20;
            if (b < 0) {
                b = 0;
            } else if (b >= 0x61) {
                b = 0x60;
            }
            StageActors_SetStageOverlayRgba(bg,
                ((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | (rgba & 0xFFU));

            if (header != NULL) {
                rgba = (u32)header->color_rgba;
                c = (s32)((rgba >> 24) & 0xFFU) - 0x20;
                if (c < 0) {
                    c = 0;
                } else if (c >= 0x100) {
                    c = 0xFF;
                }
                StageActors_SetStageOverlayRgba(header,
                    ((u32)c << 24) | ((u32)c << 16) | ((u32)c << 8) | ((rgba >> 24) & 0xFFU));
            }
            done = 0;
        }
    }
    if (panel0 != NULL) {
        rgba = (u32)panel0->color_rgba;
        c = (s32)((rgba >> 24) & 0xFFU);
        if (c != 0) {
            c -= 0x20;
            if (c < 0) {
                c = 0;
            } else if (c >= 0x100) {
                c = 0xFF;
            }
            packed = ((u32)c << 24) | ((u32)c << 16) | ((u32)c << 8) | 0xFFU;
            StageActors_SetStageOverlayRgba(state->panel_overlays[0], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[1], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[2], packed);
            StageActors_SetStageOverlayRgba(state->panel_overlays[3], packed);
            done = 0;
        }
    }
    return done;
}

void *PauseOverlayActor_Spawn(s16 menu_slot) {
    StageActorObject *actor;
    PauseOverlayActorStateData *state;
    StageOverlayLayoutDesc *panel_descs;
    StageOverlayLayoutDesc *sub_descs;
    StageOverlayLayoutDesc *header_desc;
    StageOverlayLayoutDesc *bg_desc;
    u32 align_mode;
    s32 i;

    actor = (StageActorObject *)Actor_AllocAndInsertHead(0x28, 0, 0);
    if (actor == NULL) {
        return NULL;
    }
    actor->actor_type = (u16)STAGE_ACTOR_TYPE_PAUSE_OVERLAY_A;
    actor->state_code = (s16)PAUSE_OVERLAY_STATE_INIT;
    VisualComponent_SetDepthLayer(actor, (s32)(u16)menu_slot);

    state = (PauseOverlayActorStateData *)actor->ext_data;
    state->bg_overlay = NULL;
    state->unused_overlay = NULL;
    state->header_overlay = NULL;

    panel_descs = StageActors_GetPausePanelDescs();
    for (i = 0; i < 4; i++) {
        state->panel_overlays[i] = NULL;
        panel_descs[i].menu_slot = menu_slot;
        state->panel_overlays[i] = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(&panel_descs[i]);
    }

    sub_descs = StageActors_GetPauseSubDescs();
    for (i = 0; i < 2; i++) {
        state->sub_overlays[i] = NULL;
        sub_descs[i].menu_slot = menu_slot;
        state->sub_overlays[i] = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(&sub_descs[i]);
    }

    align_mode = (gStageMenu_BootConfig == 0) ? 5U : 4U;

    header_desc = StageActors_GetPauseHeaderDesc();
    header_desc->menu_slot = menu_slot;
    header_desc->align_packed = (header_desc->align_packed & 0x1FFFFFFFU) | (align_mode << 29);
    state->header_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(header_desc);

    bg_desc = StageActors_GetPauseBgDesc();
    bg_desc->menu_slot = menu_slot;
    bg_desc->align_packed = (bg_desc->align_packed & 0x1FFFFFFFU) | (align_mode << 29);
    state->bg_overlay = (StageMenuOverlayNode *)OverlayElement_CreateFromDesc(bg_desc);

    return actor;
}

void PauseOverlayActor_Update(void *actor_state_ptr, void *actor_ptr) {
    PauseOverlayActorStateData *state = (PauseOverlayActorStateData *)actor_state_ptr;
    StageActorObject *actor = (StageActorObject *)actor_ptr;

    switch ((PauseOverlayActorState)actor->state_code) {
    case PAUSE_OVERLAY_STATE_INIT:
        actor->state_code = (s16)PAUSE_OVERLAY_STATE_FADE_OUT;
        break;
    case PAUSE_OVERLAY_STATE_FADE_OUT:
        if ((PauseOverlayActor_FadeOut(state) & 0xFF) != 0) {
            TwineStageActor_SetStateCode(actor, (s16)PAUSE_OVERLAY_STATE_HIDDEN);
        }
        break;
    case PAUSE_OVERLAY_STATE_HIDDEN:
        break;
    case PAUSE_OVERLAY_STATE_FADE_IN:
        if ((PauseOverlayActor_FadeIn(state) & 0xFF) != 0) {
            TwineStageActor_SetStateCode(actor, (s16)PAUSE_OVERLAY_STATE_VISIBLE);
        }
        break;
    case PAUSE_OVERLAY_STATE_VISIBLE:
        break;
    default:
        break;
    }
}

void PauseOverlayActor_FreeElements(void *actor_state_ptr) {
    PauseOverlayActorStateData *state = (PauseOverlayActorStateData *)actor_state_ptr;
    s32 i;

    if (state->bg_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->bg_overlay);
    }
    if (state->header_overlay != NULL) {
        TwineListNode_UnlinkAndNotify(state->header_overlay);
    }
    for (i = 0; i < 4; i++) {
        if (state->panel_overlays[i] != NULL) {
            TwineListNode_UnlinkAndNotify(state->panel_overlays[i]);
        }
    }
    for (i = 0; i < 2; i++) {
        if (state->sub_overlays[i] != NULL) {
            TwineListNode_UnlinkAndNotify(state->sub_overlays[i]);
        }
    }
}
