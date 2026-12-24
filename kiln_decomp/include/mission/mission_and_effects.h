#ifndef MISSION_AND_EFFECTS_H
#define MISSION_AND_EFFECTS_H

#include <stddef.h>
#include <stdint.h>

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

struct MissionActor;
struct MissionRoomNode;
struct RoomMeta;
struct RoomPortalNode;
struct GuardAiState;
struct MissionActorRig;

/* Stage identifiers dispatched by Mission_UpdateEndSequence (1..41). */
typedef enum MissionStageId {
    MISSION_STAGE_NONE = 0,
    MISSION_STAGE_01 = 1,
    MISSION_STAGE_02 = 2,
    MISSION_STAGE_03 = 3,
    MISSION_STAGE_04 = 4,
    MISSION_STAGE_05 = 5,
    MISSION_STAGE_06 = 6,
    MISSION_STAGE_07 = 7,
    MISSION_STAGE_08 = 8,
    MISSION_STAGE_09 = 9,
    MISSION_STAGE_10 = 10,
    MISSION_STAGE_11 = 11,
    MISSION_STAGE_12 = 12,
    MISSION_STAGE_13 = 13,
    MISSION_STAGE_14 = 14,
    MISSION_STAGE_15 = 15,
    MISSION_STAGE_16 = 16,
    MISSION_STAGE_17 = 17,
    MISSION_STAGE_18 = 18,
    MISSION_STAGE_19 = 19,
    MISSION_STAGE_20 = 20,
    MISSION_STAGE_21 = 21,
    MISSION_STAGE_22 = 22,
    MISSION_STAGE_23 = 23,
    MISSION_STAGE_24 = 24,
    MISSION_STAGE_25 = 25,
    MISSION_STAGE_26 = 26,
    MISSION_STAGE_27 = 27,
    MISSION_STAGE_28 = 28,
    MISSION_STAGE_29 = 29,
    MISSION_STAGE_30 = 30,
    MISSION_STAGE_31 = 31,
    MISSION_STAGE_32 = 32,
    MISSION_STAGE_33 = 33,
    MISSION_STAGE_34 = 34,
    MISSION_STAGE_35 = 35,
    MISSION_STAGE_36 = 36,
    MISSION_STAGE_37 = 37,
    MISSION_STAGE_38 = 38,
    MISSION_STAGE_39 = 39,
    MISSION_STAGE_40 = 40,
    MISSION_STAGE_41 = 41
} MissionStageId;

/* Cutscene / security camera playback phases in SecurityCam_Update. */
typedef enum SecurityCamPhase {
    SECURITY_CAM_PHASE_IDLE = 0,
    SECURITY_CAM_PHASE_ACTIVATE = 1,
    SECURITY_CAM_PHASE_TRACKING = 2,
    SECURITY_CAM_PHASE_SHUTDOWN = 3
} SecurityCamPhase;

/* Difficulty presets (Agent / Secret Agent / 00 Agent). */
typedef enum DifficultyLevel {
    DIFFICULTY_AGENT = 0,
    DIFFICULTY_SECRET_AGENT = 1,
    DIFFICULTY_00_AGENT = 2
} DifficultyLevel;

/* Actor kind identifiers stored in MissionActor::kind (+0x78). */
typedef enum MissionActorKind {
    ACTOR_KIND_GUARD = 0x01,
    ACTOR_KIND_PLAYER = 0x02,
    ACTOR_KIND_DOOR = 0x0B,
    ACTOR_KIND_SECURITY_CAM = 0x18,
    ACTOR_KIND_ALARM_SWITCH = 0x1C,
    ACTOR_KIND_DEAD_GUARD = 0x4C,
    ACTOR_KIND_DEAD_PLAYER = 0x4D,
    ACTOR_KIND_DEAD_PLAYER_ALT = 0x61
} MissionActorKind;

/* Primary AI state machine codes stored in MissionActor::main_state (+0x7A). */
typedef enum GuardMainState {
    GUARD_STATE_IDLE = 0x00,
    GUARD_STATE_STAND_WATCH = 0x01,
    GUARD_STATE_PATROL = 0x02,
    GUARD_STATE_DEAD = 0x03,
    GUARD_STATE_STAND_READY = 0x04,
    GUARD_STATE_LOOK_AROUND = 0x05,
    GUARD_STATE_INVESTIGATE_WALK = 0x06,
    GUARD_STATE_COMBAT_ENGAGE = 0x07,
    GUARD_STATE_COMBAT_HOLD = 0x08,
    GUARD_STATE_COMBAT_AIM_WAIT = 0x09,
    GUARD_STATE_PATROL_WAIT = 0x0A,
    GUARD_STATE_MOVE_TO_COVER = 0x0B,
    GUARD_STATE_HOLD_COVER = 0x0C,
    GUARD_STATE_PEEK_FIRE = 0x0D,
    GUARD_STATE_RELOAD = 0x0E,
    GUARD_STATE_RUN_TO_ALARM = 0x0F,
    GUARD_STATE_PRESS_ALARM = 0x10,
    GUARD_STATE_GUARD_HOSTAGE = 0x11,
    GUARD_STATE_SURRENDER = 0x12,
    GUARD_STATE_HOSTAGE_HOLD = 0x13,
    GUARD_STATE_FLEE = 0x14,
    GUARD_STATE_PATROL_ROUTE = 0x15,
    GUARD_STATE_DEAD_ALT_22 = 0x16,
    GUARD_STATE_PATROL_STOP = 0x17,
    GUARD_STATE_DEAD_ALT_24 = 0x18,
    GUARD_STATE_STAND_TALK = 0x19,
    GUARD_STATE_CROUCH_IDLE = 0x1A,
    GUARD_STATE_FLINCH_REACT = 0x1B,
    GUARD_STATE_KNOCKBACK = 0x1C,
    GUARD_STATE_FALLING_DEAD = 0x1D,
    GUARD_STATE_RETREAT = 0x1E,
    GUARD_STATE_WAIT_TIMER = 0x1F,
    GUARD_STATE_KNEEL_AIM = 0x20,
    GUARD_STATE_CHASE_VEHICLE = 0x21,
    GUARD_STATE_STRAFE_LEFT = 0x22,
    GUARD_STATE_STRAFE_RIGHT = 0x23,
    GUARD_STATE_ALERT_TURN = 0x24,
    GUARD_STATE_SEEK_COVER = 0x25,
    GUARD_STATE_IDLE_GESTURE = 0x26,
    GUARD_STATE_INIT_SPAWN = 0x27,
    GUARD_STATE_WAIT_ALARM = 0x28,
    GUARD_STATE_SCRIPTED_41 = 0x29,
    GUARD_STATE_SCRIPTED_42 = 0x2A,
    GUARD_STATE_SCRIPTED_43 = 0x2B,
    GUARD_STATE_SCRIPTED_44 = 0x2C,
    GUARD_STATE_APPROACH_TARGET = 0x2D,
    GUARD_STATE_AIM_STATIONARY = 0x2E,
    GUARD_STATE_WALK_AIM = 0x2F,
    GUARD_STATE_RUN_AIM = 0x30,
    GUARD_STATE_COMBAT_STRIDE = 0x31,
    GUARD_STATE_SIDESTEP = 0x32,
    GUARD_STATE_WAIT_ANIM_51 = 0x33,
    GUARD_STATE_WAIT_ANIM_52 = 0x34,
    GUARD_STATE_RUSH_TARGET = 0x35,
    GUARD_STATE_THROW_GRENADE = 0x36,
    GUARD_STATE_ROLL_DODGE = 0x37,
    GUARD_STATE_SNIPER_WATCH = 0x38,
    GUARD_STATE_SNIPER_AIM = 0x39,
    GUARD_STATE_SNIPER_FIRE = 0x3A,
    GUARD_STATE_COVER_FIRE = 0x3B,
    GUARD_STATE_COVER_RELOAD = 0x3C,
    GUARD_STATE_ALLY_FOLLOW = 0x3D,
    GUARD_STATE_ALLY_WAIT = 0x3E,
    GUARD_STATE_VEHICLE_MOUNT = 0x3F,
    GUARD_STATE_DEAD_ALT_64 = 0x40,
    GUARD_STATE_SCRIPTED_WALK = 0x41,
    GUARD_STATE_GUARD_POST = 0x42,
    GUARD_STATE_SENTRY_SCAN = 0x43,
    GUARD_STATE_SENTRY_FIRE = 0x44,
    GUARD_STATE_RADIO_CALL = 0x45,
    GUARD_STATE_ALARM_CHECK = 0x46,
    GUARD_STATE_PATROL_ALT_71 = 0x47,
    GUARD_STATE_PATROL_ALT_72 = 0x48,
    GUARD_STATE_PATROL_ALT_73 = 0x49,
    GUARD_STATE_PATROL_ALT_74 = 0x4A,
    GUARD_STATE_PATROL_ALT_75 = 0x4B,
    GUARD_STATE_STATE_76 = 76,
    GUARD_STATE_STATE_79 = 79,
    GUARD_STATE_STATE_80 = 80,
    GUARD_STATE_STATE_88 = 88,
    GUARD_STATE_STATE_89 = 89,
    GUARD_STATE_STATE_90 = 90,
    GUARD_STATE_STATE_101 = 101,
    GUARD_STATE_STATE_102 = 102,
    GUARD_STATE_STATE_113 = 113,
    GUARD_STATE_STATE_114 = 114,
    GUARD_STATE_STATE_115 = 115,
    GUARD_STATE_STATE_116 = 116,
    GUARD_STATE_STATE_117 = 117,
    GUARD_STATE_STATE_118 = 118,
    GUARD_STATE_STATE_119 = 119,
    GUARD_STATE_STATE_120 = 120,
    GUARD_STATE_STATE_121 = 121,
    GUARD_STATE_STATE_124 = 124,
    GUARD_STATE_STATE_125 = 125,
    GUARD_STATE_STATE_126 = 126,
    GUARD_STATE_STATE_128 = 128,
    GUARD_STATE_STATE_129 = 129,
    GUARD_STATE_STATE_131 = 131,
    GUARD_STATE_STATE_133 = 133,
    GUARD_STATE_STATE_134 = 134,
    GUARD_STATE_STATE_135 = 135,
    GUARD_STATE_STATE_136 = 136,
    GUARD_STATE_STATE_137 = 137,
    GUARD_STATE_STATE_138 = 138,
    GUARD_STATE_STATE_139 = 139,
    GUARD_STATE_STATE_148 = 148,
    GUARD_STATE_STATE_149 = 149,
    GUARD_STATE_STATE_150 = 150,
    GUARD_STATE_STATE_151 = 151,
    GUARD_STATE_STATE_155 = 155,
    GUARD_STATE_STATE_161 = 161,
    GUARD_STATE_STATE_162 = 162,
    GUARD_STATE_STATE_163 = 163,
    GUARD_STATE_STATE_164 = 164,
    GUARD_STATE_STATE_166 = 166,
    GUARD_STATE_STATE_168 = 168,
    GUARD_STATE_STATE_169 = 169,
    GUARD_STATE_STATE_170 = 170,
    GUARD_STATE_STATE_171 = 171,
    GUARD_STATE_STATE_173 = 173
} GuardMainState;

/* Sub-state / alert type stored in MissionActor::alert_type (+0x7C). */
typedef enum GuardAlertType {
    GUARD_ALERT_NONE = 0,
    GUARD_ALERT_PATROL = 1,
    GUARD_ALERT_SEARCH = 2,
    GUARD_ALERT_COMBAT = 3,
    GUARD_ALERT_HOSTAGE = 4,
    GUARD_ALERT_SUSPICIOUS = 5,
    GUARD_ALERT_CROUCH = 6,
    GUARD_ALERT_ALARM = 7,
    GUARD_ALERT_FLEE = 8,
    GUARD_ALERT_UNUSED_9 = 9,
    GUARD_ALERT_PRONE = 10,
    GUARD_ALERT_STUNNED = 11,
    GUARD_ALERT_DEAD = 12,
    GUARD_ALERT_DOOR_16 = 16,
    GUARD_ALERT_DOOR_17 = 17
} GuardAlertType;

/* Guard AI behavior/archetype modes stored in GuardAiState::behavior_mode (+0x82). */
typedef enum GuardBehaviorMode {
    GUARD_MODE_DEFAULT = 0,
    GUARD_MODE_SENTRY_2 = 2,
    GUARD_MODE_LOOKOUT_3 = 3,
    GUARD_MODE_LOOKOUT_4 = 4,
    GUARD_MODE_LOOKOUT_5 = 5,
    GUARD_MODE_LOOKOUT_6 = 6,
    GUARD_MODE_LOOKOUT_7 = 7,
    GUARD_MODE_LOOKOUT_8 = 8,
    GUARD_MODE_LOOKOUT_9 = 9,
    GUARD_MODE_LOOKOUT_10 = 10,
    GUARD_MODE_LOOKOUT_11 = 11,
    GUARD_MODE_LOOKOUT_12 = 12,
    GUARD_MODE_PATROL_13 = 13,
    GUARD_MODE_PATROL_14 = 14,
    GUARD_MODE_PATROL_15 = 15,
    GUARD_MODE_PATROL_16 = 16,
    GUARD_MODE_PATROL_17 = 17,
    GUARD_MODE_ALLY_18 = 18,
    GUARD_MODE_SCRIPTED_19 = 19,
    GUARD_MODE_SCRIPTED_20 = 20,
    GUARD_MODE_HOSTAGE_21 = 21,
    GUARD_MODE_CIVILIAN_22 = 22,
    GUARD_MODE_SCIENTIST_23 = 23,
    GUARD_MODE_VIP_24 = 24,
    GUARD_MODE_TECH_25 = 25,
    GUARD_MODE_GUARD_26 = 26,
    GUARD_MODE_SNIPER_27 = 27,
    GUARD_MODE_HEAVY_28 = 28,
    GUARD_MODE_STEALTH_29 = 29,
    GUARD_MODE_RIVAL_30 = 30,
    GUARD_MODE_FRIENDLY_31 = 31,
    GUARD_MODE_ESCAPE_32 = 32,
    GUARD_MODE_ESCORT_33 = 33,
    GUARD_MODE_BOSS_34 = 34,
    GUARD_MODE_CHASE_35 = 35,
    GUARD_MODE_TURRET_36 = 36,
    GUARD_MODE_COMMANDO_37 = 37,
    GUARD_MODE_AMBUSH_38 = 38,
    GUARD_MODE_SPECIAL_39 = 39,
    GUARD_MODE_SPECIAL_40 = 40,
    GUARD_MODE_SPECIAL_41 = 41,
    GUARD_MODE_VEHICLE_42 = 42,
    GUARD_MODE_SPECIAL_43 = 43,
    GUARD_MODE_SPECIAL_44 = 44,
    GUARD_MODE_SPECIAL_45 = 45,
    GUARD_MODE_SPECIAL_46 = 46,
    GUARD_MODE_SPECIAL_47 = 47,
    GUARD_MODE_SPECIAL_48 = 48,
    GUARD_MODE_SPECIAL_49 = 49,
    GUARD_MODE_SPECIAL_50 = 50
} GuardBehaviorMode;

/* Stance / posture codes stored in GuardAiState::stance_type (+0x81). */
typedef enum GuardStanceType {
    GUARD_STANCE_NONE = 0,
    GUARD_STANCE_STAND_1 = 1,
    GUARD_STANCE_STAND_2 = 2,
    GUARD_STANCE_CROUCH_3 = 3,
    GUARD_STANCE_CROUCH_4 = 4,
    GUARD_STANCE_PRONE_5 = 5,
    GUARD_STANCE_PRONE_6 = 6,
    GUARD_STANCE_COVER_7 = 7
} GuardStanceType;

/* Hit-zone bone buckets extracted in GuardAI_EvaluateHitReaction (0..7). */
typedef enum GuardHitZone {
    HIT_ZONE_TORSO = 0,
    HIT_ZONE_HEAD = 1,
    HIT_ZONE_CHEST = 2,
    HIT_ZONE_ABDOMEN = 3,
    HIT_ZONE_LEFT_ARM = 4,
    HIT_ZONE_RIGHT_ARM = 5,
    HIT_ZONE_LEFT_LEG = 6,
    HIT_ZONE_RIGHT_LEG = 7
} GuardHitZone;

/* Hit-reaction response classes in GuardAI_EvaluateHitReaction (guard hit-reaction jump table, bias 2). */
typedef enum GuardHitResponseClass {
    HIT_RESPONSE_BODY_A = 2,
    HIT_RESPONSE_LIMB_B = 3,
    HIT_RESPONSE_STAGGER = 4,
    HIT_RESPONSE_BODY_C = 5,
    HIT_RESPONSE_ARMOR = 6,
    HIT_RESPONSE_FLINCH = 7,
    HIT_RESPONSE_LETHAL = 8,
    HIT_RESPONSE_CRITICAL = 9,
    HIT_RESPONSE_REACTION_A = 10,
    HIT_RESPONSE_SPECIAL = 11
} GuardHitResponseClass;

/* Weapon behavior categories at WeaponConfig::behavior_class (+0x6E). */
typedef enum WeaponBehaviorClass {
    WEAPON_CLASS_UNARMED = 0,
    WEAPON_CLASS_PISTOL = 1,
    WEAPON_CLASS_RIFLE = 2,
    WEAPON_CLASS_SNIPER = 3,
    WEAPON_CLASS_HEAVY = 4,
    WEAPON_CLASS_MELEE = 5
} WeaponBehaviorClass;

/* Weapon action / burst step indices in GuardAI_AimAtTarget (0..6). */
typedef enum GuardAimStep {
    AIM_STEP_SINGLE = 0,
    AIM_STEP_RAPID = 1,
    AIM_STEP_BURST_HOLD = 2,
    AIM_STEP_AUTO = 3,
    AIM_STEP_HEAVY = 4,
    AIM_STEP_SPRAY = 5,
    AIM_STEP_SNIPER = 6
} GuardAimStep;

/* Guard spawn preset index in GuardAI_SpawnGuard (0..50). */
typedef enum GuardSpawnPreset {
    GUARD_PRESET_00 = 0,
    GUARD_PRESET_01 = 1,
    GUARD_PRESET_02 = 2,
    GUARD_PRESET_03 = 3,
    GUARD_PRESET_04 = 4,
    GUARD_PRESET_05 = 5,
    GUARD_PRESET_06 = 6,
    GUARD_PRESET_07 = 7,
    GUARD_PRESET_08 = 8,
    GUARD_PRESET_09 = 9,
    GUARD_PRESET_10 = 10,
    GUARD_PRESET_11 = 11,
    GUARD_PRESET_12 = 12,
    GUARD_PRESET_13 = 13,
    GUARD_PRESET_14 = 14,
    GUARD_PRESET_15 = 15,
    GUARD_PRESET_16 = 16,
    GUARD_PRESET_17 = 17,
    GUARD_PRESET_18 = 18,
    GUARD_PRESET_19 = 19,
    GUARD_PRESET_20 = 20,
    GUARD_PRESET_21 = 21,
    GUARD_PRESET_22 = 22,
    GUARD_PRESET_23 = 23,
    GUARD_PRESET_24 = 24,
    GUARD_PRESET_25 = 25,
    GUARD_PRESET_26 = 26,
    GUARD_PRESET_27 = 27,
    GUARD_PRESET_28 = 28,
    GUARD_PRESET_29 = 29,
    GUARD_PRESET_30 = 30,
    GUARD_PRESET_31 = 31,
    GUARD_PRESET_32 = 32,
    GUARD_PRESET_33 = 33,
    GUARD_PRESET_34 = 34,
    GUARD_PRESET_35 = 35,
    GUARD_PRESET_36 = 36,
    GUARD_PRESET_37 = 37,
    GUARD_PRESET_38 = 38,
    GUARD_PRESET_39 = 39,
    GUARD_PRESET_40 = 40,
    GUARD_PRESET_41 = 41,
    GUARD_PRESET_42 = 42,
    GUARD_PRESET_43 = 43,
    GUARD_PRESET_44 = 44,
    GUARD_PRESET_45 = 45,
    GUARD_PRESET_46 = 46,
    GUARD_PRESET_47 = 47,
    GUARD_PRESET_48 = 48,
    GUARD_PRESET_49 = 49,
    GUARD_PRESET_50 = 50
} GuardSpawnPreset;

/* Player rig sub-mode identifiers checked in GuardAI_CheckAndBroadcastAlert (0..56). */
typedef enum PlayerWeaponRigId {
    RIG_ID_00 = 0,
    RIG_ID_30 = 30,
    RIG_ID_31 = 31,
    RIG_ID_33 = 33,
    RIG_ID_34 = 34,
    RIG_ID_35 = 35,
    RIG_ID_36 = 36,
    RIG_ID_37 = 37,
    RIG_ID_44 = 44,
    RIG_ID_45 = 45,
    RIG_ID_46 = 46,
    RIG_ID_47 = 47,
    RIG_ID_48 = 48,
    RIG_ID_55 = 55,
    RIG_ID_56 = 56
} PlayerWeaponRigId;

typedef struct SplineControlPoint {
    Vec3f pos;
    Vec3f rot;
} SplineControlPoint;

typedef struct SplineData {
    SplineControlPoint *points;
    f32 progress;
    f32 speed;
    s16 point_count;
    u16 segment_index;
} SplineData;

typedef struct SecurityCamState {
    u8 cam_flags;
    u8 room_flag;
    u16 pad_02;
    SplineControlPoint *points;
    f32 progress;
    f32 speed;
    s16 point_count;
    s16 segment_index;
} SecurityCamState;

typedef struct CameraState {
    u8 pad_00[0x10];
    Vec3f view_pos;
    u8 pad_1C[0xE4];
    s32 mode_flags;
} CameraState;

typedef struct RoomPortalNode {
    struct RoomPortalNode *next;
    struct MissionActor *door_actor;
    struct MissionRoomNode *target_room;
    Vec3f portal_normal;
    u32 pad_18;
    struct MissionActor *gate_actor;
    u8 pad_20[0x06];
    u16 portal_flags;
} RoomPortalNode;

typedef struct RoomMeta {
    u8 pad_00[0x58];
    RoomPortalNode *portals_head;
    f32 floor_kill_y;
    u16 visit_stamp;
    u16 pad_62;
} RoomMeta;

typedef struct MissionRoomNode {
    struct MissionActor *actors_head;
    u8 pad_04[0x10];
    struct MissionActor *props_head;
    u8 pad_18[0x08];
    RoomMeta *room_meta;
    u8 pad_24[0x18];
    struct ActorRenderBounds *bounds;
    u8 pad_40[0x18];
    RoomPortalNode *portals_head;
    u32 pad_5C;
    u32 alert_mask;
} MissionRoomNode;

typedef struct ActorCollisionProfile {
    u8 pad_00[0x1C];
    f32 min_y;
    u8 pad_20[0x20];
    f32 max_y;
    u8 pad_44[0x34];
    Vec3f muzzle_offset;
    u8 pad_84[0x24];
    Vec3f light_offset;
} ActorCollisionProfile;

typedef struct GroundPlaneState {
    u8 pad_00[0x30];
    f32 normal[4];
} GroundPlaneState;

typedef struct ActorModelInstance {
    u8 pad_00[0x78];
    Vec3f muzzle_offset;
    u8 pad_84[0x24];
    Vec3f eye_pos;
} ActorModelInstance;

typedef struct ActorRenderBounds {
    u8 pad_00[0x18];
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 min_z;
    f32 max_z;
    u32 room_id_packed;
    u8 pad_34[0x13];
    u8 anim_bank_id;
} ActorRenderBounds;

typedef struct DoorActorState {
    u8 pad_00[0x34];
    u16 lock_mask;
    u8 pad_36[0x14];
    u8 door_type;
} DoorActorState;

typedef struct MissionActorRig {
    ActorCollisionProfile *profile;
    ActorModelInstance *model_inst;
    f32 ground_y;
    u16 flags;
    s8 weapon_slot;
    u8 pad_0F;
    u8 pad_10;
    u8 anim_bank_id;
    u16 pad_12;
    u32 render_flags;
    u8 pad_18[0x18];
    f32 torso_pitch;
    f32 torso_yaw;
    f32 torso_roll;
    u8 pad_3C[0x38];
    s32 model_entry;
    u8 pad_78[0x14];
    s16 yaw;
    u8 pad_8E[0x06];
    s16 aim_pitch;
    u8 pad_96[0x0C];
    s16 current_clip_id;
    u8 pad_A4[0x0D];
    u8 anim_state;
    u8 pad_B2;
    u8 posture;
} MissionActorRig;

typedef struct GuardAiState {
    Vec3f home_pos;
    f32 home_yaw;
    f32 state_timer;
    s32 patrol_index;
    Vec3f dest_pos;
    Vec3f waypoint_pos;
    struct MissionActor *linked_door;
    f32 step_dist;
    f32 target_dist;
    f32 move_timer;
    struct MissionActor *target;
    SplineControlPoint *patrol_points;
    f32 next_fire_time;
    s32 voice_handle;
    Vec3f alert_pos;
    u32 pad_5C;
    f32 reaction_timer;
    s32 hit_weapon_id;
    u32 special_flags;
    GroundPlaneState *ground_data;
    struct MissionActor *buddy_actor;
    s16 accuracy_pct;
    u16 speed_pct;
    s16 hearing_pct;
    s16 burst_remaining;
    s16 burst_delay;
    u8 hit_count;
    u8 anim_substate;
    u8 dodge_flag;
    u8 stance_type;
    u8 behavior_mode;
    u8 alert_counter;
    u8 patrol_loop_flag;
    u8 squad_role;
    s8 weapon_override;
    s8 damage_zone_count;
    u32 ai_flags;
    u8 pad_8C[0x40];
    u32 player_state_cc;
    u8 pad_D0[0xB2];
    s8 player_index;
    u8 pad_183[0x09];
    u32 player_weapon_flags;
    u8 pad_190[0x10];
    f32 crouch_height;
    u32 pad_1A4;
    f32 view_bob;
} GuardAiState;

typedef struct MissionActor {
    struct MissionActor *next;
    s32 actor_meta;
    u8 pad_08[0x0C];
    struct MissionActor *room_prop_next;
    u8 pad_18[0x04];
    struct MissionActor *attached_actor;
    MissionRoomNode *room;
    Vec3f pos;
    Vec3f prev_pos;
    f32 move_speed;
    f32 yaw;
    f32 pitch;
    f32 roll;
    f32 scale_z;
    f32 health;
    f32 max_health;
    u32 state_flags;
    u32 spawn_flags;
    u32 runtime_flags;
    void *patrol_path;
    MissionActorRig *rig;
    GuardAiState *ai;
    s32 hit_zone_flags;
    f32 alert_timer;
    u16 kind;
    s16 main_state;
    s16 alert_type;
    u8 is_active;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 sub_flags;
} MissionActor;

typedef struct PlayerActor {
    u8 pad_00[0x24];
    Vec3f pos;
    Vec3f prev_pos;
    ActorRenderBounds *bounds;
    u8 pad_40[0x1C];
    u32 player_flags;
    u8 pad_60[0x08];
    MissionActorRig *rig;
    GuardAiState *ai;
} PlayerActor;

typedef struct WeaponConfig {
    u8 pad_00[0x14];
    u8 pellets_per_shot;
    u8 pad_15[0x13];
    u16 burst_count_max;
    u8 pad_2A[0x06];
    s32 fire_interval;
    u8 pad_34[0x0C];
    s16 muzzle_scale;
    u8 pad_42[0x08];
    s16 muzzle_model;
    u8 pad_4C[0x0C];
    u16 fire_sfx_id;
    u16 pad_5A;
    u16 draw_sfx_id;
    u16 alert_radius;
    u8 pad_60[0x08];
    u16 sound_id;
    u8 pad_6A[0x04];
    u8 behavior_class;
    u8 pad_6F[0x79];
} WeaponConfig;

typedef struct DodgeAnimEntry {
    u8 threshold;
    u8 anim_substate;
    u16 clip_id;
} DodgeAnimEntry;

typedef struct ObjectiveStatusEntry {
    s32 status_ptr;
    s16 target_room_id;
    s16 flags;
} ObjectiveStatusEntry;

STATIC_ASSERT(sizeof(SplineControlPoint) == 0x18, "SplineControlPoint size");
STATIC_ASSERT(sizeof(WeaponConfig) == 0xE8, "WeaponConfig size");
STATIC_ASSERT(offsetof(WeaponConfig, alert_radius) == 0x5E, "WeaponConfig::alert_radius");
STATIC_ASSERT(offsetof(WeaponConfig, sound_id) == 0x68, "WeaponConfig::sound_id");
STATIC_ASSERT(offsetof(WeaponConfig, behavior_class) == 0x6E, "WeaponConfig::behavior_class");
STATIC_ASSERT(sizeof(DodgeAnimEntry) == 0x04, "DodgeAnimEntry size");
STATIC_ASSERT(sizeof(ObjectiveStatusEntry) == 0x08, "ObjectiveStatusEntry size");

typedef s32 (*WeaponRegistryStatQueryFn)(s32 weapon_slot);

static inline s32 Mission_QueryWeaponPrimaryDamage(s32 weapon_slot) {
    WeaponRegistryStatQueryFn query_fn = (WeaponRegistryStatQueryFn)(uintptr_t)WeaponRegistry_GetPrimaryDamage;
    return query_fn(weapon_slot);
}

static inline s32 Mission_QueryWeaponRangeOrSpeed(s32 weapon_slot) {
    WeaponRegistryStatQueryFn query_fn = (WeaponRegistryStatQueryFn)(uintptr_t)WeaponRegistry_GetRangeOrSpeed;
    return query_fn(weapon_slot);
}

static inline s32 Mission_QueryWeaponSecondaryStat(s32 weapon_slot) {
    WeaponRegistryStatQueryFn query_fn = (WeaponRegistryStatQueryFn)(uintptr_t)WeaponRegistry_GetSecondaryStat;
    return query_fn(weapon_slot);
}

static inline CameraState *Mission_GetCameraSlot(s32 index) {
    CameraState *const *slots = (CameraState *const *)(uintptr_t)&gAi_CameraArray;
    return slots[index];
}

static inline CameraState *Mission_GetCutsceneCamera(void) {
    return (CameraState *)(uintptr_t)gAi_MainHudCam;
}

static inline void Mission_SetCutsceneCamera(CameraState *cam) {
    gAi_MainHudCam = (u32)(uintptr_t)cam;
}

static inline MissionRoomNode *Mission_GetStageRoomHead(void) {
    return (MissionRoomNode *)(uintptr_t)(u32)gAi_WorldRootPtr;
}

static inline MissionRoomNode *Mission_GetDefaultSpawnRoom(void) {
    MissionRoomNode *const *rooms = (MissionRoomNode *const *)(uintptr_t)(u32)gAi_WorldRootPtr;
    return rooms[0];
}

static inline MissionActor *Mission_GetPlayerActor(void) {
    return (MissionActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline PlayerActor *Mission_GetActivePlayerView(void) {
    return (PlayerActor *)(uintptr_t)gAi_HitTri;
}

static inline MissionActor *Mission_GetLevelTargetActor(void) {
    return (MissionActor *)(uintptr_t)gAi_RemoteHazardActor;
}

static inline const WeaponConfig *Mission_GetWeaponConfig(s32 weapon_slot) {
    const WeaponConfig *table = (const WeaponConfig *)(uintptr_t)&gAi_WeaponDef;
    return &table[weapon_slot];
}

static inline const f32 *Mission_GetDifficultySightRanges(void) {
    return (const f32 *)(uintptr_t)&gMission_DifficultySightRanges;
}

static inline const Vec3f *Mission_GetZeroVec3f(void) {
    return (const Vec3f *)(uintptr_t)&gMission_ZeroVec3f;
}

static inline const u16 *Mission_GetAnimClipTable(const u32 *sym) {
    return (const u16 *)(uintptr_t)sym;
}

static inline DodgeAnimEntry *Mission_GetDodgeAnimTable(const u32 *sym) {
    return (DodgeAnimEntry *)(uintptr_t)sym;
}

static inline const ObjectiveStatusEntry *Mission_GetObjectiveTable(void) {
    return (const ObjectiveStatusEntry *)(uintptr_t)&gMission_ObjectiveTable;
}

static inline u8 Mission_GetStageAlertFlag(s32 index) {
    const u8 *flags = (const u8 *)(uintptr_t)&gAi_MissionFlagTable;
    return flags[index];
}

static inline void Mission_SetStageAlertFlag(s32 index, u8 value) {
    u8 *flags = (u8 *)(uintptr_t)&gAi_MissionFlagTable;
    flags[index] = value;
}

static inline const u16 *Mission_GetDamageZoneMultipliers(void) {
    return (const u16 *)(uintptr_t)&gMission_DamageZoneMultipliers;
}

static inline const u16 *Mission_GetGuardSpotClips(void) {
    return (const u16 *)(uintptr_t)&gMission_GuardSpotClips;
}

typedef s32 (*MissionAnimForceClipFn)(void *actor, s32 clip_id);
typedef void (*MissionSfxFlagFn)(void *pos_or_actor, s32 unused_arg, s32 has_health);
typedef s32 (*MissionSfxAtPosFn)(s32 sfx_id, void *world_pos);
typedef void *(*MissionFindNearestInRoomFn)(void *room, s32 type_mask, void *origin, f32 max_dist);
typedef void (*MissionNotifyRadiusRoomFn)(void *room, s32 event_type, s32 flags, void *origin, f32 radius, s32 sender);

static inline void Mission_ForceActorClip(MissionActor *actor, s32 clip_id) {
    MissionAnimForceClipFn fn = (MissionAnimForceClipFn)(uintptr_t)TwineSessionRecord_ResetAndUpdate;
    fn(actor, clip_id);
}

static inline void Mission_PlayWeaponReloadSfx(Vec3f *pos, s32 reload_type, s32 has_health) {
    MissionSfxFlagFn fn = (MissionSfxFlagFn)(uintptr_t)Sfx_PlayWeaponReload;
    fn(pos, reload_type, has_health);
}

static inline void Mission_PlayWeaponDryFireSfx(Vec3f *pos, s32 dry_type, s32 has_health) {
    MissionSfxFlagFn fn = (MissionSfxFlagFn)(uintptr_t)Sfx_PlayWeaponDryFire;
    fn(pos, dry_type, has_health);
}

static inline void Mission_PlayPlayerHurtSfx(MissionActor *actor, s32 dmg_type, s32 has_health) {
    MissionSfxFlagFn fn = (MissionSfxFlagFn)(uintptr_t)Sfx_PlayPlayerHurtLine;
    fn(actor, dmg_type, has_health);
}

static inline s32 Mission_PlaySfxAtPos(s32 sfx_id, Vec3f *pos) {
    MissionSfxAtPosFn fn = (MissionSfxAtPosFn)(uintptr_t)Sfx_PlayAtPosById;
    return fn(sfx_id, pos);
}

static inline MissionActor *Mission_FindNearestActorInRoom(MissionRoomNode *room, s32 type_mask, Vec3f *origin, f32 max_dist) {
    MissionFindNearestInRoomFn fn = (MissionFindNearestInRoomFn)(uintptr_t)Actor_FindNearestInRadius;
    return (MissionActor *)fn(room, type_mask, origin, max_dist);
}

static inline void Mission_NotifyRoomRadius(MissionRoomNode *room, s32 event_type, s32 flags, Vec3f *origin, f32 radius, s32 sender) {
    MissionNotifyRadiusRoomFn fn = (MissionNotifyRadiusRoomFn)(uintptr_t)Actor_NotifyRadius;
    fn(room, event_type, flags, origin, radius, sender);
}

static inline ActorRenderBounds *Mission_GetPropBounds(MissionActor *prop) {
    union {
        f32 as_f32;
        u32 as_u32;
    } conv;
    conv.as_f32 = prop->move_speed;
    return (ActorRenderBounds *)(uintptr_t)conv.as_u32;
}

static inline u8 *Mission_GetTextBytes(s32 string_id) {
    return (u8 *)Text_GetStringPtr(string_id, NULL);
}

static inline void Mission_SetAiPatrolIndexFromFloat(GuardAiState *ai, f32 val) {
    union {
        f32 as_f32;
        s32 as_s32;
    } conv;
    conv.as_f32 = val;
    ai->patrol_index = conv.as_s32;
}

static inline void Mission_ShowGuardObjectiveStatus(MissionActor *guard, s32 objective_idx) {
    const ObjectiveStatusEntry *tbl = Mission_GetObjectiveTable();
    void *status_ptr = (void *)(uintptr_t)(u32)tbl[objective_idx].status_ptr;
    Hud_ShowObjectiveStatus(guard, status_ptr, (s8)tbl[objective_idx].target_room_id);
}

static inline s32 Mission_TraceShotInRoom(MissionRoomNode *room, MissionActor *guard, s32 *hit_entity, s32 *hit_room, s32 flags) {
    return GuardAI_TraceShotToTarget((s32)(uintptr_t)room, guard, hit_entity, hit_room, flags);
}

static inline s32 Mission_CheckRoomLineBlocked(MissionRoomNode *room, MissionActor *guard, s32 *hit_entity, s32 *hit_room, s32 flags) {
    return GuardAI_CheckLineBlocked((s32)(uintptr_t)room, guard, hit_entity, hit_room, flags);
}

static inline void Mission_FireInRoom(MissionRoomNode *room, MissionActor *guard) {
    GuardAI_FireWeaponAtTarget((s32)(uintptr_t)room, guard);
}

static inline void Mission_SetCurrentUpdatingActor(MissionActor *guard) {
    gAi_GrappleTargetActor = (s32)(uintptr_t)guard;
}

typedef s32 (*MissionResetFrameTimerFn)(void);
typedef s32 (*MissionGetStageMusicTrackFn)(s32 stage_id);
typedef s32 (*MissionAdvanceActorPoseFn)(void *actor);
typedef void (*MissionCameraInitFn)(CameraState *cam);
typedef void (*MissionPlaybackCbFn)(void *actor);
typedef void (*MissionPlayGuardPosSfxFn)(Vec3f *pos);
typedef void (*MissionPlayGuardActorSfxFn)(MissionActor *guard);

static inline s32 Mission_ResetFrameTimer(void) {
    MissionResetFrameTimerFn fn = (MissionResetFrameTimerFn)(uintptr_t)Game_ResetFrameTimer;
    return fn();
}

static inline s32 Mission_GetStageMusicTrack(s32 stage_id) {
    MissionGetStageMusicTrackFn fn = (MissionGetStageMusicTrackFn)(uintptr_t)Audio_GetStageMusicTrack;
    return fn(stage_id);
}

static inline s32 Mission_AdvanceActorPose(MissionActor *actor) {
    MissionAdvanceActorPoseFn fn = (MissionAdvanceActorPoseFn)(uintptr_t)Anim_AdvanceActorPose;
    return fn(actor);
}

static inline void Mission_InitCutsceneCamera(CameraState *cam) {
    MissionCameraInitFn fn = (MissionCameraInitFn)(uintptr_t)Camera_InitStruct;
    fn(cam);
}

static inline MissionActor *Mission_AllocActorHead(s32 extra_size, f32 *pos, void *rot) {
    return (MissionActor *)Actor_AllocAndInsertHead(extra_size, (s32)(uintptr_t)pos, (s32)(uintptr_t)rot);
}

static inline MissionActor *Mission_AllocActorTail(s32 extra_size, void *pos, void *rot) {
    return (MissionActor *)Actor_AllocAndInsertTail(extra_size, (s32)(uintptr_t)pos, (s32)(uintptr_t)rot);
}

static inline void Mission_SetActorPlaybackCallback(MissionActor *guard, MissionPlaybackCbFn cb) {
    Anim_SetActorPlaybackFlags(guard, (s32)(uintptr_t)cb);
}

static inline void Mission_GetRandomSpawnPos(void *patrol_path, s32 room_count, f32 *pos, void *rot) {
    Pickup_GetRandomSpawnPos((s32)(uintptr_t)patrol_path, room_count, pos, rot);
}

static inline void Mission_PlayGuardHurtHeavySfx(Vec3f *pos) {
    MissionPlayGuardPosSfxFn fn = (MissionPlayGuardPosSfxFn)(uintptr_t)Sfx_PlayGuardHurtHeavy;
    fn(pos);
}

static inline void Mission_PlayGuardHurtLightSfx(Vec3f *pos) {
    MissionPlayGuardPosSfxFn fn = (MissionPlayGuardPosSfxFn)(uintptr_t)Sfx_PlayGuardHurtLight;
    fn(pos);
}

static inline void Mission_PlayGuardDeathSfx(Vec3f *pos) {
    MissionPlayGuardPosSfxFn fn = (MissionPlayGuardPosSfxFn)(uintptr_t)Sfx_PlayGuardDeath;
    fn(pos);
}

static inline void Mission_PlayGuardGunshotSfx(Vec3f *pos) {
    MissionPlayGuardPosSfxFn fn = (MissionPlayGuardPosSfxFn)(uintptr_t)Sfx_PlayGuardGunshot;
    fn(pos);
}

static inline void Mission_PlayGuardInvestigateSfx(MissionActor *guard) {
    MissionPlayGuardActorSfxFn fn = (MissionPlayGuardActorSfxFn)(uintptr_t)Sfx_PlayGuardInvestigateLine;
    fn(guard);
}

static inline WeaponConfig *Mission_GetWeaponConfigMutable(s32 weapon_slot) {
    WeaponConfig *table = (WeaponConfig *)(uintptr_t)&gAi_WeaponDef;
    return &table[weapon_slot];
}

static inline void Mission_BroadcastFlagToNearbyRooms(Vec3f *pos, MissionRoomNode *room, s32 actor_type, s32 flag_bit) {
    Actor_BroadcastFlagToNearbyRooms(pos, (void **)(uintptr_t)room, actor_type, flag_bit);
}

static inline void Mission_BuildActorMatrices(void *actor, TwineMatrix4f *rot_mtx, TwineMatrix4f *inv_mtx) {
    Matrix_BuildRotationAndInverse(actor, (s32)(uintptr_t)rot_mtx, (s32)(uintptr_t)inv_mtx);
}

static inline s32 Mission_SweepRoomWithTriTest(MissionRoomNode *room, f32 *start_pos, f32 *end_pos, void *out_hit, f32 radius, void *out_normal, u8 check_props, s32 flags) {
    return Collision_SweepRoomGeometry((void *)(uintptr_t)Collision_IntersectSegmentTriangleNoCull, room, start_pos, end_pos, out_hit, radius, out_normal, check_props, flags);
}

static inline s32 Mission_CollectLightsWithActor(Vec3f *from_pos, Vec3f *to_pos, MissionRoomNode *room, Vec3f *out_pos, s32 arg4, s32 arg5, s32 mask, s32 room_id, MissionActor *actor) {
    return Light_CollectAffectingLights(from_pos, to_pos, room, out_pos, (s32 *)(uintptr_t)arg4, arg5, mask, room_id, (s32)(uintptr_t)actor);
}

static inline void Mission_DropActorWeaponAt(MissionActor *guard, Vec3f *pos, u16 weapon_id) {
    Weapon_SpawnDroppedFromActor(guard, (s32)(uintptr_t)pos, weapon_id);
}

static inline void *Mission_RoomHandleFromS32(s32 room_val) {
    return (void *)(uintptr_t)room_val;
}

static inline s32 Mission_S32FromPtr(void *ptr) {
    return (s32)(uintptr_t)ptr;
}

static inline Vec3f *Mission_UnconstVec3f(const Vec3f *v) {
    return (Vec3f *)(uintptr_t)v;
}

static inline u8 Mission_GetPlayerCheckpointId(u32 idx) {
    const u8 *ids = (const u8 *)(uintptr_t)&gMission_PlayerCheckpointId;
    return ids[idx];
}

static inline Vec3f *Mission_GetPlayerCheckpointPos(u32 idx) {
    Vec3f *positions = (Vec3f *)(uintptr_t)&gMission_PlayerCheckpointPos;
    return &positions[idx];
}

static inline Vec3f *Mission_GetPlayerCheckpointDir(u32 idx) {
    Vec3f *dirs = (Vec3f *)(uintptr_t)&gMission_PlayerCheckpointDir;
    return &dirs[idx];
}

static inline const f64 *Mission_GetU32ToF64Bias(void) {
    return (const f64 *)(uintptr_t)&gMission_U32ToF64Bias;
}

static inline u8 Mission_GetCamStageId(void) {
    const u8 *ptr = (const u8 *)(uintptr_t)(u32)gStageMenu_HiResModeWords;
    return *ptr;
}

static inline SecurityCamState *Mission_GetCamState(MissionActor *cam_actor) {
    return (SecurityCamState *)(uintptr_t)cam_actor->ai;
}

static inline SplineData *Mission_GetCamSpline(SecurityCamState *cam) {
    return (SplineData *)(uintptr_t)&cam->points;
}

static inline DoorActorState *Mission_GetDoorState(MissionActor *door_actor) {
    return (DoorActorState *)(uintptr_t)door_actor->ai;
}

static inline MissionActor *Mission_ActorFromFloatPtr(f32 *ptr) {
    return (MissionActor *)(uintptr_t)ptr;
}

static inline Vec3f *Mission_GetRigProfilePoint(MissionActorRig *rig, s32 index) {
    Vec3f *pts = (Vec3f *)(uintptr_t)rig->profile;
    return &pts[index];
}

#endif

/* Shared internal helpers/state across split subsystem modules. */
f32 GuardAI_TurnTowardYawStep(MissionActor *guard, s32 target_yaw, f32 turn_rate);
s32 GuardAI_PlayIdleGestureImpl(MissionActor *guard);
s32 GuardAI_CheckActiveOrCull(MissionActor *guard, s32 *advance_flag_out);
s32 GuardAI_IsBehaviorModeDamageImmune(u8 mode);
s32 GuardAI_ProcessPreStateDamageAndAlerts(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);
s32 GuardAI_StepInitSpawn(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);
s32 GuardAI_StepWatchOrPatrol(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);
s32 GuardAI_StepPeekFire(MissionActor *guard, s32 *advance_flag_out);
s32 GuardAI_StepPressAlarm(MissionActor *guard, s32 *advance_flag_out);
s32 GuardAI_StepGuardHostage(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);
s32 GuardAI_StepCoverSelect(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);
s32 GuardAI_StepCombatAimHold(MissionActor *guard, s32 *advance_flag_out);
s32 GuardAI_StepTurretOrReaction(MissionActor *guard, s32 *advance_flag_out);
s32 GuardAI_StepMainState(MissionActor *guard, MissionRoomNode *room, s32 *advance_flag_out);

