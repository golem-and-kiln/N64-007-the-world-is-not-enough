#ifndef BOOT_ENTRY_AND_SCHEDULER_H
#define BOOT_ENTRY_AND_SCHEDULER_H

#include "common.h"
#include "types/twine_structs.h"

/* ROM addresses and overlay/audio segment spans used during boot and streaming. */
#define ROM_ANIM_DATA_BASE              0x000F8D70U
#define ROM_CLIP_TABLE_OFFSET           0x00437E38U
#define ROM_OVL_BANK0_START             0x014977A0U
#define ROM_OVL_BANK0_END               0x014A8380U
#define ROM_OVL_BANK1_START             0x014A8380U
#define ROM_OVL_BANK1_END               0x014BA940U
#define ROM_OVL_BANK2_START             0x014BA940U
#define ROM_OVL_BANK2_END               0x014CD630U
#define ROM_AUDIO_CTL_START             0x014CD630U
#define ROM_AUDIO_CTL_END               0x014D0ED0U
#define ROM_AUDIO_TBL_START             0x014D0ED0U
#define ROM_AUDIO_TBL_END               0x014DDC00U
#define ROM_AUDIO_SFX_START             0x014DDC00U
#define ROM_AUDIO_SFX_END               0x014E2500U
#define ROM_AUDIO_WAVE_BASE             0x014E2500U
#define ROM_AUDIO_SEQ_BANK              0x01D69630U

#define BOOT_MAIN_BSS_SIZE              0x000406F0U
#define BOOT_EXPANSION_RAM_END          0x80800000U
#define BOOT_STANDARD_RAM_END           0x80400000U
#define BOOT_EXPANSION_FB_SIZE          0x0004B000U
#define BOOT_STANDARD_FB_SIZE           0x00025800U
#define BOOT_UCODE_BOOT_SIZE            0x000000D0

#define ANIM_POSE_ALLOC_TAG             0x21
#define ANIM_BOUNDS_ALLOC_TAG           0x1C
#define RENDER_POOL_ALLOC_TAG           0x31

#define ANIM_DEFAULT_CLIP_ID            0x71
#define ANIM_MAX_CLIP_COUNT             0x40B
#define ANIM_CLIP_CACHE_SLOTS           6
#define ANIM_SKELETON_CACHE_SLOTS       8
#define ANIM_MASK_CACHE_SLOTS           6

/* Actor animation channel flag bits. */
#define ANIM_FLAG_LOOPING               0x00000001
#define ANIM_FLAG_STORAGE_MASK          0x00000003
#define ANIM_FLAG_BLEND_MASK            0x0000000C
#define ANIM_FLAG_PAUSED                0x00000010
#define ANIM_FLAG_DELAY_ACTIVE          0x00000020
#define ANIM_FLAG_HOLD_ACTIVE           0x00000040
#define ANIM_FLAG_MOVE_X                0x00000080
#define ANIM_FLAG_MOVE_Y                0x00000100
#define ANIM_FLAG_MOVE_Z                0x00000200
#define ANIM_FLAG_UPDATE_ROOT_POS       0x00001000
#define ANIM_FLAG_REVERSE               0x00002000
#define ANIM_FLAG_POSE_SYNCED           0x00004000
#define ANIM_FLAG_ROOT_VEL_RESET        0x00008000
#define ANIM_FLAG_FORCE_FIRST_TICK      0x00010000
#define ANIM_FLAG_NO_BANK_REMAP         0x00020000
#define ANIM_FLAG_KEYFRAME_MODE         0x00040000
#define ANIM_FLAG_HEAD_AIM_ACTIVE       0x00080000
#define ANIM_FLAG_HEAD_AIM_HOLD         0x00100000
#define ANIM_FLAG_FEMALE_RIG            0x00200000
#define ANIM_FLAG_TELEPORTED            0x00400000

/* Actor top-level flags (actor->flags at +0x58). */
#define ACTOR_FLAG_VISIBLE_WORLD        0x00000004
#define ACTOR_FLAG_HIDE_BONE_MODELS     0x00000008
#define ACTOR_FLAG_LIT_SURFACE          0x00000400
#define ACTOR_FLAG_ORTHO_SCREEN_SPACE   0x00001000
#define ACTOR_FLAG_DYNAMIC_LIGHT        0x00002000
#define ACTOR_FLAG_REFLECTION_PASS      0x00004000
#define ACTOR_FLAG_MINIATURE_SCALE      0x00008000
#define ACTOR_FLAG_STATIC_TINT          0x00010000
#define ACTOR_FLAG_CUTSCENE_TRACK       0x00040000

/* Camera render flags (camera->render_flags at +0x100). */
#define CAMERA_FLAG_FOG_ALPHA           0x00000001
#define CAMERA_FLAG_LIGHT_TINT          0x00000002
#define CAMERA_FLAG_ALPHA_HALF          0x00000004
#define CAMERA_FLAG_CLEAR_ACTIVE        0x00000040

typedef enum GameMode {
    GAME_MODE_BOOT_MENU = 0,
    GAME_MODE_INGAME = 1,
    GAME_MODE_PAUSE_ENTER = 2,
    GAME_MODE_PAUSE_EXIT = 3,
    GAME_MODE_STAGE_LOAD = 4,
    GAME_MODE_CUTSCENE_LOAD = 5,
    GAME_MODE_CUTSCENE_INIT = 6,
    GAME_MODE_CUTSCENE_PLAY = 7,
    GAME_MODE_DEATH_MENU_INIT = 8,
    GAME_MODE_DEATH_FADE_IN = 9,
    GAME_MODE_MISSION_FAIL = 10,
    GAME_MODE_PAUSE_RETURN = 11,
    GAME_MODE_FADE_OUT_TO_MODE = 12,
    GAME_MODE_FADE_IN_TO_MODE = 13,
    GAME_MODE_FADE_STEP = 14,
    GAME_MODE_END_SEQUENCE = 15,
    GAME_MODE_CUTSCENE_CLEANUP = 16,
    GAME_MODE_DEMO_STOP = 17,
    GAME_MODE_LOGO_FADE_IN = 18,
    GAME_MODE_MULTIPLAYER_SETUP = 19
} GameMode;

typedef enum AnimStorageMode {
    ANIM_STORAGE_PACKED_ROOT = 0,
    ANIM_STORAGE_QUAT_ROOT = 1,
    ANIM_STORAGE_PACKED_FULL = 2,
    ANIM_STORAGE_QUAT_FULL = 3
} AnimStorageMode;

typedef enum AnimEventOp {
    ANIM_EVENT_END = 0,
    ANIM_EVENT_PROP_SOUND_COOLDOWN = 1,
    ANIM_EVENT_PROP_SOUND_STAGE = 2,
    ANIM_EVENT_FOOTSTEP_DUST = 3,
    ANIM_EVENT_ACTOR_ACTION_SFX = 4,
    ANIM_EVENT_PARENT_POS_SFX = 5
} AnimEventOp;

typedef enum AnimScriptOp {
    ANIM_OP_BRANCH_TABLE_0 = 0,
    ANIM_OP_BRANCH_TABLE_1 = 1,
    ANIM_OP_BRANCH_TABLE_2 = 2,
    ANIM_OP_BRANCH_TABLE_3 = 3,
    ANIM_OP_WAIT_KEYFRAME = 4,
    ANIM_OP_END_OR_QUEUE = 5,
    ANIM_OP_LOOP_OR_PAUSE = 6,
    ANIM_OP_PING_PONG = 7,
    ANIM_OP_STOP = 8,
    ANIM_OP_NOP = 9,
    ANIM_OP_SKIP_RELATIVE = 10,
    ANIM_OP_RANDOM_BRANCH = 11,
    ANIM_OP_PLAY_UI_SFX = 12,
    ANIM_OP_PLAY_POS_SFX = 13,
    ANIM_OP_SET_MIN_FRAME = 14,
    ANIM_OP_SET_MAX_FRAME = 15,
    ANIM_OP_SET_PLAYBACK_RATE = 16,
    ANIM_OP_SET_BLEND_STEP = 17,
    ANIM_OP_SET_FRAME_SPEED = 18,
    ANIM_OP_SET_OVERRIDE_START = 19,
    ANIM_OP_DELAY_FRAMES = 20,
    ANIM_OP_CROSSFADE_CLIP = 21,
    ANIM_OP_SNAP_CLIP = 22,
    ANIM_OP_CROSSFADE_CLIP_REVERSE = 23,
    ANIM_OP_SET_FLAGS = 24,
    ANIM_OP_CLEAR_FLAGS = 25,
    ANIM_OP_SET_EVENT_STREAM = 26,
    ANIM_OP_JUMP_CLIP = 27,
    ANIM_OP_JUMP_SUBROUTINE = 28,
    ANIM_OP_SET_KEYFRAME_TABLE = 29
} AnimScriptOp;

typedef enum AnimActionMode {
    ANIM_ACTION_NONE = 0,
    ANIM_ACTION_BEGIN_BLEND_IN = 1,
    ANIM_ACTION_BLENDING_IN = 2,
    ANIM_ACTION_HOLDING = 3,
    ANIM_ACTION_BEGIN_BLEND_OUT = 4,
    ANIM_ACTION_BLENDING_OUT = 5,
    ANIM_ACTION_FINISHING = 6
} AnimActionMode;

typedef enum ActorDrawStateId {
    ACTOR_DRAW_STATE_NONE = 0,
    ACTOR_DRAW_STATE_ENV_A = 1,
    ACTOR_DRAW_STATE_SKY_A = 2,
    ACTOR_DRAW_STATE_ENV_B = 3,
    ACTOR_DRAW_STATE_SKY_B = 4,
    ACTOR_DRAW_STATE_SOLID_A = 5,
    ACTOR_DRAW_STATE_SOLID_B = 6,
    ACTOR_DRAW_STATE_DECAL_A = 7,
    ACTOR_DRAW_STATE_BLEND_C = 8,
    ACTOR_DRAW_STATE_SKY_C = 9,
    ACTOR_DRAW_STATE_ALPHA_A = 10,
    ACTOR_DRAW_STATE_SKIP = 11,
    ACTOR_DRAW_STATE_ALPHA_B = 12,
    ACTOR_DRAW_STATE_GLASS_A = 13,
    ACTOR_DRAW_STATE_MATTE_A = 14,
    ACTOR_DRAW_STATE_GLASS_B = 15,
    ACTOR_DRAW_STATE_MATTE_B = 16
} ActorDrawStateId;

typedef enum ViSwapMode {
    VI_SWAP_DRAIN_AND_WAIT = 0,
    VI_SWAP_DOUBLE_BUFFER = 1,
    VI_SWAP_TRIPLE_WAIT = 2
} ViSwapMode;

typedef enum AnimFemaleRemapClipId {
    ANIM_CLIP_IDLE_STAND = 0x002,
    ANIM_CLIP_WALK_READY = 0x007,
    ANIM_CLIP_PATROL_A = 0x106,
    ANIM_CLIP_PATROL_B = 0x10B,
    ANIM_CLIP_ALERT_A = 0x124,
    ANIM_CLIP_ALERT_B = 0x125,
    ANIM_CLIP_ALERT_C = 0x128,
    ANIM_CLIP_ALERT_D = 0x129,
    ANIM_CLIP_GUARD_A = 0x14D,
    ANIM_CLIP_GUARD_B = 0x153,
    ANIM_CLIP_RUN_FORWARD = 0x15F,
    ANIM_CLIP_WALK_FORWARD = 0x165,
    ANIM_CLIP_REACT_A = 0x209,
    ANIM_CLIP_REACT_B = 0x20A,
    ANIM_CLIP_POSE_HOLD = 0x2A9,
    ANIM_CLIP_CUTSCENE_A = 0x2E9,
    ANIM_CLIP_CUTSCENE_B = 0x2EA,
    ANIM_CLIP_CUTSCENE_C = 0x2EB,
    ANIM_CLIP_COMBAT_ALT = 0x46D
} AnimFemaleRemapClipId;

typedef struct GfxCmd {
    u32 w0;
    u32 w1;
} GfxCmd;

typedef struct Quat4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Quat4f;

typedef struct Mtx3x3Pos {
    f32 m[3][3];
    Vec3f pos;
} Mtx3x3Pos;

typedef struct Mtx4f {
    f32 m[4][4];
} Mtx4f;

typedef struct BootViModeRow {
    u32 w0;
    u32 w1;
    u32 w2;
    u32 w3;
} BootViModeRow;

typedef struct BootViModeConfig {
    BootViModeRow rows[5];
} BootViModeConfig;

typedef struct RenderFrameWorkArea {
    u8 buffer_head[0x74C];
    void *mtx_pool;
    GfxCmd *main_dl_base;
    u32 pad_754;
    u8 vtx_buffer[0x1658 - 0x758];
    void *vtx_cursor;
    u32 pad_165C;
    u8 light_buffer[0x1A60 - 0x1660];
    void *light_cursor;
    u32 pad_1A64;
    u8 overlay_dl_buffer[0x1B68 - 0x1A68];
    GfxCmd *overlay_dl_cursor;
    u32 pad_1B6C;
    u8 hud_dl_buffer[0x1C70 - 0x1B70];
    GfxCmd *hud_dl_cursor;
    u32 pad_1C74;
} RenderFrameWorkArea;

typedef struct RenderFrameContext {
    s32 active_flag;
    u32 pad_04;
    void *ucode_boot;
    s32 ucode_boot_size;
    void *ucode_text;
    s32 ucode_text_size;
    void *ucode_data;
    s32 ucode_data_size;
    void *dram_stack;
    s32 dram_stack_size;
    void *output_buff;
    void *output_buff_end;
    GfxCmd *dl_start;
    s32 dl_bytes;
    void *yield_data_ptr;
    s32 yield_data_size;
    RenderFrameWorkArea work;
} RenderFrameContext;

typedef struct SkeletonBone {
    s16 bone_idx;
    s16 parent_idx;
    Vec3f offset;
    Vec3f tip_offset;
    u32 pad_1C;
} SkeletonBone;

typedef struct SkeletonDesc {
    u32 rom_offset;
    s16 bone_count;
    s16 has_positions;
} SkeletonDesc;

typedef struct AnimClipHeader {
    u16 frame_count;
    u16 skeleton_and_flags;
    u32 data_rom_offset;
    Vec3f pos_scale;
    Vec3f pos_bias;
} AnimClipHeader;

typedef struct AnimClipBoundsTable {
    f32 total_distance;
    s32 segment_count;
    f32 delta_y;
    f32 cumulative_dist[1];
} AnimClipBoundsTable;

typedef struct AnimPoseBuffer {
    s32 header;
    u32 pad_04;
    s32 words[392];
} AnimPoseBuffer;

typedef struct ModelEntry {
    u32 display_list;
    u8 pad_04[0x42];
    u8 loaded_flag;
} ModelEntry;

struct Actor;

typedef void (*AnimQuatLerpFn)(f32 t, void *a, void *b, void *out);
typedef void (*AnimEulerToMatrixFn)(void *angles, void *out);
typedef void (*AnimFixedEulerToQuatFn)(void *angles, void *out);
typedef void (*AnimEndCallback)(void *actor);

typedef union AnimCallbackSlot {
    s32 raw;
    AnimEndCallback fn;
} AnimCallbackSlot;

typedef struct AnimChannelState {
    s32 flags;
    f32 playback_rate;
    f32 blend_step;
    f32 frame_speed;
    f32 frame_phase;
    f32 blend_factor;
    f32 blend_rate;
    f32 keyframe_dist;
    f32 target_speed;
    f32 root_y_with_bias;
    Vec3f prev_root_pos;
    Vec3f blend_root_delta;
    AnimPoseBuffer *pose_a;
    AnimPoseBuffer *pose_b;
    AnimPoseBuffer *pose_out;
    AnimClipBoundsTable *keyframe_table;
    s16 *script_pc;
    u16 *event_stream;
    ModelEntry **bone_models;
    ModelEntry *held_model_primary;
    ModelEntry *held_model_secondary;
    ModelEntry *head_model;
    AnimCallbackSlot on_end;
    f32 root_move_scale_x;
    f32 root_move_scale_y;
    f32 root_move_scale_z;
    s16 facing_yaw;
    s16 facing_pitch;
    s16 prev_frame;
    s16 active_clip_id;
    s16 current_frame;
    s16 last_event_frame;
    s16 override_start_frame;
    s16 override_end_frame;
    s16 min_frame;
    s16 max_frame;
    s16 queued_clip_id;
    s16 current_clip_id;
    s16 delay_counter;
    s16 pose_byte_size;
    s16 aim_yaw[2];
    s16 aim_pitch[2];
    u8 pad_B0;
    u8 character_id;
    u8 skeleton_id;
    u8 bone_count;
    u8 sound_cooldown;
    u8 pad_B5[3];
} AnimChannelState;

typedef struct AnimActorState {
    Vec3f *bone_starts;
    Vec3f *bone_ends;
    u32 pad_08;
    u16 status_flags;
    s8 profile_id;
    s8 pad_0F;
    u8 pad_10;
    u8 prop_sound_type;
    u16 pad_12;
    AnimChannelState channel;
} AnimActorState;

typedef struct MountTrackState {
    u8 pad_00[0x58];
    f32 yaw;
} MountTrackState;

typedef struct CharacterActionState {
    u8 pad_00[0x34];
    f32 move_speed;
    u8 pad_38[0x20];
    f32 mount_yaw;
    u8 pad_5C[0x10];
    MountTrackState *ground_mount_state;
    u8 pad_70[0x0C];
    f32 blend_weight;
    u8 pad_80[0x0C];
    f32 blend_alpha;
    u8 pad_90[0x28];
    MountTrackState *mounted_state;
    u8 pad_BC[0x60];
    f32 head_yaw_ratio;
    f32 pad_120;
    f32 head_pitch_ratio;
    u8 pad_128[0x54];
    s16 turn_rate;
    u8 pad_17E[0x12];
    s8 action_mode;
    s8 action_id;
    s8 queued_action_id;
    s8 action_timer;
    u8 action_active;
    u8 action_strength;
} CharacterActionState;

typedef struct RoomLighting {
    u8 pad_00[0x64];
    u8 light_r;
    u8 light_g;
    u8 light_b;
    u8 pad_67;
} RoomLighting;

typedef struct WaterPlane {
    u8 pad_00[0x20];
    f32 height;
} WaterPlane;

typedef struct Room {
    u8 pad_00[0x20];
    RoomLighting *lighting;
    u8 pad_24[0x18];
    WaterPlane *water_plane;
} Room;

typedef struct Actor {
    u8 pad_00[0x18];
    struct Actor *parent;
    u32 pad_1C;
    Room *room;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    u8 pad_48[0x0C];
    f32 scale;
    u32 flags;
    u32 pad_5C;
    u32 model_flags;
    f32 bounding_radius;
    AnimActorState *anim;
    CharacterActionState *char_state;
    ModelEntry *held_model;
    u32 pad_74;
    u16 actor_type;
    u16 pad_7A;
    s16 sub_type;
    u8 draw_state;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 alpha;
} Actor;

typedef struct Camera {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x34];
    f32 vp_left;
    f32 vp_right;
    f32 vp_top;
    f32 vp_bottom;
    f32 vp_offset_x;
    f32 vp_offset_y;
    u8 pad_68[0x50];
    f32 inv_view_mtx[3][3];
    u8 pad_DC[0x24];
    u32 render_flags;
    u8 pad_104[0x20];
    f32 flash_alpha;
    f32 pad_128;
    f32 fade_alpha;
    u32 pad_130;
    s32 fade_byte;
    u8 pad_138[0x0A];
    s8 clear_frames;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 pad_146[2];
} Camera;

typedef struct OverlayWidget {
    u8 pad_00[0x10];
    s32 lifetime;
    u32 pad_14;
    s32 state;
    s16 vel_x;
    s16 vel_y;
    s16 pos_x;
    s16 pos_y;
    u16 pad_24;
    u16 width;
    u8 pad_28;
    u8 height;
    u8 pad_2A;
    u8 style_flags;
} OverlayWidget;

typedef struct WeaponRegistrySlot {
    u32 slot_id;
    u8 pad_04;
    u8 char_id;
    u16 flags;
    u32 pad_08;
} WeaponRegistrySlot;

typedef struct StageMetadata {
    u32 pad_00;
    s32 stage_id;
} StageMetadata;

typedef struct AnimProfileU8Field {
    u8 val;
    u8 pad[0xE7];
} AnimProfileU8Field;

typedef struct AnimProfileU16Field {
    u16 val;
    u8 pad[0xE6];
} AnimProfileU16Field;

typedef struct AnimProfileModelField {
    s16 variant_id;
    s16 model_id;
    u8 anim_bank_idx;
    u8 pad[0xE3];
} AnimProfileModelField;

typedef struct AnimProfileF32Field {
    f32 val;
    u8 pad[0xE4];
} AnimProfileF32Field;

typedef struct AnimCharDesc {
    s16 skeleton_id;
    u16 pad_02;
    s16 *body_part_type;
    u8 *default_variants;
} AnimCharDesc;

typedef struct AnimHeadSwapEntry {
    s16 bone_idx;
    s16 variant_id;
    s16 model_sub;
} AnimHeadSwapEntry;

typedef struct AnimIndexedClipEntry {
    u16 key;
    s16 clip_id;
    u16 flags;
} AnimIndexedClipEntry;

typedef struct AnimRemapHeader {
    s16 clip_id;
    s16 variant_count;
} AnimRemapHeader;

typedef struct AnimRemapVariant {
    s8 from_variant;
    s8 to_variant;
} AnimRemapVariant;

typedef struct AnimClassVariantPair {
    s8 class_id;
    s8 variant_id;
} AnimClassVariantPair;

typedef struct AudioBankTableEntry {
    u32 sentinel;
    u32 pad_04;
    u16 bank_id;
    u16 track_id;
} AudioBankTableEntry;

typedef struct AnimPackedHalfwordVec3 {
    u16 x;
    u16 y;
    u16 z;
} AnimPackedHalfwordVec3;

typedef struct AnimSkeletonCache {
    SkeletonBone bones[0x640 / sizeof(SkeletonBone)];
} AnimSkeletonCache;

typedef struct BootDisplayBufferEntry {
    void *fb;
} BootDisplayBufferEntry;

typedef struct RenderTimePair {
    u32 hi;
    u32 lo;
} RenderTimePair;

typedef struct AnimScriptPtrTable {
    s16 *scripts[1];
} AnimScriptPtrTable;

typedef struct AnimEventPtrTable {
    u16 *streams[1];
} AnimEventPtrTable;

typedef struct AnimBoundsPtrTable {
    AnimClipBoundsTable **entries[1];
} AnimBoundsPtrTable;

typedef union BootFloatBitsConv {
    f32 fval;
    u32 bits;
} BootFloatBitsConv;


/* Shared internal helpers/state across split subsystem modules. */
extern AnimQuatLerpFn sAnimQuatLerpFn;
extern AnimEulerToMatrixFn sAnimEulerToMatrixFn;
extern AnimFixedEulerToQuatFn sAnimFixedEulerToQuatFn;
void Boot_DmaReadSync(void *dst_ptr, s32 rom_addr, u32 size);
void Anim_CopyPoseWords(void *dst_ptr, const void *src_ptr, u32 byte_count);
void Anim_PlaySfxAtPos(s32 sfx_id, void *pos_ptr);
void Anim_PlayActorActionSfx(Actor *actor, void *pos_ptr);
s32 Anim_ForceStartActorClip(void *actor_ptr, s16 clip_id);
WeaponRegistrySlot *Anim_FindWeaponRegistrySlot(u8 char_id);
s32 Anim_ClampS32(s32 val, s32 min_val, s32 max_val);
s16 Anim_ClampS16(s16 val, s16 min_val, s16 max_val);
f32 Anim_ClampF32(f32 val, f32 min_val, f32 max_val);
void Render_WriteTimePair(void *out_hi_ptr, void *out_lo_ptr, u64 value);
void Render_PushGfxCmd(u32 w0, u32 w1);
void Render_PushGfxCmdAt(void **cursor_slot, u32 w0, u32 w1);
void ModelRender_SubmitDlAtS32(ModelEntry *model, s32 *dl_cursor_slot);

#endif /* BOOT_ENTRY_AND_SCHEDULER_H */
