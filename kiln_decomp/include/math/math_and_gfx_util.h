#ifndef MATH_AND_GFX_UTIL_H
#define MATH_AND_GFX_UTIL_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

#define TWINE_MAX_PLAYERS 4
#define TWINE_MAX_CAMERAS 6
#define TWINE_NUM_STATS 58
#define TWINE_NUM_MEM_TAGS 53
#define TWINE_NUM_SEQ_SLOTS 2
#define TWINE_NUM_DRONE_ROTORS 6
#define TWINE_DEMO_MAX_FRAMES 900
#define TWINE_DEMO_FADE_START 885
#define TWINE_TRIG_MASK 0xFFFU
#define TWINE_TRIG_COS_OFFSET 0x400

typedef void (*TwineAudioCallbackFn)(void);
typedef void (*TwineSpTaskSubmitFn)(void *task);
typedef void (*TwineSpTaskWaitFn)(void);
typedef void (*TwineAudioDmaSubmitFn)(void *dma_list, u16 count, void *mesg_queue);
typedef s32 (*TwineAudioRomHandleFn)(s32 rom_addr);
typedef void *(*TwineAudioAllocFn)(s32 size, s32 align);
typedef void (*TwineAudioFreeFn)(void *ptr);

typedef enum TwineUtilStageId {
    TWINE_UTIL_STAGE_COURIER = 1,
    TWINE_UTIL_STAGE_KING_RANSOM = 2,
    TWINE_UTIL_STAGE_THAMES_CHASE = 11,
    TWINE_UTIL_STAGE_UNDERGROUND_LAIR = 16,
    TWINE_UTIL_STAGE_COLD_RECEPTION = 18,
    TWINE_UTIL_STAGE_NIGHT_WATCH = 20,
    TWINE_UTIL_STAGE_MASQUERADE = 25,
    TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_1 = 28,
    TWINE_UTIL_STAGE_CITY_OF_WALKWAYS_2 = 29,
    TWINE_UTIL_STAGE_STAGE_30 = 30,
    TWINE_UTIL_STAGE_TURNCOAT = 33,
    TWINE_UTIL_STAGE_FALLING_OUT = 34,
    TWINE_UTIL_STAGE_STAGE_35 = 35,
    TWINE_UTIL_STAGE_MIDNIGHT_DEPARTURE = 38,
    TWINE_UTIL_STAGE_GUARD_ALERT_39 = 39,
    TWINE_UTIL_STAGE_MELTDOWN = 40,
    TWINE_UTIL_STAGE_A_NEW_DAY = 41
} TwineUtilStageId;

typedef enum TwineUtilActorType {
    TWINE_UTIL_ACTOR_GUARD = 1,
    TWINE_UTIL_ACTOR_RADAR_E = 0xE,
    TWINE_UTIL_ACTOR_RADAR_F = 0xF,
    TWINE_UTIL_ACTOR_TURRET = 0x2B,
    TWINE_UTIL_ACTOR_ROTOR = 0x30,
    TWINE_UTIL_ACTOR_DRONE = 0x3B,
    TWINE_UTIL_ACTOR_TRIGGER_ZONE = 0x3C,
    TWINE_UTIL_ACTOR_RADAR_57 = 0x57
} TwineUtilActorType;

typedef enum TwineTurretModelCase {
    TWINE_TURRET_MODEL_28 = 28,
    TWINE_TURRET_MODEL_29 = 29,
    TWINE_TURRET_MODEL_30 = 30
} TwineTurretModelCase;

typedef enum TwineDroneState {
    TWINE_DRONE_STATE_WAIT_TRIGGER = 0,
    TWINE_DRONE_STATE_WAIT_FLAG = 1,
    TWINE_DRONE_STATE_FLY_PATH = 2,
    TWINE_DRONE_STATE_DONE = 3
} TwineDroneState;

typedef enum TwineDemoMode {
    TWINE_DEMO_MODE_OFF = 0,
    TWINE_DEMO_MODE_RECORD = 1,
    TWINE_DEMO_MODE_PLAYBACK = 2
} TwineDemoMode;

typedef enum TwineInputProfileState {
    TWINE_INPUT_PROF_IDLE = 0,
    TWINE_INPUT_PROF_Z = 1,
    TWINE_INPUT_PROF_B = 2,
    TWINE_INPUT_PROF_A = 3,
    TWINE_INPUT_PROF_Z_B = 4,
    TWINE_INPUT_PROF_B_A = 5,
    TWINE_INPUT_PROF_A_Z = 6,
    TWINE_INPUT_PROF_B_ALT = 7
} TwineInputProfileState;

typedef enum TwineControlPresetIndex {
    TWINE_CTRL_PRESET_0 = 0,
    TWINE_CTRL_PRESET_1 = 1,
    TWINE_CTRL_PRESET_2 = 2,
    TWINE_CTRL_PRESET_3 = 3,
    TWINE_CTRL_PRESET_4 = 4,
    TWINE_CTRL_PRESET_5 = 5,
    TWINE_CTRL_PRESET_6 = 6
} TwineControlPresetIndex;

typedef enum TwineLevelConfigId {
    TWINE_CFG_0 = 0,
    TWINE_CFG_1 = 1,
    TWINE_CFG_2 = 2,
    TWINE_CFG_3 = 3,
    TWINE_CFG_4 = 4,
    TWINE_CFG_5 = 5,
    TWINE_CFG_6 = 6,
    TWINE_CFG_7 = 7
} TwineLevelConfigId;

typedef enum TwineLoopSoundStateCode {
    TWINE_LOOP_SFX_IDLE = 0,
    TWINE_LOOP_SFX_PLAYING = 1
} TwineLoopSoundStateCode;

typedef enum TwinePickupCategory {
    TWINE_PICKUP_CAT_AMMO = 2,
    TWINE_PICKUP_CAT_ARMOR = 3,
    TWINE_PICKUP_CAT_KEYCARD = 4,
    TWINE_PICKUP_CAT_WEAPON = 5,
    TWINE_PICKUP_CAT_HEALTH = 6,
    TWINE_PICKUP_CAT_GADGET = 7,
    TWINE_PICKUP_CAT_MISC = 8
} TwinePickupCategory;

typedef enum TwinePropSoundType {
    TWINE_PROP_SFX_DOOR_METAL = 1,
    TWINE_PROP_SFX_DOOR_WOOD = 2,
    TWINE_PROP_SFX_DOOR_SLIDE = 3,
    TWINE_PROP_SFX_ELEVATOR_A = 4,
    TWINE_PROP_SFX_GATE_HEAVY = 5,
    TWINE_PROP_SFX_SWITCH = 6,
    TWINE_PROP_SFX_DOOR_CLOSE = 7,
    TWINE_PROP_SFX_ELEVATOR_B = 8,
    TWINE_PROP_SFX_DOOR_METAL_B = 9
} TwinePropSoundType;

typedef enum TwineActorActionSoundId {
    TWINE_ACTOR_ACT_1 = 1,
    TWINE_ACTOR_ACT_2 = 2,
    TWINE_ACTOR_ACT_3 = 3,
    TWINE_ACTOR_ACT_4 = 4,
    TWINE_ACTOR_ACT_5 = 5,
    TWINE_ACTOR_ACT_6 = 6,
    TWINE_ACTOR_ACT_7 = 7,
    TWINE_ACTOR_ACT_8 = 8,
    TWINE_ACTOR_ACT_9 = 9
} TwineActorActionSoundId;

typedef enum TwineSurfaceMaterialId {
    TWINE_SURFACE_CONCRETE = 1,
    TWINE_SURFACE_METAL = 2,
    TWINE_SURFACE_WOOD = 3,
    TWINE_SURFACE_SNOW = 4,
    TWINE_SURFACE_STONE = 5,
    TWINE_SURFACE_CARPET = 6,
    TWINE_SURFACE_DEFAULT = 7,
    TWINE_SURFACE_SNOW_ALT = 8,
    TWINE_SURFACE_CONCRETE_ALT = 9
} TwineSurfaceMaterialId;

typedef enum TwineLanguageId {
    TWINE_LANG_ENGLISH = 1,
    TWINE_LANG_FRENCH = 2,
    TWINE_LANG_GERMAN = 5
} TwineLanguageId;

typedef enum TwineTextBankGroup {
    TWINE_TEXT_GROUP_0 = 0x0000,
    TWINE_TEXT_GROUP_1 = 0x1000,
    TWINE_TEXT_GROUP_2 = 0x2000,
    TWINE_TEXT_GROUP_3 = 0x3000,
    TWINE_TEXT_GROUP_4 = 0x4000,
    TWINE_TEXT_GROUP_6 = 0x6000,
    TWINE_TEXT_GROUP_7 = 0x7000,
    TWINE_TEXT_GROUP_8 = 0x8000,
    TWINE_TEXT_GROUP_9 = 0x9000,
    TWINE_TEXT_GROUP_A = 0xA000,
    TWINE_TEXT_GROUP_B = 0xB000,
    TWINE_TEXT_GROUP_C = 0xC000
} TwineTextBankGroup;

typedef enum TwineSeqSlotState {
    TWINE_SEQ_SLOT_FREE = 0,
    TWINE_SEQ_SLOT_LOADING = 1,
    TWINE_SEQ_SLOT_PLAYING = 2,
    TWINE_SEQ_SLOT_STOPPING = 3
} TwineSeqSlotState;

typedef enum TwineSeqCodecStatus {
    TWINE_SEQ_CODEC_READY = 2,
    TWINE_SEQ_CODEC_EOF = 4
} TwineSeqCodecStatus;

typedef enum TwineVoiceEnvPhase {
    TWINE_ENV_PHASE_ATTACK = 0,
    TWINE_ENV_PHASE_DECAY = 1,
    TWINE_ENV_PHASE_SUSTAIN = 2,
    TWINE_ENV_PHASE_RELEASE = 3
} TwineVoiceEnvPhase;

typedef enum TwineAudioCodecType {
    TWINE_AUDIO_CODEC_PCM16 = 0,
    TWINE_AUDIO_CODEC_ADPCM = 3
} TwineAudioCodecType;

typedef enum TwineAudioMsgCode {
    TWINE_AUDIO_MSG_NEXT_BUF = 1,
    TWINE_AUDIO_MSG_QUIT = 0xFF
} TwineAudioMsgCode;

typedef enum TwineGuardEventId {
    TWINE_GUARD_EVT_1 = 1,
    TWINE_GUARD_EVT_2 = 2,
    TWINE_GUARD_EVT_3 = 3,
    TWINE_GUARD_EVT_4 = 4,
    TWINE_GUARD_EVT_5 = 5,
    TWINE_GUARD_EVT_6 = 6,
    TWINE_GUARD_EVT_7 = 7,
    TWINE_GUARD_EVT_8 = 8,
    TWINE_GUARD_EVT_9 = 9,
    TWINE_GUARD_EVT_10 = 10,
    TWINE_GUARD_EVT_11 = 11,
    TWINE_GUARD_EVT_12 = 12,
    TWINE_GUARD_EVT_13 = 13,
    TWINE_GUARD_EVT_14 = 14,
    TWINE_GUARD_EVT_15 = 15,
    TWINE_GUARD_EVT_16 = 16
} TwineGuardEventId;

typedef enum TwineGuardTriggerId {
    TWINE_GUARD_TRIG_1 = 1,
    TWINE_GUARD_TRIG_2 = 2,
    TWINE_GUARD_TRIG_3 = 3,
    TWINE_GUARD_TRIG_4 = 4,
    TWINE_GUARD_TRIG_5 = 5,
    TWINE_GUARD_TRIG_6 = 6,
    TWINE_GUARD_TRIG_7 = 7,
    TWINE_GUARD_TRIG_8 = 8,
    TWINE_GUARD_TRIG_9 = 9,
    TWINE_GUARD_TRIG_10 = 10,
    TWINE_GUARD_TRIG_11 = 11,
    TWINE_GUARD_TRIG_12 = 12,
    TWINE_GUARD_TRIG_13 = 13
} TwineGuardTriggerId;

typedef enum TwineCharacterVoiceModel {
    TWINE_MODEL_00 = 0x00,
    TWINE_MODEL_01 = 0x01,
    TWINE_MODEL_02 = 0x02,
    TWINE_MODEL_03 = 0x03,
    TWINE_MODEL_04 = 0x04,
    TWINE_MODEL_05 = 0x05,
    TWINE_MODEL_06 = 0x06,
    TWINE_MODEL_07 = 0x07,
    TWINE_MODEL_08 = 0x08,
    TWINE_MODEL_09 = 0x09,
    TWINE_MODEL_0A = 0x0A,
    TWINE_MODEL_0B = 0x0B,
    TWINE_MODEL_0C = 0x0C,
    TWINE_MODEL_0D = 0x0D,
    TWINE_MODEL_0E = 0x0E,
    TWINE_MODEL_0F = 0x0F,
    TWINE_MODEL_10 = 0x10,
    TWINE_MODEL_11 = 0x11,
    TWINE_MODEL_12 = 0x12,
    TWINE_MODEL_13 = 0x13,
    TWINE_MODEL_14 = 0x14,
    TWINE_MODEL_15 = 0x15,
    TWINE_MODEL_16 = 0x16,
    TWINE_MODEL_17 = 0x17,
    TWINE_MODEL_18 = 0x18,
    TWINE_MODEL_19 = 0x19,
    TWINE_MODEL_1A = 0x1A,
    TWINE_MODEL_1B = 0x1B,
    TWINE_MODEL_1C = 0x1C,
    TWINE_MODEL_1D = 0x1D,
    TWINE_MODEL_1E = 0x1E,
    TWINE_MODEL_1F = 0x1F,
    TWINE_MODEL_20 = 0x20,
    TWINE_MODEL_21 = 0x21,
    TWINE_MODEL_22 = 0x22,
    TWINE_MODEL_23 = 0x23,
    TWINE_MODEL_24 = 0x24,
    TWINE_MODEL_25 = 0x25,
    TWINE_MODEL_26 = 0x26,
    TWINE_MODEL_27 = 0x27,
    TWINE_MODEL_28 = 0x28,
    TWINE_MODEL_29 = 0x29,
    TWINE_MODEL_2A = 0x2A,
    TWINE_MODEL_2B = 0x2B,
    TWINE_MODEL_2C = 0x2C,
    TWINE_MODEL_2D = 0x2D,
    TWINE_MODEL_2E = 0x2E,
    TWINE_MODEL_2F = 0x2F,
    TWINE_MODEL_30 = 0x30,
    TWINE_MODEL_31 = 0x31,
    TWINE_MODEL_32 = 0x32,
    TWINE_MODEL_33 = 0x33,
    TWINE_MODEL_34 = 0x34,
    TWINE_MODEL_35 = 0x35,
    TWINE_MODEL_36 = 0x36,
    TWINE_MODEL_37 = 0x37,
    TWINE_MODEL_38 = 0x38,
    TWINE_MODEL_39 = 0x39,
    TWINE_MODEL_3A = 0x3A,
    TWINE_MODEL_3B = 0x3B,
    TWINE_MODEL_3C = 0x3C,
    TWINE_MODEL_3D = 0x3D,
    TWINE_MODEL_3E = 0x3E,
    TWINE_MODEL_3F = 0x3F,
    TWINE_MODEL_40 = 0x40,
    TWINE_MODEL_41 = 0x41,
    TWINE_MODEL_42 = 0x42,
    TWINE_MODEL_43 = 0x43,
    TWINE_MODEL_44 = 0x44,
    TWINE_MODEL_45 = 0x45,
    TWINE_MODEL_46 = 0x46,
    TWINE_MODEL_47 = 0x47,
    TWINE_MODEL_48 = 0x48,
    TWINE_MODEL_49 = 0x49,
    TWINE_MODEL_4A = 0x4A,
    TWINE_MODEL_4B = 0x4B,
    TWINE_MODEL_4C = 0x4C,
    TWINE_MODEL_4D = 0x4D,
    TWINE_MODEL_4E = 0x4E,
    TWINE_MODEL_4F = 0x4F,
    TWINE_MODEL_50 = 0x50,
    TWINE_MODEL_51 = 0x51,
    TWINE_MODEL_52 = 0x52,
    TWINE_MODEL_53 = 0x53,
    TWINE_MODEL_54 = 0x54,
    TWINE_MODEL_55 = 0x55,
    TWINE_MODEL_56 = 0x56,
    TWINE_MODEL_57 = 0x57,
    TWINE_MODEL_58 = 0x58,
    TWINE_MODEL_59 = 0x59,
    TWINE_MODEL_5A = 0x5A,
    TWINE_MODEL_5B = 0x5B,
    TWINE_MODEL_5C = 0x5C,
    TWINE_MODEL_5D = 0x5D,
    TWINE_MODEL_5E = 0x5E,
    TWINE_MODEL_5F = 0x5F,
    TWINE_MODEL_60 = 0x60,
    TWINE_MODEL_61 = 0x61,
    TWINE_MODEL_62 = 0x62,
    TWINE_MODEL_63 = 0x63,
    TWINE_MODEL_64 = 0x64,
    TWINE_MODEL_65 = 0x65,
    TWINE_MODEL_66 = 0x66,
    TWINE_MODEL_67 = 0x67,
    TWINE_MODEL_68 = 0x68,
    TWINE_MODEL_69 = 0x69,
    TWINE_MODEL_6A = 0x6A,
    TWINE_MODEL_6B = 0x6B,
    TWINE_MODEL_6C = 0x6C,
    TWINE_MODEL_6D = 0x6D,
    TWINE_MODEL_6E = 0x6E,
    TWINE_MODEL_6F = 0x6F,
    TWINE_MODEL_70 = 0x70,
    TWINE_MODEL_71 = 0x71,
    TWINE_MODEL_72 = 0x72,
    TWINE_MODEL_73 = 0x73,
    TWINE_MODEL_74 = 0x74,
    TWINE_MODEL_75 = 0x75,
    TWINE_MODEL_76 = 0x76,
    TWINE_MODEL_77 = 0x77,
    TWINE_MODEL_78 = 0x78
} TwineCharacterVoiceModel;

typedef struct TwineMat3x3 {
    f32 m[3][3];
} TwineMat3x3;

typedef struct TwineGlobalTransformState {
    Vec3f input;
    Vec3f output;
    TwineMat3x3 matrix;
    Vec3f translation;
} TwineGlobalTransformState;

typedef struct TwineMatrix4x3Data {
    TwineMat3x3 matrix;
    Vec3f translation;
} TwineMatrix4x3Data;

typedef struct TwineUtilActor {
    struct TwineUtilActor *room_next;
    u8 pad_04[0x0C];
    struct TwineUtilActor *global_next;
    u8 pad_14[0x04];
    struct TwineUtilActor *owner;
    u32 pad_1C;
    void **room_head;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f prev_rot;
    u32 pad_54;
    u32 state_flags;
    u32 model_flags;
    u32 flags;
    u32 pad_64;
    void *model_or_ai_data;
    void *ext_data;
    u8 pad_70[0x08];
    s16 type_id;
    s16 state;
    s16 timer;
} TwineUtilActor;

typedef struct TwineTurretExt {
    TwineUtilActor *spawned_guard;
    void *patrol_path;
    u16 yaw_range;
    u16 pitch_range;
    s16 fire_rate;
    s16 turret_model;
    s16 respawn_timer;
    s16 fire_burst;
    s8 team_id;
    u8 is_alerted_flag;
    u8 aggro_flag;
    u8 health_a;
    u8 health_b;
    u8 health_c;
    s8 sight_range;
} TwineTurretExt;

typedef struct TwineGuardAiData {
    u8 pad_00[0x14];
    u32 ai_flags;
    u8 pad_18[0x99];
    u8 model_id;
} TwineGuardAiData;

typedef struct TwinePropAudioData {
    u8 pad_00[0x0C];
    u16 prop_flags;
    u8 pad_0E[0x03];
    u8 sound_type;
} TwinePropAudioData;

typedef struct MathTwineGuardExt {
    u8 pad_00[0x18];
    Vec3f target_pos;
    u8 pad_24[0x3C];
    f32 sight_distance;
    u32 ai_flags;
    u8 pad_6C[0x1C];
    u32 behavior_flags;
    u8 pad_8C[0xF7];
    s8 controller_port;
} MathTwineGuardExt;

typedef struct TwinePlayerActor {
    u8 pad_00[0x24];
    Vec3f pos;
    u8 pad_30[0x38];
    void **light_ctx_ptr;
    MathTwineGuardExt *ext_data;
} TwinePlayerActor;

typedef struct TwineLoopSoundState {
    s32 voice_handle;
    f32 current_volume;
    f32 prev_distance;
    f32 inner_radius;
    f32 outer_radius;
    u16 sfx_id;
    u8 stop_flag_idx;
    u8 stop_flag_val;
    u8 active_state;
    u8 max_volume;
    u8 require_indoors_flag;
    u8 pad_1B;
} TwineLoopSoundState;

typedef struct TwineDroneExt {
    TwineLoopSoundState sound;
    void *spline_path;
    f32 spline_t;
    f32 spline_speed;
    s16 spline_total_segs;
    s16 spline_cur_seg;
    TwineUtilActor *rotor_actors[TWINE_NUM_DRONE_ROTORS];
    u8 trigger_flag_a;
    u8 trigger_val_a;
    u8 trigger_flag_b;
    u8 trigger_val_b;
    u8 active_seg_trigger;
    u8 active_flag_b;
    u8 wait_bit_idx;
    u8 start_flag_idx;
} TwineDroneExt;

typedef struct TwineDroneTemplate {
    s32 model_id;
    u8 pad_04[0x24];
    s16 *bank_id_ptr;
    s16 trigger_flag_a;
    s16 trigger_val_a;
    s16 trigger_flag_b;
    s16 trigger_val_b;
    s16 active_seg_trigger;
    s16 active_flag_b;
    s16 wait_bit_idx;
    u8 pad_3A[0x06];
    s16 start_flag_idx;
} TwineDroneTemplate;

typedef struct TwineRadarBlipDesc {
    u8 pad_00[0x0C];
    u16 sfx_id;
    u16 stop_flag_idx;
    u16 stop_flag_val;
    u16 outer_radius;
    u16 inner_radius;
    u16 max_volume;
    s16 blip_kind;
    u16 indoors_flag;
} TwineRadarBlipDesc;

typedef struct TwineSplineHead {
    Vec3f start_pos;
    Vec3f start_rot;
} TwineSplineHead;

typedef struct TwineCameraListener {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x44];
    f32 fov_or_fade;
    u8 pad_64[0x9C];
    u32 flags;
} TwineCameraListener;

typedef struct TwineLevelFadeState {
    u8 pad_00[0x12C];
    f32 fade_alpha;
} TwineLevelFadeState;

typedef struct TwineDemoOverlayElem {
    u8 pad_00[0x10];
    u32 color_word;
    u32 pad_14;
    s32 text_ptr;
    s16 text_len;
    u16 text_flags;
    s16 coord_x;
    s16 coord_y;
} TwineDemoOverlayElem;

typedef struct TwineDemoInputFrame {
    u16 buttons_a;
    u16 buttons_b;
    u16 stick_x;
    u16 stick_y;
    s32 frame_a;
    s32 frame_b;
} TwineDemoInputFrame;

typedef struct TwineControllerPad {
    u16 held_buttons;
    u16 changed_buttons;
    s16 stick_x;
    s16 stick_y;
} TwineControllerPad;

typedef struct TwineObjectiveDef {
    s8 stat_id;
    u8 flags;
    u16 button_mask;
    u16 stick_mask;
    u8 action_idx;
    u8 pad_07;
} TwineObjectiveDef;

typedef struct TwineStatSlot {
    u8 flags;
    s8 counter_slot;
} TwineStatSlot;

typedef struct TwinePlayerMissionStats {
    u8 init_clear_flag_a;
    u8 default_enabled_a;
    u8 init_clear_flag_b;
    u8 player_active;
    u8 default_enabled_b;
    u8 default_enabled_c;
    u8 default_enabled_d;
    u8 default_enabled_e;
    u8 default_enabled_f;
    u8 config_byte;
    s16 config_id;
    TwineStatSlot entries[TWINE_NUM_STATS];
    s32 stick_x;
    s32 stick_y;
    s32 stick_dx;
    s32 stick_dy;
    s32 edge_x;
    s32 edge_y;
    s32 dir_x;
    s32 dir_y;
} TwinePlayerMissionStats;

typedef struct TwineMemHeapBlock {
    struct TwineMemHeapBlock *prev;
    struct TwineMemHeapBlock *next;
    u32 size;
} TwineMemHeapBlock;

typedef struct TwineMemTagStat {
    s32 allocated_bytes;
    s32 alignment;
    s32 reserved;
} TwineMemTagStat;

typedef struct TwineLevelRoomBox {
    void *default_room_list;
} TwineLevelRoomBox;

typedef struct TwineSeqSlot {
    u8 codec_state[0x11A0];
    s32 frame_blocks;
    u8 codec_tail[0x39];
    s8 codec_status;
    u8 pal_scale_byte;
    u8 pad_11DF;
    TwineMesgQueue mesg_queue;
    void *mesg_buf[2];
    u8 slot_state;
    s8 pan;
    u8 surround;
    u8 loop_count;
    s32 volume;
    s32 sample_rate;
    s32 audio_channel_id;
    u32 *stream_buf;
    s32 buffer_samples;
    s8 stop_countdown;
    u8 fade_ticks;
    u16 pad_121A;
    u32 samples_played;
    f32 tempo_scale;
    s32 seq_id;
} TwineSeqSlot;

typedef struct TwineMixerVoice {
    u8 state;
    u8 loop_enabled;
    u8 rom_streaming;
    u8 pad_03;
    f32 pitch_ratio;
    f64 sample_pos;
    s32 sample_pos_int;
    s32 prev_sample_pos_int;
    s16 cur_gains[4];
    u16 pad_20;
    u16 decay_duration;
    f32 sustain_level;
    u16 release_duration;
    u16 pad_2A;
    u32 *sample_data_ptr;
    u32 total_samples;
    u32 loop_start;
    u32 loop_length;
    u32 release_loop_flag;
    s16 target_gains[4];
    u16 env_duration;
    u16 pad_4A;
    f32 env_current;
    s32 env_elapsed;
    f32 env_target;
    f32 env_start;
    u8 env_phase;
    u8 codec_type;
    u16 pad_5E;
    u8 bus_id;
    u8 bus_dirty_flag;
    u8 pad_62[6];
} TwineMixerVoice;

typedef struct TwineAdpcmFetchState {
    void *ptr0;
    void *ptr1;
    s16 size0;
    s16 size1;
} TwineAdpcmFetchState;

typedef struct TwinePcmTailInfo {
    s16 main_samples;
    s16 loop_samples;
} TwinePcmTailInfo;

typedef union TwineMixerVoiceTail {
    u32 *adpcm_book_ptr;
    TwinePcmTailInfo pcm;
} TwineMixerVoiceTail;

typedef struct TwineMixerSynthCmd {
    s32 gain_init[4];
    s32 gain_step[4];
    s16 phase_frac;
    u16 pitch_fixed;
    TwineAdpcmFetchState main_part;
    TwineAdpcmFetchState loop_part;
    u8 adpcm_main_frames;
    u8 adpcm_loop_frames;
    u8 main_align;
    u8 loop_align;
    TwineMixerVoiceTail tail;
    u32 *output_cmd_ptr;
    s16 end_offset;
    s16 loop_offset;
    s16 out_sample_pos;
    s16 lead_in_samples;
} TwineMixerSynthCmd;

typedef struct TwineMixerFrame {
    u16 cmd_count;
    u16 synth_buf_offset;
    u32 bus_mask;
    u32 *aux_bus_ptr;
    u32 *synth_cfg_ptr;
    TwineMixerSynthCmd cmds[32];
} TwineMixerFrame;

typedef struct TwineSampleCacheEntry {
    struct TwineSampleCacheEntry *next;
    struct TwineSampleCacheEntry *prev;
    u32 *buf_ptr;
    u32 *sample_key;
    u16 ttl;
    u16 pad_12;
} TwineSampleCacheEntry;

typedef struct TwineAdpcmDmaEntry {
    struct TwineAdpcmDmaEntry *next;
    struct TwineAdpcmDmaEntry *prev;
    u32 rom_offset;
    u32 *rom_key;
    u32 cached_bytes;
    u32 *ram_buf;
} TwineAdpcmDmaEntry;

typedef struct TwineDmaRequest {
    u32 size;
    u32 rom_addr;
    u32 ram_addr;
} TwineDmaRequest;

typedef struct TwineSynthTap {
    u32 offset_samples;
    u32 gain;
    u16 filter_coef;
    u16 pad_0A;
} TwineSynthTap;

typedef struct TwineSynthSetupInput {
    u32 duration_ms;
    u16 tap_delays_ms[8];
    u8 tap_gains[8];
    u8 tap_count;
    u8 output_gain;
    u8 has_filter_coefs;
    u8 pad_1D;
    u16 filter_coefs[4];
} TwineSynthSetupInput;

typedef struct TwineSynthConfig {
    u32 *buffer_ptr;
    s32 buffer_samples;
    s16 tap_count;
    s16 output_gain;
    s32 tap_offsets[8];
    s16 tap_gains[8];
    u16 filter_coefs[4];
} TwineSynthConfig;

typedef struct TwineAudioOsTask {
    u32 type;
    u32 flags;
    u32 *ucode_boot;
    u32 ucode_boot_size;
    u32 *ucode;
    u32 ucode_size;
    u32 *ucode_data;
    u32 ucode_data_size;
    u32 *dram_stack;
    u32 dram_stack_size;
    u32 *output_buff;
    u32 *output_buff_size;
    u32 *data_ptr;
    u32 data_size;
    u32 *yield_data_ptr;
    u32 yield_data_size;
} TwineAudioOsTask;

/* Typed global accessors to keep .c free of raw casts and offset arithmetic */
static inline void *MathUtil_GetDefaultRoomList(void) {
    TwineLevelRoomBox *box = (TwineLevelRoomBox *)(uintptr_t)gAi_WorldRootPtr;
    return box->default_room_list;
}

static inline TwinePlayerActor **MathUtil_GetPlayers(void) {
    return (TwinePlayerActor **)(uintptr_t)&gAi_MainPlayerActor;
}

static inline TwineCameraListener **MathUtil_GetCameraListeners(void) {
    return (TwineCameraListener **)(uintptr_t)&gAi_CameraArray;
}

static inline u8 *MathUtil_GetMissionFlags(void) {
    return (u8 *)(uintptr_t)&gAi_MissionFlagTable;
}

static inline u16 *MathUtil_GetActivePickupFlags(void) {
    return (u16 *)(uintptr_t)&gInput_ContPakDetected;
}

static inline TwinePlayerMissionStats *MathUtil_GetPlayerStatsTable(void) {
    return (TwinePlayerMissionStats *)(uintptr_t)&gStage_PlayerSaveRecords;
}

static inline TwineControllerPad *MathUtil_GetControllerPads(void) {
    return (TwineControllerPad *)(uintptr_t)&gInput_ContPrevButtons;
}

static inline s16 *MathUtil_GetInputProfileStates(void) {
    return (s16 *)(uintptr_t)&gMath_InputProfileStates;
}

static inline s32 *MathUtil_GetInputActionSlots(void) {
    return (s32 *)(uintptr_t)&gMath_InputActionSlots;
}

static inline u16 MathUtil_GetMultiplayerPlayerCount(void) {
    return *(u16 *)(uintptr_t)&gMath_MultiplayerPlayerCount;
}

static inline u8 MathUtil_IsCutsceneOrPauseFlagSet(void) {
    return gStage_ProfileSlotStats[0];
}

static inline u8 MathUtil_GetDemoMode(void) {
    return gMath_DemoMode[0];
}

static inline void MathUtil_SetDemoMode(u8 mode) {
    gMath_DemoMode[0] = mode;
}

static inline u8 MathUtil_GetDemoCycleState(void) {
    return gMath_DemoCycleState[0];
}

static inline void MathUtil_SetDemoCycleState(u8 val) {
    gMath_DemoCycleState[0] = val;
}

static inline u8 MathUtil_GetDemoStageCounter(void) {
    return *(u8 *)(uintptr_t)&gMath_DemoStageCounter;
}

static inline void MathUtil_SetDemoStageCounter(u8 val) {
    *(u8 *)(uintptr_t)&gMath_DemoStageCounter = val;
}

static inline s8 *MathUtil_GetObjectiveTableS8(u32 *table_sym) {
    return (s8 *)(void *)table_sym;
}

static inline TwineObjectiveDef *MathUtil_S8ToObjectiveDefs(s8 *objectives) {
    return (TwineObjectiveDef *)(void *)objectives;
}

static inline TwineObjectiveDef *MathUtil_GetObjectiveDefTable(u32 *table_sym) {
    return (TwineObjectiveDef *)(uintptr_t)table_sym;
}

static inline f32 *MathUtil_GetSinTable(void) {
    return (f32 *)(uintptr_t)&gMath_SinTable;
}

static inline TwineGlobalTransformState *MathUtil_GetGlobalTransform(void) {
    return (TwineGlobalTransformState *)((uintptr_t)&gMath_GlobalTransform - 0xC);
}

static inline TwineMemTagStat *MathUtil_GetMemTagStats(void) {
    return (TwineMemTagStat *)(uintptr_t)&gMath_MemTagStats;
}

static inline TwineMemHeapBlock *MathUtil_GetFreeHeapHead(void) {
    return (TwineMemHeapBlock *)(uintptr_t)gMath_FreeHeapHead;
}

static inline void MathUtil_SetFreeHeapHead(TwineMemHeapBlock *blk) {
    gMath_FreeHeapHead = (u32)(uintptr_t)blk;
}

static inline TwineMemHeapBlock *MathUtil_GetAllocHeapHead(void) {
    return (TwineMemHeapBlock *)(uintptr_t)gMath_AllocHeapHead;
}

static inline void MathUtil_SetAllocHeapHead(TwineMemHeapBlock *blk) {
    gMath_AllocHeapHead = (u32)(uintptr_t)blk;
}

static inline s8 MathUtil_IsDynamicHeapActive(void) {
    return gMath_IsDynamicHeapActive[0];
}

static inline void MathUtil_SetDynamicHeapActive(s8 flag) {
    gMath_IsDynamicHeapActive[0] = flag;
}

static inline u16 *MathUtil_GetSfxIdTable(u32 *table_sym) {
    return (u16 *)(uintptr_t)table_sym;
}

static inline TwineUtilActor *MathUtil_GetActorListHead(void) {
    return (TwineUtilActor *)(uintptr_t)(u32)Actor_GetListHead();
}

static inline u8 *MathUtil_GetLangBankBuffer(void) {
    return (u8 *)(uintptr_t)(u32)gMath_LangBankBuffer;
}

static inline u32 *MathUtil_GetLangTableAt(u32 table_ptr) {
    return (u32 *)(uintptr_t)table_ptr;
}

static inline u8 *MathUtil_GetCustomStringBuffer(s32 index) {
    return ((u8 *)(uintptr_t)&gMath_CustomStringBuffer) + (index * 0x12C);
}

static inline Vec3f *MathUtil_GetTurretRotorOffsets(void) {
    return (Vec3f *)(uintptr_t)&gMath_TurretRotorOffsets;
}

static inline f32 *MathUtil_GetTurretRotorYawOffsets(void) {
    return (f32 *)(uintptr_t)&kConstFloat_Math_EE98;
}

static inline TwineDemoInputFrame *MathUtil_GetDemoBuffer(void) {
    return (TwineDemoInputFrame *)(uintptr_t)gMath_DemoBuffer;
}

static inline void MathUtil_SetDemoBufferToDefault(void) {
    gMath_DemoBuffer = (s32)(intptr_t)&gMath_DemoBufferToDefault;
}

static inline TwineDemoOverlayElem *MathUtil_GetDemoOverlayElem(void) {
    return (TwineDemoOverlayElem *)(uintptr_t)gMath_DemoOverlayElem;
}

static inline void MathUtil_SetDemoOverlayElem(void *elem) {
    gMath_DemoOverlayElem = (u32)(uintptr_t)elem;
}

static inline TwineLevelFadeState *MathUtil_GetLevelFadeState(void) {
    return (TwineLevelFadeState *)(uintptr_t)gStageMenu_PrimaryCameraSlot;
}

static inline TwineSeqSlot *MathUtil_GetSeqSlots(void) {
    return (TwineSeqSlot *)(uintptr_t)&gMath_SeqSlots;
}

static inline u8 MathUtil_IsSeqDriverActive(void) {
    return gMath_IsSeqDriverActive[0];
}

static inline void MathUtil_SetSeqDriverActive(u8 active) {
    gMath_IsSeqDriverActive[0] = active;
}

static inline u8 MathUtil_IsSeqBankAllocated(void) {
    return gMath_IsSeqBankAllocated[0];
}

static inline void MathUtil_SetSeqBankAllocated(u8 allocated) {
    gMath_IsSeqBankAllocated[0] = allocated;
}

static inline u8 MathUtil_IsPalMode(void) {
    return gMath_IsPalMode[0];
}

static inline u32 *MathUtil_GetSeqBankTable(void) {
    return (u32 *)(uintptr_t)gMath_SeqBankTable;
}

static inline void MathUtil_SetSeqBankTable(u32 *ptr) {
    gMath_SeqBankTable = (u32)(uintptr_t)ptr;
}

static inline u32 **MathUtil_GetSeqSharedBuffers(void) {
    return (u32 **)(uintptr_t)&gMath_SeqSharedBuffers;
}

static inline TwineMesgQueue *MathUtil_GetSeqMesgQueue(void) {
    return (TwineMesgQueue *)(uintptr_t)&gMath_SeqMesgQueue;
}

static inline void **MathUtil_GetSeqMesgQueueBuf(void) {
    return (void **)(uintptr_t)&gMath_SeqMesgQueueBuf;
}

static inline TwineAudioAllocFn MathUtil_GetAudioAllocFn(void) {
    return (TwineAudioAllocFn)(uintptr_t)gMath_AudioAllocFn;
}

static inline TwineAudioFreeFn MathUtil_GetAudioFreeFn(void) {
    return (TwineAudioFreeFn)(uintptr_t)gMath_AudioFreeFn;
}

static inline TwineAudioRomHandleFn MathUtil_GetAudioRomHandleFn(void) {
    return (TwineAudioRomHandleFn)(uintptr_t)gMath_AudioRomHandleFn;
}

static inline TwineAudioDmaSubmitFn MathUtil_GetAudioDmaSubmitFn(void) {
    return (TwineAudioDmaSubmitFn)(uintptr_t)gMath_AudioDmaSubmitFn;
}

static inline TwineSpTaskSubmitFn MathUtil_GetSpTaskSubmitFn(void) {
    return (TwineSpTaskSubmitFn)(uintptr_t)gAudio_MemoryCallbacks;
}

static inline TwineSpTaskWaitFn MathUtil_GetSpTaskWaitFn(void) {
    return (TwineSpTaskWaitFn)(uintptr_t)gMath_SpTaskWaitFn;
}

static inline TwineAudioCallbackFn MathUtil_GetSeqUpdateCallback(void) {
    return (TwineAudioCallbackFn)(uintptr_t)gMath_SeqUpdateCallback;
}

static inline void MathUtil_SetSeqUpdateCallback(TwineAudioCallbackFn fn) {
    gMath_SeqUpdateCallback = (u32)(uintptr_t)fn;
}

static inline TwineAudioCallbackFn MathUtil_GetAudioFrameCallback(void) {
    return (TwineAudioCallbackFn)(uintptr_t)gMath_AudioFrameCallback;
}

static inline void **MathUtil_GetAiBuffers(void) {
    return (void **)(uintptr_t)&gMath_AiBuffers;
}

static inline u8 MathUtil_GetAiBufIndex(void) {
    return gMath_AiBufIndex[0];
}

static inline void MathUtil_SetAiBufIndex(u8 idx) {
    gMath_AiBufIndex[0] = idx;
}

static inline u8 MathUtil_GetAudioInitAbortFlag(void) {
    return gMath_AudioInitAbortFlag[0];
}

static inline TwineMesgQueue *MathUtil_GetAiMesgQueue(void) {
    return (TwineMesgQueue *)(uintptr_t)&gMath_AiMesgQueue;
}

static inline TwineMesgQueue *MathUtil_GetAdpcmDmaMesgQueue(void) {
    return (TwineMesgQueue *)(uintptr_t)&gMath_AdpcmDmaMesgQueue;
}

static inline void **MathUtil_GetAdpcmDmaMesgBuf(void) {
    return (void **)(uintptr_t)&gMath_AdpcmDmaMesgBuf;
}

static inline u8 MathUtil_GetAdpcmDmaPending(void) {
    return gMath_AdpcmDmaPending[0];
}

static inline void MathUtil_SetAdpcmDmaPending(u8 val) {
    gMath_AdpcmDmaPending[0] = val;
}

static inline u8 MathUtil_GetSpTaskActive(void) {
    return gMath_SpTaskActive[0];
}

static inline void MathUtil_SetSpTaskActive(u8 val) {
    gMath_SpTaskActive[0] = val;
}

static inline u8 MathUtil_GetActiveFrameBank(void) {
    return gMath_ActiveFrameBank[0];
}

static inline void MathUtil_SetActiveFrameBank(u8 bank) {
    gMath_ActiveFrameBank[0] = bank;
}

static inline u8 MathUtil_IsAudio3DEnabled(void) {
    return gAudioDriver_IsInitializedFlag[0];
}

static inline TwineMixerVoice *MathUtil_GetMixerVoices(void) {
    return (TwineMixerVoice *)(uintptr_t)gAudio_ChannelTable;
}

static inline void MathUtil_SetMixerVoices(TwineMixerVoice *voices) {
    gAudio_ChannelTable = (s32)(intptr_t)voices;
    gMath_MixerVoices = (u32)(uintptr_t)voices;
}

static inline s32 MathUtil_GetSampleCacheCount(void) {
    return *(s32 *)(uintptr_t)&gMath_SampleCacheCount;
}

static inline void MathUtil_SetSampleCacheCount(s32 count) {
    *(s32 *)(uintptr_t)&gMath_SampleCacheCount = count;
}

static inline void *MathUtil_GetSynthWorkBuffer(void) {
    return (void *)(uintptr_t)gMath_SynthWorkBuffer;
}

static inline u32 *MathUtil_GetAuxBusBuffer(void) {
    return (u32 *)(uintptr_t)gMath_AuxBusBuffer;
}

static inline void MathUtil_SetAuxBusBuffer(void *buf) {
    gMath_AuxBusBuffer = (u32)(uintptr_t)buf;
}

static inline TwineMixerFrame *MathUtil_GetCurMixerFrame(void) {
    return (TwineMixerFrame *)(uintptr_t)gMath_CurMixerFrame;
}

static inline void MathUtil_SetCurMixerFrame(TwineMixerFrame *frame) {
    gMath_CurMixerFrame = (u32)(uintptr_t)frame;
}

static inline u16 *MathUtil_GetCurFrameCmdCountPtr(void) {
    return *(u16 **)(uintptr_t)&gMath_CurFrameCmdCountPtr;
}

static inline void MathUtil_SetCurFrameCmdCountPtr(u16 *ptr) {
    *(u16 **)(uintptr_t)&gMath_CurFrameCmdCountPtr = ptr;
}

static inline TwineMixerFrame *MathUtil_GetFrameBankPtr(u32 bank_idx) {
    u32 *banks = (u32 *)(uintptr_t)&gMath_FrameBankPtr;
    return (TwineMixerFrame *)(uintptr_t)banks[bank_idx];
}

static inline void MathUtil_SetFrameBankPtr(u32 bank_idx, TwineMixerFrame *ptr) {
    u32 *banks = (u32 *)(uintptr_t)&gMath_FrameBankPtr;
    banks[bank_idx] = (u32)(uintptr_t)ptr;
}

static inline u16 *MathUtil_GetFrameBankCountPtr(u32 bank_idx) {
    u16 *counts = (u16 *)(uintptr_t)&gMath_FrameBankCountPtr;
    return &counts[bank_idx];
}

static inline void MathUtil_ResetFrameBankCounts(void) {
    gMath_FrameBankCountPtr = 0;
    gMath_FrameBankCounts = 0;
}

static inline TwineMixerSynthCmd *MathUtil_GetCmdAllocCursor(void) {
    return (TwineMixerSynthCmd *)(uintptr_t)gMath_CmdAllocCursor;
}

static inline void MathUtil_SetCmdAllocCursor(TwineMixerSynthCmd *ptr) {
    gMath_CmdAllocCursor = (u32)(uintptr_t)ptr;
}

static inline void MathUtil_SetSynthCmdAlignedBase(void *ptr) {
    gMath_SynthCmdAlignedBase = (s32)((uintptr_t)ptr & ~(uintptr_t)0xF);
}

static inline TwineDmaRequest *MathUtil_GetDmaRequestArray(void) {
    return (TwineDmaRequest *)(uintptr_t)gAudio_DmaTaskList;
}

static inline void MathUtil_SetDmaRequestArray(TwineDmaRequest *arr) {
    gAudio_DmaTaskList = (s32)(intptr_t)arr;
}

static inline TwineDmaRequest *MathUtil_GetDmaRequestCursor(void) {
    return (TwineDmaRequest *)(uintptr_t)gMath_DmaRequestCursor;
}

static inline void MathUtil_SetDmaRequestCursor(TwineDmaRequest *ptr) {
    gMath_DmaRequestCursor = (s32)(intptr_t)ptr;
}

static inline void MathUtil_ResetDmaRequestCursors(void) {
    TwineDmaRequest *base = MathUtil_GetDmaRequestArray();
    gMath_DmaRequestCursors_1 = 0;
    gMath_DmaRequestCursors_2 = (s32)((uintptr_t)base & ~(uintptr_t)0xF);
    gMath_DmaRequestCursor = (s32)(intptr_t)base;
}

static inline TwineSampleCacheEntry *MathUtil_GetSampleCachePool(void) {
    return (TwineSampleCacheEntry *)(uintptr_t)gMath_SampleCachePool;
}

static inline void MathUtil_SetSampleCachePool(TwineSampleCacheEntry *pool) {
    gMath_SampleCachePool = (u32)(uintptr_t)pool;
}

static inline u8 *MathUtil_GetSampleCacheData(void) {
    return (u8 *)(uintptr_t)gMath_SampleCacheData;
}

static inline void MathUtil_SetSampleCacheData(u8 *data) {
    gMath_SampleCacheData = (u32)(uintptr_t)data;
}

static inline TwineSampleCacheEntry *MathUtil_GetSampleCacheActive(void) {
    return (TwineSampleCacheEntry *)(uintptr_t)gMath_SampleCacheActive;
}

static inline void MathUtil_SetSampleCacheActive(TwineSampleCacheEntry *head) {
    gMath_SampleCacheActive = (u32)(uintptr_t)head;
}

static inline TwineSampleCacheEntry *MathUtil_GetSampleCacheFree(void) {
    return (TwineSampleCacheEntry *)(uintptr_t)gMath_SampleCacheFree;
}

static inline void MathUtil_SetSampleCacheFree(TwineSampleCacheEntry *head) {
    gMath_SampleCacheFree = (u32)(uintptr_t)head;
}

static inline u8 *MathUtil_GetAdpcmDmaData(void) {
    return (u8 *)(uintptr_t)gMath_AdpcmDmaData;
}

static inline void MathUtil_SetAdpcmDmaData(u8 *data) {
    gMath_AdpcmDmaData = (u32)(uintptr_t)data;
}

static inline TwineAdpcmDmaEntry *MathUtil_GetAdpcmDmaPool(void) {
    return (TwineAdpcmDmaEntry *)(uintptr_t)gMath_AdpcmDmaPool;
}

static inline void MathUtil_SetAdpcmDmaPool(TwineAdpcmDmaEntry *pool) {
    gMath_AdpcmDmaPool = (u32)(uintptr_t)pool;
}

static inline TwineAdpcmDmaEntry *MathUtil_GetAdpcmDmaTail(void) {
    return (TwineAdpcmDmaEntry *)(uintptr_t)gMath_AdpcmDmaTail;
}

static inline void MathUtil_SetAdpcmDmaTail(TwineAdpcmDmaEntry *tail) {
    gMath_AdpcmDmaTail = (u32)(uintptr_t)tail;
}

static inline TwineAdpcmDmaEntry *MathUtil_GetAdpcmDmaHead(void) {
    return (TwineAdpcmDmaEntry *)(uintptr_t)gMath_AdpcmDmaHead;
}

static inline void MathUtil_SetAdpcmDmaHead(TwineAdpcmDmaEntry *head) {
    gMath_AdpcmDmaHead = (u32)(uintptr_t)head;
}

static inline TwineAdpcmDmaEntry *MathUtil_GetAdpcmDmaFree(void) {
    return (TwineAdpcmDmaEntry *)(uintptr_t)gMath_AdpcmDmaFree;
}

static inline void MathUtil_SetAdpcmDmaFree(TwineAdpcmDmaEntry *free_head) {
    gMath_AdpcmDmaFree = (u32)(uintptr_t)free_head;
}

static inline TwineSynthConfig *MathUtil_GetSynthConfig(void) {
    return (TwineSynthConfig *)(uintptr_t)gMath_SynthConfig;
}

static inline void MathUtil_SetSynthConfig(TwineSynthConfig *cfg) {
    gMath_SynthConfig = (s32)(intptr_t)cfg;
}

static inline u16 *MathUtil_GetAdpcmDmaCountsTable(void) {
    return (u16 *)(uintptr_t)&gMath_AdpcmDmaCountsTable;
}

static inline TwineAudioOsTask *MathUtil_GetAudioOsTask(void) {
    return (TwineAudioOsTask *)(uintptr_t)&gMath_AudioOsTask;
}

static inline u32 MathUtil_GetAudioUcodeBootSize(void) {
    return (u32)((uintptr_t)&gAudio_RspUcodeBootEnd - (uintptr_t)&gAudio_RspUcodeBootStart);
}

static inline f32 MathUtil_U32BitsToF32(u32 bits) {
    union {
        u32 u;
        f32 f;
    } conv;
    conv.u = bits;
    return conv.f;
}

static inline u16 *MathUtil_Vec3fAsPosArg(Vec3f *pos) {
    return (u16 *)(void *)pos;
}

static inline u16 *MathUtil_U16ToPosPtr(u16 val) {
    return (u16 *)(uintptr_t)val;
}

static inline void *MathUtil_GetPlayerLightTarget(TwinePlayerActor *player) {
    u8 *base = (u8 *)(*(player->light_ctx_ptr));
    return (void *)(base + 0xA8);
}

static inline u32 MathUtil_GetLangSectionAddr(u32 offset) {
    return (u32)(uintptr_t)(MathUtil_GetLangBankBuffer() + offset);
}

static inline s32 MathUtil_RomSymAsS32(const void *rom_sym) {
    return (s32)(intptr_t)rom_sym;
}

static inline TwineMemHeapBlock *MathUtil_GetHeapBlockFromPayload(void *payload) {
    return ((TwineMemHeapBlock *)payload) - 1;
}

static inline void *MathUtil_GetHeapPayloadFromBlock(TwineMemHeapBlock *blk) {
    return (void *)(blk + 1);
}

static inline TwineMemHeapBlock *MathUtil_GetHeapBlockEnd(TwineMemHeapBlock *blk) {
    return (TwineMemHeapBlock *)(((u8 *)blk) + blk->size);
}

static inline TwineMemHeapBlock *MathUtil_AllocTailSubBlock(TwineMemHeapBlock *blk, u32 total_block_bytes) {
    return (TwineMemHeapBlock *)((((u8 *)blk) + blk->size) - total_block_bytes);
}

static inline u32 *MathUtil_ByteOffsetU32Ptr(u32 *base, u32 byte_offset) {
    return (u32 *)(((u8 *)base) + byte_offset);
}

static inline void *MathUtil_ByteOffsetVoidPtr(void *base, u32 byte_offset) {
    return (void *)(((u8 *)base) + byte_offset);
}

static inline void MathUtil_InitAudioTaskDesc(TwineAudioOsTask *task, TwineMixerFrame *frame, u16 cmd_count) {
    task->type = 2U;
    task->ucode_boot_size = MathUtil_GetAudioUcodeBootSize();
    task->ucode = &gAudio_RspUcodeMain;
    task->ucode_size = 0x1000U;
    task->ucode_data = &gMath_AudioTaskDesc;
    task->flags = 0U;
    task->ucode_boot = &gAudio_RspUcodeBootStart;
    task->ucode_data_size = 0x800U;
    task->data_ptr = (u32 *)frame;
    task->data_size = (u32)cmd_count;
}

static inline s32 MathUtil_SeqMarkerCbToS32(void (*cb)(s32, void *, s32, void *)) {
    return (s32)(intptr_t)cb;
}

static inline s32 MathUtil_SeqPitchCbToS32(s32 (*cb)(s32, s32, s32, s32, s32)) {
    return (s32)(intptr_t)cb;
}

static inline u8 MathUtil_ReadMsgByte(const void *msg) {
    return *(const u8 *)msg;
}

static inline void *MathUtil_ByteOffsetConstVoid(const void *base, u32 byte_offset) {
    return (void *)(((const u8 *)base) + byte_offset);
}

typedef s32 (*TwineRestoreIntFn)(s32 mask);

static inline void MathUtil_RestoreInt(s32 mask) {
    TwineRestoreIntFn fn = (TwineRestoreIntFn)__osRestoreInt;
    fn(mask);
}

static inline u8 *MathUtil_MixerVoiceAsU8(TwineMixerVoice *voice) {
    return (u8 *)(void *)voice;
}

static inline TwineMixerVoice *MathUtil_U8ToMixerVoice(u8 *voice) {
    return (TwineMixerVoice *)(void *)voice;
}

static inline u32 *MathUtil_U8ByteOffsetAsU32Ptr(u8 *base, u32 byte_offset) {
    return (u32 *)(void *)(base + byte_offset);
}

static inline u32 *MathUtil_SynthCfgAsU32Ptr(TwineSynthConfig *cfg) {
    return (u32 *)(void *)cfg;
}

#endif /* MATH_AND_GFX_UTIL_H */
