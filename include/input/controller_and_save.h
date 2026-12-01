#ifndef INPUT_CONTROLLER_AND_SAVE_H
#define INPUT_CONTROLLER_AND_SAVE_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"

/* Function pointer typedefs */
typedef void (*InputViCallbackFn)(void);
typedef void (*InputThreadEntryFn)(void *);
typedef void (*InputVoidFn)(void);

static inline InputThreadEntryFn Input_MakeThreadEntry(InputVoidFn fn) {
    return (InputThreadEntryFn)(uintptr_t)fn;
}

/* Scheduler task message types */
typedef enum InputSchedMsgType {
    INPUT_SCHED_MSG_GFX_TASK = 1,
    INPUT_SCHED_MSG_AUDIO_TASK = 2,
    INPUT_SCHED_MSG_RSP_DONE = 0x81
} InputSchedMsgType;

/* Actor types toggled during cutscenes */
typedef enum InputCutsceneActorType {
    INPUT_CS_ACTOR_GUARD = 1,
    INPUT_CS_ACTOR_PLAYER = 2,
    INPUT_CS_ACTOR_SCRIPTED_GUARD = 0x4C,
    INPUT_CS_ACTOR_MP_PLAYER = 0x4D
} InputCutsceneActorType;

/* Cutscene timeline stream opcodes (0x00..0x24) */
typedef enum InputCutsceneOpcode {
    INPUT_CS_CMD_SET_STAGE = 0x00,
    INPUT_CS_CMD_CAMERA_POS = 0x01,
    INPUT_CS_CMD_CAMERA_POS_STEP = 0x02,
    INPUT_CS_CMD_SKIP_12_A = 0x03,
    INPUT_CS_CMD_CAMERA_TRACK_RESET = 0x04,
    INPUT_CS_CMD_CAMERA_TARGET_POS = 0x05,
    INPUT_CS_CMD_CAMERA_TARGET_STEP = 0x06,
    INPUT_CS_CMD_SKIP_12_B = 0x07,
    INPUT_CS_CMD_CAMERA_TRACK_ADVANCE = 0x08,
    INPUT_CS_CMD_CAMERA_FOV_INIT = 0x09,
    INPUT_CS_CMD_CAMERA_FOV_LERP = 0x0A,
    INPUT_CS_CMD_PROP_A = 0x0B,
    INPUT_CS_CMD_PROP_B = 0x0C,
    INPUT_CS_CMD_PROP_C = 0x0D,
    INPUT_CS_CMD_SET_TRACK_ANIM = 0x0E,
    INPUT_CS_CMD_MOVE_TRACK_TO = 0x0F,
    INPUT_CS_CMD_ROTATE_TRACK_TO = 0x10,
    INPUT_CS_CMD_SET_TRACK_POSE = 0x11,
    INPUT_CS_CMD_SPAWN_ACTOR_A = 0x12,
    INPUT_CS_CMD_SPAWN_ACTOR_B = 0x13,
    INPUT_CS_CMD_MOVE_TRACK_POS = 0x14,
    INPUT_CS_CMD_ROTATE_TRACK_EULER = 0x15,
    INPUT_CS_CMD_SET_TRACK_SCALE = 0x16,
    INPUT_CS_CMD_SET_TRACK_ALPHA = 0x17,
    INPUT_CS_CMD_SKIP_12_C = 0x18,
    INPUT_CS_CMD_ADVANCE_TRACK_POS = 0x19,
    INPUT_CS_CMD_CAMERA_FADE = 0x1A,
    INPUT_CS_CMD_HUD_REMAINING_SEC = 0x1B,
    INPUT_CS_CMD_TRACK_SOUND_OR_VFX = 0x1C,
    INPUT_CS_CMD_STOP_TRACK_SOUND = 0x1D,
    INPUT_CS_CMD_HUD_OBJECTIVE_TIMER = 0x1E,
    INPUT_CS_CMD_RESTART_MUSIC = 0x1F,
    INPUT_CS_CMD_STOP_MUSIC = 0x20,
    INPUT_CS_CMD_SPECIAL_EVENT = 0x21,
    INPUT_CS_CMD_WAIT_FRAMES = 0x22,
    INPUT_CS_CMD_END_STREAM = 0x23,
    INPUT_CS_CMD_NOP = 0x24
} InputCutsceneOpcode;

/* Special cutscene event codes dispatched by INPUT_CS_CMD_SPECIAL_EVENT */
typedef enum InputCutsceneSpecialEvent {
    INPUT_CS_EVENT_EXPLOSION_SHAKE = 0x64,
    INPUT_CS_EVENT_SET_CAMERA_RETRACK = 0x65,
    INPUT_CS_EVENT_RESPAWN_GUARDS = 0x66,
    INPUT_CS_EVENT_SPAWN_GUARD_EFFECT = 0x67,
    INPUT_CS_EVENT_SPAWN_GUARD_ALT = 0x68,
    INPUT_CS_EVENT_APPLY_ANIM_PROFILE = 0x69,
    INPUT_CS_EVENT_FAIL_OR_TRANSITION = 0x6A,
    INPUT_CS_EVENT_COMPLETE_OBJECTIVE_A = 0x6B,
    INPUT_CS_EVENT_SET_LOOK_TARGET = 0x6C,
    INPUT_CS_EVENT_CLEAR_LOOK_TARGET = 0x6D,
    INPUT_CS_EVENT_COMPLETE_OBJECTIVE_B = 0x6E,
    INPUT_CS_EVENT_COMPLETE_OBJECTIVES_C = 0x6F,
    INPUT_CS_EVENT_ENABLE_TRACK_VFX = 0x70,
    INPUT_CS_EVENT_DISABLE_TRACK_VFX = 0x71,
    INPUT_CS_EVENT_TRIGGER_FAIL_4 = 0x72,
    INPUT_CS_EVENT_DETONATE_CHARGE = 0x73,
    INPUT_CS_EVENT_SPAWN_TRACK_VFX_ACTOR = 0x74,
    INPUT_CS_EVENT_SET_TRACK_MODEL = 0x75,
    INPUT_CS_EVENT_SET_END_FLAG = 0x76
} InputCutsceneSpecialEvent;

/* libultra PFS error codes passed to Pak_MapPfsError */
typedef enum InputPfsErrorCode {
    INPUT_PFS_ERR_OK = 0,
    INPUT_PFS_ERR_NOPACK = 1,
    INPUT_PFS_ERR_NEW_PACK = 2,
    INPUT_PFS_ERR_INCONSISTENT = 3,
    INPUT_PFS_ERR_CONTRFAIL = 4,
    INPUT_PFS_ERR_INVALID = 5,
    INPUT_PFS_ERR_BAD_DATA = 6,
    INPUT_PFS_ERR_DATA_FULL = 7,
    INPUT_PFS_ERR_DIR_FULL = 8,
    INPUT_PFS_ERR_EXIST = 9,
    INPUT_PFS_ERR_ID_FATAL = 10,
    INPUT_PFS_ERR_DEVICE = 11
} InputPfsErrorCode;

/* Game-level Controller Pak status codes */
typedef enum InputPakStatusCode {
    INPUT_PAK_STATUS_OK = 0,
    INPUT_PAK_STATUS_LOAD_OK = 1,
    INPUT_PAK_STATUS_SAVE_OK = 3,
    INPUT_PAK_STATUS_DELETE_OK = 4,
    INPUT_PAK_STATUS_ERR_0F = 0x0F,
    INPUT_PAK_STATUS_NOPACK = 0x10,
    INPUT_PAK_STATUS_INVALID = 0x11,
    INPUT_PAK_STATUS_NEW_PACK = 0x12,
    INPUT_PAK_STATUS_CONTRFAIL = 0x15,
    INPUT_PAK_STATUS_ID_FATAL = 0x20,
    INPUT_PAK_STATUS_REPAIR_FAIL = 0x21,
    INPUT_PAK_STATUS_REPAIR_NEW = 0x22,
    INPUT_PAK_STATUS_CRC_FAIL = 0x24,
    INPUT_PAK_STATUS_DEVICE_ALT = 0x25,
    INPUT_PAK_STATUS_FULL = 0x30,
    INPUT_PAK_STATUS_NO_CONT = 0x40,
    INPUT_PAK_STATUS_NO_EXPANSION = 0x41,
    INPUT_PAK_STATUS_RUMBLE_OR_DEVICE = 0x62,
    INPUT_PAK_STATUS_CORRUPT_ID = 0x63,
    INPUT_PAK_STATUS_SLOT_EMPTY = 0x80,
    INPUT_PAK_STATUS_SLOT_FOREIGN = 0x81,
    INPUT_PAK_STATUS_SLOT_INVALID = 0x82,
    INPUT_PAK_STATUS_PORT_READY = 0xA4,
    INPUT_PAK_STATUS_PORT_REPAIRED = 0xA5
} InputPakStatusCode;

/* Asynchronous SI / Controller Pak / EEPROM command IDs */
typedef enum InputPakAsyncCommand {
    INPUT_PAK_CMD_NONE = 0,
    INPUT_PAK_CMD_EEPROM_READ = 1,
    INPUT_PAK_CMD_EEPROM_WRITE = 2,
    INPUT_PAK_CMD_PFS_NUM_FILES = 3,
    INPUT_PAK_CMD_PFS_FREE_BLOCKS = 4,
    INPUT_PAK_CMD_PFS_FILE_STATE = 5,
    INPUT_PAK_CMD_PFS_DELETE_FILE = 6,
    INPUT_PAK_CMD_PFS_INIT_PAK = 7,
    INPUT_PAK_CMD_PFS_REPAIR_ID = 8,
    INPUT_PAK_CMD_PFS_RW_FILE = 9,
    INPUT_PAK_CMD_PFS_ALLOC_FILE = 10,
    INPUT_PAK_CMD_PFS_FIND_FILE = 11,
    INPUT_PAK_CMD_MOTOR_INIT = 12,
    INPUT_PAK_CMD_CONT_QUERY = 13,
    INPUT_PAK_CMD_GBPAK_INIT = 14
} InputPakAsyncCommand;

/* Ed decompression stream modes */
typedef enum InputEdMode {
    INPUT_ED_MODE_UNCOMPRESSED = 0,
    INPUT_ED_MODE_HUFFMAN_LZ = 1,
    INPUT_ED_MODE_LZ_FAST = 2
} InputEdMode;

/* Light ray-sweep hit classification */
typedef enum InputLightHitKind {
    INPUT_LIGHT_HIT_NONE = 0,
    INPUT_LIGHT_HIT_ROOM = 1,
    INPUT_LIGHT_HIT_ACTOR = 2
} InputLightHitKind;

/* Actor type values mapped by Actor_GetTypeMaskBit */
typedef enum InputActorTypeCode {
    INPUT_ACTOR_TYPE_GUARD = 1,
    INPUT_ACTOR_TYPE_PLAYER = 2,
    INPUT_ACTOR_TYPE_RESERVED_4 = 4,
    INPUT_ACTOR_TYPE_RESERVED_5 = 5,
    INPUT_ACTOR_TYPE_RESERVED_8 = 8,
    INPUT_ACTOR_TYPE_RESERVED_16 = 16,
    INPUT_ACTOR_TYPE_RESERVED_32 = 32
} InputActorTypeCode;

/* Audio music table entry (12 bytes) */
typedef struct InputMusicTrackEntry {
    u32 rom_start;
    u32 rom_end;
    u16 bank_id;
    u16 track_id;
} InputMusicTrackEntry;

/* Spatial sound listener / source views */
typedef struct InputSoundListener {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x1C];
    f32 yaw;
} InputSoundListener;

typedef struct InputSoundSource {
    Vec3f pos;
} InputSoundSource;

/* Task scheduler message and flags */
typedef struct InputSchedMessage {
    u8 msg_type;
    u8 pad_01[3];
    void *task_ptr;
} InputSchedMessage;

typedef struct InputSchedActiveFlags {
    u8 gfx_busy;
    u8 audio_state;
    u16 pad_02;
} InputSchedActiveFlags;

/* Heap allocator block header (16 bytes) */
typedef struct InputHeapBlock {
    u16 flags;
    s16 tag;
    u32 size;
    u32 pad_08;
    u32 pad_0C;
} InputHeapBlock;

/* Async DMA batch item and queue state */
typedef struct InputDmaBatchItem {
    u32 nbytes;
    u32 dev_addr;
    void *vaddr;
} InputDmaBatchItem;

typedef struct InputDmaAsyncState {
    u8 active;
    u8 pad_01;
    u16 total_count;
    u16 current_index;
    u16 pad_06;
    InputDmaBatchItem *items;
    void *notify_queue;
} InputDmaAsyncState;

/* Display list command pair (8 bytes) */
typedef struct InputGfxCmd {
    u32 words[2];
} InputGfxCmd;

/* Plane / frustum / portal / room / light structures */
typedef struct InputPlane4f {
    f32 a;
    f32 b;
    f32 c;
    f32 d;
} InputPlane4f;

typedef struct InputLightSource {
    struct InputLightSource *next;
    Vec3f pos_a;
    Vec3f pos_b;
    Vec3f dir;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 flag_index;
} InputLightSource;

typedef struct InputPortalQuadTri {
    u8 i0;
    u8 i1;
    u8 i2;
} InputPortalQuadTri;

typedef struct InputPortalWideTri {
    u16 i0;
    u16 i1;
    u16 i2;
} InputPortalWideTri;

typedef struct InputPortalGeom {
    u8 pad_00[0x34];
    Vec3f *vertices;
    u8 pad_38[0x04];
    void *indices;
    u16 tri_count;
    u8 pad_42[0x06];
    u32 flags;
} InputPortalGeom;

typedef struct InputPortalActor {
    u8 pad_00[0x58];
    u32 render_flags;
    u8 pad_5C[0x1E];
    s16 state_code;
} InputPortalActor;

struct InputRoomNode;

typedef struct InputRoomPortal {
    struct InputRoomPortal *next;
    struct InputRoomPortalGeomWrapper *geom_wrapper;
    struct InputRoomNode *target_room;
    InputPlane4f plane;
    InputPortalActor *actor;
} InputRoomPortal;

typedef struct InputRoomPortalGeomWrapper {
    u8 pad_00[0x3C];
    InputPortalGeom *geom;
} InputRoomPortalGeomWrapper;

typedef struct InputRoomMeta {
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    InputPlane4f planes[4];
    InputLightSource *lights;
    f32 light_intensity;
    InputRoomPortal *portals;
    u16 pad_5C;
    u16 pad_5E;
    u16 frame_stamp;
    u16 visit_stamp;
} InputRoomMeta;

typedef struct InputRoomActor {
    struct InputRoomActor *next;
    u8 pad_04[0x18];
    struct InputRoomActor *active_next;
    u8 pad_20[0x38];
    u32 flags;
    u8 pad_5C[0x1E];
    s16 state_code;
} InputRoomActor;

typedef struct InputRoomNode {
    InputRoomActor *actors;
    u8 pad_04[0x0C];
    struct InputRoomNode *list_next;
    u8 pad_14[0x08];
    struct InputRoomNode *active_next;
    InputRoomMeta *meta;
    u8 pad_24[0x1C];
    Vec3f center;
    f32 radius;
    u8 pad_50[0x08];
    u32 room_flags;
} InputRoomNode;

typedef struct InputLightCamera {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x30];
    f32 pad_4C;
    f32 max_x;
    f32 min_x;
    f32 max_y;
    f32 min_y;
    u8 pad_60[0x08];
    f32 fov_x;
    f32 fov_y;
    u8 pad_70[0x18];
    f32 inv_mat[3][3];
    Vec3f forward_dir;
    u8 pad_B8[0x04];
    f32 forward_dist;
} InputLightCamera;

typedef struct InputTransformProbe {
    Vec3f in_pos;
    Vec3f out_pos;
} InputTransformProbe;

typedef struct InputClippedVertex {
    Vec3f pos;
    u32 pad_0C[6];
} InputClippedVertex;

typedef struct InputClippedTriangle {
    InputClippedVertex verts[3];
} InputClippedTriangle;

typedef struct InputRoomBoundsRect {
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
} InputRoomBoundsRect;

/* Hit-reaction structures for Combat_ProcessActorHitReaction */
typedef struct InputHitSegment {
    f32 x;
    f32 height_y;
    f32 z;
} InputHitSegment;

typedef struct InputHitDetail {
    InputHitSegment *segments;
    u32 pad_04;
    f32 base_y;
    u8 pad_0C[0xA6];
    u8 disabled_index;
    s8 point_count;
} InputHitDetail;

typedef struct InputHitPropEntry {
    s8 start_index;
    s8 end_index;
    u16 pad_02;
    s32 model_id;
} InputHitPropEntry;

typedef struct InputModelAssetEntry {
    s32 dl_ptr;
    u8 pad_04[0x42];
    u8 render_flags;
} InputModelAssetEntry;

typedef struct InputCombatActor {
    u8 pad_00[0x20];
    InputRoomNode *room;
    Vec3f pos;
    u8 pad_30[0x38];
    InputHitDetail *hit_detail;
    u8 pad_6C[0x16];
    s16 alpha_level;
} InputCombatActor;

typedef struct InputLevelBufferRoot {
    InputRoomNode *default_room_list;
    u8 pad_04[0x748];
    s32 mtx_pool_base;
} InputLevelBufferRoot;

/* Cutscene subsystem structures */
typedef struct InputCutsceneModelMeta {
    u8 pad_00[0x47];
    u8 anim_bank_mode;
    u8 flags_48;
} InputCutsceneModelMeta;

typedef struct InputCutsceneModel {
    u8 pad_00[0x30];
    u32 packed_type_id;
    u8 pad_34[0x08];
    InputCutsceneModelMeta *meta;
    u8 pad_40[0x08];
    u8 flags_48;
} InputCutsceneModel;

typedef struct InputCutsceneGuardInfo {
    u8 pad_00[0x4A];
    u8 alert_state;
    u8 pad_4B[0x137];
    s16 blend_layer;
} InputCutsceneGuardInfo;

typedef struct InputCutsceneAnimState {
    u8 pad_00[0x08];
    f32 step_height;
    u16 anim_flags;
    u8 pad_0E[0x03];
    u8 anim_bank_mode;
    u8 pad_12[0x02];
    u32 channel_flags;
    u8 pad_18[0x18];
    f32 playback_speed;
    f32 speed_override;
    f32 clip_distance_xz;
    u8 pad_3C[0x34];
    void *prop_model;
    u8 pad_74[0x14];
    f32 velocity_x;
    f32 velocity_y;
    f32 velocity_z;
    u8 pad_94[0x04];
    s16 clip_a;
    s16 clip_b;
    u8 pad_9C[0x15];
    u8 action_type;
    u8 pad_B2[0xCE];
    s16 blend_layer;
} InputCutsceneAnimState;

typedef struct InputCutsceneActor {
    u8 pad_00[0x08];
    s32 world_root;
    u8 pad_0C[0x04];
    struct InputCutsceneActor *next;
    u8 pad_14[0x0C];
    InputCutsceneModel *model_wrapper;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    u8 pad_48[0x0C];
    f32 scale;
    u32 flags;
    u8 pad_5C[0x04];
    u32 state_flags;
    u8 pad_64[0x04];
    InputCutsceneAnimState *anim;
    InputCutsceneGuardInfo *guard_info;
    InputCutsceneModel *model;
    f32 alpha_scale;
    u16 actor_type;
    u16 sub_type;
    s16 track_index;
    u8 active_flag;
    u8 pad_7F;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_84[0x7C];
    u32 body_flags;
    u8 pad_104[0x3E];
    s16 pose_mode;
} InputCutsceneActor;

typedef struct InputCutsceneCamera {
    u8 pad_00[0x08];
    s32 world_root;
    u8 pad_0C[0x04];
    Vec3f pos;
    u8 pad_1C[0x18];
    f32 pitch;
    f32 yaw;
    f32 roll;
    u8 pad_40[0xB4];
    s32 retrack_timer;
    u8 pad_F8[0x08];
    u32 flags;
    u8 pad_104[0x28];
    f32 fade_alpha;
} InputCutsceneCamera;

typedef struct InputCutsceneTrack {
    Vec3f curr_pos;
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f prev_pos;
    Vec3f next_pos;
    Vec3f start_rot;
    Vec3f end_rot;
    InputCutsceneActor *actor;
    f32 start_scale;
    f32 end_scale;
    f32 start_alpha;
    f32 end_alpha;
    s32 voice_handle;
    s16 pos_timer;
    s16 pos_duration;
    s16 rot_timer;
    s16 rot_duration;
    s16 scale_timer;
    s16 scale_duration;
    s16 alpha_timer;
    s16 alpha_duration;
    s16 anim_clip_a;
    s16 anim_clip_b;
    s16 anim_speed_arg;
    s16 wheel_spin_angle;
    u8 parent_track;
    u8 look_target_track;
    u8 vfx_active;
    u8 sound_track_ref;
    f32 parent_matrix[3][3];
    u8 pad_AC[0x0C];
    s32 loop_handle;
    f32 loop_min_dist;
    f32 loop_max_dist;
    f32 sfx_min_dist;
    f32 sfx_max_dist;
    u16 loop_sfx_id;
    u8 loop_state_byte_e2;
    u8 loop_state_byte_e3;
    u8 loop_state_byte_e4;
    u8 loop_state_byte_e5;
    u8 loop_state_byte_e6;
    u8 pad_D3;
} InputCutsceneTrack;

typedef struct InputCutsceneContext {
    u32 *stream_pc;
    void *stream_buf;
    s32 frame_count;
    s32 wait_frames;
    s16 cutscene_id;
    s16 active_flag;
    InputCutsceneTrack tracks[0x38];
} InputCutsceneContext;

typedef struct InputCutsceneStageMeta {
    s16 bank_id;
    u8 pad_02[0xE6];
} InputCutsceneStageMeta;

typedef struct InputCutscenePropEntry {
    s16 *model_id_ptr;
    u32 pad_04;
    u32 pad_08;
} InputCutscenePropEntry;

typedef struct InputCutsceneSubtitle {
    u8 pad_00[0x20];
    Vec3f offset;
    u8 pad_2C[0x04];
    f32 pos_x;
    f32 pos_y;
} InputCutsceneSubtitle;

typedef struct InputCutsceneGuard {
    u8 pad_00[0x24];
    Vec3f pos;
    Vec3f rot;
    u8 pad_3C[0x24];
    u32 flags;
    u8 pad_64[0x04];
    InputCutsceneAnimState *anim;
    void *unused_model;
    u8 pad_70[0x14];
} InputCutsceneGuard;

typedef struct InputCutsceneVfxEntity {
    u8 pad_00[0x20];
    InputCutsceneAnimState *anim;
    Vec3f pos;
    Vec3f rot;
    u8 pad_48[0x18];
    u32 flags;
    u8 pad_64[0x08];
    struct InputCutsceneVfxTarget *target;
} InputCutsceneVfxEntity;

typedef struct InputCutsceneVfxTarget {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x04];
    s32 vel_x;
    s32 vel_y;
    s32 vel_z;
    u8 pad_6C[0x1C];
    u32 flags;
} InputCutsceneVfxTarget;

/* Controller & Controller Pak structures */
typedef struct InputPfsHandle {
    u8 header[0x0C];
    u8 id[0x20];
    u8 rest[0x3C];
} InputPfsHandle;

typedef struct InputPfsFileState {
    u32 file_size;
    u32 game_code;
    u16 company_code;
    char ext_name[4];
    char game_name[16];
    u16 pad_1E;
} InputPfsFileState;

typedef struct InputPakSlotInfo {
    u16 occupied;
    char game_name[17];
    char ext_name[5];
} InputPakSlotInfo;

typedef struct InputContStatus {
    u16 type;
    u8 status;
    u8 errno_val;
} InputContStatus;

typedef struct InputContPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 errno_val;
    u8 pad_05;
} InputContPad;

/* Ed decompression header & context */
typedef struct InputEdHeader {
    u8 magic[3];
    u8 mode_and_endian;
    u32 decompressed_size;
    u32 compressed_size;
    u32 first_words[1];
} InputEdHeader;

typedef struct InputEdStreamContext {
    u8 *dst;
    InputEdHeader *src;
    u32 compressed_size;
    u32 decompressed_size;
    s32 mode;
    s32 host_endian;
    s32 stream_endian;
    s32 status;
} InputEdStreamContext;

/* Overlay pool & layout descriptor structures */
typedef struct InputListNode {
    struct InputListNode *next;
    struct InputListNode *prev;
} InputListNode;

typedef struct InputOverlayElement {
    struct InputOverlayElement *next;
    struct InputOverlayElement *prev;
    u8 pad_08[0x08];
    s32 pos_x;
    s32 pos_y;
    s32 text_ptr;
    s16 text_len;
    u16 text_flags;
    u16 coord_x;
    s16 coord_y;
    u16 default_width;
    u16 width;
    u32 style_flags;
} InputOverlayElement;

typedef struct InputOverlayLayoutDesc {
    s32 pos_x;
    s32 pos_y;
    u16 align_packed;
    u16 text_flags;
    u16 coord_x;
    u8 coord_y;
    u8 pad_0F;
    u16 width;
    u8 alpha;
    u8 blend_nibble_pair;
    u16 string_id;
    u16 pad_16;
    s32 entry_index;
    s32 bank_index;
    s16 slot_index;
} InputOverlayLayoutDesc;

typedef struct InputControllerState {
    u16 prev_buttons;
    u16 pressed_buttons;
    s16 stick_x;
    s16 stick_y;
} InputControllerState;

typedef struct InputPakAsyncRequest {
    u16 cmd;
    u16 pad_02;
    void *pfs;
    s32 file_no;
    s32 *company_code;
    u8 *game_code;
    s32 data_size;
    u16 *buffer;
    s32 *out_status;
} InputPakAsyncRequest;

typedef struct InputOsIoMesg {
    u32 words[8];
} InputOsIoMesg;

typedef struct InputParticleSlot {
    u8 raw[0x3C];
} InputParticleSlot;

typedef struct InputEdBitReader {
    u32 bit_buf;
    u32 next_word;
    const u32 *word_ptr;
    s32 bits_avail;
} InputEdBitReader;

/* Typed inline accessors for globals declared as scalars/arrays in twine_globals.h */
static inline f32 Input_PtrBitsToF32(const void *bits_ptr) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.u = (u32)(uintptr_t)bits_ptr;
    return conv.f;
}

static inline void *Input_F32ToPtrBits(f32 val) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.f = val;
    return (void *)(uintptr_t)conv.u;
}

static inline const u8 *Input_GetSfxTrackFlagsTable(void) {
    return (const u8 *)(uintptr_t)&gInput_SfxTrackFlagsTable;
}

static inline const u8 *Input_GetSfxMinDistTable(void) {
    return (const u8 *)(uintptr_t)&gInput_SfxMinDistTable;
}

static inline const u8 *Input_GetSfxMaxDistTable(void) {
    return (const u8 *)(uintptr_t)&gInput_SfxMaxDistTable;
}

static inline const InputMusicTrackEntry *Input_GetMusicTrackTable(void) {
    return (const InputMusicTrackEntry *)(uintptr_t)&gInput_MusicTrackTable;
}

static inline s32 *Input_GetActiveVoiceTable(void) {
    return (s32 *)(uintptr_t)&gInput_ActiveVoiceTable;
}

static inline InputViCallbackFn Input_GetViCallback(void) {
    return (InputViCallbackFn)(uintptr_t)gInput_ViCallback;
}

static inline void Input_SetViCallback(void *callback) {
    gInput_ViCallback = (u32)(uintptr_t)callback;
}

static inline InputSchedActiveFlags *Input_GetSchedActiveFlags(void) {
    return (InputSchedActiveFlags *)(uintptr_t)&gInput_SchedActiveFlags;
}

static inline InputSchedMessage *Input_GetSchedGfxMsg(void) {
    return (InputSchedMessage *)(uintptr_t)&gInput_SchedGfxMsg;
}

static inline InputSchedMessage *Input_GetSchedAudioMsg(void) {
    return (InputSchedMessage *)(uintptr_t)&gInput_SchedAudioMsg;
}

static inline InputHeapBlock *Input_GetHeapHead(void) {
    u32 addr = *(const u32 *)(uintptr_t)&gInput_HeapHead;
    return (InputHeapBlock *)(uintptr_t)addr;
}

static inline void Input_SetHeapHead(InputHeapBlock *head) {
    *(u32 *)(uintptr_t)&gInput_HeapHead = (u32)(uintptr_t)head;
}

static inline InputDmaAsyncState *Input_GetDmaAsyncState(void) {
    return (InputDmaAsyncState *)(uintptr_t)&gInput_DmaAsyncState;
}

static inline InputGfxCmd *Input_GetDisplayListCursor(void) {
    return (InputGfxCmd *)(uintptr_t)(u32)gInput_DisplayListCursor;
}

static inline void Input_SetDisplayListCursor(InputGfxCmd *cmd) {
    gInput_DisplayListCursor = (s32)(intptr_t)cmd;
}

static inline InputHitPropEntry *Input_GetHitPropTable(void) {
    return (InputHitPropEntry *)(uintptr_t)&gInput_HitPropTable;
}

static inline const s16 *Input_GetDisabledHitSegmentFlags(void) {
    return (const s16 *)(uintptr_t)&gInput_DisabledHitSegmentFlags;
}

static inline f32 (*Input_GetScratchMatrix(void))[4] {
    return (f32 (*)[4])(uintptr_t)&gCamera_ScratchMatrixA;
}

static inline InputLevelBufferRoot *Input_GetLevelBufferRoot(void) {
    return (InputLevelBufferRoot *)(uintptr_t)gAi_WorldRootPtr;
}

static inline InputRoomNode *Input_GetDefaultRoomHead(void) {
    InputLevelBufferRoot *root = Input_GetLevelBufferRoot();
    return root->default_room_list;
}

static inline InputCutsceneContext *Input_GetCutsceneCtx(void) {
    return (InputCutsceneContext *)(uintptr_t)gInput_CutsceneCtx;
}

static inline void Input_SetCutsceneCtx(InputCutsceneContext *ctx) {
    gInput_CutsceneCtx = (u32)(uintptr_t)ctx;
}

static inline InputCutsceneCamera *Input_GetCutsceneCamera(void) {
    return (InputCutsceneCamera *)(uintptr_t)gAi_MainHudCam;
}

static inline void Input_SetCutsceneCamera(InputCutsceneCamera *cam) {
    gAi_MainHudCam = (u32)(uintptr_t)cam;
}

static inline InputCutsceneActor *Input_GetCutscenePlayer(void) {
    return (InputCutsceneActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline InputCutsceneActor *Input_GetMainPlayer(void) {
    return (InputCutsceneActor *)(uintptr_t)gAi_CameraArray;
}

static inline InputCutsceneActor **Input_GetPlayerSlotTable(void) {
    return (InputCutsceneActor **)(uintptr_t)&gAi_CameraArray;
}

static inline InputCutsceneActor *Input_GetAlertGuard(void) {
    return (InputCutsceneActor *)(uintptr_t)gAi_CrushDoorActor;
}

static inline InputCutsceneActor *Input_GetLaserTarget(void) {
    return (InputCutsceneActor *)(uintptr_t)gInput_LaserTarget;
}

static inline void Input_SetLaserTarget(InputCutsceneActor *actor) {
    gInput_LaserTarget = (u32)(uintptr_t)actor;
}

static inline InputCutsceneActor *Input_GetCutsceneTriggerActor(void) {
    return (InputCutsceneActor *)(uintptr_t)gInput_CutsceneTriggerActor;
}

static inline void Input_SetCutsceneTriggerActor(InputCutsceneActor *actor) {
    gInput_CutsceneTriggerActor = (u32)(uintptr_t)actor;
}

static inline InputCutsceneSubtitle *Input_GetSubtitleActorA(void) {
    return (InputCutsceneSubtitle *)(uintptr_t)gInput_SubtitleActorA;
}

static inline void Input_SetSubtitleActorA(InputCutsceneSubtitle *sub) {
    gInput_SubtitleActorA = (u32)(uintptr_t)sub;
}

static inline InputCutsceneSubtitle *Input_GetSubtitleActorB(void) {
    return (InputCutsceneSubtitle *)(uintptr_t)gInput_SubtitleActorB;
}

static inline void Input_SetSubtitleActorB(InputCutsceneSubtitle *sub) {
    gInput_SubtitleActorB = (u32)(uintptr_t)sub;
}

static inline const u8 *Input_GetCutsceneStageStartTable(void) {
    return (const u8 *)(uintptr_t)&gInput_CutsceneStageStartTable;
}

static inline const u32 *Input_GetCutsceneRomOffsets(void) {
    return (const u32 *)(uintptr_t)&gInput_CutsceneRomOffsets;
}

static inline const InputCutsceneStageMeta *Input_GetCutsceneStageMetaTable(void) {
    return (const InputCutsceneStageMeta *)(uintptr_t)&gInput_CutsceneStageMetaTable;
}

static inline const InputCutscenePropEntry *Input_GetCutscenePropTable(void) {
    return (const InputCutscenePropEntry *)(uintptr_t)&gCore_WeaponBankTable;
}

static inline s16 *Input_GetCutsceneBankList(void) {
    return (s16 *)(uintptr_t)&gInput_CutsceneBankList;
}

static inline u8 *Input_GetEntitySlotFlags(void) {
    return (u8 *)(uintptr_t)&gAi_MissionFlagTable;
}

static inline InputPfsHandle *Input_GetPfsHandles(void) {
    return (InputPfsHandle *)(uintptr_t)&gInput_PfsHandles;
}

static inline u8 *Input_GetActivePakId(void) {
    return (u8 *)(uintptr_t)&gInput_ActivePakId;
}

static inline InputPfsFileState *Input_GetPfsFileStates(void) {
    return (InputPfsFileState *)(uintptr_t)&gInput_PfsFileStates;
}

static inline InputPakSlotInfo *Input_GetPakSlots(void) {
    return (InputPakSlotInfo *)(uintptr_t)&gInput_PakSlots;
}

static inline InputContStatus *Input_GetContStatuses(void) {
    return (InputContStatus *)(uintptr_t)&gInput_ContStatuses;
}

static inline InputContPad *Input_GetContPads(void) {
    return (InputContPad *)(uintptr_t)&gInput_ContPads;
}

static inline u16 *Input_GetContActiveFlags(void) {
    return (u16 *)(uintptr_t)&gInput_ContActiveFlags;
}

static inline u16 *Input_GetContRepeatTimers(void) {
    return (u16 *)(uintptr_t)&gInput_ContRepeatTimers;
}

static inline u16 *Input_GetContRepeatSnapshots(void) {
    return (u16 *)(uintptr_t)&gInput_ContRepeatSnapshots;
}

static inline u16 *Input_GetContRepeatMasks(void) {
    return (u16 *)(uintptr_t)&gInput_ContRepeatMasks;
}

static inline u16 *Input_GetContRepeatRates(void) {
    return (u16 *)(uintptr_t)&gInput_ContRepeatRates;
}

static inline s16 *Input_GetContRepeatHoldCounts(void) {
    return (s16 *)(uintptr_t)&gInput_ContRepeatHoldCounts;
}

static inline s16 *Input_GetContLockoutTimers(void) {
    return (s16 *)(uintptr_t)&gInput_ContLockoutTimers;
}

static inline s16 *Input_GetContStickMasks(void) {
    return (s16 *)(uintptr_t)&gInput_ContStickMasks;
}

static inline u16 *Input_GetContMotorStates(void) {
    return (u16 *)(uintptr_t)&gInput_ContMotorStates;
}

static inline s16 *Input_GetContPakDetected(void) {
    return (s16 *)(uintptr_t)&gInput_ContPakDetected;
}

static inline u16 *Input_GetContPakCachedDetected(void) {
    return (u16 *)(uintptr_t)&gInput_ContPakCachedDetected;
}

static inline u16 *Input_GetContPrevButtons(void) {
    return (u16 *)(uintptr_t)&gInput_ContPrevButtons;
}

static inline u16 *Input_GetContPressedButtons(void) {
    return (u16 *)(uintptr_t)&gInput_ContPressedButtons;
}

static inline s16 *Input_GetContStickX(void) {
    return (s16 *)(uintptr_t)&gInput_ContStickX;
}

static inline s16 *Input_GetContStickY(void) {
    return (s16 *)(uintptr_t)&gInput_ContStickY;
}

static inline s16 *Input_GetContUnusedTimers(void) {
    return (s16 *)(uintptr_t)&gInput_ContUnusedTimers;
}

static inline s16 *Input_GetPakPortAvailable(void) {
    return (s16 *)(uintptr_t)&gInput_PakPortAvailable;
}

static inline u16 *Input_GetSaveBufferPtr(void) {
    u32 addr = *(const u32 *)(uintptr_t)&gInput_SaveBufferPtr;
    return (u16 *)(uintptr_t)addr;
}

static inline void Input_SetSaveBufferPtr(u16 *buf) {
    *(u32 *)(uintptr_t)&gInput_SaveBufferPtr = (u32)(uintptr_t)buf;
}

static inline InputControllerState *Input_GetControllerStates(void) {
    return (InputControllerState *)(uintptr_t)&gInput_ContPrevButtons;
}

static inline InputPakAsyncRequest *Input_GetPakAsyncRequest(void) {
    return (InputPakAsyncRequest *)(uintptr_t)&gInput_PakAsyncRequest;
}

static inline s8 *Input_GetVfxStepCounterPtr(void) {
    return (s8 *)(uintptr_t)&gInput_VfxStepCounterPtr;
}

static inline char *Input_GetPakNoteNameBuf(void) {
    return (char *)(uintptr_t)&gInput_PakNoteNameBuf;
}

static inline char *Input_GetPakNoteExtBuf(void) {
    return (char *)(uintptr_t)&gInput_PakNoteExtBuf;
}

static inline char *Input_GetPakAsciiNameBuf(void) {
    return (char *)gInput_PakAsciiNameBuf;
}

static inline char *Input_GetPakExtCodeBuf(void) {
    return (char *)gInput_PakExtCodeBuf;
}

static inline u16 *Input_GetEdDistHuffTable(void) {
    return (u16 *)(uintptr_t)&gInput_EdDistHuffTable;
}

static inline u16 *Input_GetEdLitHuffTable(void) {
    return (u16 *)(uintptr_t)&gInput_EdLitHuffTable;
}

static inline u32 *Input_GetEdBitCounts(void) {
    return (u32 *)(uintptr_t)&gInput_EdBitCounts;
}

static inline u32 *Input_GetEdCodeLengths(void) {
    return (u32 *)(uintptr_t)&gInput_EdCodeLengths;
}

static inline u32 *Input_GetEdSymbols(void) {
    return (u32 *)(uintptr_t)&gInput_EdSymbols;
}

static inline u32 *Input_GetEdCodes(void) {
    return (u32 *)(uintptr_t)&gInput_EdCodes;
}

static inline u8 *Input_GetEdMaxSubLen(void) {
    return (u8 *)(uintptr_t)&gInput_EdMaxSubLen;
}

static inline const u8 *Input_GetEdLenExtraBits(void) {
    return (const u8 *)(uintptr_t)&gInput_EdLenExtraBits;
}

static inline const u8 *Input_GetEdLenBase(void) {
    return (const u8 *)(uintptr_t)&gInput_EdLenBase;
}

static inline const s8 *Input_GetEdDistExtraBits(void) {
    return (const s8 *)(uintptr_t)&gInput_EdDistExtraBits;
}

static inline const u16 *Input_GetEdDistBase(void) {
    return (const u16 *)(uintptr_t)&gInput_EdDistBase;
}

static inline InputRoomNode *Input_GetActiveLightRoomHead(void) {
    return (InputRoomNode *)(uintptr_t)gCamera_VisibleRoomHead;
}

static inline void Input_SetActiveLightRoomHead(InputRoomNode *room) {
    gCamera_VisibleRoomHead = (u32)(uintptr_t)room;
}

static inline InputRoomActor *Input_GetVisibleActorHead(void) {
    return (InputRoomActor *)(uintptr_t)gCamera_ShadowEntityHead;
}

static inline void Input_SetVisibleActorHead(InputRoomActor *actor) {
    gCamera_ShadowEntityHead = (u32)(uintptr_t)actor;
}

static inline InputLightCamera *Input_GetActiveLightCamera(void) {
    return (InputLightCamera *)(uintptr_t)gInput_ActiveLightCamera;
}

static inline void Input_SetActiveLightCamera(InputLightCamera *cam) {
    gInput_ActiveLightCamera = (u32)(uintptr_t)cam;
}

static inline InputRoomNode **Input_GetVisitedRooms(void) {
    return (InputRoomNode **)(uintptr_t)&gInput_VisitedRooms;
}

static inline InputRoomBoundsRect *Input_GetVisitedRoomBounds(void) {
    return (InputRoomBoundsRect *)(uintptr_t)&gInput_VisitedRoomBounds;
}

static inline InputTransformProbe *Input_GetGlobalTransformProbe(void) {
    return (InputTransformProbe *)(uintptr_t)&gInput_GlobalTransformProbe;
}

static inline InputClippedVertex *Input_GetPortalTriVerts(void) {
    return (InputClippedVertex *)(uintptr_t)&gInput_PortalTriVerts;
}

static inline InputClippedVertex *Input_GetPortalClipScratch(void) {
    return (InputClippedVertex *)(uintptr_t)&gInput_PortalClipScratch;
}

static inline Vec3f Input_GetOriginVec3f(void) {
    const Vec3f *origin = (const Vec3f *)(uintptr_t)&gInput_OriginVec3f;
    return *origin;
}

static inline void *Input_GetRomAudioTableBase(void) {
    return (void *)(uintptr_t)&gRom_AudioTableBase;
}

static inline u32 Input_GetCutsceneDataRomBase(void) {
    return (u32)(uintptr_t)&gRom_CutsceneDataStart;
}

static inline s32 Input_ReadPakAsyncStatus(void) {
    return (s32)gInput_PakAsyncStatus;
}

static inline char *Input_S8PtrToCharPtr(s8 *ptr) {
    return (char *)ptr;
}

static inline char *Input_U8PtrToCharPtr(u8 *ptr) {
    return (char *)ptr;
}

static inline u8 *Input_CharPtrToU8Ptr(char *ptr) {
    return (u8 *)ptr;
}

static inline s8 *Input_CharPtrToS8Ptr(char *ptr) {
    return (s8 *)ptr;
}

static inline s8 *Input_U8PtrToS8Ptr(u8 *ptr) {
    return (s8 *)ptr;
}

static inline u8 *Input_S8PtrToU8Ptr(s8 *ptr) {
    return (u8 *)ptr;
}

static inline u8 *Input_U16PtrToU8Ptr(u16 *ptr) {
    return (u8 *)ptr;
}

static inline InputEdStreamContext *Input_U32PtrToEdCtx(u32 *ptr) {
    return (InputEdStreamContext *)(void *)ptr;
}

static inline f64 Input_Fabsd(f64 val) {
    return (val < 0.0) ? -val : val;
}

static inline f32 Input_U32BitsToF32(u32 bits) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.u = bits;
    return conv.f;
}

static inline f32 Input_ReadStreamF32(u32 **pc_ptr) {
    u32 word = **pc_ptr;
    (*pc_ptr)++;
    return Input_U32BitsToF32(word);
}

static inline void **Input_PtrToMesgSlot(void *slot) {
    return (void **)slot;
}

static inline char *Input_VoidPtrToCharPtr(void *ptr) {
    return (char *)ptr;
}

typedef s32 (*InputMotorAccessFn)(void *pfs, s32 flag);

static inline s32 Input_CallMotorAccess(void *pfs, s32 flag) {
    InputMotorAccessFn fn = (InputMotorAccessFn)__osMotorAccess;
    return fn(pfs, flag);
}


/* Shared internal helpers/state across split subsystem modules. */
void Input_RestartMusicTrackId(s32 track_id);
void *Input_SpawnTrackEffectActor(s32 track_idx, s32 effect_id, s32 scale, s32 flags);
void Input_TriggerFailOutcome(s32 outcome_code);

#endif /* INPUT_CONTROLLER_AND_SAVE_H */
