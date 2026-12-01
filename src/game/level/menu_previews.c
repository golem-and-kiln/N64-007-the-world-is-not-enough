/* Modular unit level/menu_previews: MenuPreview_DestroyActor, MenuPreview_InitCamera, MenuPreview_ClearActor and helpers. */

#include "game_api.h"
#include "level/stage_lookup_tables.h"

void MenuPreview_DestroyActor(void) {
    StageMenuContext *menu_ctx = StageMenu_GetContext();
    StageMenuActor *actor = StageMenu_GetPreviewActor();

    if (actor != NULL) {
        if (menu_ctx->text_alpha != 0xFFU) {
            ListNode_Unlink(actor);
            StageMenu_SetPreviewActor(NULL);
            actor->state_flags |= 1U;
            return;
        }
        actor->tint_a = 0xFFU;
        if ((StageMpSubmenuMode)gMenu_DrawCharacterOrWeaponRow_State == STAGE_MP_LIST_CHARACTER) {
            actor->rot.y += 34.133335f;
        }
    }
}

void MenuPreview_InitCamera(void) {
    StagePlayerBodySlot **players = StageMenu_GetPlayerBodySlots();
    StageCameraSlot *cam_slot = StageMenu_GetPrimaryCameraSlot();
    u8 slot_idx = gStageMenu_ResetGlobalState_Buffer_1[0];

    gAnim_InitSystem_Flag = 1;
    gMenuPreview_InitCamera_Buffer[0] = 1U;
    if ((players[slot_idx] != NULL) && (StageMenu_GetPreviewCameraVisual() == NULL)) {
        StageMenuVisualComponent *visual = (OpaquePtr)(uintptr_t)(u32)((s32)Memory_AllocTagged(0x60, 0));

        StageMenu_SetPreviewCameraVisual(visual);
        if (visual != NULL) {
            VisualComponent_Init(StageMenu_VisualAsVoidPtrPtr(visual), 0);
            if (visual->motion_metrics == NULL) {
                visual->motion_metrics = (OpaquePtr)(uintptr_t)(u32)((s32)Memory_AllocTagged(0x68, 1));
                if (visual->motion_metrics == NULL) {
                    return;
                }
            }
            {
                StageMenuMotionExt *motion_ext = (StageMenuMotionExt *)visual->motion_metrics;
                motion_ext->primary_slot = 0U;
                motion_ext->secondary_slot = 0U;
            }
            if (cam_slot != NULL) {
                cam_slot->override_active = 1;
                cam_slot->flags |= 0x20U;
                cam_slot->room_list = visual;
            }
        }
    }
}

void MenuPreview_ClearActor(void) {
    StageMenuActor *actor = StageMenu_GetPreviewActor();

    gAnim_InitSystem_Flag = 0;
    if (actor != NULL) {
        ListNode_Unlink(actor);
        StageMenu_SetPreviewActor(NULL);
        actor->state_flags |= 1U;
    }
}

void MenuPreview_FreeCamera(void) {
    StageMenuVisualComponent *visual = StageMenu_GetPreviewCameraVisual();

    if (visual != NULL) {
        if (visual->motion_metrics != NULL) {
            Memory_FreeTagged(visual->motion_metrics, 1);
            visual->motion_metrics = NULL;
        }
        Memory_FreeTagged(visual, 0);
        StageMenu_SetPreviewCameraVisual(NULL);
    }
    gAnim_InitSystem_Flag = 0;
    gMenuPreview_InitCamera_Buffer[0] = 0U;
}
