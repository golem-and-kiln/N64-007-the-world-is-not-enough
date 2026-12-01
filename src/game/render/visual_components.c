/* Modular unit render/visual_components: VisualComponent_Init, VisualComponent_Alloc. */

#include "game_api.h"
#include "render/models_and_anim.h"

void VisualComponent_Init(void ** visual, s32 flags) {
    RenderVisualComponent *comp = Render_PtrAsVisual(visual);
    comp->next = NULL;
    comp->prev = NULL;
    comp->child_head = NULL;
    comp->child_tail = NULL;
    comp->ext = NULL;
    comp->sibling_or_room = Render_PtrAsVisual(Render_S32AsPtr(flags));
    comp->prop_next = NULL;
    comp->anim_state = NULL;
    comp->mesh_def = NULL;
    comp->pos.z = 0.0f;
    comp->pos.y = 0.0f;
    comp->pos.x = 0.0f;
    comp->rot.z = 0.0f;
    comp->rot.y = 0.0f;
    comp->rot.x = 0.0f;
    comp->hdr.flags_raw &= 0xFFFF0003U;
    comp->motion_flags &= 0x7FFFFFU;
    comp->motion_flags &= 0xFF81FFFFU;
}

void * VisualComponent_Alloc(s32 flags, s32 is_extended) {
    RenderVisualComponent *comp;
    if ((is_extended & 0xFF) == 0) {
        comp = Render_PtrAsVisual(Render_AllocTaggedPtr(0x60, 0));
        VisualComponent_Init(Render_PtrAsVoidPtrSlot(comp), flags);
        return comp;
    }
    comp = Render_PtrAsVisual(Render_AllocTaggedPtr(0xC8, 0));
    VisualComponent_Init(Render_PtrAsVoidPtrSlot(comp), flags);
    comp->ext = Render_GetExtendedBlock(comp);
    comp->ext->bone_mtx_ptr = NULL;
    comp->ext->portal_links = NULL;
    comp->ext->floor_plane_y = -500.0f;
    return comp;
}
