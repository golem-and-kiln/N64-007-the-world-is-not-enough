/* Extended stack-arg bridges (>4 arguments on N64 o32 ABI) */
#include "common.h"
#include "semantic_bridge.h"

extern void Anim_BuildActorBoneMatrices(void * actor, void * camera_mtx, void * model, s32 flags, s32 unused_param, u8 draw_mode);
void bridge_Anim_BuildActorBoneMatrices(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_camera_mtx = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_model = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_flags = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_unused_param = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_draw_mode = (u8)w_5;
    Anim_BuildActorBoneMatrices(arg_0_actor, arg_1_camera_mtx, arg_2_model, arg_3_flags, arg_4_unused_param, arg_5_draw_mode);
}

extern void Anim_BlendActorTwoClips(void * actor, u32 clip_a, u32 clip_b, f32 blend_t, f32 weight);
void bridge_Anim_BlendActorTwoClips(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    u32 arg_1_clip_a = (u32)(ctx->r5);
    u32 arg_2_clip_b = (u32)(ctx->r6);
    f32 arg_3_blend_t = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_weight = *(float *)&w_4;
    Anim_BlendActorTwoClips(arg_0_actor, arg_1_clip_a, arg_2_clip_b, arg_3_blend_t, arg_4_weight);
}

extern void Anim_InterpolateTwoFrames(void * out_pose, u32 clip_id, u16 frame_a, u16 frame_b, f32 blend_t, u32 loop_flag);
void bridge_Anim_InterpolateTwoFrames(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_pose = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    u32 arg_1_clip_id = (u32)(ctx->r5);
    u16 arg_2_frame_a = (u16)(ctx->r6);
    u16 arg_3_frame_b = (u16)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_blend_t = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u32 arg_5_loop_flag = (u32)w_5;
    Anim_InterpolateTwoFrames(arg_0_out_pose, arg_1_clip_id, arg_2_frame_a, arg_3_frame_b, arg_4_blend_t, arg_5_loop_flag);
}

extern void Render_SetupPlayerViewport(s32 player_idx, s32 viewport_idx, s32 width, s32 height, u8 split_mode);
void bridge_Render_SetupPlayerViewport(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_player_idx = (s32)(ctx->r4);
    s32 arg_1_viewport_idx = (s32)(ctx->r5);
    s32 arg_2_width = (s32)(ctx->r6);
    s32 arg_3_height = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_split_mode = (u8)w_4;
    Render_SetupPlayerViewport(arg_0_player_idx, arg_1_viewport_idx, arg_2_width, arg_3_height, arg_4_split_mode);
}

extern void Matrix_SetScaleTranslateF(void * mtx, f32 x, f32 y, f32 z, f32 scale);
void bridge_Matrix_SetScaleTranslateF(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_mtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_x = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_y = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_z = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_scale = *(float *)&w_4;
    Matrix_SetScaleTranslateF(arg_0_mtx, arg_1_x, arg_2_y, arg_3_z, arg_4_scale);
}

extern void ModelRender_DrawHeldProp(void * dl_ctx, void * actor, void * camera_mtx, void * model_data, s32 pass_mode);
void bridge_ModelRender_DrawHeldProp(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_dl_ctx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_actor = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_camera_mtx = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_model_data = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_pass_mode = (s32)w_4;
    ModelRender_DrawHeldProp(arg_0_dl_ctx, arg_1_actor, arg_2_camera_mtx, arg_3_model_data, arg_4_pass_mode);
}

extern void Matrix_SetRotationYTranslateF(void * mtx, f32 x, f32 y, f32 z, void * angle_rad);
void bridge_Matrix_SetRotationYTranslateF(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_mtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_x = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_y = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_z = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_angle_rad = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    Matrix_SetRotationYTranslateF(arg_0_mtx, arg_1_x, arg_2_y, arg_3_z, arg_4_angle_rad);
}

extern int32_t Pak_QueueAsyncRequest(u16 cmd, void * pfs, s32 file_no, void * company_code, void * game_code, s32 data_size, void * buffer, void * out_status);
void bridge_Pak_QueueAsyncRequest(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u16 arg_0_cmd = (u16)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pfs = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_file_no = (s32)(ctx->r6);
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_company_code = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_game_code = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_data_size = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_buffer = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    void * arg_7_out_status = (w_7 != 0u) ? (void *)(rdram + (w_7 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Pak_QueueAsyncRequest(arg_0_cmd, arg_1_pfs, arg_2_file_no, arg_3_company_code, arg_4_game_code, arg_5_data_size, arg_6_buffer, arg_7_out_status);
}

extern int32_t Light_CollectAffectingLights(void * room_list, void * pos, void * out_lights, void * out_dirs, void * out_colors, s32 max_lights, s32 mask, s32 room_id, s32 flags);
void bridge_Light_CollectAffectingLights(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_room_list = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_out_lights = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_dirs = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_colors = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_max_lights = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_mask = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_room_id = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_flags = (s32)w_8;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Light_CollectAffectingLights(arg_0_room_list, arg_1_pos, arg_2_out_lights, arg_3_out_dirs, arg_4_out_colors, arg_5_max_lights, arg_6_mask, arg_7_room_id, arg_8_flags);
}

extern void Actor_NotifyRadius(void * room_actors, s32 event_type, s32 flags, void * origin, f32 radius, s32 sender);
void bridge_Actor_NotifyRadius(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_room_actors = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_event_type = (s32)(ctx->r5);
    s32 arg_2_flags = (s32)(ctx->r6);
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_origin = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_radius = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_sender = (s32)w_5;
    Actor_NotifyRadius(arg_0_room_actors, arg_1_event_type, arg_2_flags, arg_3_origin, arg_4_radius, arg_5_sender);
}

extern int32_t Font_MeasureWrappedTextHeight(s32 text_ptr, u16 max_width, u16 flags, s32 font_id, s32 line_spacing);
void bridge_Font_MeasureWrappedTextHeight(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_text_ptr = (s32)(ctx->r4);
    u16 arg_1_max_width = (u16)(ctx->r5);
    u16 arg_2_flags = (u16)(ctx->r6);
    s32 arg_3_font_id = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_line_spacing = (s32)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Font_MeasureWrappedTextHeight(arg_0_text_ptr, arg_1_max_width, arg_2_flags, arg_3_font_id, arg_4_line_spacing);
}

extern void OverlayElement_SetupSecondary(u8 element_slot, u16 x, u16 y, u16 width, u16 alpha);
void bridge_OverlayElement_SetupSecondary(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u8 arg_0_element_slot = (u8)(ctx->r4);
    u16 arg_1_x = (u16)(ctx->r5);
    u16 arg_2_y = (u16)(ctx->r6);
    u16 arg_3_width = (u16)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_alpha = (u16)w_4;
    OverlayElement_SetupSecondary(arg_0_element_slot, arg_1_x, arg_2_y, arg_3_width, arg_4_alpha);
}

extern void Menu_SetSplitWidgetFocus(u16 active_widget, u16 inactive_widget, void * unused_a, void * unused_b, u16 focus_state, u16 blur_state);
void bridge_Menu_SetSplitWidgetFocus(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u16 arg_0_active_widget = (u16)(ctx->r4);
    u16 arg_1_inactive_widget = (u16)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_unused_a = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_unused_b = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_focus_state = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_blur_state = (u16)w_5;
    Menu_SetSplitWidgetFocus(arg_0_active_widget, arg_1_inactive_widget, arg_2_unused_a, arg_3_unused_b, arg_4_focus_state, arg_5_blur_state);
}

extern void Menu_SetWidgetFocusWithLabel(void * unused_a, u16 widget, void * unused_b, void * unused_c, u16 unused_d, u16 focus_state);
void bridge_Menu_SetWidgetFocusWithLabel(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_unused_a = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    u16 arg_1_widget = (u16)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_unused_b = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_unused_c = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_unused_d = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_focus_state = (u16)w_5;
    Menu_SetWidgetFocusWithLabel(arg_0_unused_a, arg_1_widget, arg_2_unused_b, arg_3_unused_c, arg_4_unused_d, arg_5_focus_state);
}

extern int32_t IndexedContainer_Init(void * container, void * entries, u16 total_bytes, s8 initial_flag, u16 pos_x, u8 pos_y, u8 row_height, u8 max_rows, u8 visible_rows, void * on_draw, void * on_select);
void bridge_IndexedContainer_Init(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_container = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_entries = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    u16 arg_2_total_bytes = (u16)(ctx->r6);
    s8 arg_3_initial_flag = (s8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_pos_x = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_pos_y = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_row_height = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u8 arg_7_max_rows = (u8)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u8 arg_8_visible_rows = (u8)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    void * arg_9_on_draw = (w_9 != 0u) ? (void *)(rdram + (w_9 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    void * arg_10_on_select = (w_10 != 0u) ? (void *)(rdram + (w_10 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)IndexedContainer_Init(arg_0_container, arg_1_entries, arg_2_total_bytes, arg_3_initial_flag, arg_4_pos_x, arg_5_pos_y, arg_6_row_height, arg_7_max_rows, arg_8_visible_rows, arg_9_on_draw, arg_10_on_select);
}

extern void Camera_BuildPerspectiveMatrix(void * out_mtx, void * out_persp_norm, f32 fovy, f32 aspect, f32 near_plane, f32 far_plane, f32 scale);
void bridge_Camera_BuildPerspectiveMatrix(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_mtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_out_persp_norm = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_2_fovy = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_aspect = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_near_plane = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_far_plane = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_scale = *(float *)&w_6;
    Camera_BuildPerspectiveMatrix(arg_0_out_mtx, arg_1_out_persp_norm, arg_2_fovy, arg_3_aspect, arg_4_near_plane, arg_5_far_plane, arg_6_scale);
}

extern void Camera_PushPerspectiveMatrix(void * out_n64_mtx, void * out_persp_norm, f32 fovy, f32 aspect, f32 near_plane, f32 far_plane, f32 scale);
void bridge_Camera_PushPerspectiveMatrix(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_n64_mtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_out_persp_norm = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_2_fovy = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_aspect = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_near_plane = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_far_plane = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_scale = *(float *)&w_6;
    Camera_PushPerspectiveMatrix(arg_0_out_n64_mtx, arg_1_out_persp_norm, arg_2_fovy, arg_3_aspect, arg_4_near_plane, arg_5_far_plane, arg_6_scale);
}

extern void Render_WriteScaledVertex(void * out_vtx, s32 pos_array, s32 uv_array, s32 color_array, s32 pos_idx, s32 color_idx, s32 uv_idx, f32 scale);
void bridge_Render_WriteScaledVertex(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_vtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_pos_array = (s32)(ctx->r5);
    s32 arg_2_uv_array = (s32)(ctx->r6);
    s32 arg_3_color_array = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_pos_idx = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_color_idx = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_uv_idx = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    f32 arg_7_scale = *(float *)&w_7;
    Render_WriteScaledVertex(arg_0_out_vtx, arg_1_pos_array, arg_2_uv_array, arg_3_color_array, arg_4_pos_idx, arg_5_color_idx, arg_6_uv_idx, arg_7_scale);
}

extern void Render_EmitTextureLoadCommands(void * tex_info, void * dl_ptr, s32 tile_mode, void * tex_table, s32 flags);
void bridge_Render_EmitTextureLoadCommands(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_tex_info = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_dl_ptr = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_tile_mode = (s32)(ctx->r6);
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_tex_table = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_flags = (s32)w_4;
    Render_EmitTextureLoadCommands(arg_0_tex_info, arg_1_dl_ptr, arg_2_tile_mode, arg_3_tex_table, arg_4_flags);
}

extern void Render_EmitCombineAndBlendMode(void * mat_cmd, void * dl_ptr, u32 blend_mode, s32 unused_arg, void * tex_table, u8 flags, void * out_state);
void bridge_Render_EmitCombineAndBlendMode(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_mat_cmd = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_dl_ptr = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    u32 arg_2_blend_mode = (u32)(ctx->r6);
    s32 arg_3_unused_arg = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_tex_table = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_flags = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_out_state = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    Render_EmitCombineAndBlendMode(arg_0_mat_cmd, arg_1_dl_ptr, arg_2_blend_mode, arg_3_unused_arg, arg_4_tex_table, arg_5_flags, arg_6_out_state);
}

extern void Render_BuildMaterialDisplayList(void * cmd_stream, void * pos_data, void * uv_data, void * color_data, s32 mat_flags, f32 vtx_scale, s32 vtx_buf, s32 dl_buf, s32 pass_mode, void * out_vtx_used, void * out_dl_used);
void bridge_Render_BuildMaterialDisplayList(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_cmd_stream = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos_data = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_uv_data = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_color_data = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_mat_flags = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_vtx_scale = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_vtx_buf = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_dl_buf = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_pass_mode = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    void * arg_9_out_vtx_used = (w_9 != 0u) ? (void *)(rdram + (w_9 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    void * arg_10_out_dl_used = (w_10 != 0u) ? (void *)(rdram + (w_10 & SEMANTIC_RDRAM_MASK)) : NULL;
    Render_BuildMaterialDisplayList(arg_0_cmd_stream, arg_1_pos_data, arg_2_uv_data, arg_3_color_data, arg_4_mat_flags, arg_5_vtx_scale, arg_6_vtx_buf, arg_7_dl_buf, arg_8_pass_mode, arg_9_out_vtx_used, arg_10_out_dl_used);
}

extern void Camera_BuildEulerTransformMatrix(void * out_mtx, f32 rot_x, f32 rot_y, f32 rot_z, f32 pos_x, f32 pos_y, f32 pos_z);
void bridge_Camera_BuildEulerTransformMatrix(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_mtx = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_rot_x = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_rot_y = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_rot_z = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_pos_x = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_pos_y = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_pos_z = *(float *)&w_6;
    Camera_BuildEulerTransformMatrix(arg_0_out_mtx, arg_1_rot_x, arg_2_rot_y, arg_3_rot_z, arg_4_pos_x, arg_5_pos_y, arg_6_pos_z);
}

extern void Render_SubmitSkinnedMesh(void * visual_slot, s32 bone_state, void * actor, void * camera, s32 alpha_override);
void bridge_Render_SubmitSkinnedMesh(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_visual_slot = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_bone_state = (s32)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_actor = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_camera = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_alpha_override = (s32)w_4;
    Render_SubmitSkinnedMesh(arg_0_visual_slot, arg_1_bone_state, arg_2_actor, arg_3_camera, arg_4_alpha_override);
}

extern void Render_EmitHudQuad(void * dl_cursor, s32 tex_data, s32 tex_fmt, s32 clamp_mode, u32 width, s32 height, s32 unused_arg, u32 tex_w, u32 tex_h, u32 u0, u32 v0, u32 v1, f32 pos_x, f32 pos_y);
void bridge_Render_EmitHudQuad(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_dl_cursor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_tex_data = (s32)(ctx->r5);
    s32 arg_2_tex_fmt = (s32)(ctx->r6);
    s32 arg_3_clamp_mode = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u32 arg_4_width = (u32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_height = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_unused_arg = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u32 arg_7_tex_w = (u32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u32 arg_8_tex_h = (u32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u32 arg_9_u0 = (u32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    u32 arg_10_v0 = (u32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    u32 arg_11_v1 = (u32)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    f32 arg_12_pos_x = *(float *)&w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    f32 arg_13_pos_y = *(float *)&w_13;
    Render_EmitHudQuad(arg_0_dl_cursor, arg_1_tex_data, arg_2_tex_fmt, arg_3_clamp_mode, arg_4_width, arg_5_height, arg_6_unused_arg, arg_7_tex_w, arg_8_tex_h, arg_9_u0, arg_10_v0, arg_11_v1, arg_12_pos_x, arg_13_pos_y);
}

extern void Render_EmitTransformedHudQuad(void * dl_cursor, s32 tex_data, s32 tex_fmt, s32 clamp_mode, s32 width, s32 height, s32 unused_a, s32 unused_b, s32 unused_c, s32 unused_d, u32 tex_w, u32 tex_h, u32 u0, u32 v0, f32 pos_x, f32 pos_y);
void bridge_Render_EmitTransformedHudQuad(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_dl_cursor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_tex_data = (s32)(ctx->r5);
    s32 arg_2_tex_fmt = (s32)(ctx->r6);
    s32 arg_3_clamp_mode = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_width = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_height = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_unused_a = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_unused_b = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_unused_c = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s32 arg_9_unused_d = (s32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    u32 arg_10_tex_w = (u32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    u32 arg_11_tex_h = (u32)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    u32 arg_12_u0 = (u32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    u32 arg_13_v0 = (u32)w_13;
    uint32_t sp_14 = (uint32_t)ctx->r29 + 56u;
    uint32_t w_14 = N64_MEM_W(rdram, sp_14);
    f32 arg_14_pos_x = *(float *)&w_14;
    uint32_t sp_15 = (uint32_t)ctx->r29 + 60u;
    uint32_t w_15 = N64_MEM_W(rdram, sp_15);
    f32 arg_15_pos_y = *(float *)&w_15;
    Render_EmitTransformedHudQuad(arg_0_dl_cursor, arg_1_tex_data, arg_2_tex_fmt, arg_3_clamp_mode, arg_4_width, arg_5_height, arg_6_unused_a, arg_7_unused_b, arg_8_unused_c, arg_9_unused_d, arg_10_tex_w, arg_11_tex_h, arg_12_u0, arg_13_v0, arg_14_pos_x, arg_15_pos_y);
}

extern int32_t WorldRoom_TraceNextRoom(void * actor, void * start_room, void * end_pos, void * out_hit_pos, void * out_normal);
void bridge_WorldRoom_TraceNextRoom(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_room = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_end_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_hit_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_normal = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)WorldRoom_TraceNextRoom(arg_0_actor, arg_1_start_room, arg_2_end_pos, arg_3_out_hit_pos, arg_4_out_normal);
}

extern int32_t Model_TestTriangleFrustumPlane(void * vtx_a, void * vtx_b, void * vtx_c, f32 unused_min, f32 max_z, f32 unused_x, f32 unused_y);
void bridge_Model_TestTriangleFrustumPlane(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_vtx_a = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_vtx_b = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vtx_c = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_unused_min = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_max_z = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_unused_x = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_unused_y = *(float *)&w_6;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Model_TestTriangleFrustumPlane(arg_0_vtx_a, arg_1_vtx_b, arg_2_vtx_c, arg_3_unused_min, arg_4_max_z, arg_5_unused_x, arg_6_unused_y);
}

extern int32_t Math_Solve3x3LinearSystem(void * rhs_vec, s32 col_x, s32 col_y, s32 col_z, void * out_vec);
void bridge_Math_Solve3x3LinearSystem(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_rhs_vec = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_col_x = (s32)(ctx->r5);
    s32 arg_2_col_y = (s32)(ctx->r6);
    s32 arg_3_col_z = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_vec = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Math_Solve3x3LinearSystem(arg_0_rhs_vec, arg_1_col_x, arg_2_col_y, arg_3_col_z, arg_4_out_vec);
}

extern int32_t Math_EvaluatePolynomial(s32 degree, void * x_samples, void * y_samples, f32 x_eval, f32 unused_eps);
void bridge_Math_EvaluatePolynomial(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_degree = (s32)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_x_samples = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_y_samples = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_x_eval = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_unused_eps = *(float *)&w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Math_EvaluatePolynomial(arg_0_degree, arg_1_x_samples, arg_2_y_samples, arg_3_x_eval, arg_4_unused_eps);
}

extern void Spline_EvaluateHermite(void * p0, void * p1, void * t0, void * t1, f32 u, void * out_pos);
void bridge_Spline_EvaluateHermite(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_p0 = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_p1 = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_t0 = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_t1 = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_u = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_pos = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    Spline_EvaluateHermite(arg_0_p0, arg_1_p1, arg_2_t0, arg_3_t1, arg_4_u, arg_5_out_pos);
}

extern void Spline_InitCubicForwardDiff(void * p0, void * p1, void * p2, void * p3, s32 step_count, void * out_state);
void bridge_Spline_InitCubicForwardDiff(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_p0 = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_p1 = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_p2 = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_p3 = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_step_count = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_state = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    Spline_InitCubicForwardDiff(arg_0_p0, arg_1_p1, arg_2_p2, arg_3_p3, arg_4_step_count, arg_5_out_state);
}

extern int32_t Collision_TestSegmentTriangle(void * seg_start, void * seg_end, void * vtx_a, void * vtx_b, void * vtx_c);
void bridge_Collision_TestSegmentTriangle(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_seg_start = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_seg_end = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vtx_a = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_vtx_b = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vtx_c = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_TestSegmentTriangle(arg_0_seg_start, arg_1_seg_end, arg_2_vtx_a, arg_3_vtx_b, arg_4_vtx_c);
}

extern int32_t Collision_TestBoxPlaneMax(void * box_min, void * box_max, void * edge_dir, void * plane, f32 margin);
void bridge_Collision_TestBoxPlaneMax(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_box_min = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_box_max = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_edge_dir = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_plane = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_margin = *(float *)&w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_TestBoxPlaneMax(arg_0_box_min, arg_1_box_max, arg_2_edge_dir, arg_3_plane, arg_4_margin);
}

extern int32_t Collision_TestBoxPlaneMin(void * box_min, void * box_max, void * edge_dir, void * plane, f32 margin);
void bridge_Collision_TestBoxPlaneMin(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_box_min = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_box_max = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_edge_dir = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_plane = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_margin = *(float *)&w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_TestBoxPlaneMin(arg_0_box_min, arg_1_box_max, arg_2_edge_dir, arg_3_plane, arg_4_margin);
}

extern int32_t Collision_TestSegmentSegment(void * box_a_min, void * box_a_max, void * seg_a_start, void * seg_a_dir, void * seg_b_start, void * seg_b_dir, f32 margin_a, f32 margin_b);
void bridge_Collision_TestSegmentSegment(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_box_a_min = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_box_a_max = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_seg_a_start = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_seg_a_dir = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_seg_b_start = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_seg_b_dir = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_margin_a = *(float *)&w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    f32 arg_7_margin_b = *(float *)&w_7;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_TestSegmentSegment(arg_0_box_a_min, arg_1_box_a_max, arg_2_seg_a_start, arg_3_seg_a_dir, arg_4_seg_b_start, arg_5_seg_b_dir, arg_6_margin_a, arg_7_margin_b);
}

extern void Camera_OrbitBehindTarget(void * target_pos, void * target_rot, void * camera, f32 lerp_factor, f32 orbit_dist);
void bridge_Camera_OrbitBehindTarget(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_target_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_target_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_camera = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_lerp_factor = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_orbit_dist = *(float *)&w_4;
    Camera_OrbitBehindTarget(arg_0_target_pos, arg_1_target_rot, arg_2_camera, arg_3_lerp_factor, arg_4_orbit_dist);
}

extern void Camera_SetViewportRect(void * camera, f32 x, f32 y, f32 width, f32 height, void * unused_ptr, f32 fov_y);
void bridge_Camera_SetViewportRect(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_camera = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_x = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_y = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_width = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_height = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_unused_ptr = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_fov_y = *(float *)&w_6;
    Camera_SetViewportRect(arg_0_camera, arg_1_x, arg_2_y, arg_3_width, arg_4_height, arg_5_unused_ptr, arg_6_fov_y);
}

extern int32_t Collision_IntersectRayTriangle(void * ray_origin, void * ray_end, void * vtx_a, void * vtx_b, void * vtx_c, void * out_hit_pos);
void bridge_Collision_IntersectRayTriangle(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_ray_origin = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_ray_end = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vtx_a = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_vtx_b = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vtx_c = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_hit_pos = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_IntersectRayTriangle(arg_0_ray_origin, arg_1_ray_end, arg_2_vtx_a, arg_3_vtx_b, arg_4_vtx_c, arg_5_out_hit_pos);
}

extern int32_t Collision_RaycastWorldAndActors(void * start_room, void * start_pos, void * end_pos, void * out_hit_pos, f32 radius, void * out_normal, void * ignore_actor, void * filter_flags);
void bridge_Collision_RaycastWorldAndActors(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_start_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_end_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_hit_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_radius = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_normal = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_ignore_actor = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    void * arg_7_filter_flags = (w_7 != 0u) ? (void *)(rdram + (w_7 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_RaycastWorldAndActors(arg_0_start_room, arg_1_start_pos, arg_2_end_pos, arg_3_out_hit_pos, arg_4_radius, arg_5_out_normal, arg_6_ignore_actor, arg_7_filter_flags);
}

extern int32_t Collision_RaycastActors(void * start_room, void * start_pos, void * end_pos, f32 radius, void * out_hit_pos, void * out_normal, s32 ignore_actor, s32 filter_flags);
void bridge_Collision_RaycastActors(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_start_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_end_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_radius = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_hit_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_normal = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_ignore_actor = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_filter_flags = (s32)w_7;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_RaycastActors(arg_0_start_room, arg_1_start_pos, arg_2_end_pos, arg_3_radius, arg_4_out_hit_pos, arg_5_out_normal, arg_6_ignore_actor, arg_7_filter_flags);
}

extern int32_t Collision_RaycastWorldFiltered(void * start_room, void * start_pos, void * end_pos, void * out_hit_pos, f32 radius, void * out_normal, void * ignore_actor, void * filter_flags);
void bridge_Collision_RaycastWorldFiltered(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_start_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_end_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_hit_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_radius = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_normal = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_ignore_actor = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    void * arg_7_filter_flags = (w_7 != 0u) ? (void *)(rdram + (w_7 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_RaycastWorldFiltered(arg_0_start_room, arg_1_start_pos, arg_2_end_pos, arg_3_out_hit_pos, arg_4_radius, arg_5_out_normal, arg_6_ignore_actor, arg_7_filter_flags);
}

extern int32_t Collision_IntersectSegmentTriangle(void * seg_start, void * seg_end, void * vtx_a, void * vtx_b, void * vtx_c, void * out_hit_pos);
void bridge_Collision_IntersectSegmentTriangle(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_seg_start = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_seg_end = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vtx_a = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_vtx_b = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vtx_c = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_hit_pos = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_IntersectSegmentTriangle(arg_0_seg_start, arg_1_seg_end, arg_2_vtx_a, arg_3_vtx_b, arg_4_vtx_c, arg_5_out_hit_pos);
}

extern int32_t Collision_IntersectSegmentTriangleNoCull(void * seg_start, void * seg_end, void * vtx_a, void * vtx_b, void * vtx_c, void * out_hit_pos);
void bridge_Collision_IntersectSegmentTriangleNoCull(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_seg_start = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_seg_end = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vtx_a = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_vtx_b = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vtx_c = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_hit_pos = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_IntersectSegmentTriangleNoCull(arg_0_seg_start, arg_1_seg_end, arg_2_vtx_a, arg_3_vtx_b, arg_4_vtx_c, arg_5_out_hit_pos);
}

extern int32_t Collision_SweepRoomGeometry(void * tri_test_fn, void * room, void * start_pos, void * end_pos, void * out_hit_pos, f32 radius, void * out_normal, u8 check_props, s32 filter_flags);
void bridge_Collision_SweepRoomGeometry(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_tri_test_fn = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_room = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_start_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_end_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_hit_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_radius = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_out_normal = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u8 arg_7_check_props = (u8)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_filter_flags = (s32)w_8;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_SweepRoomGeometry(arg_0_tri_test_fn, arg_1_room, arg_2_start_pos, arg_3_end_pos, arg_4_out_hit_pos, arg_5_radius, arg_6_out_normal, arg_7_check_props, arg_8_filter_flags);
}

extern void * Collision_TestSegmentActorMesh(void * actor_slot, void * start_pos, void * end_pos, s32 mesh_flags, void * out_hit_pos, u8 check_cull, u8 use_approx, s32 filter_flags);
void bridge_Collision_TestSegmentActorMesh(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor_slot = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_end_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_mesh_flags = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_hit_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_check_cull = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_use_approx = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_filter_flags = (s32)w_7;
    void *r = Collision_TestSegmentActorMesh(arg_0_actor_slot, arg_1_start_pos, arg_2_end_pos, arg_3_mesh_flags, arg_4_out_hit_pos, arg_5_check_cull, arg_6_use_approx, arg_7_filter_flags);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern int32_t Collision_ResolveSphereSlide(void * room, void * pos, void * vel, f32 radius, s32 step_flags, void * out_ground, void * out_hit_room, s32 filter_flags);
void bridge_Collision_ResolveSphereSlide(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_radius = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_step_flags = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_ground = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_out_hit_room = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_filter_flags = (s32)w_7;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_ResolveSphereSlide(arg_0_room, arg_1_pos, arg_2_vel, arg_3_radius, arg_4_step_flags, arg_5_out_ground, arg_6_out_hit_room, arg_7_filter_flags);
}

extern int32_t Collision_MoveActorWithCollision(void * actor, void * start_room, void * start_pos, void * target_pos, void * out_pos, f32 radius, f32 step_height, f32 gravity, s32 move_flags, void * out_ground, void * out_room, void * out_hit_actor);
void bridge_Collision_MoveActorWithCollision(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_room = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_start_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_target_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_radius = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_step_height = *(float *)&w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    f32 arg_7_gravity = *(float *)&w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_move_flags = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    void * arg_9_out_ground = (w_9 != 0u) ? (void *)(rdram + (w_9 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    void * arg_10_out_room = (w_10 != 0u) ? (void *)(rdram + (w_10 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    void * arg_11_out_hit_actor = (w_11 != 0u) ? (void *)(rdram + (w_11 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_MoveActorWithCollision(arg_0_actor, arg_1_start_room, arg_2_start_pos, arg_3_target_pos, arg_4_out_pos, arg_5_radius, arg_6_step_height, arg_7_gravity, arg_8_move_flags, arg_9_out_ground, arg_10_out_room, arg_11_out_hit_actor);
}

extern int32_t Collision_SlideActorAgainstWorld(void * actor, void * start_room, void * start_pos, void * target_pos, void * out_pos, f32 radius, f32 step_height, f32 gravity, s32 move_flags, void * out_ground, void * out_room, void * out_hit_actor);
void bridge_Collision_SlideActorAgainstWorld(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_start_room = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_start_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_target_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_radius = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_step_height = *(float *)&w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    f32 arg_7_gravity = *(float *)&w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_move_flags = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    void * arg_9_out_ground = (w_9 != 0u) ? (void *)(rdram + (w_9 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    void * arg_10_out_room = (w_10 != 0u) ? (void *)(rdram + (w_10 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    void * arg_11_out_hit_actor = (w_11 != 0u) ? (void *)(rdram + (w_11 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Collision_SlideActorAgainstWorld(arg_0_actor, arg_1_start_room, arg_2_start_pos, arg_3_target_pos, arg_4_out_pos, arg_5_radius, arg_6_step_height, arg_7_gravity, arg_8_move_flags, arg_9_out_ground, arg_10_out_room, arg_11_out_hit_actor);
}

extern void Surface_ApplyHitImpact(void * hit_actor, f32 damage, f32 radius, void * room, void * hit_pos, s32 hit_flags, void * attacker);
void bridge_Surface_ApplyHitImpact(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_hit_actor = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_damage = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_radius = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_room = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_hit_pos = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_hit_flags = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_attacker = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    Surface_ApplyHitImpact(arg_0_hit_actor, arg_1_damage, arg_2_radius, arg_3_room, arg_4_hit_pos, arg_5_hit_flags, arg_6_attacker);
}

extern void Surface_DamageProp(void * room, void * prop, void * hit_pos, f32 damage, void * attacker);
void bridge_Surface_DamageProp(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_prop = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_hit_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_damage = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_attacker = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    Surface_DamageProp(arg_0_room, arg_1_prop, arg_2_hit_pos, arg_3_damage, arg_4_attacker);
}

extern void * Surface_ResolveBulletImpact(s8 spawn_decal, s8 spawn_fx, void * room, void * hit_pos, void * target_actor, void * hit_normal, void * out_decal);
void bridge_Surface_ResolveBulletImpact(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s8 arg_0_spawn_decal = (s8)(ctx->r4);
    s8 arg_1_spawn_fx = (s8)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_room = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_hit_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_target_actor = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_hit_normal = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    void * arg_6_out_decal = (w_6 != 0u) ? (void *)(rdram + (w_6 & SEMANTIC_RDRAM_MASK)) : NULL;
    void *r = Surface_ResolveBulletImpact(arg_0_spawn_decal, arg_1_spawn_fx, arg_2_room, arg_3_hit_pos, arg_4_target_actor, arg_5_hit_normal, arg_6_out_decal);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Projectile_SpawnAndFire(s16 proj_type, void * owner, void * start_pos, void * target_pos, void * rot, s32 unused_arg, s32 damage_flags);
void bridge_Projectile_SpawnAndFire(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s16 arg_0_proj_type = (s16)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_owner = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_start_pos = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_target_pos = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_rot = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_unused_arg = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_damage_flags = (s32)w_6;
    void *r = Projectile_SpawnAndFire(arg_0_proj_type, arg_1_owner, arg_2_start_pos, arg_3_target_pos, arg_4_rot, arg_5_unused_arg, arg_6_damage_flags);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Platform_SpawnMoverActor(s32 room_id, s32 spawn_flag, void * parent, void * prop_def, void * waypoints, s32 waypoint_count, u16 mover_flags);
void bridge_Platform_SpawnMoverActor(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_room_id = (s32)(ctx->r4);
    s32 arg_1_spawn_flag = (s32)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_parent = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_prop_def = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_waypoints = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_waypoint_count = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_mover_flags = (u16)w_6;
    void *r = Platform_SpawnMoverActor(arg_0_room_id, arg_1_spawn_flag, arg_2_parent, arg_3_prop_def, arg_4_waypoints, arg_5_waypoint_count, arg_6_mover_flags);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * MovingProp_Spawn(void * pos, void * rot, void * vel, s32 axis_mask, s32 unused_arg, u8 flag_id);
void bridge_MovingProp_Spawn(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_axis_mask = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_unused_arg = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_flag_id = (u8)w_5;
    void *r = MovingProp_Spawn(arg_0_pos, arg_1_rot, arg_2_vel, arg_3_axis_mask, arg_4_unused_arg, arg_5_flag_id);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void Vfx_SpawnSparkBurst(void * vel_dir, void * pos, f32 spread, u32 count, s32 anim_id, s32 anim_flags);
void bridge_Vfx_SpawnSparkBurst(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_vel_dir = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_2_spread = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    u32 arg_3_count = (u32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_anim_id = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_anim_flags = (s32)w_5;
    Vfx_SpawnSparkBurst(arg_0_vel_dir, arg_1_pos, arg_2_spread, arg_3_count, arg_4_anim_id, arg_5_anim_flags);
}

extern void Vfx_SpawnDebrisBurst(void * vel_dir, void * pos, void * unused_arg, f32 spread, u32 count);
void bridge_Vfx_SpawnDebrisBurst(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_vel_dir = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_unused_arg = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_spread = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u32 arg_4_count = (u32)w_4;
    Vfx_SpawnDebrisBurst(arg_0_vel_dir, arg_1_pos, arg_2_unused_arg, arg_3_spread, arg_4_count);
}

extern void Vfx_SpawnFireBurst(void * vel_dir, void * pos, f32 spread, u32 count, s32 anim_id, s32 anim_flags);
void bridge_Vfx_SpawnFireBurst(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_vel_dir = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_2_spread = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    u32 arg_3_count = (u32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_anim_id = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_anim_flags = (s32)w_5;
    Vfx_SpawnFireBurst(arg_0_vel_dir, arg_1_pos, arg_2_spread, arg_3_count, arg_4_anim_id, arg_5_anim_flags);
}

extern void * Pickup_SpawnWorldItem(void * pos, void * rot, u16 model_id, s32 anim_id, u16 item_category, u16 item_id, u16 ammo_count, u16 diff_a, u16 diff_b, u16 diff_c, s32 spawn_flags, u16 stage_flag_id, s32 link_id, u8 link_flag);
void bridge_Pickup_SpawnWorldItem(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    u16 arg_2_model_id = (u16)(ctx->r6);
    s32 arg_3_anim_id = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_item_category = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_item_id = (u16)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_ammo_count = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_diff_a = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_diff_b = (u16)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u16 arg_9_diff_c = (u16)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_spawn_flags = (s32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    u16 arg_11_stage_flag_id = (u16)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    s32 arg_12_link_id = (s32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    u8 arg_13_link_flag = (u8)w_13;
    void *r = Pickup_SpawnWorldItem(arg_0_pos, arg_1_rot, arg_2_model_id, arg_3_anim_id, arg_4_item_category, arg_5_item_id, arg_6_ammo_count, arg_7_diff_a, arg_8_diff_b, arg_9_diff_c, arg_10_spawn_flags, arg_11_stage_flag_id, arg_12_link_id, arg_13_link_flag);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Pickup_SpawnItemEx(void * pos, void * rot, u16 model_id, s32 anim_id, u16 item_category, u16 item_id, u16 ammo_count, u16 diff_a, u16 diff_b, u16 diff_c, s32 spawn_flags, u16 stage_flag_id, s32 link_id, u8 link_flag);
void bridge_Pickup_SpawnItemEx(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    u16 arg_2_model_id = (u16)(ctx->r6);
    s32 arg_3_anim_id = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_item_category = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_item_id = (u16)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_ammo_count = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_diff_a = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_diff_b = (u16)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u16 arg_9_diff_c = (u16)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_spawn_flags = (s32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    u16 arg_11_stage_flag_id = (u16)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    s32 arg_12_link_id = (s32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    u8 arg_13_link_flag = (u8)w_13;
    void *r = Pickup_SpawnItemEx(arg_0_pos, arg_1_rot, arg_2_model_id, arg_3_anim_id, arg_4_item_category, arg_5_item_id, arg_6_ammo_count, arg_7_diff_a, arg_8_diff_b, arg_9_diff_c, arg_10_spawn_flags, arg_11_stage_flag_id, arg_12_link_id, arg_13_link_flag);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Mine_SpawnProjectile(void * pos, void * rot, void * vel, void * owner, u16 weapon_id, u16 timer_ticks, u16 detonate_flags, u16 damage_scale, s32 room_id, s32 flags_a, s32 flags_b, s32 flags_c, s32 flags_d, s32 flags_e);
void bridge_Mine_SpawnProjectile(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_owner = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_weapon_id = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_timer_ticks = (u16)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_detonate_flags = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_damage_scale = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_room_id = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s32 arg_9_flags_a = (s32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_flags_b = (s32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    s32 arg_11_flags_c = (s32)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    s32 arg_12_flags_d = (s32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    s32 arg_13_flags_e = (s32)w_13;
    void *r = Mine_SpawnProjectile(arg_0_pos, arg_1_rot, arg_2_vel, arg_3_owner, arg_4_weapon_id, arg_5_timer_ticks, arg_6_detonate_flags, arg_7_damage_scale, arg_8_room_id, arg_9_flags_a, arg_10_flags_b, arg_11_flags_c, arg_12_flags_d, arg_13_flags_e);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void Vfx_SpawnParticleEx(s16 effect_type, void * pos, void * rot, s32 rand_rate, u16 min_scale, u16 max_scale, u8 flags, s32 model_id, u16 anim_id);
void bridge_Vfx_SpawnParticleEx(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s16 arg_0_effect_type = (s16)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_rot = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_rand_rate = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_min_scale = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u16 arg_5_max_scale = (u16)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_flags = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_model_id = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_anim_id = (u16)w_8;
    Vfx_SpawnParticleEx(arg_0_effect_type, arg_1_pos, arg_2_rot, arg_3_rand_rate, arg_4_min_scale, arg_5_max_scale, arg_6_flags, arg_7_model_id, arg_8_anim_id);
}

extern void * Vfx_SpawnBillboard(void * room, void * pos, void * rot, void * vel, f32 scale, f32 growth, s32 entity_type, u32 model_id, u32 anim_id, u32 color_rgba, u32 blend_rgba);
void bridge_Vfx_SpawnBillboard(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_room = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_rot = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_vel = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_scale = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_growth = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_entity_type = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u32 arg_7_model_id = (u32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u32 arg_8_anim_id = (u32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u32 arg_9_color_rgba = (u32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    u32 arg_10_blend_rgba = (u32)w_10;
    void *r = Vfx_SpawnBillboard(arg_0_room, arg_1_pos, arg_2_rot, arg_3_vel, arg_4_scale, arg_5_growth, arg_6_entity_type, arg_7_model_id, arg_8_anim_id, arg_9_color_rgba, arg_10_blend_rgba);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void Player_ApplyDamage(void * player, void * attacker, void * hit_dir, f32 damage, s32 hit_type, s32 armor_flags, s32 limb_id, s32 sound_flags);
void bridge_Player_ApplyDamage(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_player = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_attacker = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_hit_dir = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_damage = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_hit_type = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_armor_flags = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_limb_id = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_sound_flags = (s32)w_7;
    Player_ApplyDamage(arg_0_player, arg_1_attacker, arg_2_hit_dir, arg_3_damage, arg_4_hit_type, arg_5_armor_flags, arg_6_limb_id, arg_7_sound_flags);
}

extern void Hud_InitOverlaySlot(void * overlay, void * state_out, s16 pos_x, s16 pos_y, s32 flags, s32 texture_id);
void bridge_Hud_InitOverlaySlot(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_overlay = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_state_out = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s16 arg_2_pos_x = (s16)(ctx->r6);
    s16 arg_3_pos_y = (s16)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_flags = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_texture_id = (s32)w_5;
    Hud_InitOverlaySlot(arg_0_overlay, arg_1_state_out, arg_2_pos_x, arg_3_pos_y, arg_4_flags, arg_5_texture_id);
}

extern void * Beam_SpawnTracer(void * start_pos, void * end_pos, void * color, void * owner, s32 beam_type);
void bridge_Beam_SpawnTracer(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_start_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_end_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_color = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_owner = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_beam_type = (s32)w_4;
    void *r = Beam_SpawnTracer(arg_0_start_pos, arg_1_end_pos, arg_2_color, arg_3_owner, arg_4_beam_type);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void Beam_SubdivideSegment(f32 step, void * p0, void * p1, void * p2, void * out_verts, s32 depth);
void bridge_Beam_SubdivideSegment(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    f32 arg_0_step = (f32)(ctx->f12.fl);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_p0 = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_p1 = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_p2 = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_verts = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_depth = (s32)w_5;
    Beam_SubdivideSegment(arg_0_step, arg_1_p0, arg_2_p1, arg_3_p2, arg_4_out_verts, arg_5_depth);
}

extern void Decal_PlaceOrientedMark(void * hit_obj, void * room, s32 decal_type, f32 nx, f32 ny, f32 nz, s32 flags, s32 color);
void bridge_Decal_PlaceOrientedMark(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_hit_obj = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_room = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_decal_type = (s32)(ctx->r6);
    f32 arg_3_nx = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_ny = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_nz = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_flags = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_color = (s32)w_7;
    Decal_PlaceOrientedMark(arg_0_hit_obj, arg_1_room, arg_2_decal_type, arg_3_nx, arg_4_ny, arg_5_nz, arg_6_flags, arg_7_color);
}

extern void Hud_QueueTextMessage(s32 channel, void * player, void * text, s32 param_a, s32 param_b, s32 flags, s32 pos_x, s32 pos_y, s32 duration, s32 color, s32 style);
void bridge_Hud_QueueTextMessage(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_channel = (s32)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_player = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_text = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_param_a = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_param_b = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_flags = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_pos_x = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_pos_y = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_duration = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s32 arg_9_color = (s32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_style = (s32)w_10;
    Hud_QueueTextMessage(arg_0_channel, arg_1_player, arg_2_text, arg_3_param_a, arg_4_param_b, arg_5_flags, arg_6_pos_x, arg_7_pos_y, arg_8_duration, arg_9_color, arg_10_style);
}

extern void Hud_SubmitSubtitleText(void * player, void * text, s32 align_x, s32 align_y, f32 duration, s32 color_slot);
void bridge_Hud_SubmitSubtitleText(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_player = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_text = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_align_x = (s32)(ctx->r6);
    s32 arg_3_align_y = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_duration = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_color_slot = (s32)w_5;
    Hud_SubmitSubtitleText(arg_0_player, arg_1_text, arg_2_align_x, arg_3_align_y, arg_4_duration, arg_5_color_slot);
}

extern void * SecurityCam_Spawn(void * pos, void * rot, s32 model_id, s32 path_id, u8 flags, u8 room_flag, s32 cam_data);
void bridge_SecurityCam_Spawn(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_model_id = (s32)(ctx->r6);
    s32 arg_3_path_id = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_flags = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_room_flag = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_cam_data = (s32)w_6;
    void *r = SecurityCam_Spawn(arg_0_pos, arg_1_rot, arg_2_model_id, arg_3_path_id, arg_4_flags, arg_5_room_flag, arg_6_cam_data);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern int32_t GuardAI_TraceShotToTarget(s32 flags, void * guard, void * hit_entity, void * hit_room, s32 target_pos);
void bridge_GuardAI_TraceShotToTarget(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_flags = (s32)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_guard = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_hit_entity = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_hit_room = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_target_pos = (s32)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)GuardAI_TraceShotToTarget(arg_0_flags, arg_1_guard, arg_2_hit_entity, arg_3_hit_room, arg_4_target_pos);
}

extern int32_t GuardAI_CheckLineBlocked(s32 flags, void * guard, void * hit_entity, void * hit_room, s32 target_pos);
void bridge_GuardAI_CheckLineBlocked(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_flags = (s32)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_guard = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_hit_entity = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_hit_room = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_target_pos = (s32)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)GuardAI_CheckLineBlocked(arg_0_flags, arg_1_guard, arg_2_hit_entity, arg_3_hit_room, arg_4_target_pos);
}

extern void * GuardAI_SpawnGuard(void * pos, void * rot, void * patrol_path, s32 room, s32 spawn_flags, s32 model_id, s32 head_id, s32 body_id, s32 weapon_id, s32 preset_slot, s32 accuracy_pct, s32 speed_pct, s32 hearing_pct, s32 health, s32 reaction_flags, s32 preset_id);
void bridge_GuardAI_SpawnGuard(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_patrol_path = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_room = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_spawn_flags = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_model_id = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_head_id = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_body_id = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_weapon_id = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s32 arg_9_preset_slot = (s32)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_accuracy_pct = (s32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    s32 arg_11_speed_pct = (s32)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    s32 arg_12_hearing_pct = (s32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    s32 arg_13_health = (s32)w_13;
    uint32_t sp_14 = (uint32_t)ctx->r29 + 56u;
    uint32_t w_14 = N64_MEM_W(rdram, sp_14);
    s32 arg_14_reaction_flags = (s32)w_14;
    uint32_t sp_15 = (uint32_t)ctx->r29 + 60u;
    uint32_t w_15 = N64_MEM_W(rdram, sp_15);
    s32 arg_15_preset_id = (s32)w_15;
    void *r = GuardAI_SpawnGuard(arg_0_pos, arg_1_rot, arg_2_patrol_path, arg_3_room, arg_4_spawn_flags, arg_5_model_id, arg_6_head_id, arg_7_body_id, arg_8_weapon_id, arg_9_preset_slot, arg_10_accuracy_pct, arg_11_speed_pct, arg_12_hearing_pct, arg_13_health, arg_14_reaction_flags, arg_15_preset_id);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Turret_Spawn(void * pos, void * rot, s32 unused_a, s32 unused_b, s32 turret_model, s32 diff_a, s32 diff_b, s32 diff_c, u16 yaw_range, u16 pitch_range, s32 team_id, s32 fire_rate, s32 fire_burst, u8 aggro_flag, s32 sight_range);
void bridge_Turret_Spawn(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_unused_a = (s32)(ctx->r6);
    s32 arg_3_unused_b = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_turret_model = (s32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_diff_a = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_diff_b = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_diff_c = (s32)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_yaw_range = (u16)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u16 arg_9_pitch_range = (u16)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    s32 arg_10_team_id = (s32)w_10;
    uint32_t sp_11 = (uint32_t)ctx->r29 + 44u;
    uint32_t w_11 = N64_MEM_W(rdram, sp_11);
    s32 arg_11_fire_rate = (s32)w_11;
    uint32_t sp_12 = (uint32_t)ctx->r29 + 48u;
    uint32_t w_12 = N64_MEM_W(rdram, sp_12);
    s32 arg_12_fire_burst = (s32)w_12;
    uint32_t sp_13 = (uint32_t)ctx->r29 + 52u;
    uint32_t w_13 = N64_MEM_W(rdram, sp_13);
    u8 arg_13_aggro_flag = (u8)w_13;
    uint32_t sp_14 = (uint32_t)ctx->r29 + 56u;
    uint32_t w_14 = N64_MEM_W(rdram, sp_14);
    s32 arg_14_sight_range = (s32)w_14;
    void *r = Turret_Spawn(arg_0_pos, arg_1_rot, arg_2_unused_a, arg_3_unused_b, arg_4_turret_model, arg_5_diff_a, arg_6_diff_b, arg_7_diff_c, arg_8_yaw_range, arg_9_pitch_range, arg_10_team_id, arg_11_fire_rate, arg_12_fire_burst, arg_13_aggro_flag, arg_14_sight_range);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern void * Drone_Spawn(void * pos, void * rot, void * vel, void * room, s32 model_id);
void bridge_Drone_Spawn(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_pos = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_rot = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_room = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_model_id = (s32)w_4;
    void *r = Drone_Spawn(arg_0_pos, arg_1_rot, arg_2_vel, arg_3_room, arg_4_model_id);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern int32_t SeqPlayer_PlaySequence(u32 slot_index, s32 seq_id, s8 volume, s8 pan, u8 flags, u8 loop_count, u8 fade_ticks);
void bridge_SeqPlayer_PlaySequence(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u32 arg_0_slot_index = (u32)(ctx->r4);
    s32 arg_1_seq_id = (s32)(ctx->r5);
    s8 arg_2_volume = (s8)(ctx->r6);
    s8 arg_3_pan = (s8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_flags = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_loop_count = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_fade_ticks = (u8)w_6;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)SeqPlayer_PlaySequence(arg_0_slot_index, arg_1_seq_id, arg_2_volume, arg_3_pan, arg_4_flags, arg_5_loop_count, arg_6_fade_ticks);
}

extern int32_t SeqPlayer_FadeVolumeBySeqId(s32 seq_id, s8 target_vol, s8 step_a, s8 step_b, u8 flags);
void bridge_SeqPlayer_FadeVolumeBySeqId(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_seq_id = (s32)(ctx->r4);
    s8 arg_1_target_vol = (s8)(ctx->r5);
    s8 arg_2_step_a = (s8)(ctx->r6);
    s8 arg_3_step_b = (s8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_flags = (u8)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)SeqPlayer_FadeVolumeBySeqId(arg_0_seq_id, arg_1_target_vol, arg_2_step_a, arg_3_step_b, arg_4_flags);
}

extern int32_t SeqPlayer_AdjustChannelPitch(s32 unused_a, s32 delta_coarse, s32 unused_b, s32 delta_fine, s32 slot_index);
void bridge_SeqPlayer_AdjustChannelPitch(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_unused_a = (s32)(ctx->r4);
    s32 arg_1_delta_coarse = (s32)(ctx->r5);
    s32 arg_2_unused_b = (s32)(ctx->r6);
    s32 arg_3_delta_fine = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_slot_index = (s32)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)SeqPlayer_AdjustChannelPitch(arg_0_unused_a, arg_1_delta_coarse, arg_2_unused_b, arg_3_delta_fine, arg_4_slot_index);
}

extern void AudioChannel_SetStereoGain(s32 channel_idx, u32 volume, u32 pan, u32 surround_pan, u32 flags);
void bridge_AudioChannel_SetStereoGain(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_channel_idx = (s32)(ctx->r4);
    u32 arg_1_volume = (u32)(ctx->r5);
    u32 arg_2_pan = (u32)(ctx->r6);
    u32 arg_3_surround_pan = (u32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u32 arg_4_flags = (u32)w_4;
    AudioChannel_SetStereoGain(arg_0_channel_idx, arg_1_volume, arg_2_pan, arg_3_surround_pan, arg_4_flags);
}

extern void AudioMixer_ComputePanVolumes(void * out_left, void * out_right, u32 volume, u32 pan, u32 surround, void * out_aux_l, u32 flags, void * out_aux_r);
void bridge_AudioMixer_ComputePanVolumes(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_out_left = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_out_right = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    u32 arg_2_volume = (u32)(ctx->r6);
    u32 arg_3_pan = (u32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u32 arg_4_surround = (u32)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_aux_l = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u32 arg_6_flags = (u32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    void * arg_7_out_aux_r = (w_7 != 0u) ? (void *)(rdram + (w_7 & SEMANTIC_RDRAM_MASK)) : NULL;
    AudioMixer_ComputePanVolumes(arg_0_out_left, arg_1_out_right, arg_2_volume, arg_3_pan, arg_4_surround, arg_5_out_aux_l, arg_6_flags, arg_7_out_aux_r);
}

extern int32_t AudioVoice_PlayTrackNote(u32 packed_note, u16 seq_id, u8 channel, s32 pitch_offset, u8 pan, u8 reverb, u8 flags, u16 attack_ms, u16 decay_ms, u8 group_id);
void bridge_AudioVoice_PlayTrackNote(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u32 arg_0_packed_note = (u32)(ctx->r4);
    u16 arg_1_seq_id = (u16)(ctx->r5);
    u8 arg_2_channel = (u8)(ctx->r6);
    s32 arg_3_pitch_offset = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_pan = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_reverb = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_flags = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_attack_ms = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_decay_ms = (u16)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u8 arg_9_group_id = (u8)w_9;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioVoice_PlayTrackNote(arg_0_packed_note, arg_1_seq_id, arg_2_channel, arg_3_pitch_offset, arg_4_pan, arg_5_reverb, arg_6_flags, arg_7_attack_ms, arg_8_decay_ms, arg_9_group_id);
}

extern int32_t AudioVoice_StartSfx(u32 packed_sfx, s32 handle_id, u8 channel, s32 pitch_offset, u8 pan, u8 reverb, u16 attack_ms, u16 decay_ms, u8 group_id, s16 transpose);
void bridge_AudioVoice_StartSfx(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u32 arg_0_packed_sfx = (u32)(ctx->r4);
    s32 arg_1_handle_id = (s32)(ctx->r5);
    u8 arg_2_channel = (u8)(ctx->r6);
    s32 arg_3_pitch_offset = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_pan = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_reverb = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_attack_ms = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_decay_ms = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u8 arg_8_group_id = (u8)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s16 arg_9_transpose = (s16)w_9;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioVoice_StartSfx(arg_0_packed_sfx, arg_1_handle_id, arg_2_channel, arg_3_pitch_offset, arg_4_pan, arg_5_reverb, arg_6_attack_ms, arg_7_decay_ms, arg_8_group_id, arg_9_transpose);
}

extern void AudioBus_StartVolumeFade(u8 bus_idx, u16 duration_ms, u8 target_vol, u8 mode, u8 stop_on_zero);
void bridge_AudioBus_StartVolumeFade(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u8 arg_0_bus_idx = (u8)(ctx->r4);
    u16 arg_1_duration_ms = (u16)(ctx->r5);
    u8 arg_2_target_vol = (u8)(ctx->r6);
    u8 arg_3_mode = (u8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_stop_on_zero = (u8)w_4;
    AudioBus_StartVolumeFade(arg_0_bus_idx, arg_1_duration_ms, arg_2_target_vol, arg_3_mode, arg_4_stop_on_zero);
}

extern int32_t AudioSeq_StartPlayer(void * seq_header, void * track_data, void * cue_table, void * bank_ptr, void * callback);
void bridge_AudioSeq_StartPlayer(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_seq_header = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_track_data = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_cue_table = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_bank_ptr = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_callback = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioSeq_StartPlayer(arg_0_seq_header, arg_1_track_data, arg_2_cue_table, arg_3_bank_ptr, arg_4_callback);
}

extern int32_t AudioBank_MountSoundBank(void * bank_list, s32 bank_id, s32 sample_addr, void * sample_table, void * bank_info);
void bridge_AudioBank_MountSoundBank(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_bank_list = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_bank_id = (s32)(ctx->r5);
    s32 arg_2_sample_addr = (s32)(ctx->r6);
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_sample_table = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_bank_info = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioBank_MountSoundBank(arg_0_bank_list, arg_1_bank_id, arg_2_sample_addr, arg_3_sample_table, arg_4_bank_info);
}

extern int32_t AudioBank_StartMusicWithCallback(u16 bank_id, u16 seq_id, s32 flags, void * out_handle, u8 bus_idx);
void bridge_AudioBank_StartMusicWithCallback(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u16 arg_0_bank_id = (u16)(ctx->r4);
    u16 arg_1_seq_id = (u16)(ctx->r5);
    s32 arg_2_flags = (s32)(ctx->r6);
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_handle = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_bus_idx = (u8)w_4;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioBank_StartMusicWithCallback(arg_0_bank_id, arg_1_seq_id, arg_2_flags, arg_3_out_handle, arg_4_bus_idx);
}

extern int32_t AudioStream_StartChannel(s32 bus_idx, s32 buf_ptr, s32 buf_size, s32 pitch, u8 vol, u8 pan, u8 surround, u8 flags, s32 loop_start, s32 loop_end);
void bridge_AudioStream_StartChannel(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_bus_idx = (s32)(ctx->r4);
    s32 arg_1_buf_ptr = (s32)(ctx->r5);
    s32 arg_2_buf_size = (s32)(ctx->r6);
    s32 arg_3_pitch = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_vol = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_pan = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_surround = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u8 arg_7_flags = (u8)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_loop_start = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    s32 arg_9_loop_end = (s32)w_9;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioStream_StartChannel(arg_0_bus_idx, arg_1_buf_ptr, arg_2_buf_size, arg_3_pitch, arg_4_vol, arg_5_pan, arg_6_surround, arg_7_flags, arg_8_loop_start, arg_9_loop_end);
}

extern void AudioStream_SetChannelMix(s32 channel_idx, s32 volume, s32 pan, s32 surround, u8 flags);
void bridge_AudioStream_SetChannelMix(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_channel_idx = (s32)(ctx->r4);
    s32 arg_1_volume = (s32)(ctx->r5);
    s32 arg_2_pan = (s32)(ctx->r6);
    s32 arg_3_surround = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_flags = (u8)w_4;
    AudioStream_SetChannelMix(arg_0_channel_idx, arg_1_volume, arg_2_pan, arg_3_surround, arg_4_flags);
}

extern void Audio3D_ComputeListenerSpatialMix(void * emitter, void * out_vol, void * out_pitch, void * out_pan, void * out_reverb, void * out_doppler);
void bridge_Audio3D_ComputeListenerSpatialMix(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_emitter = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_out_vol = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_out_pitch = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_pan = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_reverb = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_doppler = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    Audio3D_ComputeListenerSpatialMix(arg_0_emitter, arg_1_out_vol, arg_2_out_pitch, arg_3_out_pan, arg_4_out_reverb, arg_5_out_doppler);
}

extern void Audio3D_ApplyEmitterMixToVoice(void * emitter, f32 volume, f32 pitch_scale, f32 pan, f32 reverb);
void bridge_Audio3D_ApplyEmitterMixToVoice(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_emitter = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_volume = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_pitch_scale = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_pan = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_reverb = *(float *)&w_4;
    Audio3D_ApplyEmitterMixToVoice(arg_0_emitter, arg_1_volume, arg_2_pitch_scale, arg_3_pan, arg_4_reverb);
}

extern int32_t Audio3D_StartEmitterOneShot(void * emitter, void * pos, void * vel, f32 min_dist, f32 max_dist, s32 sfx_id, u16 priority, u8 vol, u8 group_id);
void bridge_Audio3D_StartEmitterOneShot(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_emitter = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_min_dist = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_max_dist = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_sfx_id = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_priority = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u8 arg_7_vol = (u8)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u8 arg_8_group_id = (u8)w_8;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Audio3D_StartEmitterOneShot(arg_0_emitter, arg_1_pos, arg_2_vel, arg_3_min_dist, arg_4_max_dist, arg_5_sfx_id, arg_6_priority, arg_7_vol, arg_8_group_id);
}

extern int32_t Audio3D_StartEmitterLoop(void * emitter, void * pos, void * vel, f32 min_dist, f32 max_dist, s32 sfx_id, u16 priority, u16 duration, u8 vol, u8 group_id);
void bridge_Audio3D_StartEmitterLoop(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_emitter = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_vel = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_3_min_dist = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_max_dist = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_sfx_id = (s32)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u16 arg_6_priority = (u16)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_duration = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u8 arg_8_vol = (u8)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u8 arg_9_group_id = (u8)w_9;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Audio3D_StartEmitterLoop(arg_0_emitter, arg_1_pos, arg_2_vel, arg_3_min_dist, arg_4_max_dist, arg_5_sfx_id, arg_6_priority, arg_7_duration, arg_8_vol, arg_9_group_id);
}

extern int32_t Audio3D_AddListener(void * listener, void * pos, void * forward, void * up, void * vel, u8 flags);
void bridge_Audio3D_AddListener(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_listener = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_forward = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_up = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vel = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_flags = (u8)w_5;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Audio3D_AddListener(arg_0_listener, arg_1_pos, arg_2_forward, arg_3_up, arg_4_vel, arg_5_flags);
}

extern int32_t Audio3D_AddListenerWithCone(void * listener, void * pos, void * forward, void * up, void * vel, f32 inner_angle, f32 outer_angle, f32 outer_gain, s32 cone_flags, u8 flags);
void bridge_Audio3D_AddListenerWithCone(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_listener = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_forward = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_up = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_vel = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_inner_angle = *(float *)&w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    f32 arg_6_outer_angle = *(float *)&w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    f32 arg_7_outer_gain = *(float *)&w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    s32 arg_8_cone_flags = (s32)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u8 arg_9_flags = (u8)w_9;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Audio3D_AddListenerWithCone(arg_0_listener, arg_1_pos, arg_2_forward, arg_3_up, arg_4_vel, arg_5_inner_angle, arg_6_outer_angle, arg_7_outer_gain, arg_8_cone_flags, arg_9_flags);
}

extern int32_t Audio3D_InsertRankedEmitter(void * emitter, f32 score, f32 vol, f32 pitch, f32 pan, f32 reverb);
void bridge_Audio3D_InsertRankedEmitter(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_emitter = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    f32 arg_1_score = *(float *)&(uint32_t){(uint32_t)(ctx->r5)};
    f32 arg_2_vol = *(float *)&(uint32_t){(uint32_t)(ctx->r6)};
    f32 arg_3_pitch = *(float *)&(uint32_t){(uint32_t)(ctx->r7)};
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_pan = *(float *)&w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    f32 arg_5_reverb = *(float *)&w_5;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Audio3D_InsertRankedEmitter(arg_0_emitter, arg_1_score, arg_2_vol, arg_3_pitch, arg_4_pan, arg_5_reverb);
}

extern int32_t AudioUtil_BinarySearch(void * key, void * base, s32 count, s32 elem_size, void * compare_fn);
void bridge_AudioUtil_BinarySearch(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_key = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_base = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_2_count = (s32)(ctx->r6);
    s32 arg_3_elem_size = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_compare_fn = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioUtil_BinarySearch(arg_0_key, arg_1_base, arg_2_count, arg_3_elem_size, arg_4_compare_fn);
}

extern int32_t AudioEngine_Init(s32 sample_rate, u8 max_voices, s8 sfx_voices, s8 seq_voices, u16 flags, s32 heap_ptr);
void bridge_AudioEngine_Init(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_sample_rate = (s32)(ctx->r4);
    u8 arg_1_max_voices = (u8)(ctx->r5);
    s8 arg_2_sfx_voices = (s8)(ctx->r6);
    s8 arg_3_seq_voices = (s8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_flags = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_heap_ptr = (s32)w_5;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioEngine_Init(arg_0_sample_rate, arg_1_max_voices, arg_2_sfx_voices, arg_3_seq_voices, arg_4_flags, arg_5_heap_ptr);
}

extern int32_t AudioEngine_InitEmbedded(s32 sample_rate, u8 max_voices, s8 sfx_voices, s8 seq_voices, u16 flags, s32 heap_ptr);
void bridge_AudioEngine_InitEmbedded(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_sample_rate = (s32)(ctx->r4);
    u8 arg_1_max_voices = (u8)(ctx->r5);
    s8 arg_2_sfx_voices = (s8)(ctx->r6);
    s8 arg_3_seq_voices = (s8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u16 arg_4_flags = (u16)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    s32 arg_5_heap_ptr = (s32)w_5;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioEngine_InitEmbedded(arg_0_sample_rate, arg_1_max_voices, arg_2_sfx_voices, arg_3_seq_voices, arg_4_flags, arg_5_heap_ptr);
}

extern int32_t AudioVoice_PlayInstrumentNote(u32 packed_note, u16 instr_id, s32 handle_id, u8 channel, u8 velocity, u8 pan, u8 reverb, u16 attack_ms, u16 decay_ms, u8 group_id, u8 flags);
void bridge_AudioVoice_PlayInstrumentNote(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    u32 arg_0_packed_note = (u32)(ctx->r4);
    u16 arg_1_instr_id = (u16)(ctx->r5);
    s32 arg_2_handle_id = (s32)(ctx->r6);
    u8 arg_3_channel = (u8)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    u8 arg_4_velocity = (u8)w_4;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    u8 arg_5_pan = (u8)w_5;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    u8 arg_6_reverb = (u8)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    u16 arg_7_attack_ms = (u16)w_7;
    uint32_t sp_8 = (uint32_t)ctx->r29 + 32u;
    uint32_t w_8 = N64_MEM_W(rdram, sp_8);
    u16 arg_8_decay_ms = (u16)w_8;
    uint32_t sp_9 = (uint32_t)ctx->r29 + 36u;
    uint32_t w_9 = N64_MEM_W(rdram, sp_9);
    u8 arg_9_group_id = (u8)w_9;
    uint32_t sp_10 = (uint32_t)ctx->r29 + 40u;
    uint32_t w_10 = N64_MEM_W(rdram, sp_10);
    u8 arg_10_flags = (u8)w_10;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)AudioVoice_PlayInstrumentNote(arg_0_packed_note, arg_1_instr_id, arg_2_handle_id, arg_3_channel, arg_4_velocity, arg_5_pan, arg_6_reverb, arg_7_attack_ms, arg_8_decay_ms, arg_9_group_id, arg_10_flags);
}

extern void VoiceCodec_InitDecoder(void * decoder, s32 stream_cb, s32 stream_ctx, s32 output_cb, s32 user_data);
void bridge_VoiceCodec_InitDecoder(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_decoder = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_1_stream_cb = (s32)(ctx->r5);
    s32 arg_2_stream_ctx = (s32)(ctx->r6);
    s32 arg_3_output_cb = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_user_data = (s32)w_4;
    VoiceCodec_InitDecoder(arg_0_decoder, arg_1_stream_cb, arg_2_stream_ctx, arg_3_output_cb, arg_4_user_data);
}

extern void VoiceCodec_ReconstructSpectrum(s32 band_count, s32 mode, void * out_left, void * out_right, void * qmf_a, void * qmf_b, s32 gain_table, s32 step);
void bridge_VoiceCodec_ReconstructSpectrum(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_band_count = (s32)(ctx->r4);
    s32 arg_1_mode = (s32)(ctx->r5);
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_out_left = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_right = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_qmf_a = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_qmf_b = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_6 = (uint32_t)ctx->r29 + 24u;
    uint32_t w_6 = N64_MEM_W(rdram, sp_6);
    s32 arg_6_gain_table = (s32)w_6;
    uint32_t sp_7 = (uint32_t)ctx->r29 + 28u;
    uint32_t w_7 = N64_MEM_W(rdram, sp_7);
    s32 arg_7_step = (s32)w_7;
    VoiceCodec_ReconstructSpectrum(arg_0_band_count, arg_1_mode, arg_2_out_left, arg_3_out_right, arg_4_qmf_a, arg_5_qmf_b, arg_6_gain_table, arg_7_step);
}

extern void * Ovl12_Mission_SpawnChaseVehicle(s32 vehicle_type, void * pos, void * rot, s32 path_id, s32 flags);
void bridge_Ovl12_Mission_SpawnChaseVehicle(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    s32 arg_0_vehicle_type = (s32)(ctx->r4);
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_pos = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_rot = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    s32 arg_3_path_id = (s32)(ctx->r7);
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    s32 arg_4_flags = (s32)w_4;
    void *r = Ovl12_Mission_SpawnChaseVehicle(arg_0_vehicle_type, arg_1_pos, arg_2_rot, arg_3_path_id, arg_4_flags);
    ctx->r2 = (r != NULL) ? (uint64_t)(0x80000000u | (uint32_t)((uint8_t *)r - rdram)) : 0ull;
}

extern int32_t Ovl12_Mission_IntersectLineSegments2D(void * p1, void * p2, void * q1, void * q2, void * out_a, void * out_b);
void bridge_Ovl12_Mission_IntersectLineSegments2D(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_p1 = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_p2 = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_q1 = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_q2 = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    void * arg_4_out_a = (w_4 != 0u) ? (void *)(rdram + (w_4 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_5 = (uint32_t)ctx->r29 + 20u;
    uint32_t w_5 = N64_MEM_W(rdram, sp_5);
    void * arg_5_out_b = (w_5 != 0u) ? (void *)(rdram + (w_5 & SEMANTIC_RDRAM_MASK)) : NULL;
    ctx->r2 = (uint64_t)(int64_t)(int32_t)Ovl12_Mission_IntersectLineSegments2D(arg_0_p1, arg_1_p2, arg_2_q1, arg_3_q2, arg_4_out_a, arg_5_out_b);
}

extern void Ovl12_Mission_ProjectPointToSegment2D(void * seg_start, void * seg_end, void * point, void * out_proj, f32 clamp_t);
void bridge_Ovl12_Mission_ProjectPointToSegment2D(uint8_t *rdram, RecompCtx *ctx) {
    (void)rdram;
    uint32_t gp_0 = (uint32_t)(ctx->r4);
    void * arg_0_seg_start = (gp_0 != 0u) ? (void *)(rdram + (gp_0 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_1 = (uint32_t)(ctx->r5);
    void * arg_1_seg_end = (gp_1 != 0u) ? (void *)(rdram + (gp_1 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_2 = (uint32_t)(ctx->r6);
    void * arg_2_point = (gp_2 != 0u) ? (void *)(rdram + (gp_2 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t gp_3 = (uint32_t)(ctx->r7);
    void * arg_3_out_proj = (gp_3 != 0u) ? (void *)(rdram + (gp_3 & SEMANTIC_RDRAM_MASK)) : NULL;
    uint32_t sp_4 = (uint32_t)ctx->r29 + 16u;
    uint32_t w_4 = N64_MEM_W(rdram, sp_4);
    f32 arg_4_clamp_t = *(float *)&w_4;
    Ovl12_Mission_ProjectPointToSegment2D(arg_0_seg_start, arg_1_seg_end, arg_2_point, arg_3_out_proj, arg_4_clamp_t);
}
