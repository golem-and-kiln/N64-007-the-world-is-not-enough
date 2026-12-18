#ifndef CAMERA_AND_GBI_H
#define CAMERA_AND_GBI_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"

/* N64 F3DEX 64-bit GBI command word pair */
typedef struct GbiCmd {
    u32 hi;
    u32 lo;
} GbiCmd;

/* N64 Vtx_t (16-byte vertex layout) */
typedef struct GbiVertex {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s32 uv_packed;
    u32 color_rgba;
} GbiVertex;

/* N64 Vp_t (16-byte viewport scale/translation) */
typedef struct N64Viewport {
    s16 vscale_x;
    s16 vscale_y;
    s16 vscale_z;
    s16 vscale_pad;
    s16 vtrans_x;
    s16 vtrans_y;
    s16 vtrans_z;
    s16 vtrans_pad;
} N64Viewport;

/* N64 Mtx (64-byte fixed-point 4x4 matrix block) */
typedef struct N64Mtx {
    s32 words[16];
} N64Mtx;

/* 3x3 single-precision matrix */
typedef struct TwineMatrix3f {
    f32 m[3][3];
} TwineMatrix3f;

/* Skinned beam triangle vertex (36 bytes = 9 floats) */
typedef struct SkinnedBeamVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
    f32 r;
    f32 g;
    f32 b;
    f32 a;
} SkinnedBeamVertex;

/* Camera oscillation actor timer sub-struct */
typedef struct CameraTimerState {
    u8 pad_00[2];
    u8 countdown;
    u8 pad_03;
} CameraTimerState;

/* Camera / prop actor header */
typedef struct CameraActor {
    u8 pad_00[0x40];
    f32 angle_units;
    u8 pad_44[0x1C];
    s32 flags;
    u8 pad_64[0x08];
    CameraTimerState *timer_state;
    u8 pad_70[0x08];
    u16 actor_type;
    s16 state_mode;
} CameraActor;

/* Global player camera state pointed to by gCamera_PlayerState */
typedef struct CameraPlayerState {
    u8 pad_00[0x38];
    f32 fov_angle_rad;
} CameraPlayerState;

/* Camera prop spawn descriptor */
typedef struct CameraPropDef {
    u16 model_id;
    u8 pad_02[0x26];
    s16 *bank_id_ptr;
} CameraPropDef;

/* Display list segment / mesh entry */
typedef struct MeshDisplayEntry {
    s32 dl_cmds;
    u8 pad_04[0x1C];
    f32 reflection_plane_y;
    u8 pad_24[0x21];
    u8 render_mode;
    u8 frame_stamp;
    u8 pad_47;
} MeshDisplayEntry;

/* Texture animation descriptor (12 bytes) */
typedef struct TextureAnimHeader {
    u8 flags;
    u8 pad_01;
    u16 width_minus_1;
    u16 height_minus_1;
    u8 frame_count;
    u8 frame_delay;
    u32 base_tex_addr;
} TextureAnimHeader;

/* Active texture animation instance (16 bytes) */
typedef struct TextureAnimState {
    u32 *dl_timg_addr_slot;
    u32 base_tex_addr;
    u8 current_frame;
    u8 frame_count;
    u8 tick_counter;
    u8 frame_delay;
    s16 frame_byte_stride;
    u16 pad_0E;
} TextureAnimState;

/* Material texture table entry (12 bytes) */
typedef struct MaterialTextureEntry {
    u8 flags;
    u8 pad_01;
    u16 width_minus_1;
    u16 height_minus_1;
    u8 anim_flag;
    u8 pad_07;
    u32 img_addr;
} MaterialTextureEntry;

/* Material palette/TLUT entry (8 bytes) */
typedef struct MaterialPaletteEntry {
    u8 format_tag;
    u8 pad_01[3];
    u32 tlut_addr;
} MaterialPaletteEntry;

/* Visual flags descriptor attached to entities */
typedef struct VisualFlagsBox {
    u8 pad_00[0x48];
    u8 flags;
} VisualFlagsBox;

/* Portal mesh container */
typedef struct PortalMeshRef {
    u8 pad_00[0x3C];
    s32 *mesh_entry;
} PortalMeshRef;

/* Forward declarations for linked scene structs */
struct RoomNode;
struct RoomPortalLink;
struct RoomStaticProp;
struct WorldEntity;
struct AttachmentNode;

/* Room portal link node */
typedef struct RoomPortalLink {
    struct RoomPortalLink *next;
    PortalMeshRef *portal_mesh;
    struct RoomNode *target_room;
    u8 pad_0C[0x1A];
    u16 flags;
} RoomPortalLink;

/* Room visual projection & tint header (pointed to by room->visual_hdr) */
typedef struct RoomVisualHeader {
    f32 screen_min_x;
    f32 screen_max_x;
    f32 screen_min_y;
    f32 screen_max_y;
    u8 pad_10[0x48];
    RoomPortalLink *portal_links;
    u8 pad_5C[0x04];
    u16 tint_frame_stamp;
    u8 pad_62[0x02];
    u8 env_r;
    u8 env_g;
    u8 env_b;
    u8 pad_67;
} RoomVisualHeader;

/* Static room prop / geometry instance */
typedef struct RoomStaticProp {
    u8 pad_00[0x14];
    struct RoomStaticProp *next;
    struct RoomNode *owner_room;
    struct RoomStaticProp *deferred_next;
    u8 pad_20[0x04];
    Vec3f pos;
    Vec3f rot;
    MeshDisplayEntry *mesh_entry;
    Vec3f cull_center;
    f32 cull_radius;
    u8 pad_50[0x04];
    u8 anim_slot;
    u8 anim_stamp;
    u8 pad_56[0x02];
    s32 flags;
    s32 transform_flags;
} RoomStaticProp;

/* Attached sub-model node */
typedef struct AttachmentNode {
    u8 pad_00[0x08];
    struct AttachmentNode *next;
    u8 pad_0C[0x0C];
    MeshDisplayEntry *mesh_entry;
    u8 pad_1C[0x04];
    Vec3f pos;
    Vec3f rot;
    s32 is_hud_space;
} AttachmentNode;

/* Dynamic entity in room or shadow pass */
typedef struct WorldEntity {
    struct WorldEntity *next;
    u8 pad_04[0x04];
    AttachmentNode *attachments;
    u8 pad_0C[0x10];
    struct WorldEntity *next_shadow;
    struct RoomNode *room;
    Vec3f pos;
    u8 pad_30[0x0C];
    Vec3f rot;
    u8 pad_48[0x0C];
    f32 scale;
    s32 flags;
    u8 pad_5C[0x08];
    f32 radius;
    u8 pad_68[0x08];
    VisualFlagsBox *visual;
    u8 pad_74[0x0A];
    u8 actor_type;
    u8 pad_7F;
} WorldEntity;

/* Visible room node */
typedef struct RoomNode {
    WorldEntity *entity_list;
    u8 pad_04[0x04];
    AttachmentNode *attachments;
    u8 pad_0C[0x08];
    RoomStaticProp *static_props;
    u8 pad_18[0x04];
    struct RoomNode *next;
    RoomVisualHeader *visual_hdr;
    u8 pad_24[0x18];
    MeshDisplayEntry *mesh_entry;
    u8 pad_40[0x18];
    s32 flags;
} RoomNode;

/* Camera / viewport state passed across scene rendering passes */
typedef struct CameraContext {
    Vec3f eye_angles_tmp;
    u8 pad_0C[0x04];
    Vec3f base_pos;
    Vec3f render_pos;
    u8 pad_28[0x0C];
    Vec3f base_rot;
    Vec3f render_rot;
    f32 scale_factor;
    f32 view_min_x;
    f32 view_max_x;
    f32 view_min_y;
    f32 view_max_y;
    f32 offset_x;
    f32 offset_y;
    u8 pad_68[0x08];
    f32 scissor_pad_x;
    f32 scissor_pad_y;
    u8 pad_78[0x08];
    f32 aspect;
    f32 fov_y;
    TwineMatrix3f view_mtx;
    Vec3f neg_cam_pos;
    TwineMatrix3f inv_rot_mtx;
    u8 pad_DC[0x0C];
    Vec3f transformed_pos;
    void *current_room;
    u8 pad_F8[0x08];
    s32 flags;
    u8 pad_104[0x1C];
    f32 shake_intensity;
    f32 glare_alpha;
    u8 pad_128[0x18];
    s16 player_slot;
    u8 pad_142;
    u8 fog_r;
    u8 fog_g;
    u8 fog_b;
    u8 fog_a;
    u8 pad_147;
    f32 lod_bias;
} CameraContext;

/* Per-frame render buffer & matrix pool context (gCamera_FrameContext) */
typedef struct RenderFrameContext {
    N64Mtx sky_mtx[6];
    N64Mtx view_mtx[6];
    N64Viewport world_vp[6];
    s16 world_persp_norm[8];
    N64Mtx hud_mtx[6];
    N64Viewport hud_vp[6];
    s16 hud_persp_norm[8];
    N64Mtx ortho_mtx[6];
    N64Viewport ortho_vp[6];
    s16 ortho_persp_norm[6];
    N64Mtx *mtx_pool;
    u8 pad_750[0xF08];
    u32 scene_end_dl;
    u8 pad_165C[0x404];
    u32 sky_dl;
    u8 pad_1A64[0x104];
    u32 overlay_pre_dl;
    u8 pad_1B6C[0x104];
    u32 overlay_post_dl;
} RenderFrameContext;

/* HUD sprite / text element */
typedef struct HudSpriteElem {
    u8 pad_00[0x08];
    s32 tex_data;
    s32 palette_data;
    u8 pad_10[0x08];
    s32 text_ptr;
    u16 text_len;
    u16 flags;
    s16 pos_x;
    s16 pos_y;
    u16 tex_w;
    u16 draw_w;
    u8 tex_h;
    u8 draw_h;
    u8 tile_grid;
    u8 pad_2B;
} HudSpriteElem;

/* Packed 5-byte font glyph entry */
typedef struct FontGlyphEntry {
    u8 u;
    u8 v;
    u8 width;
    u8 height;
    s8 y_offset;
} FontGlyphEntry;

/* Font kerning table entry (8 bytes) */
typedef struct FontKerningEntry {
    u8 *pairs;
    u8 pair_count;
    u8 pad_05[3];
} FontKerningEntry;

/* Font glyph table header */
typedef struct FontGlyphTable {
    u32 pad_00;
    u32 tex_index;
    u8 *glyph_block;
    FontKerningEntry *kerning_table;
    u8 space_width;
    s8 char_spacing;
    u8 pad_12[2];
} FontGlyphTable;

/* Global font texture bank container (gCamera_FontTextureBank) */
typedef struct FontTextureBank {
    u8 pad_00[0x18];
    MaterialTextureEntry *tex_table;
} FontTextureBank;

/* HUD global alpha state (gCamera_HudAlphaState) */
typedef struct HudAlphaState {
    u8 pad_00[0x30];
    u8 alpha;
} HudAlphaState;

/* Enumerations for switch statements */
typedef enum CameraOscillateState {
    CAM_OSC_ROTATE_UP = 0,
    CAM_OSC_HOLD_TOP = 1,
    CAM_OSC_ROTATE_DOWN = 2,
    CAM_OSC_HOLD_BOTTOM = 3
} CameraOscillateState;

typedef enum GbiTileLoadMode {
    TILE_LOAD_NONE = 0,
    TILE_LOAD_CI_1 = 1,
    TILE_LOAD_CI_2 = 2,
    TILE_LOAD_CI_3 = 3,
    TILE_LOAD_CI_4 = 4,
    TILE_LOAD_IA_5 = 5,
    TILE_LOAD_IA_6 = 6,
    TILE_LOAD_CI_7 = 7,
    TILE_LOAD_CI_8 = 8,
    TILE_LOAD_IA_9 = 9,
    TILE_LOAD_CI_10 = 10,
    TILE_LOAD_SKIP_11 = 11,
    TILE_LOAD_CI_12 = 12,
    TILE_LOAD_CI_13 = 13,
    TILE_LOAD_CI_14 = 14,
    TILE_LOAD_IA_15 = 15,
    TILE_LOAD_CI_16 = 16
} GbiTileLoadMode;

typedef enum MaterialCmdOpcode {
    MAT_CMD_VTX_U8_TRIPLE = 0,
    MAT_CMD_VTX_U16_TRIPLE = 1,
    MAT_CMD_VTX_U16_SINGLE = 2,
    MAT_CMD_VTX_U8_SINGLE = 3,
    MAT_CMD_TRI_LIST = 4,
    MAT_CMD_TRI_BATCH = 5,
    MAT_CMD_TEX_PAL_AND_TRIS = 6,
    MAT_CMD_PAL_TEX_AND_TRIS = 7,
    MAT_CMD_SKIP3_AND_TRIS = 8,
    MAT_CMD_NOP_SKIP4 = 9,
    MAT_CMD_LOAD_TEXTURE = 10,
    MAT_CMD_SET_PALETTE = 11,
    MAT_CMD_END = 12
} MaterialCmdOpcode;

typedef enum CameraVisorMode {
    CAM_VISOR_NONE = 0,
    CAM_VISOR_THERMAL = 1,
    CAM_VISOR_NIGHT = 2,
    CAM_VISOR_SCOPE = 4
} CameraVisorMode;

typedef enum RenderActorKind {
    RENDER_ACTOR_NONE = 0,
    RENDER_ACTOR_KIND_3 = 3,
    RENDER_ACTOR_KIND_4 = 4,
    RENDER_ACTOR_KIND_5 = 5,
    RENDER_ACTOR_KIND_6 = 6,
    RENDER_ACTOR_KIND_7 = 7,
    RENDER_ACTOR_KIND_8 = 8,
    RENDER_ACTOR_KIND_9 = 9,
    RENDER_ACTOR_KIND_10 = 10,
    RENDER_ACTOR_KIND_11 = 11,
    RENDER_ACTOR_KIND_12 = 12,
    RENDER_ACTOR_KIND_13 = 13,
    RENDER_ACTOR_EFFECT_DEFAULT = 14,
    RENDER_ACTOR_KIND_15 = 15,
    RENDER_ACTOR_KIND_16 = 16
} RenderActorKind;

typedef enum GbiSkinnedOpcode {
    GBI_OP_VTX = 0x01000000,
    GBI_OP_TRI1_RAW_LOW = 0x00000005,
    GBI_OP_TRI2 = 0x06000000,
    GBI_OP_ENDDL = 0xDF000000
} GbiSkinnedOpcode;

typedef enum HudTextControlCode {
    HUD_TEXT_CTRL_SET_X = 0x01,
    HUD_TEXT_CTRL_ADVANCE_X = 0x02,
    HUD_TEXT_CTRL_SET_WRAP = 0x03,
    HUD_TEXT_CTRL_SET_WRAP_INDENT = 0x04,
    HUD_TEXT_CTRL_SET_COLOR = 0x05,
    HUD_TEXT_CTRL_SKIP_BYTE = 0x06,
    HUD_TEXT_CTRL_SET_COLOR_ALPHA = 0x07,
    HUD_TEXT_CTRL_TAB = 0x09,
    HUD_TEXT_CTRL_NEWLINE = 0x0A,
    HUD_TEXT_CTRL_SPACE = 0x20
} HudTextControlCode;

/* Typed inline accessors for globals typed generically in twine_globals.h */
static inline GbiCmd *Camera_AllocMainDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)(u32)gCamera_MainDlCmd;
    gCamera_MainDlCmd += (s32)(count * sizeof(GbiCmd));
    return cmd;
}

static inline GbiCmd *Camera_AllocMatDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)gCamera_MatDlCmd;
    gCamera_MatDlCmd += count * (u32)sizeof(GbiCmd);
    return cmd;
}

static inline GbiCmd *Camera_AllocSkyDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)gCamera_SkyDlCmd;
    gCamera_SkyDlCmd += count * (u32)sizeof(GbiCmd);
    return cmd;
}

static inline GbiCmd *Camera_AllocSceneEndDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)(u32)gInput_DisplayListCursor;
    gInput_DisplayListCursor += (s32)(count * sizeof(GbiCmd));
    return cmd;
}

static inline GbiCmd *Camera_AllocOverlayPreDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)gCamera_OverlayPreDlCmd;
    gCamera_OverlayPreDlCmd += count * (u32)sizeof(GbiCmd);
    return cmd;
}

static inline GbiCmd *Camera_AllocOverlayPostDlCmd(u32 count) {
    GbiCmd *cmd = (GbiCmd *)(uintptr_t)gCamera_OverlayPostDlCmd;
    gCamera_OverlayPostDlCmd += count * (u32)sizeof(GbiCmd);
    return cmd;
}

static inline u32 Camera_K0ToPhys(const void *ptr) {
    return (u32)((uintptr_t)ptr - 0x80000000U);
}

static inline RenderFrameContext *Camera_GetFrameContext(void) {
    return (RenderFrameContext *)(uintptr_t)gCamera_FrameContext;
}

static inline CameraPlayerState *Camera_GetPlayerState(void) {
    return (CameraPlayerState *)(uintptr_t)gCamera_PlayerState;
}

static inline void Camera_SetPlayerState(CameraPlayerState *state) {
    gCamera_PlayerState = (u32)(uintptr_t)state;
}

static inline void *Camera_GetBootWorldRoomList(void) {
    void **slot = (void **)(uintptr_t)(u32)gAi_WorldRootPtr;
    return *slot;
}

static inline TextureAnimState **Camera_GetTexAnimList(void) {
    return (TextureAnimState **)(uintptr_t)&gCamera_TexAnimList;
}

static inline GbiVertex *Camera_AllocMatVertex(void) {
    GbiVertex *vtx = (GbiVertex *)(uintptr_t)(u32)gCamera_MatVertex;
    gCamera_MatVertex += (s32)sizeof(GbiVertex);
    return vtx;
}

static inline RoomNode *Camera_GetVisibleRoomHead(void) {
    return (RoomNode *)(uintptr_t)(u32)gCamera_VisibleRoomHead;
}

static inline WorldEntity *Camera_GetShadowEntityHead(void) {
    return (WorldEntity *)(uintptr_t)(u32)gCamera_ShadowEntityHead;
}

static inline RoomStaticProp *Camera_GetDeferredPropHead(void) {
    return (RoomStaticProp *)(uintptr_t)gCamera_DeferredPropHead;
}

static inline void Camera_SetDeferredPropHead(RoomStaticProp *prop) {
    gCamera_DeferredPropHead = (u32)(uintptr_t)prop;
}

static inline WorldEntity **Camera_GetDeferredEntitySlots(void) {
    return (WorldEntity **)(uintptr_t)&gCamera_DeferredEntitySlots;
}

static inline TwineMatrix4f *Camera_GetScratchMatrixA(void) {
    return (TwineMatrix4f *)(uintptr_t)&gCamera_ScratchMatrixA;
}

static inline TwineMatrix4f *Camera_GetScratchMatrixB(void) {
    return (TwineMatrix4f *)(uintptr_t)&gCamera_ScratchMatrixB;
}

static inline TwineMatrix4f *Camera_GetScratchMatrixC(void) {
    return (TwineMatrix4f *)(uintptr_t)&gCamera_ScratchMatrixC;
}

static inline N64Mtx *Camera_GetScratchN64Matrix(void) {
    return (N64Mtx *)(uintptr_t)&gCamera_ScratchN64Matrix;
}

static inline void *Camera_GetFramebufferPtr(s32 idx) {
    u32 *table = (u32 *)(uintptr_t)&gCamera_FramebufferPtr;
    return (void *)(uintptr_t)table[idx];
}

static inline void *Camera_GetZBufferPtr(void) {
    return (void *)(uintptr_t)(u32)gCamera_ZBufferPtr;
}

static inline const u32 *Camera_GetCycleModeTable(void) {
    return (const u32 *)(uintptr_t)&gCamera_CycleModeTable;
}

static inline const f32 *Camera_GetFlareOffsetTable(void) {
    return (const f32 *)(uintptr_t)&gCamera_FlareOffsetTable;
}

static inline const f32 *Camera_GetFlareScaleTable(void) {
    return (const f32 *)(uintptr_t)kStr_Str_0698;
}

static inline const u8 *Camera_GetFlareSpriteIndexTable(void) {
    return &gCamera_FlareSpriteIndexTable;
}

static inline const u8 *Camera_GetFlareRedTable(void) {
    return (const u8 *)(uintptr_t)&gCamera_FlareRedTable;
}

static inline const u8 *Camera_GetFlareGreenTable(void) {
    return (const u8 *)(uintptr_t)&gCamera_FlareGreenTable;
}

static inline const u8 *Camera_GetFlareBlueTable(void) {
    return (const u8 *)(uintptr_t)&gCamera_FlareBlueTable;
}

static inline const s8 *Camera_GetRippleWaveTable(void) {
    return (const s8 *)(uintptr_t)&gCamera_RippleWaveTable;
}

static inline const s8 *Camera_GetVisorWobbleTable(void) {
    return (const s8 *)(uintptr_t)&gCamera_VisorWobbleTable;
}

static inline const s32 *Camera_GetBillboardMaskTable(void) {
    return (const s32 *)(uintptr_t)&gCamera_BillboardMaskTable;
}

static inline f32 Camera_GetDefaultFarClip(void) {
    const f32 *ptr = (const f32 *)(uintptr_t)kStr_C_0740;
    return *ptr;
}

static inline const u8 *Camera_GetAnimStampTable(void) {
    return (const u8 *)(uintptr_t)&gAi_MissionFlagTable;
}

static inline const u32 *Camera_GetHudTextColorTable(void) {
    return (const u32 *)(uintptr_t)&gCamera_HudTextColorTable;
}

static inline FontTextureBank *Camera_GetFontTextureBank(void) {
    return (FontTextureBank *)(uintptr_t)gCamera_FontTextureBank;
}

static inline HudAlphaState *Camera_GetHudAlphaState(void) {
    return (HudAlphaState *)(uintptr_t)gCamera_HudAlphaState;
}

static inline const u8 *Camera_U16PtrAsBytes(const u16 *ptr) {
    return (const u8 *)(uintptr_t)ptr;
}

static inline u8 *Camera_U32AsBytes(u32 addr) {
    return (u8 *)(uintptr_t)addr;
}

static inline GbiCmd **Camera_AsGbiCmdCursor(s32 **dl_cursor) {
    return (GbiCmd **)(uintptr_t)dl_cursor;
}

static inline GbiCmd *Camera_S32PtrAsGbiCmd(s32 *ptr) {
    return (GbiCmd *)(uintptr_t)ptr;
}

static inline s32 *Camera_GbiCmdAsS32Ptr(GbiCmd *cmd) {
    return (s32 *)(uintptr_t)cmd;
}

static inline const FontGlyphEntry *Camera_GetGlyphEntry(const FontGlyphTable *font, u32 glyph_idx) {
    return (const FontGlyphEntry *)(uintptr_t)(font->glyph_block + (glyph_idx * 5U));
}

static inline MeshDisplayEntry *Camera_AsMeshDisplayEntry(s32 *ptr) {
    return (MeshDisplayEntry *)(uintptr_t)ptr;
}

static inline MeshDisplayEntry *Camera_S32AsMeshDisplayEntry(s32 addr) {
    return (MeshDisplayEntry *)(uintptr_t)(u32)addr;
}

static inline const Vec3f *Camera_S32AsVec3fPtr(s32 addr) {
    return (const Vec3f *)(uintptr_t)(u32)addr;
}

static inline const u32 *Camera_S32AsU32Ptr(s32 addr) {
    return (const u32 *)(uintptr_t)(u32)addr;
}

static inline const s32 *Camera_S32AsS32Ptr(s32 addr) {
    return (const s32 *)(uintptr_t)(u32)addr;
}

static inline const MaterialTextureEntry *Camera_S32AsTexTable(s32 addr) {
    return (const MaterialTextureEntry *)(uintptr_t)(u32)addr;
}

static inline const MaterialPaletteEntry *Camera_S32AsPalTable(s32 addr) {
    return (const MaterialPaletteEntry *)(uintptr_t)(u32)addr;
}

static inline GbiVertex *Camera_PhysToK0Vertices(u32 phys_addr) {
    return (GbiVertex *)(uintptr_t)(phys_addr - 0x80000000U);
}

static inline const GbiCmd *Camera_VoidPtrToGbiCmd(const void *ptr) {
    return (const GbiCmd *)ptr;
}

static inline const FontGlyphTable *Camera_VoidPtrToFontTable(const void *ptr) {
    return (const FontGlyphTable *)ptr;
}

static inline MeshDisplayEntry *Camera_GetForegroundPrimaryMesh(void) {
    return (MeshDisplayEntry *)(uintptr_t)(u32)gCamera_ForegroundPrimaryMesh;
}

static inline MeshDisplayEntry *Camera_GetForegroundSecondaryMesh(void) {
    return (MeshDisplayEntry *)(uintptr_t)(u32)gCamera_ForegroundSecondaryMesh;
}

static inline TwineMatrix4f *Camera_F32PtrAsMatrix4f(f32 *ptr) {
    return (TwineMatrix4f *)(uintptr_t)ptr;
}

static inline void **Camera_VoidPtrAsVoidPtrPtr(void *ptr) {
    return (void **)ptr;
}

static inline u32 *Camera_U32AsU32Ptr(u32 addr) {
    return (u32 *)(uintptr_t)addr;
}

static inline void *Camera_U32AsVoidPtr(u32 addr) {
    return (void *)(uintptr_t)addr;
}

static inline void *Camera_ConstToVoidPtr(const void *ptr) {
    return (void *)(uintptr_t)ptr;
}

static inline s32 *Camera_MeshAsS32Ptr(MeshDisplayEntry *mesh) {
    return (s32 *)(uintptr_t)mesh;
}

static inline const GbiCmd *Camera_S32AsGbiCmd(s32 addr) {
    return (const GbiCmd *)(uintptr_t)(u32)addr;
}

static inline s32 *Camera_S32AsMutS32Ptr(s32 addr) {
    return (s32 *)(uintptr_t)(u32)addr;
}

static inline s8 *Camera_ConstBytesAsS8Ptr(const u8 *ptr) {
    return (s8 *)(uintptr_t)ptr;
}

static inline void Camera_ReadGbiVertexUv(const GbiVertex *vtx, f32 *out_u, f32 *out_v) {
    const s16 *uv_shorts = (const s16 *)(uintptr_t)&vtx->uv_packed;
    *out_u = (f32)uv_shorts[0];
    *out_v = (f32)uv_shorts[1];
}


/* Shared internal helpers/state across split subsystem modules. */
u32 Render_ComputeLoadBlockDxtWord(u32 texels, u32 width_div, u32 dxt_num);

#endif /* CAMERA_AND_GBI_H */
