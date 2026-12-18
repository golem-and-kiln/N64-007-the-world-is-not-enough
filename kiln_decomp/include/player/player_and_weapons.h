#ifndef PLAYER_AND_WEAPONS_H
#define PLAYER_AND_WEAPONS_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

/* Forward declarations */
typedef struct PropActor PropActor;
typedef struct PlayerRoom PlayerRoom;
typedef struct PlayerHudElem PlayerHudElem;
typedef struct PlayerState PlayerState;
typedef struct PlayerWeaponConfig PlayerWeaponConfig;

/* Typedef'd function pointers */
typedef void (*GadgetEquipCallbackFn)(void *player);
typedef s32 (*SfxPlayUiSoundFn)(s32 sfx_id);
typedef s32 (*InventoryAddWeaponFn)(s32 player_state, s32 weapon_id, s32 ammo_flags, s32 extra_flag);

/* Common actor/entity type identifiers stored in PropActor::actor_type (+0x78) */
typedef enum PlayerActorTypeId {
    PLAYER_ACTOR_TYPE_GUARD = 0x01,
    PLAYER_ACTOR_TYPE_PLAYER = 0x02,
    PLAYER_ACTOR_TYPE_ALLY = 0x03,
    PLAYER_ACTOR_TYPE_FALLING_DEBRIS = 0x08,
    PLAYER_ACTOR_TYPE_RISING_SMOKE = 0x09,
    PLAYER_ACTOR_TYPE_VFX_EMITTER = 0x0A,
    PLAYER_ACTOR_TYPE_MOVING_PROP = 0x0C,
    PLAYER_ACTOR_TYPE_DESTRUCTIBLE_ALT = 0x10,
    PLAYER_ACTOR_TYPE_SWITCH_DEFAULT = 0x11,
    PLAYER_ACTOR_TYPE_SWITCH_CONSOLE = 0x12,
    PLAYER_ACTOR_TYPE_SHOCKWAVE_RING = 0x14,
    PLAYER_ACTOR_TYPE_BILLBOARD_TRACER_A = 0x17,
    PLAYER_ACTOR_TYPE_BILLBOARD_SMOKE = 0x19,
    PLAYER_ACTOR_TYPE_BILLBOARD_FIRE = 0x1A,
    PLAYER_ACTOR_TYPE_BILLBOARD_SPLASH = 0x1B,
    PLAYER_ACTOR_TYPE_BILLBOARD_STEAM = 0x1C,
    PLAYER_ACTOR_TYPE_BILLBOARD_BLAST = 0x1D,
    PLAYER_ACTOR_TYPE_SPARK_PARTICLE = 0x21,
    PLAYER_ACTOR_TYPE_BILLBOARD_GLOW = 0x22,
    PLAYER_ACTOR_TYPE_PICKUP = 0x24,
    PLAYER_ACTOR_TYPE_MINE_FALLING = 0x28,
    PLAYER_ACTOR_TYPE_BILLBOARD_RING = 0x2C,
    PLAYER_ACTOR_TYPE_VIEWMODEL = 0x30,
    PLAYER_ACTOR_TYPE_EXPLOSION_FLASH = 0x32,
    PLAYER_ACTOR_TYPE_TRIGGER_ZONE = 0x3C,
    PLAYER_ACTOR_TYPE_MOUNT_TURRET = 0x3D,
    PLAYER_ACTOR_TYPE_LOOP_PROP = 0x3F,
    PLAYER_ACTOR_TYPE_BARREL_BOMB = 0x40,
    PLAYER_ACTOR_TYPE_TIMED_EMITTER_A = 0x47,
    PLAYER_ACTOR_TYPE_TIMED_EMITTER_B = 0x48,
    PLAYER_ACTOR_TYPE_TIMED_EMITTER_C = 0x49,
    PLAYER_ACTOR_TYPE_DUST_SPAWNER = 0x4A,
    PLAYER_ACTOR_TYPE_STEAM_VENT = 0x4B,
    PLAYER_ACTOR_TYPE_DEAD_GUARD = 0x4C,
    PLAYER_ACTOR_TYPE_MP_PLAYER = 0x4D,
    PLAYER_ACTOR_TYPE_TARGET_PROP = 0x50,
    PLAYER_ACTOR_TYPE_BARREL_CHAIN = 0x51,
    PLAYER_ACTOR_TYPE_DOOR_PANEL = 0x52,
    PLAYER_ACTOR_TYPE_WATER_SPLASH = 0x53,
    PLAYER_ACTOR_TYPE_BILLBOARD_SPARK = 0x54,
    PLAYER_ACTOR_TYPE_MINE_PLANTED = 0x55,
    PLAYER_ACTOR_TYPE_TARGET_SWITCH = 0x58,
    PLAYER_ACTOR_TYPE_CAMERA_TARGET = 0x5A,
    PLAYER_ACTOR_TYPE_BREAKABLE_GLASS = 0x5B,
    PLAYER_ACTOR_TYPE_GLASS_SHARD = 0x5C,
    PLAYER_ACTOR_TYPE_DESTRUCTIBLE_PROP = 0x5E,
    PLAYER_ACTOR_TYPE_SWITCH_ALT_A = 0x5F,
    PLAYER_ACTOR_TYPE_SWITCH_ALT_B = 0x60,
    PLAYER_ACTOR_TYPE_CUTSCENE_PLAYER = 0x61,
    PLAYER_ACTOR_TYPE_DUST_CLOUD = 0x65,
    PLAYER_ACTOR_TYPE_FIRE_PARTICLE = 0x66,
    PLAYER_ACTOR_TYPE_FIRE_HAZARD = 0x6C
} PlayerActorTypeId;

typedef enum AnimPropStateMode {
    ANIM_PROP_STATE_IDLE = 0,
    ANIM_PROP_STATE_FLASH_A = 1,
    ANIM_PROP_STATE_ACTIVE = 2,
    ANIM_PROP_STATE_FLASH_B = 3
} AnimPropStateMode;

typedef enum LoopPropStateMode {
    LOOP_PROP_STATE_WAIT = 0,
    LOOP_PROP_STATE_RUNNING = 1,
    LOOP_PROP_STATE_FINISHED = 3
} LoopPropStateMode;

typedef enum TargetPropStateMode {
    TARGET_PROP_STATE_FIND_NEAREST = 0,
    TARGET_PROP_STATE_FOLLOW = 1
} TargetPropStateMode;

typedef enum PropCategoryId {
    PROP_CATEGORY_SWITCH_DEFAULT = 0x2D,
    PROP_CATEGORY_DESTRUCTIBLE_A = 0x2E,
    PROP_CATEGORY_SWITCH_CONSOLE = 0x2F,
    PROP_CATEGORY_SWITCH_ALT_A = 0x8E,
    PROP_CATEGORY_DESTRUCTIBLE_B = 0x8F,
    PROP_CATEGORY_SWITCH_ALT_B = 0x90
} PropCategoryId;

typedef enum DestructibleStateMode {
    DESTRUCTIBLE_STATE_IDLE = 0,
    DESTRUCTIBLE_STATE_TRIGGERED = 1,
    DESTRUCTIBLE_STATE_COOLDOWN = 2
} DestructibleStateMode;

typedef enum SwitchPropStateMode {
    SWITCH_STATE_WAIT_PRESS = 0,
    SWITCH_STATE_WAIT_RELEASE = 1,
    SWITCH_STATE_ADVANCE_ON = 2,
    SWITCH_STATE_WAIT_RESET = 3,
    SWITCH_STATE_WAIT_RESET_RELEASE = 4,
    SWITCH_STATE_ADVANCE_OFF = 5
} SwitchPropStateMode;

typedef enum PickupCategoryId {
    PICKUP_CAT_WEAPON = 0,
    PICKUP_CAT_GADGET = 1,
    PICKUP_CAT_AMMO = 2
} PickupCategoryId;

typedef enum MultiplayerFlagItemId {
    MP_ITEM_FLAG_BLUE = 23,
    MP_ITEM_FLAG_RED = 24,
    MP_ITEM_FLAG_GOLD = 25
} MultiplayerFlagItemId;

typedef enum PickupAmmoGrantId {
    PICKUP_AMMO_NONE = 0,
    PICKUP_AMMO_9MM_A = 1,
    PICKUP_AMMO_9MM_B = 2,
    PICKUP_AMMO_RIFLE_A = 3,
    PICKUP_AMMO_9MM_C = 4,
    PICKUP_AMMO_SHOTGUN = 5,
    PICKUP_AMMO_MAGNUM = 6,
    PICKUP_AMMO_GRENADE = 7,
    PICKUP_AMMO_SMG = 8,
    PICKUP_AMMO_ROCKET = 9,
    PICKUP_AMMO_DART = 10,
    PICKUP_AMMO_MINE_A = 11,
    PICKUP_AMMO_MINE_B = 12,
    PICKUP_AMMO_MINE_C = 13
} PickupAmmoGrantId;

typedef enum MineDifficultyTier {
    MINE_DIFF_TIER_0 = 0,
    MINE_DIFF_TIER_1 = 1,
    MINE_DIFF_TIER_2 = 2,
    MINE_DIFF_TIER_3 = 3,
    MINE_DIFF_TIER_4 = 4,
    MINE_DIFF_TIER_5 = 5,
    MINE_DIFF_TIER_6 = 6,
    MINE_DIFF_TIER_7 = 7,
    MINE_DIFF_TIER_8 = 8
} MineDifficultyTier;

typedef enum MineStateMode {
    MINE_STATE_ARMING = 0,
    MINE_STATE_ARMED = 3
} MineStateMode;

typedef enum RemoteMineStateMode {
    REMOTE_MINE_STATE_ARMING = 0,
    REMOTE_MINE_STATE_FALLING = 1,
    REMOTE_MINE_STATE_BOUNCE = 2,
    REMOTE_MINE_STATE_SETTLED = 3,
    REMOTE_MINE_STATE_DETONATED = 4
} RemoteMineStateMode;

typedef enum PropDebrisStateMode {
    DEBRIS_STATE_IDLE = 0,
    DEBRIS_STATE_ROTATE = 1,
    DEBRIS_STATE_SPIN_ALT = 2,
    DEBRIS_STATE_SETTLED = 4
} PropDebrisStateMode;

typedef enum VfxPanelStateMode {
    VFX_PANEL_STATE_IDLE = 0,
    VFX_PANEL_STATE_ACTIVE = 1,
    VFX_PANEL_STATE_DONE = 2
} VfxPanelStateMode;

typedef enum VfxGlassStateMode {
    VFX_GLASS_STATE_WAIT = 0,
    VFX_GLASS_STATE_SHATTERING = 1
} VfxGlassStateMode;

typedef enum VfxEmitterStateMode {
    VFX_EMITTER_STATE_INIT = 0,
    VFX_EMITTER_STATE_ACTIVE = 1,
    VFX_EMITTER_STATE_COOLDOWN = 2
} VfxEmitterStateMode;

typedef enum TracerSparkColorIndex {
    TRACER_SPARK_COLOR_CYAN = 0,
    TRACER_SPARK_COLOR_WHITE = 1,
    TRACER_SPARK_COLOR_RED = 2,
    TRACER_SPARK_COLOR_YELLOW = 3,
    TRACER_SPARK_COLOR_GREEN = 4,
    TRACER_SPARK_COLOR_MAGENTA = 5
} TracerSparkColorIndex;

typedef enum VisualDepthLayer {
    VISUAL_LAYER_PRIMARY = 0,
    VISUAL_LAYER_SECONDARY = 1,
    VISUAL_LAYER_TERTIARY = 2,
    VISUAL_LAYER_QUATERNARY = 3
} VisualDepthLayer;

typedef enum PlayerSlotIndex {
    PLAYER_SLOT_0 = 0,
    PLAYER_SLOT_1 = 1,
    PLAYER_SLOT_2 = 2,
    PLAYER_SLOT_3 = 3
} PlayerSlotIndex;

typedef enum PlayerWeaponStateId {
    PLAYER_WPN_STATE_IDLE = 0,
    PLAYER_WPN_STATE_LOCKED_1 = 1,
    PLAYER_WPN_STATE_FREE_2 = 2,
    PLAYER_WPN_STATE_LOCKED_3 = 3,
    PLAYER_WPN_STATE_LOCKED_4 = 4,
    PLAYER_WPN_STATE_LOCKED_5 = 5,
    PLAYER_WPN_STATE_FREE_6 = 6,
    PLAYER_WPN_STATE_LOCKED_7 = 7,
    PLAYER_WPN_STATE_LOCKED_8 = 8,
    PLAYER_WPN_STATE_FREE_9 = 9,
    PLAYER_WPN_STATE_LOCKED_10 = 10
} PlayerWeaponStateId;

typedef enum CrosshairColorId {
    CROSSHAIR_COLOR_RED = 0,
    CROSSHAIR_COLOR_GREEN_TINT = 1,
    CROSSHAIR_COLOR_BLUE_TINT = 2
} CrosshairColorId;

typedef enum PlayerStagePresetId {
    PLAYER_STAGE_DEFAULT = 0,
    PLAYER_STAGE_01 = 1,
    PLAYER_STAGE_11 = 11,
    PLAYER_STAGE_18 = 18,
    PLAYER_STAGE_25 = 25,
    PLAYER_STAGE_28 = 28,
    PLAYER_STAGE_29 = 29,
    PLAYER_STAGE_33 = 33,
    PLAYER_STAGE_38 = 38
} PlayerStagePresetId;

/* Room structs */
typedef struct PlayerRoomBounds {
    u8 pad_00[0x20];
    f32 min_y;
    f32 max_y;
} PlayerRoomBounds;

typedef struct PlayerRoomMesh {
    u8 pad_00[0x5C];
    f32 water_height;
} PlayerRoomMesh;

struct PlayerRoom {
    PropActor *actors_head;
    u8 pad_04[0x1C];
    PlayerRoomMesh *mesh_hdr;
    u8 pad_24[0x18];
    PlayerRoomBounds *bounds;
};

/* Model / prop definition structs */
typedef struct PropModelInfo {
    u8 pad_00[0x1E];
    u8 prop_category;
    u8 pad_1F;
} PropModelInfo;

typedef struct PropModelDef {
    u8 pad_00[0x14];
    f32 radius;
    u8 pad_18[0x08];
    f32 bottom_y;
    PropModelInfo *model_info;
    u8 pad_28[0x08];
    u32 packed_model_id;
    u8 pad_34[0x04];
    s32 has_collision;
    u8 pad_3C[0x09];
    u8 default_frame;
    u8 pad_46;
    u8 surface_material;
} PropModelDef;

typedef struct PropSpawnDesc {
    u16 model_id;
    u8 pad_02;
    u8 hit_count_raw;
    u16 duration_ticks;
    u8 pad_06[0x1E];
    PropModelInfo *model_info;
    s16 *bank_id_ptr;
    u16 param_2C;
    u16 param_2E;
    u16 param_30;
    u16 param_32;
    u16 param_34;
    u16 param_36;
    u16 param_38;
    u16 param_3A;
    u8 pad_3C[0x04];
    u16 param_40;
    u16 pad_42;
} PropSpawnDesc;

typedef struct PlayerSpawnDef {
    u8 pad_00[0x2C];
    u16 weapon_a;
    u16 ammo_a;
    u16 weapon_b;
    u16 ammo_b;
    u8 pad_34;
    u8 start_item_0;
    u8 pad_36;
    u8 start_item_1;
    u8 pad_38;
    u8 start_item_2;
    u8 pad_3A;
    u8 start_item_3;
    u8 pad_3C[0x03];
    u8 start_item_4;
    u16 difficulty_mode;
    u16 pad_42;
} PlayerSpawnDef;

/* Rig / skeleton structs */
typedef struct PlayerBoneData {
    u8 pad_00[0x78];
    Vec3f muzzle_offset;
} PlayerBoneData;

typedef struct PlayerRig {
    PlayerBoneData *bones_a;
    PlayerBoneData *bones_b;
    f32 ground_y;
    u16 rig_flags;
    s8 primary_weapon;
    s8 equipped_weapon;
    s8 secondary_weapon;
    u8 pad_11[0x23];
    s32 yaw_delta;
    u8 pad_38[0x6A];
    s16 clip_or_action_id;
    u8 pad_A4[0x0F];
    s8 bone_count;
} PlayerRig;

/* Common actor header (0x84 bytes) */
struct PropActor {
    PropActor *next;
    PropActor *prev;
    void *decal_list;
    PropActor *prev_global;
    PropActor *next_global;
    void *alt_room;
    PropActor *owner_actor;
    u32 pad_1C;
    PlayerRoom *room;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f vel;
    f32 scale;
    u32 render_flags;
    u32 flags_5C;
    u32 state_flags;
    f32 radius;
    PlayerRig *rig;
    void *extra_state;
    PropModelDef *prop_def;
    f32 health;
    u16 actor_type;
    s16 sub_state;
    s16 weapon_state;
    u8 anim_frame;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_83;
};

/* Sub-state structs attached to PropActor::extra_state (+0x6C) */
typedef struct MovingPropState {
    Vec3f rot_vel;
    u8 trigger_flag;
    u8 required_flag_val;
    u16 pad_0E;
} MovingPropState;

typedef struct AnimPropState {
    u32 packed_model_bank;
    u8 trigger_flag;
    u8 base_variant;
    u16 pad_06;
} AnimPropState;

typedef struct LoopPropState {
    s32 sfx_handle;
    f32 min_range;
    f32 max_range;
    f32 volume;
    f32 pitch;
    u16 sfx_id;
    u8 loop_mode_a;
    u8 loop_mode_b;
    u8 pad_18;
    u8 sfx_volume;
    u8 active_flag;
    u8 pad_1B;
    void *spline_points;
    f32 spline_t;
    f32 spline_step_a;
    s16 point_count;
    s16 current_point;
    f32 spline_speed;
    u8 trigger_flag;
    u8 trigger_actor_type;
    u8 loop_enabled;
    u8 remove_on_end;
} LoopPropState;

typedef struct LoopPropPathEntry {
    Vec3f pos;
    Vec3f rot;
} LoopPropPathEntry;

typedef struct VfxParticleState {
    f32 speed_or_spread;
    Vec3f vel;
    Vec3f rot_vel;
    s16 lifetime;
    u8 alpha_step;
    u8 pad_1F;
} VfxParticleState;

typedef struct VfxEmitterState {
    s32 spawn_table;
    s8 pad_04;
    u8 spawn_count;
    u16 pad_06;
} VfxEmitterState;

typedef struct SwitchPropState {
    u32 pad_00;
    void *waypoint_data;
    f32 move_speed;
    u8 pad_0C[0x20];
    u32 trigger_mask;
    u32 pad_30;
    u16 target_flag;
    u16 sfx_or_cond_flag;
    u16 cond_flag_val;
    u16 toggle_model_flag;
    u16 base_model_id;
    u16 bank_id;
    u16 sfx_id;
    u16 blink_counter;
    u16 hold_timer;
    u8 pad_46[0x05];
    u8 active_flag_4B;
    u32 flags_4C;
} SwitchPropState;

typedef struct PickupState {
    Vec3f spawn_pos;
    Vec3f vel;
    s32 despawn_timer;
    f32 floor_y;
    u32 pad_20;
    u16 stage_flag_id;
    u16 item_category;
    u16 item_id;
    u16 ammo_or_obj;
    u8 pad_2C;
    u8 respawn_flag;
    u8 dropped_flag;
    u8 world_flag;
    u16 pickup_cooldown;
    u16 pad_32;
} PickupState;

typedef struct MineState {
    s32 fuse_timer;
    Vec3f fragment_pos[3];
    u32 pad_28;
    f32 vel_y;
    u32 pad_30;
    f32 ground_y;
    u32 packed_model_bank;
    u16 detonate_mode;
    u16 owner_slot;
} MineState;

typedef struct MineSpawnPosEntry {
    Vec3f pos;
    Vec3f rot;
} MineSpawnPosEntry;

typedef struct VfxBillboardState {
    Vec3f vel;
    s32 lifetime;
    s32 sfx_handle;
    f32 growth_rate;
    s32 spawn_table;
    u32 packed_model_bank;
    u8 pad_20;
    u8 spawn_count;
    u8 trigger_flag;
    s8 delta_r;
    s8 delta_g;
    s8 delta_b;
    s8 delta_a;
    u8 min_rate;
    u8 max_rate;
    u8 sfx_volume;
    u8 active_flag;
    u8 pad_2B;
} VfxBillboardState;

typedef struct VfxWaterSplashState {
    u32 packed_model_bank;
    u8 trigger_flag;
    u8 required_flag_val;
    u8 anim_frame_or_out;
    u8 max_frames;
    u8 emit_droplets;
    u8 pad_09[3];
} VfxWaterSplashState;

typedef struct VfxBreakableGlassState {
    void *spline_points;
    f32 spline_t;
    f32 spline_step;
    s16 point_count;
    s16 current_point;
    s32 sfx_handle;
    f32 min_range;
    f32 max_range;
    f32 volume;
    f32 pitch;
    u16 sfx_id;
    u8 loop_mode_a;
    u8 loop_mode_b;
    u8 pad_28;
    u8 sfx_volume;
    u8 active_flag;
    u8 pad_2B;
    u16 frame_index;
    u8 start_flag;
    u8 done_flag;
} VfxBreakableGlassState;

typedef struct VfxTrailState {
    Vec3f vel;
    s32 timer;
    u8 pad_10[0x08];
    s32 reserved_18;
    u32 packed_model_bank;
    u8 pad_20[0x0C];
    s32 sfx_handle;
    f32 min_range;
    f32 max_range;
    f32 volume;
    f32 pitch;
    u16 sfx_id;
    u8 loop_mode_a;
    u8 loop_mode_b;
    u8 pad_44;
    u8 sfx_volume;
    u8 active_flag;
    u8 pad_47;
} VfxTrailState;

typedef struct ExplosiveBarrelState {
    f32 explosion_radius;
    s16 fuse_timer;
    u16 explosion_sfx_id;
    u8 trigger_flag;
    u8 trigger_value;
    u8 play_sound;
    u8 output_flag;
    u8 apply_impact;
    u8 silent_flag;
    u16 pad_0E;
} ExplosiveBarrelState;

/* Player HUD, Camera, Multiplayer & Inventory structs */
struct PlayerHudElem {
    u8 pad_00[0x10];
    u32 color_rgba;
    u8 pad_14[0x0A];
    u16 flags_1E;
    s16 pos_x;
    s16 pos_y;
    u16 pad_24;
    u16 width_26;
    u8 anim_pad_28;
    u8 height_29;
    u8 anim_pad_2A;
    u8 anim_bits;
};

typedef struct PlayerMountState {
    u8 pad_00[0x10];
    f32 base_yaw;
} PlayerMountState;

typedef struct PlayerCameraState {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x0C];
    Vec3f prev_pos;
    f32 pad_34;
    f32 fov_y;
    u8 pad_3C[0x10];
    f32 zoom_scale;
    u8 pad_50[0x28];
    f32 viewport_w;
    f32 viewport_h;
    u8 pad_80[0x74];
    PlayerRoom *tracked_room;
    u8 pad_F8[0x08];
    u32 cam_flags;
    u8 pad_104[0x0C];
    f32 stick_x;
    f32 stick_y;
    u32 pad_118;
    f32 speed_gate;
    u8 pad_120[0x10];
    s32 state_130;
    u8 pad_134[0x04];
    PropActor *owner_actor;
    u8 pad_13C[0x06];
    s16 cam_mode_142;
} PlayerCameraState;

typedef struct PlayerMpInfo {
    u8 pad_00[0x08];
    void *status_overlay;
    u8 pad_0C[0x04];
    u8 flag_state;
    u8 pad_11;
    u8 team_id;
    u8 pad_13;
} PlayerMpInfo;

typedef struct PlayerWeaponSlot {
    u8 owned_count;
    u8 alt_mode;
    u8 dual_variant;
    s8 clip_ammo;
    f32 zoom_scale;
} PlayerWeaponSlot;

struct PlayerState {
    u32 team_mask;
    s32 last_attacker_id;
    s32 loop_voice_a;
    s32 loop_voice_b;
    u8 pad_10[0x0C];
    f32 aim_stick_x;
    f32 aim_stick_y;
    f32 move_stick_x;
    f32 move_stick_y;
    f32 look_delta_x;
    f32 look_delta_y;
    f32 look_pitch;
    u32 pad_38;
    f32 zoom_fov_scale;
    f32 target_zoom_scale;
    f32 max_zoom_scale;
    u8 pad_48[0x08];
    Vec3f hit_origin;
    u32 pad_5C;
    f32 armor;
    f32 max_armor;
    f32 health_copy;
    u32 stats_6C[4];
    s32 state_7C;
    u8 pad_80[0x08];
    u32 hit_zone_flags;
    f32 bob_scale;
    u32 pad_90;
    f32 move_speed_scale;
    f32 crouch_speed_scale;
    f32 turn_pi;
    u8 pad_A0[0x08];
    PropActor *viewmodel_gun;
    PropActor *viewmodel_arm;
    PropActor *viewmodel_hand;
    PlayerMpInfo *mp_info;
    u32 pad_B8;
    PropActor *mount_or_turret;
    s32 state_C0;
    PropActor *viewmodel_shadow;
    u8 pad_C8[0x04];
    s32 state_CC;
    u8 pad_D0[0x20];
    f32 stand_eye_height;
    u8 pad_F4[0x08];
    f32 crouch_eye_height;
    u8 pad_100[0x04];
    u32 zero_init_104[6];
    s32 recoil_state_a;
    s32 recoil_state_b;
    s32 recoil_state_c;
    Vec3f spawn_pos_copy;
    s16 saved_weapon;
    u8 pad_136[0x40];
    s16 state_176;
    s16 state_178;
    s16 state_17A;
    s16 state_17C;
    u8 stop_bob_flag;
    u8 active_17F;
    u8 state_180;
    u8 pad_181;
    s8 player_index;
    u8 pickup_count;
    u8 team_color_a;
    u8 crosshair_color_idx;
    u8 state_186;
    u8 state_187;
    u8 state_188;
    u8 pad_189[3];
    u8 state_18C;
    u8 state_18D;
    u8 pad_18E;
    u8 state_18F;
    u8 state_190;
    u8 state_191;
    u8 pad_192[2];
    u8 state_194;
    u8 weapon_fire_flag;
    u8 state_196;
    u8 state_197;
    u8 state_198;
    u8 state_199;
    u8 state_19A;
    u8 pad_19B;
    s32 state_19C;
    u8 pad_1A0[0x10];
    s32 state_1B0;
    u8 pad_1B4[0x08];
    u16 ammo_counts[0x20];
    PlayerWeaponSlot weapons[0x3B];
    PlayerHudElem *hud_slots_3D4[4];
    PlayerHudElem *hud_slots_3E4[6];
    PlayerHudElem *hud_3FC;
    PlayerHudElem *hud_400;
    PlayerHudElem *hud_404;
    PlayerHudElem *hud_408;
    PlayerHudElem *hud_40C;
    PlayerHudElem *crosshair_elem;
    PlayerHudElem *hud_414;
    s32 cooldowns[8];
    u8 pad_438[0x40];
    PlayerHudElem *hud_478;
    PlayerHudElem *hud_47C;
    PlayerHudElem *hud_480;
    PlayerHudElem *hud_484;
    PlayerHudElem *hud_488;
    s32 state_48C;
    s32 state_490;
    u8 pad_494[0x80];
    s32 state_514;
    u8 pad_518[0x08];
    s16 radar_or_zoom_520;
    u8 pad_522[0x86];
    u8 state_5A8;
    u8 pad_5A9[3];
};

/* Weapon & gadget data tables */
struct PlayerWeaponConfig {
    u16 flags;
    u16 base_weapon_id;
    s8 dual_offset;
    u8 max_carry_count;
    u8 pad_06[0x0A];
    f32 move_speed_mult;
    u8 pad_14[0x16];
    u8 fire_mode_count;
    u8 pad_2B[0x35];
    u32 behavior_flags;
    u8 pad_64[0x06];
    s16 model_id;
    s16 bank_id;
    u8 pad_6E[0x02];
    f32 zoom_fov;
    u8 pad_74[0x0C];
    u8 ammo_type;
    u8 pad_81;
    u8 clip_size;
    u8 reload_step;
    u8 pad_84[0x18];
    u16 equip_anim_id;
    u8 pad_9E[0x4A];
};

typedef struct GadgetItemDef {
    s16 icon_a;
    s16 icon_b;
    u32 pad_04;
    GadgetEquipCallbackFn on_equip;
    u16 sfx_id;
    s16 slot_idx;
} GadgetItemDef;

typedef struct AmmoLimitEntry {
    s16 pickup_amount;
    s16 max_ammo;
} AmmoLimitEntry;

typedef struct MpColorRecord {
    u8 data[0x18];
} MpColorRecord;

typedef struct PlayerInputConfigEntry {
    u8 invert_look_y;
    u8 invert_y;
    u8 auto_aim;
    u8 aim_mode;
    u8 pad_04;
    u8 status_flag;
    u8 zoom_memory;
    u8 pad_07;
    u8 show_crosshair;
    u8 pad_09[0x05];
    u8 sight_mode;
    u8 pad_0F;
    u8 crosshair_mode;
    u8 pad_11[0x8F];
} PlayerInputConfigEntry;

typedef struct PlayerSlotHudDesc {
    u8 data[0x24];
} PlayerSlotHudDesc;

typedef struct PlayerMpBannerDesc {
    u8 pad_00[0x0C];
    s16 banner_a;
    u8 pad_0E[0x06];
    s16 banner_b;
    u8 pad_16[0x0A];
} PlayerMpBannerDesc;

typedef struct PlayerGuardHitInfo {
    u8 pad_00[0x50];
    Vec3f hit_origin;
    u32 pad_5C;
    f32 armor;
    f32 health;
    u32 flags_68;
    u8 pad_6C[0x16];
    u8 behavior_mode;
    u8 pad_83[0x05];
    u32 hit_zone_flags;
} PlayerGuardHitInfo;

/* Size & offset assertions */
STATIC_ASSERT(sizeof(MovingPropState) == 0x10, "MovingPropState size");
STATIC_ASSERT(sizeof(AnimPropState) == 0x08, "AnimPropState size");
STATIC_ASSERT(sizeof(VfxParticleState) == 0x20, "VfxParticleState size");
STATIC_ASSERT(sizeof(PickupState) == 0x34, "PickupState size");
STATIC_ASSERT(sizeof(MineState) == 0x40, "MineState size");
STATIC_ASSERT(sizeof(VfxWaterSplashState) == 0x0C, "VfxWaterSplashState size");
STATIC_ASSERT(sizeof(ExplosiveBarrelState) == 0x10, "ExplosiveBarrelState size");
STATIC_ASSERT(sizeof(PlayerWeaponSlot) == 0x08, "PlayerWeaponSlot size");
STATIC_ASSERT(sizeof(PlayerWeaponConfig) == 0xE8, "PlayerWeaponConfig size");
STATIC_ASSERT(sizeof(AmmoLimitEntry) == 0x04, "AmmoLimitEntry size");
STATIC_ASSERT(sizeof(PlayerInputConfigEntry) == 0xA0, "PlayerInputConfigEntry size");
#if defined(__mips__) || (UINTPTR_MAX == 0xFFFFFFFFU)
STATIC_ASSERT(sizeof(PropActor) == 0x84, "PropActor size");
STATIC_ASSERT(offsetof(PropActor, room) == 0x20, "PropActor::room");
STATIC_ASSERT(offsetof(PropActor, rig) == 0x68, "PropActor::rig");
STATIC_ASSERT(offsetof(PropActor, extra_state) == 0x6C, "PropActor::extra_state");
STATIC_ASSERT(offsetof(PropActor, actor_type) == 0x78, "PropActor::actor_type");
STATIC_ASSERT(sizeof(LoopPropState) == 0x34, "LoopPropState size");
STATIC_ASSERT(sizeof(SwitchPropState) == 0x50, "SwitchPropState size");
STATIC_ASSERT(sizeof(VfxBillboardState) == 0x2C, "VfxBillboardState size");
STATIC_ASSERT(sizeof(VfxBreakableGlassState) == 0x30, "VfxBreakableGlassState size");
STATIC_ASSERT(sizeof(VfxTrailState) == 0x48, "VfxTrailState size");
STATIC_ASSERT(sizeof(PlayerState) == 0x5AC, "PlayerState size");
STATIC_ASSERT(offsetof(PlayerState, ammo_counts) == 0x1BC, "PlayerState::ammo_counts");
STATIC_ASSERT(offsetof(PlayerState, weapons) == 0x1FC, "PlayerState::weapons");
STATIC_ASSERT(offsetof(PlayerState, hud_slots_3D4) == 0x3D4, "PlayerState::hud_slots_3D4");
STATIC_ASSERT(offsetof(PlayerState, hud_slots_3E4) == 0x3E4, "PlayerState::hud_slots_3E4");
STATIC_ASSERT(offsetof(PlayerState, crosshair_elem) == 0x410, "PlayerState::crosshair_elem");
STATIC_ASSERT(offsetof(PlayerState, state_5A8) == 0x5A8, "PlayerState::state_5A8");
STATIC_ASSERT(sizeof(GadgetItemDef) == 0x10, "GadgetItemDef size");
#endif

/* Clean typed inline accessors (avoiding casts in .c) */
static inline u8 *Player_CharToU8Ptr(char *ptr) {
    return (u8 *)(uintptr_t)ptr;
}

static inline s32 Player_PlayUiSfx(s32 sfx_id) {
    SfxPlayUiSoundFn fn = (SfxPlayUiSoundFn)(uintptr_t)Sfx_PlayUiSound;
    return fn(sfx_id);
}

static inline void Player_AddWeaponItem(PlayerState *state, s32 weapon_id, s32 ammo_flags) {
    Inventory_AddWeapon((s32)(uintptr_t)state, weapon_id, ammo_flags);
}

static inline s32 Player_HasInventoryItem(PlayerState *state, s32 item_id) {
    return Inventory_HasItem((s32)(uintptr_t)state, item_id, 1);
}

static inline void Player_SetInventoryFlag(PlayerState *state, s32 item_id, s32 flag_val) {
    Inventory_SetItemFlag((s32)(uintptr_t)state, item_id, flag_val);
}

static inline void Player_CancelReloadForActor(PropActor *actor) {
    Player_CancelReloadAndEquip((s32)(uintptr_t)actor);
}

static inline s32 Player_PlaySfxAtVec3(s32 sfx_id, const Vec3f *pos) {
    return Sfx_PlayAtPosById(sfx_id, (u16 *)(uintptr_t)pos);
}

static inline void Player_PlayExplosionSfxAtVec3(const Vec3f *pos) {
    Sfx_PlayExplosion((u16 *)(uintptr_t)pos);
}

static inline void Player_PlayPickupSfxByTypeAtVec3(const Vec3f *pos, u8 category) {
    Sfx_PlayItemPickupByType((u16 *)(uintptr_t)pos, category);
}

static inline void Player_PlayPickupCollectAtVec3(const Vec3f *pos) {
    Sfx_PlayPickupCollect((u16 *)(uintptr_t)pos);
}

static inline void Player_PlaySurfaceVentAtVec3(const Vec3f *pos) {
    Sfx_PlaySurfaceVent((u16 *)(uintptr_t)pos);
}

static inline void *Player_GetBootRoomList(void) {
    const u32 *ptr = (const u32 *)(uintptr_t)(u32)gAi_WorldRootPtr;
    return (void *)(uintptr_t)*ptr;
}

static inline PropActor *Player_GetInteractionTarget(void) {
    return (PropActor *)(uintptr_t)gAi_GrappleTargetActor;
}

static inline PropActor *Player_GetPrimaryActor(void) {
    return (PropActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline PropActor *Player_GetSlotActor(s32 index) {
    PropActor *const *slots = (PropActor *const *)(uintptr_t)&gAi_MainPlayerActor;
    return slots[index];
}

static inline void Player_SetSlotActor(s32 index, PropActor *actor) {
    PropActor **slots = (PropActor **)(uintptr_t)&gAi_MainPlayerActor;
    slots[index] = actor;
}

static inline void Player_SetSlotState(s32 index, PlayerState *state) {
    PlayerState **slots = (PlayerState **)(uintptr_t)&gStageMenu_ActivePlayerActors;
    slots[index] = state;
}

static inline PlayerCameraState *Player_GetCameraSlot(s32 index) {
    PlayerCameraState *const *slots = (PlayerCameraState *const *)(uintptr_t)&gAi_CameraArray;
    return slots[index];
}

static inline PropActor *Player_GetActiveGuardTarget(void) {
    return (PropActor *)(uintptr_t)gPlayer_ActiveGuardTarget;
}

static inline PropActor *Player_GetActiveViewActor(void) {
    return (PropActor *)(uintptr_t)gAi_HitTri;
}

static inline PropActor *Player_GetGlobalActorListHead(void) {
    return (PropActor *)(uintptr_t)Actor_GetListHead();
}

static inline u8 Player_GetStageFlag(u32 flag_idx) {
    const u8 *flags = (const u8 *)(uintptr_t)&gAi_MissionFlagTable;
    return flags[flag_idx];
}

static inline void Player_SetStageFlag(u32 flag_idx, u8 value) {
    u8 *flags = (u8 *)(uintptr_t)&gAi_MissionFlagTable;
    flags[flag_idx] = value;
}

static inline const PlayerWeaponConfig *Player_GetWeaponConfig(s32 weapon_id) {
    const PlayerWeaponConfig *tbl = (const PlayerWeaponConfig *)(uintptr_t)&gAi_WeaponDef;
    return &tbl[weapon_id];
}

static inline const GadgetItemDef *Player_GetGadgetItemDef(s32 item_id) {
    const GadgetItemDef *tbl = (const GadgetItemDef *)(uintptr_t)&gStageMenu_MpCharacterTable;
    return &tbl[item_id];
}

static inline const AmmoLimitEntry *Player_GetAmmoLimit(s32 ammo_type) {
    const AmmoLimitEntry *tbl = (const AmmoLimitEntry *)(uintptr_t)&gPlayer_AmmoLimit;
    return &tbl[ammo_type];
}

static inline PlayerInputConfigEntry *Player_GetInputConfig(s32 player_idx) {
    PlayerInputConfigEntry *tbl = (PlayerInputConfigEntry *)(uintptr_t)&gStage_PlayerSaveRecords;
    return &tbl[player_idx];
}

static inline void Player_InsertIntoRoomList(PropActor *actor, PlayerRoom *room) {
    ListNode_InsertIntoRoomList(actor, (void **)(uintptr_t)room);
}

static inline void Player_NotifyRoomRadius(PlayerRoom *room, s32 event_type, s32 flags, const Vec3f *origin, f32 radius, s32 sender) {
    Actor_NotifyRadius((void **)(uintptr_t)room, event_type, flags, (void *)(uintptr_t)origin, radius, sender);
}

static inline void *Player_GetCollisionTriTestFn(void) {
    return (void *)(uintptr_t)&Collision_IntersectSegmentTriangle;
}

static inline void SwitchProp_SetHitCount(SwitchPropState *state, u8 hits) {
    state->flags_4C = (state->flags_4C & 0x00FFFFFFU) | ((u32)hits << 24);
}

static inline const s32 *Player_GetLockpickModelTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_LockpickModelTable;
}

static inline const s32 *Player_GetLockpickBankTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_LockpickBankTable;
}

static inline const s32 *Player_GetScannerModelTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_ScannerModelTable;
}

static inline const s32 *Player_GetScannerBankTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_ScannerBankTable;
}

static inline const s32 *Player_GetKeycardModelTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_KeycardModelTable;
}

static inline const s32 *Player_GetKeycardBankTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_KeycardBankTable;
}

static inline const s32 *Player_GetDecryptorModelTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_DecryptorModelTable;
}

static inline const s32 *Player_GetDecryptorBankTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_DecryptorBankTable;
}

static inline const s32 *Player_GetDecryptorMsgATable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_DecryptorMsgATable;
}

static inline const s32 *Player_GetDecryptorMsgBTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_DecryptorMsgBTable;
}

static inline const s32 *Player_GetRemoteTriggerModelTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_RemoteTriggerModelTable;
}

static inline const s32 *Player_GetRemoteTriggerBankTable(void) {
    return (const s32 *)(uintptr_t)&gPlayer_RemoteTriggerBankTable;
}

static inline f32 Player_GetLoopMinRange(s32 idx) {
    const f32 *tbl = (const f32 *)(uintptr_t)&gInput_SfxMinDistTable;
    return tbl[idx];
}

static inline f32 Player_GetLoopMaxRange(s32 idx) {
    const f32 *tbl = (const f32 *)(uintptr_t)&gInput_SfxMaxDistTable;
    return tbl[idx];
}

static inline const s16 *Player_GetTracerBeamSfxTable(void) {
    return (const s16 *)(uintptr_t)&gPlayer_TracerBeamSfxTable;
}

static inline const u16 *Player_GetParticleModelTable(void) {
    return (const u16 *)(uintptr_t)&gPlayer_ParticleModelTable;
}

static inline const u8 *Player_GetParticleColorR(void) {
    return (const u8 *)(uintptr_t)&gPlayer_ParticleColorR;
}

static inline const u8 *Player_GetParticleColorG(void) {
    return (const u8 *)(uintptr_t)&gPlayer_ParticleColorG;
}

static inline const u8 *Player_GetParticleColorB(void) {
    return (const u8 *)(uintptr_t)&gPlayer_ParticleColorB;
}

static inline Vec3f *Player_GetSpawnPointPos(s32 idx) {
    Vec3f *tbl = (Vec3f *)(uintptr_t)&gMission_PlayerCheckpointPos;
    return &tbl[idx];
}

static inline Vec3f *Player_GetSpawnPointRot(s32 idx) {
    Vec3f *tbl = (Vec3f *)(uintptr_t)&gMission_PlayerCheckpointDir;
    return &tbl[idx];
}

static inline u8 *Player_GetSpawnPointTeamPtr(s32 idx) {
    u8 *tbl = (u8 *)(uintptr_t)&gMission_PlayerCheckpointId;
    return &tbl[idx];
}

static inline MpColorRecord *Player_GetMpColorEntry(u32 idx) {
    MpColorRecord *tbl = (MpColorRecord *)(uintptr_t)&gPlayer_MpColorEntry;
    return &tbl[idx];
}

static inline void Player_SetMpBannerIds(s16 banner_a, s16 banner_b) {
    gPlayer_MpBannerIds_2 = banner_a;
    gPlayer_MpBannerIds_1 = banner_b;
}

static inline PlayerMpBannerDesc *Player_GetMpBannerDesc(void) {
    return (PlayerMpBannerDesc *)((u8 *)(uintptr_t)&gPlayer_MpBannerDesc - 0xC);
}

static inline PlayerState *Player_FindPlayerStateById(s32 player_id) {
    return (PlayerState *)(uintptr_t)Ovl01_Multiplayer_FindPlayerIndex(player_id);
}

static inline void *Player_ConstPtrToVoidPtr(const void *ptr) {
    return (void *)(uintptr_t)ptr;
}

static inline PropActor *Player_VoidPtrToActor(void *ptr) {
    return (PropActor *)ptr;
}

static inline f32 *Player_Vec3AsF32Ptr(Vec3f *vec) {
    return &vec->x;
}

static inline s16 *Player_GetMpBannerXPtr(void) {
    return (s16 *)(uintptr_t)&gPlayer_MpBannerDesc;
}

static inline s8 *Player_GetMpBannerYPtr(void) {
    return (s8 *)(uintptr_t)((u8 *)(uintptr_t)&gPlayer_MpBannerDesc + 2);
}

static inline void Player_SetGlobalSwitchRenderFlag(u8 val) {
    u8 *ptr = (u8 *)(uintptr_t)&gPlayer_GlobalSwitchRenderFlag;
    *ptr = val;
}

static inline void Player_SetDefaultSpeedCaps(f32 cap_a, f32 cap_b) {
    f32 *ptr_a = (f32 *)(uintptr_t)kStr_A_7C98;
    *ptr_a = cap_a;
    kConstFloat_Player_7C9C = cap_b;
}

static inline f32 Player_GetAltSpeedCap(void) {
    return *(const f32 *)(uintptr_t)kStr_C_0740;
}

static inline s32 Player_GetMpTeamPresetId(u32 idx) {
    const s32 *tbl = (const s32 *)(uintptr_t)&gAi_PlayerSessionSlots;
    return tbl[idx * 6];
}

static inline u8 Player_GetMpCharacterHealth(u32 idx) {
    const u8 *tbl = (const u8 *)(uintptr_t)&gPlayer_MpCharacterHealth;
    return tbl[idx * 24];
}

static inline u8 Player_GetMpCharacterPresetFlag(u32 idx) {
    const u8 *tbl = (const u8 *)(uintptr_t)&gPlayer_MpCharacterPresetFlag;
    return tbl[idx * 24];
}

static inline u8 Player_GetCharacterArmorPreset(s32 char_id) {
    const u8 *tbl = (const u8 *)(uintptr_t)&gAi_CharHealthTier;
    return tbl[char_id * 12];
}

static inline PlayerHudElem *Player_CreateHudFromDescOffset(s32 offset_bytes) {
    u8 *base = (u8 *)(uintptr_t)&gPlayer_CreateHudFromDescOffset;
    return OverlayElement_CreateFromDesc(base + offset_bytes);
}

static inline void Player_SetHudSlotDescIndex(s8 player_idx) {
    s16 *a = (s16 *)(uintptr_t)&gPlayer_CreateHudFromDescOffset;
    s16 *b = (s16 *)(uintptr_t)&gPlayer_HudSlotDescIndex;
    *a = (s16)player_idx;
    *b = (s16)player_idx;
}

static inline void Player_SetHudDescByte(u32 offset_bytes, s8 val) {
    s8 *base = (s8 *)(uintptr_t)&gPlayer_CreateHudFromDescOffset;
    base[offset_bytes] = val;
}

static inline void Player_SetHudNightVisionFlag(void) {
    gPlayer_HudNightVisionFlag_2[0] = 1;
    gPlayer_HudNightVisionFlag_1[0] = 1;
}

static inline const void *Player_GetObjectiveDefC4(void) {
    return (const void *)(uintptr_t)&gPlayer_ObjectiveDefC4;
}

static inline const char *Player_GetFmtStr4110(void) {
    return kStr_s_d_s_d_s_4110;
}

static inline const char *Player_GetFmtStr41A8(void) {
    return kStr_s_s_41A8;
}

static inline const char *Player_GetFmtStr41E0(void) {
    return kStr_s_s_41E0;
}

static inline const char *Player_GetFmtStr42E0(void) {
    return kStr_s_s_42E0;
}

static inline const char *Player_GetFmtStr42E8(void) {
    return kStr_s_s_42E8;
}

static inline f32 Player_GetChargeImpactDamage(void) {
    return *(const f32 *)(uintptr_t)&gPlayer_ChargeImpactDamage;
}

static inline f32 Player_GetChargeImpactRadius(void) {
    return *(const f32 *)(uintptr_t)kStr_A_6CB8;
}

static inline void *Player_GetChargeImpactActor(void) {
    return (void *)(uintptr_t)&gPlayer_ChargeImpactActor;
}

static inline const Vec3f *Player_GetZeroVec3(void) {
    return (const Vec3f *)(uintptr_t)&gPlayer_ZeroVec3;
}

static inline PlayerSpawnDef *Player_S32ToSpawnDef(s32 val) {
    return (PlayerSpawnDef *)(uintptr_t)(u32)val;
}

static inline s16 Player_PtrToSlotIndex(void *ptr) {
    return (s16)(uintptr_t)ptr;
}

static inline void Player_ClearGlobalFlagE19F4(void) {
    u8 *flag_ptr = (u8 *)(uintptr_t)&gPlayer_GlobalFlagE19F4;
    *flag_ptr = 0U;
}

static inline const PlayerMountState *Player_GetMountState(const PropActor *mount) {
    return (const PlayerMountState *)mount->extra_state;
}

#endif /* PLAYER_AND_WEAPONS_H */
