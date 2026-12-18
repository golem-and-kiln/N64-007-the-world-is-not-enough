#ifndef RENDER_MODELS_AND_ANIM_H
#define RENDER_MODELS_AND_ANIM_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"
#include <math.h>
#include <stdint.h>

extern void *memcpy(void *dest, const void *src, size_t len);

/* ============================================================================
 * Named Enumerations (used in all switch statements)
 * ============================================================================ */

typedef enum RenderViewportPassFlag {
    RENDER_PASS_NONE = 0x0,
    RENDER_PASS_WORLD = 0x1,
    RENDER_PASS_OVERLAY = 0x2,
    RENDER_PASS_ALL = 0x3,
    RENDER_PASS_DEPTH = 0x4
} RenderViewportPassFlag;

typedef enum HudClipStage {
    HUD_CLIP_LEFT = 0,
    HUD_CLIP_TOP = 1,
    HUD_CLIP_PASS_TOP = 2,
    HUD_CLIP_RIGHT = 3,
    HUD_CLIP_BOTTOM = 4,
    HUD_CLIP_X_MIN = 5
} HudClipStage;

typedef enum ModelBoneCmdOp {
    BONE_CMD_VERTICES_3 = 0x0,
    BONE_CMD_VERTICES_2A = 0x1,
    BONE_CMD_VERTICES_2B = 0x2,
    BONE_CMD_VERTICES_3_SKIN = 0x3,
    BONE_CMD_TRI_SINGLE = 0x4,
    BONE_CMD_TRI_STRIP_0 = 0x5,
    BONE_CMD_TRI_STRIP_2 = 0x6,
    BONE_CMD_TRI_STRIP_1 = 0x7,
    BONE_CMD_TRI_STRIP_3 = 0x8,
    BONE_CMD_TRANSFORM_4 = 0x9,
    BONE_CMD_SUBMESH_FLAG = 0xA,
    BONE_CMD_SKIP_2 = 0xB,
    BONE_CMD_END = 0xC
} ModelBoneCmdOp;

typedef enum ModelEntityType {
    MODEL_ENTITY_LOOP_PROP = 0x00,
    MODEL_ENTITY_MOVER_0E = 0x01,
    MODEL_ENTITY_MOVER_0F = 0x02,
    MODEL_ENTITY_MOVER_00 = 0x03,
    MODEL_ENTITY_MOVER_01 = 0x04,
    MODEL_ENTITY_MOVER_02 = 0x05,
    MODEL_ENTITY_MOVER_06 = 0x06,
    MODEL_ENTITY_MOVER_03 = 0x07,
    MODEL_ENTITY_MOVER_07 = 0x08,
    MODEL_ENTITY_PLAYER_SPAWN_1 = 0x09,
    MODEL_ENTITY_PLAYER_SPAWN_2 = 0x0A,
    MODEL_ENTITY_PLAYER_SPAWN_4 = 0x0B,
    MODEL_ENTITY_GUARD_OR_TURRET_A = 0x0E,
    MODEL_ENTITY_GUARD_PRESET = 0x0F,
    MODEL_ENTITY_GUARD_OR_TURRET_B = 0x11,
    MODEL_ENTITY_CHASE_VEHICLE = 0x13,
    MODEL_ENTITY_ANIM_STATIC_14 = 0x14,
    MODEL_ENTITY_ANIM_STATIC_15 = 0x15,
    MODEL_ENTITY_STATIC_PROP_18 = 0x18,
    MODEL_ENTITY_STATIC_PROP_19 = 0x19,
    MODEL_ENTITY_STATIC_PROP_1B = 0x1B,
    MODEL_ENTITY_ANIM_PROP_35 = 0x1C,
    MODEL_ENTITY_ANIM_PROP_36 = 0x1D,
    MODEL_ENTITY_INTERACT_1E = 0x1E,
    MODEL_ENTITY_INTERACT_1F = 0x1F,
    MODEL_ENTITY_COND_PROP_21 = 0x21,
    MODEL_ENTITY_DYNAMIC_OBJ_22 = 0x22,
    MODEL_ENTITY_PLAYER_SPAWN_MAIN = 0x23,
    MODEL_ENTITY_MP_SPAWN_A = 0x24,
    MODEL_ENTITY_MP_SPAWN_B = 0x25,
    MODEL_ENTITY_MP_SPAWN_C = 0x26,
    MODEL_ENTITY_DOOR_27 = 0x27,
    MODEL_ENTITY_FOG_SKY_29 = 0x29,
    MODEL_ENTITY_FOG_SKY_2A = 0x2A,
    MODEL_ENTITY_MODEL_ENTRY_2B = 0x2B,
    MODEL_ENTITY_MP_SPAWN_D = 0x2C,
    MODEL_ENTITY_SWITCH_2D = 0x2D,
    MODEL_ENTITY_DESTRUCTIBLE_2E = 0x2E,
    MODEL_ENTITY_SWITCH_2F = 0x2F,
    MODEL_ENTITY_MAT_30 = 0x30,
    MODEL_ENTITY_MAT_31 = 0x31,
    MODEL_ENTITY_MAT_32 = 0x32,
    MODEL_ENTITY_MAT_33 = 0x33,
    MODEL_ENTITY_MAT_34 = 0x34,
    MODEL_ENTITY_MAT_35 = 0x35,
    MODEL_ENTITY_MOVER_0A = 0x36,
    MODEL_ENTITY_MOVER_0B = 0x37,
    MODEL_ENTITY_MOVER_0C = 0x38,
    MODEL_ENTITY_MOVER_0D = 0x39,
    MODEL_ENTITY_MOVER_FLAG_A = 0x3A,
    MODEL_ENTITY_MOVER_FLAG_B = 0x3B,
    MODEL_ENTITY_PROP_3C = 0x3C,
    MODEL_ENTITY_PROP_3D = 0x3D,
    MODEL_ENTITY_PROP_3E = 0x3E,
    MODEL_ENTITY_PROP_40 = 0x40,
    MODEL_ENTITY_MOVER_09 = 0x41,
    MODEL_ENTITY_EXT_OBJ_42 = 0x42,
    MODEL_ENTITY_EXT_OBJ_43 = 0x43,
    MODEL_ENTITY_EXT_OBJ_44 = 0x44,
    MODEL_ENTITY_EXT_OBJ_45 = 0x45,
    MODEL_ENTITY_EXT_OBJ_46 = 0x46,
    MODEL_ENTITY_EXT_OBJ_47 = 0x47,
    MODEL_ENTITY_EXT_OBJ_48 = 0x48,
    MODEL_ENTITY_EXT_OBJ_49 = 0x49,
    MODEL_ENTITY_MOVER_12 = 0x4A,
    MODEL_ENTITY_TRIGGER_4B = 0x4B,
    MODEL_ENTITY_TRIGGER_4C = 0x4C,
    MODEL_ENTITY_LIGHT_MARKER_4D = 0x4D,
    MODEL_ENTITY_LIGHT_MARKER_4E = 0x4E,
    MODEL_ENTITY_EXT_OBJ_4F = 0x4F,
    MODEL_ENTITY_EXT_OBJ_50 = 0x50,
    MODEL_ENTITY_MAT_51 = 0x51,
    MODEL_ENTITY_PROP_52 = 0x52,
    MODEL_ENTITY_PROP_53 = 0x53,
    MODEL_ENTITY_SECURITY_CAM = 0x54,
    MODEL_ENTITY_MAT_55 = 0x55,
    MODEL_ENTITY_STAGE_MENU = 0x56,
    MODEL_ENTITY_TRACK_START = 0x58,
    MODEL_ENTITY_TRACK_END = 0x59,
    MODEL_ENTITY_MINE_5A = 0x5A,
    MODEL_ENTITY_MP_FLAG = 0x5B,
    MODEL_ENTITY_LASER_EMITTER = 0x5C,
    MODEL_ENTITY_PICKUP_EX = 0x5D,
    MODEL_ENTITY_DRONE = 0x5E,
    MODEL_ENTITY_TRIGGER_ZONE = 0x5F,
    MODEL_ENTITY_HOMING_PROJ = 0x60,
    MODEL_ENTITY_MISSILE_SALVO = 0x61,
    MODEL_ENTITY_BARREL_40 = 0x62,
    MODEL_ENTITY_MP_CRATE = 0x63,
    MODEL_ENTITY_MP_TEAM_BASE = 0x64,
    MODEL_ENTITY_MP_UPLINK = 0x66,
    MODEL_ENTITY_PROP_68 = 0x68,
    MODEL_ENTITY_TIMER_COLORS = 0x69,
    MODEL_ENTITY_VFX_EMITTER = 0x6A,
    MODEL_ENTITY_VFX_PARTICLE_47 = 0x6B,
    MODEL_ENTITY_VFX_PARTICLE_48 = 0x6C,
    MODEL_ENTITY_VFX_PARTICLE_49 = 0x6D,
    MODEL_ENTITY_VFX_DUST = 0x6E,
    MODEL_ENTITY_VFX_STEAM = 0x6F,
    MODEL_ENTITY_PLAYER_SPAWN_7 = 0x70,
    MODEL_ENTITY_CAMERA_PROP = 0x71,
    MODEL_ENTITY_TARGET_PROP = 0x72,
    MODEL_ENTITY_MAT_73 = 0x73,
    MODEL_ENTITY_MAT_74 = 0x74,
    MODEL_ENTITY_MAT_75 = 0x75,
    MODEL_ENTITY_MAT_76 = 0x76,
    MODEL_ENTITY_MAT_77 = 0x77,
    MODEL_ENTITY_MAT_78 = 0x78,
    MODEL_ENTITY_MODEL_ENTRY_79 = 0x79,
    MODEL_ENTITY_MODEL_ENTRY_7A = 0x7A,
    MODEL_ENTITY_BARREL_51 = 0x7B,
    MODEL_ENTITY_DOOR_PANEL = 0x7C,
    MODEL_ENTITY_WATER_SPLASH = 0x7D,
    MODEL_ENTITY_MINE_7E = 0x7E,
    MODEL_ENTITY_MAT_80 = 0x80,
    MODEL_ENTITY_REACTOR_TIMER = 0x81,
    MODEL_ENTITY_ESCAPE_SUB = 0x82,
    MODEL_ENTITY_PICKUP_SIMPLE = 0x83,
    MODEL_ENTITY_INTERACT_84 = 0x84,
    MODEL_ENTITY_INTERACT_85 = 0x85,
    MODEL_ENTITY_DOOR_86 = 0x86,
    MODEL_ENTITY_PROP_87 = 0x87,
    MODEL_ENTITY_INTERACT_88 = 0x88,
    MODEL_ENTITY_INTERACT_89 = 0x89,
    MODEL_ENTITY_DOOR_8A = 0x8A,
    MODEL_ENTITY_PROP_8B = 0x8B,
    MODEL_ENTITY_PROP_8C = 0x8C,
    MODEL_ENTITY_BREAKABLE_GLASS = 0x8D,
    MODEL_ENTITY_SWITCH_8E = 0x8E,
    MODEL_ENTITY_DESTRUCTIBLE_8F = 0x8F,
    MODEL_ENTITY_SWITCH_90 = 0x90,
    MODEL_ENTITY_COUNTDOWN_A = 0x91,
    MODEL_ENTITY_COUNTDOWN_B = 0x92,
    MODEL_ENTITY_COUNTDOWN_C = 0x93,
    MODEL_ENTITY_COUNTDOWN_D = 0x94,
    MODEL_ENTITY_VALVE_CTRL = 0x95,
    MODEL_ENTITY_MOVER_13 = 0x96,
    MODEL_ENTITY_MAT_97 = 0x97,
    MODEL_ENTITY_GUNSHIP = 0x98,
    MODEL_ENTITY_PROP_99 = 0x99,
    MODEL_ENTITY_PROP_9A = 0x9A,
    MODEL_ENTITY_PROP_9B = 0x9B,
    MODEL_ENTITY_PROP_9C = 0x9C,
    MODEL_ENTITY_PROP_9D = 0x9D,
    MODEL_ENTITY_PROP_9E = 0x9E,
    MODEL_ENTITY_MOVER_14_A = 0x9F,
    MODEL_ENTITY_MOVER_14_B = 0xA0,
    MODEL_ENTITY_MOVER_0A_1 = 0xA1,
    MODEL_ENTITY_MOVER_0B_1 = 0xA2,
    MODEL_ENTITY_MOVER_0A_2 = 0xA3,
    MODEL_ENTITY_MOVER_0B_2 = 0xA4,
    MODEL_ENTITY_MOVER_0A_3 = 0xA5,
    MODEL_ENTITY_MOVER_0B_3 = 0xA6,
    MODEL_ENTITY_MOVER_0A_4 = 0xA7,
    MODEL_ENTITY_MOVER_0B_4 = 0xA8,
    MODEL_ENTITY_MOVER_0A_5 = 0xA9,
    MODEL_ENTITY_MOVER_0B_5 = 0xAA,
    MODEL_ENTITY_MOVER_14_C = 0xAB,
    MODEL_ENTITY_MOVER_14_D = 0xAC,
    MODEL_ENTITY_MAT_C7 = 0xC7,
    MODEL_ENTITY_PROP_C8 = 0xC8,
    MODEL_ENTITY_HUD_PROMPT = 0xC9,
    MODEL_ENTITY_FIRE_HAZARD = 0xCA,
    MODEL_ENTITY_PROP_CB = 0xCB
} ModelEntityType;

typedef enum GuardSpawnPresetKind {
    GUARD_PRESET_TURRET_A = 0x02,
    GUARD_PRESET_TURRET_B = 0x03,
    GUARD_PRESET_TURRET_C = 0x1C,
    GUARD_PRESET_TURRET_D = 0x1D,
    GUARD_PRESET_TURRET_E = 0x1E,
    GUARD_PRESET_TURRET_F = 0x32,
    GUARD_PRESET_MAX = 0x33
} GuardSpawnPresetKind;

typedef enum StageAssetPreloadId {
    STAGE_ID_00 = 0x00,
    STAGE_ID_01 = 0x01,
    STAGE_ID_02 = 0x02,
    STAGE_ID_03 = 0x03,
    STAGE_ID_04 = 0x04,
    STAGE_ID_05 = 0x05,
    STAGE_ID_06 = 0x06,
    STAGE_ID_07 = 0x07,
    STAGE_ID_08 = 0x08,
    STAGE_ID_09 = 0x09,
    STAGE_ID_0A = 0x0A,
    STAGE_ID_0B = 0x0B,
    STAGE_ID_0C = 0x0C,
    STAGE_ID_0D = 0x0D,
    STAGE_ID_0E = 0x0E,
    STAGE_ID_0F = 0x0F,
    STAGE_ID_10 = 0x10,
    STAGE_ID_11 = 0x11,
    STAGE_ID_12 = 0x12,
    STAGE_ID_13 = 0x13,
    STAGE_ID_14 = 0x14,
    STAGE_ID_15 = 0x15,
    STAGE_ID_16 = 0x16,
    STAGE_ID_17 = 0x17,
    STAGE_ID_18 = 0x18,
    STAGE_ID_19 = 0x19,
    STAGE_ID_1A = 0x1A,
    STAGE_ID_1B = 0x1B,
    STAGE_ID_1C = 0x1C,
    STAGE_ID_1D = 0x1D,
    STAGE_ID_1E = 0x1E,
    STAGE_ID_1F = 0x1F,
    STAGE_ID_20 = 0x20,
    STAGE_ID_21 = 0x21,
    STAGE_ID_22 = 0x22,
    STAGE_ID_23 = 0x23,
    STAGE_ID_24 = 0x24,
    STAGE_ID_25 = 0x25,
    STAGE_ID_26 = 0x26,
    STAGE_ID_27 = 0x27,
    STAGE_ID_28 = 0x28,
    STAGE_ID_29 = 0x29
} StageAssetPreloadId;

/* ============================================================================
 * Math & Geometry Structures
 * ============================================================================ */

typedef struct RenderVec2f {
    f32 x;
    f32 y;
} RenderVec2f;

typedef struct RenderVec5f {
    f32 x;
    f32 y;
    f32 z;
    f32 u;
    f32 v;
} RenderVec5f;

typedef struct RenderQuat {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} RenderQuat;

typedef struct RenderPlane4f {
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
} RenderPlane4f;

typedef struct RenderBox3f {
    Vec3f min;
    Vec3f max;
} RenderBox3f;

typedef struct RenderVec3Pair {
    Vec3f first;
    Vec3f second;
} RenderVec3Pair;

typedef struct RenderMatrix3x3f {
    f32 m[3][3];
} RenderMatrix3x3f;

typedef struct RenderSplineForwardDiff {
    Vec3f pos;
    Vec3f vel;
    Vec3f accel;
    Vec3f jerk;
} RenderSplineForwardDiff;

typedef struct RenderSplineState {
    s32 step_count;
    f32 x;
    f32 dx;
    f32 ddx;
    f32 dddx;
    f32 y;
    f32 dy;
    f32 ddy;
    f32 dddy;
    f32 z;
    f32 dz;
    f32 ddz;
    f32 dddz;
} RenderSplineState;

typedef struct RenderClipVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 u;
    f32 v;
    f32 color_r;
    f32 color_g;
    f32 color_b;
} RenderClipVertex;

typedef struct RenderGfxCmd {
    u32 w0;
    u32 w1;
} RenderGfxCmd;

/* ============================================================================
 * Camera, World Room, Portal, and Visual Scene Graph Structures
 * ============================================================================ */

typedef struct RenderPortalLink RenderPortalLink;
typedef struct RenderVisualComponent RenderVisualComponent;
typedef struct RenderVisualExt RenderVisualExt;
typedef struct RenderWorldRoot RenderWorldRoot;

typedef union RenderNodeHeader {
    u32 flags_raw;
    struct {
        u16 node_type;
        u16 flags_5a;
    } parts;
} RenderNodeHeader;

typedef struct RenderLightMarker {
    struct RenderLightMarker *next;
    Vec3f pos;
    Vec3f end_pos;
    Vec3f color_scale;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 marker_type;
} RenderLightMarker;

typedef struct RenderModelMeshDef {
    void *display_list;
    u32 rom_geo_offset;
    Vec3f sphere_center;
    f32 sphere_radius;
    f32 bounds_min[3];
    f32 bounds_max[3];
    u32 room_portal_word;
    Vec3f *vtx_positions;
    u16 *cell_masks;
    void *tri_indices;
    u16 tri_count;
    u16 vertex_count;
    u8 submesh_flag;
    u8 loaded_flag;
    u8 usage_state;
    u8 model_flag;
    u32 flags_48;
} RenderModelMeshDef;

struct RenderPortalLink {
    RenderPortalLink *next;
    RenderVisualComponent *door_visual;
    RenderVisualComponent *target_room;
    RenderPlane4f plane;
    u32 actor_link;
    RenderPortalLink *pair_link;
    u16 pad_24;
    u16 portal_flags;
    u8 portal_id_a;
    u8 portal_id_b;
    u16 pad_2a;
};

struct RenderVisualExt {
    u32 pad_00[4];
    void *morph_targets;
    u32 pad_14[4];
    Vec3f shadow_vec;
    u32 pad_30[2];
    f32 tint_r;
    f32 tint_g;
    f32 tint_b;
    u32 pad_44[2];
    u32 pvs_stamp;
    RenderLightMarker *light_markers;
    void *bone_mtx_ptr;
    RenderPortalLink *portal_links;
    f32 floor_plane_y;
    u32 pad_60;
    u8 tint_r_byte;
    u8 tint_g_byte;
    u8 tint_b_byte;
    u8 pad_67;
};

struct RenderVisualComponent {
    RenderVisualComponent *next;
    RenderVisualComponent *prev;
    RenderVisualComponent *child_head;
    RenderVisualComponent *child_tail;
    RenderVisualComponent *sibling_or_room;
    RenderVisualComponent *prop_next;
    RenderVisualComponent *owner_room;
    void *anim_state;
    RenderVisualExt *ext;
    Vec3f pos;
    Vec3f rot;
    RenderModelMeshDef *mesh_def;
    Vec3f sphere_center;
    f32 sphere_radius;
    u32 display_flags;
    union {
        f32 max_speed;
        struct {
            u8 param_54;
            u8 param_55;
            u16 pad_56;
        } bytes;
    } aux_54;
    RenderNodeHeader hdr;
    u32 motion_flags;
};

typedef struct RenderActorNode {
    RenderVisualComponent base;
    u32 state_60;
    f32 hit_radius;
    u32 state_68;
    void *actor_def;
    void *mesh_bounds;
    f32 max_dist;
    u8 actor_type;
    u8 pad_79[5];
    u8 extra_byte_7e;
    u8 pad_7f;
} RenderActorNode;

struct RenderWorldRoot {
    RenderVisualComponent *room_list;
    s32 stage_id;
};

typedef struct RenderHudDrawCmd {
    struct RenderHudDrawCmd *next;
    struct RenderHudDrawCmd *chain_next;
    u32 pad_08[2];
    u32 cmd_word;
    u32 env_word;
    u32 text_or_ptr;
    u16 flags_1c;
    u16 sub_flags;
    u16 scissor_x;
    u16 scissor_y;
    u16 scissor_w;
    u16 pad_26;
    u32 pass_bits;
    u8 scissor_h;
    u8 pad_2d[3];
} RenderHudDrawCmd;

typedef struct RenderCameraState {
    RenderWorldRoot *world_root;
    RenderHudDrawCmd *hud_cmd_head;
    s32 pass_flags;
    f32 near_plane;
    Vec3f pos;
    f32 eye_height;
    u32 pad_20[5];
    Vec3f rot;
    f32 view_scale_x;
    f32 view_scale_y;
    f32 view_scale_z;
    f32 bob_scale;
    f32 hud_offset_x;
    u32 pad_54;
    f32 hud_offset_y;
    u32 pad_5c;
    f32 hud_scroll_x;
    f32 hud_scroll_y;
    u32 pad_68[35];
    s32 viewport_mode;
    u32 pad_f8;
    s32 scissor_enabled;
    s32 active_flag;
    u32 pad_104[7];
    Vec3f target_offset;
    f32 bob_phase;
    f32 aspect_ratio;
    u32 pad_130[2];
    s32 scissor_x;
    s32 scissor_y;
    u32 pad_140[2];
    f32 fov_scale;
} RenderCameraState;

typedef struct RenderActorPose {
    u32 pad_00[9];
    Vec3f pos;
    Vec3f rot_rad;
    Vec3f cam_angles;
} RenderActorPose;

/* ============================================================================
 * Model Geometry, Animation & Stage Loading Structures
 * ============================================================================ */

typedef struct RenderModelMorphState {
    void *morph_buffer;
    void *src_vtx_a;
    void *src_vtx_b;
    void *dst_vtx;
    u32 vertex_count;
    f32 keyframe_prev;
    f32 keyframe_next;
    f32 keyframe_cur;
    u16 stride_a;
    u16 stride_b;
} RenderModelMorphState;

typedef struct RenderTexPaletteEntry {
    u32 flags;
    u32 offset_or_ptr;
} RenderTexPaletteEntry;

typedef struct RenderTexMetaEntry {
    u16 flags;
    u16 width;
    u16 height;
    u8 shift_or_fmt;
    u8 pad_07;
    u32 data_offset;
} RenderTexMetaEntry;

typedef struct RenderRomStageHeader {
    u32 rom_objects_offset;
    u32 object_count;
    u32 rom_radar_offset;
    u32 radar_count;
    union {
        u32 offset;
        RenderTexPaletteEntry *ptr;
    } tex_slots;
    u32 tex_slot_count;
    union {
        u32 offset;
        RenderTexMetaEntry *ptr;
    } anim_slots;
    u32 anim_slot_count;
    u32 tex_pixels_offset;
    u32 tex_pixels_size;
    u32 anim_frames_offset;
    u32 anim_frames_size;
} RenderRomStageHeader;

typedef struct RenderRomModelHeader {
    u32 rom_vtx_offset;
    u16 vertex_count;
    u16 pad_06;
    u32 rom_uv_offset;
    u16 uv_count;
    u16 pad_0e;
    u32 rom_color_offset;
    u16 color_count;
    u16 pad_16;
    u32 rom_cmd_offset;
    u16 cmd_size;
    u8 entity_type;
    u8 morph_count;
} RenderRomModelHeader;

typedef struct RenderModelRamHeader {
    Vec3f *vtx_data;
    u16 vertex_count;
    u16 pad_06;
    void *uv_data;
    u16 uv_count;
    u16 pad_0e;
    void *color_data;
    u16 color_count;
    u16 pad_16;
    void *cmd_data;
    u16 cmd_size;
    u8 entity_type;
    u8 morph_count;
} RenderModelRamHeader;

typedef struct RenderBootContext {
    u32 pad_00[2];
    RenderVisualComponent **world_root_ptr;
} RenderBootContext;

typedef struct RenderModelInstanceDesc {
    u32 pad_00[9];
    RenderRomModelHeader *rom_header;
    s16 *bank_ref;
    u16 param_2c;
    u16 param_2e;
} RenderModelInstanceDesc;

typedef struct RenderStageObjectPlacement {
    u16 object_id;
    u16 point_count;
    u8 variant_a;
    u8 pad_05;
    u16 variant_b;
    u32 rom_points_offset;
    Vec3f pos;
    Vec3f rot_deg;
    union {
        u32 rom_offset;
        RenderModelRamHeader *ram_hdr;
        RenderRomModelHeader *rom_hdr;
    } model_hdr;
    s16 *bank_ref;
    u16 param_2c;
    u16 param_2e;
    u16 param_30;
    u16 param_32;
    u16 param_34;
    u16 param_36;
    u16 param_38;
    u16 param_3a;
    u32 flags_3c;
    u16 param_40;
    u16 param_42;
} RenderStageObjectPlacement;

typedef struct RenderModelBankEntry {
    void *display_list;
    u32 rom_geo_offset;
    u32 rom_anim_offset;
    u32 pad_0c;
    void *vtx_data;
    u32 pad_14[8];
    void *vtx_table;
    u32 pad_38[3];
    u8 pad_44;
    u8 loaded_flag;
    u8 usage_state;
    u8 render_mode;
    u32 pad_48;
} RenderModelBankEntry;

typedef struct RenderModelBoneTable {
    u32 header_val;
    void *bone_data;
} RenderModelBoneTable;

typedef struct RenderModelAnimTable {
    u32 pad_00[2];
    void *anim_data;
} RenderModelAnimTable;

typedef struct RenderModelBankMeta {
    s16 bank_id;
    u16 entry_count;
    s32 ref_count;
    void *pad_08;
    void *pad_0c;
    RenderModelBoneTable *bone_table;
    void *pad_14;
    RenderModelAnimTable *anim_table;
} RenderModelBankMeta;

typedef struct RenderBankRegistrySlot {
    u32 rom_header_offset;
    RenderRomStageHeader *bank_meta;
    RenderModelMeshDef *entries;
    u32 entry_count;
} RenderBankRegistrySlot;

typedef struct RenderOverlayRomSlot {
    u32 bss_start;
    u32 bss_end;
    s32 rom_start;
    s32 rom_end;
} RenderOverlayRomSlot;

typedef struct RenderHudTextMetrics {
    f32 min_x;
    f32 min_y;
    f32 max_x;
    f32 max_y;
    u16 glyph_advance;
    u16 pad_12;
} RenderHudTextMetrics;

typedef struct RenderHudTextLine {
    u16 text_offset;
    u16 line_width;
} RenderHudTextLine;

typedef struct RenderTrackSlotRecord {
    s32 fields[7];
} RenderTrackSlotRecord;

typedef struct RenderPresetModelRef {
    s16 bank_id;
    u8 raw_bytes[230];
} RenderPresetModelRef;

typedef struct RenderBankTableEntry {
    s16 bank_id;
    u8 raw_bytes[14];
} RenderBankTableEntry;

typedef struct RenderStageRomEntry {
    u32 rom_offset;
    u32 pad_04[3];
} RenderStageRomEntry;

typedef struct RenderPropDefEntry {
    u8 raw_bytes[52];
} RenderPropDefEntry;

typedef struct RenderPropLookupEntry {
    s16 *bank_id_ptr;
    u8 raw_bytes[8];
} RenderPropLookupEntry;

typedef struct RenderAnimQuadTarget {
    u32 pad_00[2];
    u32 tex_data_offset;
    u32 palette_offset;
    u32 pad_10[5];
    u16 width;
    u16 draw_width;
    union {
        u32 word_28;
        struct {
            u8 val_28;
            u8 val_29;
            u16 val_2a;
        } bytes;
    } flags_28;
} RenderAnimQuadTarget;

typedef struct RenderRadarPoint {
    f32 fields[7];
} RenderRadarPoint;

typedef struct RenderHudGlyphEntry {
    s16 width;
    s16 height;
    u16 advance;
    u16 flags;
} RenderHudGlyphEntry;

typedef struct RenderHudTextFormatLine {
    u16 offset;
    u16 width;
} RenderHudTextFormatLine;

typedef s32 (*RenderTriTestFn)(void *, void *, void *, f32, f32, f32, f32);

/* ============================================================================
 * Typed Inline Accessors & Pointer Helpers (keeps .c file cast-free)
 * ============================================================================ */

static inline void *Render_S32AsPtr(s32 val) {
    return (void *)(uintptr_t)(u32)val;
}

static inline void *Render_U32AsPtr(u32 val) {
    return (void *)(uintptr_t)val;
}

static inline RenderActorPose *Render_PtrAsActorPose(void *ptr) {
    return (RenderActorPose *)ptr;
}

static inline RenderCameraState *Render_PtrAsCamera(void *ptr) {
    return (RenderCameraState *)ptr;
}

static inline RenderVisualComponent *Render_PtrAsVisual(void *ptr) {
    return (RenderVisualComponent *)ptr;
}

static inline RenderVisualComponent **Render_PtrAsVisualPtr(void **ptr) {
    return (RenderVisualComponent **)ptr;
}

static inline RenderWorldRoot *Render_PtrAsWorldRoot(void *ptr) {
    return (RenderWorldRoot *)ptr;
}

static inline RenderModelMeshDef *Render_PtrAsMeshDef(void *ptr) {
    return (RenderModelMeshDef *)ptr;
}

static inline RenderModelMorphState *Render_PtrAsMorphState(void *ptr) {
    return (RenderModelMorphState *)ptr;
}

static inline RenderModelInstanceDesc *Render_PtrAsModelDesc(void *ptr) {
    return (RenderModelInstanceDesc *)ptr;
}

static inline RenderModelBankEntry *Render_PtrAsBankEntry(void *ptr) {
    return (RenderModelBankEntry *)ptr;
}

static inline RenderVec2f *Render_PtrAsVec2f(void *ptr) {
    return (RenderVec2f *)ptr;
}

static inline Vec3f *Render_PtrAsVec3f(void *ptr) {
    return (Vec3f *)ptr;
}

static inline Vec3s *Render_PtrAsVec3s(void *ptr) {
    return (Vec3s *)ptr;
}

static inline RenderVec5f *Render_PtrAsVec5f(void *ptr) {
    return (RenderVec5f *)ptr;
}

static inline RenderVec3Pair *Render_PtrAsVec3Pair(void *ptr) {
    return (RenderVec3Pair *)ptr;
}

static inline RenderQuat *Render_PtrAsQuat(void *ptr) {
    return (RenderQuat *)ptr;
}

static inline RenderPlane4f *Render_PtrAsPlane4f(void *ptr) {
    return (RenderPlane4f *)ptr;
}

static inline RenderMatrix3x3f *Render_PtrAsMatrix3x3(void *ptr) {
    return (RenderMatrix3x3f *)ptr;
}

static inline RenderSplineForwardDiff *Render_PtrAsSplineDiff(void *ptr) {
    return (RenderSplineForwardDiff *)ptr;
}

static inline RenderClipVertex *Render_PtrAsClipVertex(void *ptr) {
    return (RenderClipVertex *)ptr;
}

static inline f32 *Render_PtrAsF32(void *ptr) {
    return (f32 *)ptr;
}

static inline u8 *Render_PtrAsU8(void *ptr) {
    return (u8 *)ptr;
}

static inline u8 *Render_GetEngineRomBase(void) {
    return (u8 *)&gRom_FrontendNavDataStart;
}

static inline s32 Render_GetEngineRomOffset(u32 rel_offset) {
    return (s32)((uintptr_t)&gRom_CutsceneDataStart + (uintptr_t)rel_offset);
}

static inline u8 *Render_GetOverlayLoadBase(void) {
    return (u8 *)(uintptr_t)Ovl00_Frontend_InitMainScreen;
}

static inline RenderWorldRoot *Render_GetScratchWorldRoot(void) {
    return (RenderWorldRoot *)(uintptr_t)(u32)gAi_WorldRootPtr;
}

static inline void Render_SetScratchWorldRoot(RenderWorldRoot *root) {
    gAi_WorldRootPtr = (s32)(uintptr_t)root;
}

static inline RenderBankRegistrySlot *Render_GetBankRegistry(void) {
    return (RenderBankRegistrySlot *)&gRender_BankRegistry;
}

static inline RenderStageRomEntry *Render_GetStageRomEntry(s32 stage_id) {
    return ((RenderStageRomEntry *)&gRender_StageRomEntry) + stage_id;
}

static inline RenderOverlayRomSlot *Render_GetOverlayRomSlot(s32 index) {
    return ((RenderOverlayRomSlot *)&gRender_OverlayRomSlot) + index;
}

static inline RenderPresetModelRef *Render_GetPresetModelRef(s32 index) {
    return ((RenderPresetModelRef *)&gRender_PresetModelRef) + index;
}

static inline RenderBankTableEntry *Render_GetBankTableEntry(s32 index) {
    return ((RenderBankTableEntry *)&gRender_BankTableEntry) + index;
}

static inline RenderPropLookupEntry *Render_GetPropLookupEntry(s32 index) {
    return ((RenderPropLookupEntry *)&gCore_WeaponBankTable) + index;
}

static inline f32 *Render_GetStageFogFovPtr(void) {
    return (f32 *)(uintptr_t)kStr_C_0740;
}

static inline const Vec3f *Render_GetDefaultMarkerDir(void) {
    return (const Vec3f *)&gRender_DefaultMarkerDir;
}

static inline f64 Render_GetDegreeToTurnScale(void) {
    return *(const f64 *)(const void *)&gRender_DegreeToTurnScale;
}

static inline const f32 *Render_GetSinTable(void) {
    return (const f32 *)&gMath_SinTable;
}

static inline RenderGfxCmd *Render_NextDisplayListCmd(void) {
    RenderGfxCmd *cmd = (RenderGfxCmd *)(uintptr_t)(u32)gCamera_MainDlCmd;
    gCamera_MainDlCmd += 8;
    return cmd;
}

static inline void **Render_GetBootStateSlots(void) {
    return (void **)&gAi_CameraArray;
}

static inline s32 *Render_GetPlayerSpawnIds(void) {
    return &gAi_MainPlayerActor;
}

static inline RenderTrackSlotRecord *Render_GetTrackSlotsA(void) {
    return (RenderTrackSlotRecord *)&gAi_HudTeamColor;
}

static inline RenderTrackSlotRecord *Render_GetTrackSlotsB(void) {
    return (RenderTrackSlotRecord *)&gAi_RadarTeamColor;
}

static inline Vec3f *Render_GetPlayerSpawnPosList(void) {
    return (Vec3f *)&gMission_PlayerCheckpointPos;
}

static inline Vec3f *Render_GetPlayerSpawnRotList(void) {
    return (Vec3f *)&gMission_PlayerCheckpointDir;
}

static inline void **Render_GetPlayerActorList(void) {
    return (void **)&gAi_MainPlayerActor;
}

static inline s16 *Render_GetPreloadBankList(const u32 *global_sym) {
    return (s16 *)(uintptr_t)global_sym;
}

static inline void *Render_AllocTaggedPtr(s32 size, s32 tag_id) {
    return (void *)(uintptr_t)Memory_AllocTagged(size, tag_id);
}

static inline void Render_SetActiveTexTablePtr(void *table_ptr, void *base_ptr) {
    Render_SetActiveTextureTable((s32)(uintptr_t)table_ptr, base_ptr);
}

static inline RenderClipVertex *Render_GetClipBufA(void) {
    return (RenderClipVertex *)&gRender_ClipBufA;
}

static inline RenderClipVertex *Render_GetClipBufB(void) {
    return (RenderClipVertex *)&gRender_ClipBufB;
}

static inline RenderActorNode *Render_PtrAsActorNode(void *ptr) {
    return (RenderActorNode *)ptr;
}

static inline s32 *Render_PtrAsS32(void *ptr) {
    return (s32 *)ptr;
}

static inline void Render_SetVisualSubFlags(RenderVisualComponent *comp, u16 mask) {
    comp->hdr.flags_raw = (comp->hdr.flags_raw & 0xFFFF0003U) |
                          ((((comp->hdr.flags_raw >> 2) & 0x3FFFU) | (u32)mask) << 2);
}

static inline void Render_OrMotionShift17(RenderVisualComponent *comp, u32 bits) {
    comp->motion_flags = (comp->motion_flags & 0xFF81FFFFU) |
                         ((((comp->motion_flags >> 17) & 0x3FU) | bits) << 17);
}

static inline void Render_OrMotionShift23(RenderVisualComponent *comp, u32 bits) {
    comp->motion_flags = (comp->motion_flags & 0x007FFFFFU) |
                         (((comp->motion_flags >> 23) | bits) << 23);
}

static inline void Render_SetClipOutputPtr(RenderClipVertex *ptr) {
    gRender_ClipOutputPtr = (u32)(uintptr_t)ptr;
}

static inline RenderClipVertex *Render_GetClipOutputPtr(void) {
    return (RenderClipVertex *)(uintptr_t)gRender_ClipOutputPtr;
}

static inline void Render_SetClipSrcPtr(RenderClipVertex *ptr) {
    gRender_ClipSrcPtr = (u32)(uintptr_t)ptr;
}

static inline RenderClipVertex *Render_GetClipSrcPtr(void) {
    return (RenderClipVertex *)(uintptr_t)gRender_ClipSrcPtr;
}

static inline void Render_SetClipDstPtr(RenderClipVertex *ptr) {
    gRender_ClipDstPtr = (u32)(uintptr_t)ptr;
}

static inline RenderClipVertex *Render_GetClipDstPtr(void) {
    return (RenderClipVertex *)(uintptr_t)gRender_ClipDstPtr;
}

static inline void Render_SetClipCurPtr(RenderClipVertex *ptr) {
    gRender_ClipCurPtr = (u32)(uintptr_t)ptr;
}

static inline void Render_SetClipSwapPtr(RenderClipVertex *ptr) {
    gRender_ClipSwapPtr = (u32)(uintptr_t)ptr;
}

static inline void **Render_PtrAsVoidPtrSlot(void *ptr) {
    return (void **)ptr;
}

static inline RenderVisualExt *Render_PtrAsExt(void *ptr) {
    return (RenderVisualExt *)ptr;
}

static inline RenderVisualExt *Render_GetExtendedBlock(RenderVisualComponent *comp) {
    return (RenderVisualExt *)(comp + 1);
}

static inline RenderPortalLink *Render_PtrAsPortalLink(void *ptr) {
    return (RenderPortalLink *)ptr;
}

static inline u16 *Render_PtrAsU16(void *ptr) {
    return (u16 *)ptr;
}

static inline RenderStageObjectPlacement *Render_PtrAsStageObj(void *ptr) {
    return (RenderStageObjectPlacement *)ptr;
}

static inline RenderRomStageHeader *Render_PtrAsStageHeader(void *ptr) {
    return (RenderRomStageHeader *)ptr;
}

static inline RenderTexPaletteEntry *Render_PtrAsTexPalette(void *ptr) {
    return (RenderTexPaletteEntry *)ptr;
}

static inline RenderTexMetaEntry *Render_PtrAsTexMeta(void *ptr) {
    return (RenderTexMetaEntry *)ptr;
}

static inline RenderBootContext *Render_GetBootContext(void) {
    return (RenderBootContext *)(uintptr_t)(u32)gAi_CameraArray;
}

static inline s32 Render_GetBootWorldRootS32(void) {
    return (s32)(uintptr_t)Render_GetBootContext()->world_root_ptr;
}

static inline RenderVisualComponent *Render_GetBootWorldRoomList(void) {
    return *Render_GetBootContext()->world_root_ptr;
}

static inline RenderStageObjectPlacement *Render_ModelHeaderArgAsPlacement(u16 *model_header) {
    return (RenderStageObjectPlacement *)(void *)model_header;
}

static inline RenderRomStageHeader *Render_U16PtrAsStageHdr(u16 *ptr) {
    return (RenderRomStageHeader *)(void *)ptr;
}

static inline RenderAnimQuadTarget *Render_PtrAsAnimQuadTarget(void *ptr) {
    return (RenderAnimQuadTarget *)ptr;
}

static inline RenderRadarPoint *Render_PtrAsRadarList(void *ptr) {
    return (RenderRadarPoint *)ptr;
}

static inline s16 *Render_PtrAsS16(void *ptr) {
    return (s16 *)ptr;
}

static inline s16 *Render_GetRomBankList(const u32 *sym) {
    return (s16 *)(uintptr_t)sym;
}

static inline s16 *Render_GetOverlayStageIdTable(void) {
    return (s16 *)(uintptr_t)&gRender_OverlayStageIdTable;
}

static inline s16 *Render_GetCoreBankListPtr(void) {
    return (s16 *)&gCore_StageSelectWeaponSlots;
}

static inline s16 *Render_GetSharedBankListPtr(void) {
    return (s16 *)&gRender_SharedBankListPtr;
}

static inline RenderGfxCmd *Render_GetDisplayListCmdHead(void) {
    return (RenderGfxCmd *)(uintptr_t)(u32)gCamera_MainDlCmd;
}

static inline RenderPlane4f *Render_PtrAsPlane(void *ptr) {
    return (RenderPlane4f *)ptr;
}

static inline RenderMatrix3x3f *Render_PtrAsMatrix3x3f(void *ptr) {
    return (RenderMatrix3x3f *)ptr;
}

static inline RenderSplineState *Render_PtrAsSplineState(void *ptr) {
    return (RenderSplineState *)ptr;
}

static inline u8 *Render_GetFogColorBytes(void) {
    return gRender_FogColorBytes;
}

static inline u8 *Render_GetSkyColorBytes(void) {
    return gRender_SkyColorBytes;
}

static inline Vec3f *Render_S32AsVec3f(s32 addr) {
    return (Vec3f *)(uintptr_t)addr;
}


/* Shared internal helpers/state across split subsystem modules. */
void *Render_AllocScratchRootPtr(void);
RenderPortalLink *RoomPortal_AllocLinkNode(void *portal_def);

#endif /* RENDER_MODELS_AND_ANIM_H */
