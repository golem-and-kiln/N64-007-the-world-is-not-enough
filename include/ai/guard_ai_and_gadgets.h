#ifndef AI_GUARD_AI_AND_GADGETS_H
#define AI_GUARD_AI_AND_GADGETS_H

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

#if UINTPTR_MAX == 0xFFFFFFFFu
#define AI_ASSERT_32_OFFSET(st, fld, off, msg) STATIC_ASSERT(offsetof(st, fld) == (off), msg)
#define AI_ASSERT_32_SIZE(st, sz, msg) STATIC_ASSERT(sizeof(st) == (sz), msg)
#else
#define AI_ASSERT_32_OFFSET(st, fld, off, msg) typedef char ai_assert_unused_##st##_##fld
#define AI_ASSERT_32_SIZE(st, sz, msg) typedef char ai_assert_unused_sz_##st
#endif

/* Function pointer callback invoked by weapons with custom post-fire handlers (AiWeaponDef + 0xD0). */
typedef void (*AiWeaponFireCallback)(void *player, void *callback_arg);

/* Actor kind identifiers referenced across player, weapon, gadget, and HUD systems. */
typedef enum AiActorKind {
    AI_ACTOR_KIND_NONE = 0,
    AI_ACTOR_KIND_PLAYER = 2,
    AI_ACTOR_KIND_GUARD = 3,
    AI_ACTOR_KIND_DOOR_OR_OBJECT = 11,
    AI_ACTOR_KIND_SWITCH_MIN = 16,
    AI_ACTOR_KIND_SWITCH_MAX = 18,
    AI_ACTOR_KIND_SUBTITLE = 25,
    AI_ACTOR_KIND_SKI_GATE = 27,
    AI_ACTOR_KIND_BEAM_TRACER = 28,
    AI_ACTOR_KIND_HUD_ICON = 48,
    AI_ACTOR_KIND_COUNTDOWN_TEN_MS = 78,
    AI_ACTOR_KIND_MISSION_PROMPT = 89,
    AI_ACTOR_KIND_SKI_POLE_OR_VEHICLE = 93,
    AI_ACTOR_KIND_SPECIAL_PROP_MIN = 94,
    AI_ACTOR_KIND_SPECIAL_PROP_MAX = 96,
    AI_ACTOR_KIND_ROCKET_CAMERA = 105,
    AI_ACTOR_KIND_WATCH_LASER_TARGET = 114
} AiActorKind;

/* Player high-level action mode (actor->action_mode, +0x7C). */
typedef enum AiPlayerActionMode {
    AI_ACTION_ON_FOOT = 0,
    AI_ACTION_LADDER = 1,
    AI_ACTION_SKIING = 2,
    AI_ACTION_SWIMMING = 3,
    AI_ACTION_FREEFALL_OR_SLIDE = 4,
    AI_ACTION_MOUNTED_TURRET = 5,
    AI_ACTION_JETPACK_OR_GLIDE = 6,
    AI_ACTION_VEHICLE_EXIT = 7,
    AI_ACTION_KNOCKBACK = 8,
    AI_ACTION_HIT_IMPULSE_ALT = 9,
    AI_ACTION_DEAD = 10
} AiPlayerActionMode;

/* Player lifecycle state (actor->lifecycle_state, +0x7A). */
typedef enum AiActorLifecycleState {
    AI_LIFECYCLE_SPAWN = 0,
    AI_LIFECYCLE_ACTIVE = 1,
    AI_LIFECYCLE_DYING = 2,
    AI_LIFECYCLE_DEAD = 3,
    AI_LIFECYCLE_RESPAWNING = 4,
    AI_LIFECYCLE_WAIT_5 = 5,
    AI_LIFECYCLE_STATE_6 = 6,
    AI_LIFECYCLE_STATE_7 = 7,
    AI_LIFECYCLE_STATE_8 = 8
} AiActorLifecycleState;

/* Viewmodel / weapon equip state machine (viewmodel->lifecycle_state, +0x7A). */
typedef enum AiViewmodelState {
    AI_VM_STATE_IDLE = 0,
    AI_VM_STATE_EQUIP_IN = 1,
    AI_VM_STATE_EQUIP_HOLD = 2,
    AI_VM_STATE_EQUIP_DONE = 3,
    AI_VM_STATE_LOWER_DONE = 4,
    AI_VM_STATE_RELOAD = 5,
    AI_VM_STATE_FIRE_HOLD = 6,
    AI_VM_STATE_FIRE_LOOP = 7,
    AI_VM_STATE_HOLSTER_SWITCH = 8,
    AI_VM_STATE_ALT_HOLD = 9,
    AI_VM_STATE_DROP_PREP = 10,
    AI_VM_STATE_DROP_ACTIVE = 11
} AiViewmodelState;

/* Weapon identifier values dispatched across equip, dual-wield, and gadget logic. */
typedef enum AiWeaponId {
    AI_WEAPON_NONE = 0,
    AI_WEAPON_UNARMED = 1,
    AI_WEAPON_WATCH_LASER = 4,
    AI_WEAPON_WATCH_DART = 5,
    AI_WEAPON_PP7 = 15,
    AI_WEAPON_PP7_SILENCED = 16,
    AI_WEAPON_GOLD_PP7 = 17,
    AI_WEAPON_WATCH_GRAPPLE = 18,
    AI_WEAPON_WATCH_STUN = 19,
    AI_WEAPON_SNIPER_RIFLE = 24,
    AI_WEAPON_Q_GOGGLES = 27,
    AI_WEAPON_FLASHLIGHT = 28,
    AI_WEAPON_GRENADE = 29,
    AI_WEAPON_REMOTE_MINE = 30,
    AI_WEAPON_PROXIMITY_MINE = 31,
    AI_WEAPON_TIMED_MINE = 32,
    AI_WEAPON_BOND_LASER_OR_ROCKET = 33,
    AI_WEAPON_WATCH_KEYCHAIN = 34,
    AI_WEAPON_GADGET_35 = 35,
    AI_WEAPON_GADGET_36 = 36,
    AI_WEAPON_GADGET_37 = 37,
    AI_WEAPON_GADGET_38 = 38,
    AI_WEAPON_FIRST_NON_GUN = 39,
    AI_WEAPON_CAMERA_OR_BINOC = 40,
    AI_WEAPON_KEYCARD_SCANNER = 41,
    AI_WEAPON_MAX_SELECTABLE = 55
} AiWeaponId;

/* Weapon command IDs handled by Player_ExecuteWeaponCommand. */
typedef enum AiWeaponCommand {
    AI_WPN_CMD_SELECT_EXACT = 0,
    AI_WPN_CMD_ADD_AND_SELECT = 1,
    AI_WPN_CMD_TOGGLE_SILENCER_OR_MODE = 2,
    AI_WPN_CMD_FORCE_EQUIP = 3
} AiWeaponCommand;

/* Player ladder sub-states (player_data->ladder_substate, +0x181). */
typedef enum AiLadderSubState {
    AI_LADDER_IDLE = 0,
    AI_LADDER_CLIMBING = 1,
    AI_LADDER_MOUNTING_TOP = 2,
    AI_LADDER_EXIT_TOP = 3,
    AI_LADDER_RELEASE = 4
} AiLadderSubState;

/* Player grappling/zipline sub-states (gPlayer_Respawn_State_2). */
typedef enum AiGrappleState {
    AI_GRAPPLE_IDLE = 0,
    AI_GRAPPLE_EXTENDING = 1,
    AI_GRAPPLE_PULLING = 2
} AiGrappleState;

/* Player mounted/turret sub-states (player_data->mounted_substate, +0x18A). */
typedef enum AiMountedSubState {
    AI_MOUNTED_ENTER = 0,
    AI_MOUNTED_ACTIVE = 1,
    AI_MOUNTED_EXIT = 2
} AiMountedSubState;

/* Player death fade sub-states (player_data->death_fade_state, +0x180). */
typedef enum AiDeathFadeState {
    AI_DEATH_FADE_NONE = 0,
    AI_DEATH_FADE_IN = 1,
    AI_DEATH_FADE_HOLD = 2
} AiDeathFadeState;

/* Night-vision / scanner waveform HUD overlay states (player_data->scanner_state, +0x5A8). */
typedef enum AiScannerOverlayState {
    AI_SCANNER_INIT = 0,
    AI_SCANNER_ACTIVE_WAIT = 1,
    AI_SCANNER_DRAW_WAVEFORM = 2,
    AI_SCANNER_FADE_IN = 3,
    AI_SCANNER_FADE_OUT = 4
} AiScannerOverlayState;

/* HUD text channel types dispatched in Hud_QueueTextMessage. */
typedef enum AiHudTextChannel {
    AI_HUD_CH_TOP_ALERT = 0,
    AI_HUD_CH_OBJECTIVE_POPUP = 1,
    AI_HUD_CH_SUBTITLE_BOTTOM = 2,
    AI_HUD_CH_BRIEFING_CENTER = 3,
    AI_HUD_CH_RADIO_POPUP = 4,
    AI_HUD_CH_OBJECTIVE_BANNER = 5,
    AI_HUD_CH_PROMPT_BOTTOM = 6
} AiHudTextChannel;

/* Mission prompt proximity/condition check modes in Hud_UpdateMissionPrompt. */
typedef enum AiMissionPromptCheck {
    AI_PROMPT_ALWAYS = 0,
    AI_PROMPT_REQUIRE_KEYCARD_FLAG = 1,
    AI_PROMPT_REQUIRE_OBJ_NOT_COMPLETE = 2,
    AI_PROMPT_DISTANCE_ONLY = 3,
    AI_PROMPT_REQUIRE_PLAYER_FLAG = 4,
    AI_PROMPT_REQUIRE_SCANNER_EQUIPPED = 5
} AiMissionPromptCheck;

/* Mission prompt overlay states. */
typedef enum AiMissionPromptState {
    AI_PROMPT_STATE_READY = 0
} AiMissionPromptState;

/* Pause banner overlay animation states. */
typedef enum AiPauseBannerState {
    AI_BANNER_FADE_IN = 0,
    AI_BANNER_HOLD = 1,
    AI_BANNER_FADE_OUT = 2
} AiPauseBannerState;

/* Countdown timer actor states. */
typedef enum AiCountdownState {
    AI_COUNTDOWN_IDLE = 0,
    AI_COUNTDOWN_WAIT_FLAG = 1,
    AI_COUNTDOWN_ROLLING = 2
} AiCountdownState;

/* Tracer beam update states. */
typedef enum AiBeamState {
    AI_BEAM_UPDATE = 0,
    AI_BEAM_DONE = 1,
    AI_BEAM_FREE = 4
} AiBeamState;

/* Rocket / remote projectile HUD states. */
typedef enum AiRocketState {
    AI_ROCKET_FLYING = 0,
    AI_ROCKET_DETONATING = 1,
    AI_ROCKET_CLEANUP = 2,
    AI_ROCKET_ACTIVE = 7,
    AI_ROCKET_EXPIRE = 8
} AiRocketState;

/* Splitscreen camera viewport layouts (gHud_QueueTextMessage_State_2). */
typedef enum AiSplitScreenCount {
    AI_SPLIT_1P = 1,
    AI_SPLIT_2P = 2,
    AI_SPLIT_3P = 3,
    AI_SPLIT_4P = 4
} AiSplitScreenCount;

/* Underwater / special stage IDs checked on player spawn in Player_UpdatePhysicsAndCamera. */
typedef enum AiStageId {
    AI_STAGE_01 = 1,
    AI_STAGE_16 = 16,
    AI_STAGE_20 = 20,
    AI_STAGE_25 = 25,
    AI_STAGE_29 = 29,
    AI_STAGE_33 = 33,
    AI_STAGE_34 = 34,
    AI_STAGE_40 = 40,
    AI_STAGE_41 = 41
} AiStageId;

/* Gadget overlay bank index presets used by Player_LoadWeaponModel. */
typedef enum AiGadgetOverlayBank {
    AI_GADGET_BANK_NIGHT_VISION = 0,
    AI_GADGET_BANK_ZOOM_SCOPE = 1,
    AI_GADGET_BANK_XRAY = 2,
    AI_GADGET_BANK_BINOCULARS = 3,
    AI_GADGET_BANK_SNIPER = 4,
    AI_GADGET_BANK_CAMERA = 5
} AiGadgetOverlayBank;

/* Door interaction check subsets for Player_UpdateWeaponCombat. */
typedef enum AiDoorBehaviorClass {
    AI_DOOR_CLASS_NONE = 0,
    AI_DOOR_CLASS_4 = 4,
    AI_DOOR_CLASS_5 = 5,
    AI_DOOR_CLASS_6 = 6,
    AI_DOOR_CLASS_7 = 7,
    AI_DOOR_CLASS_8 = 8,
    AI_DOOR_CLASS_9 = 9,
    AI_DOOR_CLASS_10 = 10,
    AI_DOOR_CLASS_11 = 11,
    AI_DOOR_CLASS_12 = 12,
    AI_DOOR_CLASS_13 = 13,
    AI_DOOR_CLASS_14 = 14,
    AI_DOOR_CLASS_15 = 15,
    AI_DOOR_CLASS_16 = 16,
    AI_DOOR_CLASS_17 = 17,
    AI_DOOR_CLASS_18 = 18,
    AI_DOOR_CLASS_19 = 19,
    AI_DOOR_CLASS_20 = 20
} AiDoorBehaviorClass;

/* Armor/damage scaling presets in Player_UpdateWeaponsAndGadgets. */
typedef enum AiDifficultyLevel {
    AI_DIFFICULTY_AGENT = 0,
    AI_DIFFICULTY_SECRET_AGENT = 1,
    AI_DIFFICULTY_00_AGENT = 2
} AiDifficultyLevel;

/* Surface type IDs mapped to blood/impact probability in Player_UpdateWeaponsAndGadgets. */
typedef enum AiSurfaceMaterialIndex {
    AI_MAT_0 = 0,
    AI_MAT_1 = 1,
    AI_MAT_2 = 2,
    AI_MAT_3 = 3,
    AI_MAT_4 = 4,
    AI_MAT_5 = 5
} AiSurfaceMaterialIndex;

/* Difficulty-indexed random damage-flash gate thresholds (1..5 -> 1,5,10,25,50%). */
typedef enum AiHurtFlashTier {
    AI_HURT_TIER_1 = 1,
    AI_HURT_TIER_2 = 2,
    AI_HURT_TIER_3 = 3,
    AI_HURT_TIER_4 = 4,
    AI_HURT_TIER_5 = 5
} AiHurtFlashTier;

/* Gadget slot layout indices in Player_LoadWeaponModel (gadget bank 5). */
typedef enum AiGadgetHudQuadSlot {
    AI_GADGET_QUAD_0 = 0,
    AI_GADGET_QUAD_1 = 1,
    AI_GADGET_QUAD_2 = 2,
    AI_GADGET_QUAD_3 = 3,
    AI_GADGET_QUAD_4 = 4,
    AI_GADGET_QUAD_5 = 5
} AiGadgetHudQuadSlot;

/* Crosshair visibility color presets in Hud_UpdatePlayerDisplay. */
typedef enum AiCrosshairColorTier {
    AI_XHAIR_DEFAULT = 0,
    AI_XHAIR_TARGET_GREEN = 15,
    AI_XHAIR_TARGET_YELLOW = 16,
    AI_XHAIR_TARGET_RED = 17
} AiCrosshairColorTier;

/* Language selection IDs mapped to briefing string banks in Mission_FormatObjectiveText. */
typedef enum AiBriefingLangId {
    AI_LANG_ENGLISH = 0,
    AI_LANG_FRENCH = 2,
    AI_LANG_GERMAN = 5
} AiBriefingLangId;

/* Mission prompt slot selector in Hud_UpdateMissionPrompt (prompt_mode 1..7). */
typedef enum AiPromptModeSelector {
    AI_PROMPT_MODE_1 = 1,
    AI_PROMPT_MODE_2 = 2,
    AI_PROMPT_MODE_3 = 3,
    AI_PROMPT_MODE_4 = 4,
    AI_PROMPT_MODE_5 = 5,
    AI_PROMPT_MODE_6 = 6,
    AI_PROMPT_MODE_7 = 7
} AiPromptModeSelector;

/* Actor skeletal locator joint indices checked for sphere-slide knockback. */
typedef enum AiActorJointId {
    AI_JOINT_HEAD = 7,
    AI_JOINT_TORSO = 14
} AiActorJointId;

/* Sub-mount point vector (12 bytes) inside a model's locator table. */
typedef struct AiModelLocator {
    Vec3f pos;
} AiModelLocator;
STATIC_ASSERT(sizeof(AiModelLocator) == 0x0C, "AiModelLocator size");

/* Hit collision triangle / surface descriptor (gAi_HitTri). */
typedef struct AiCollisionTri {
    Vec3f *verts[3];             /* 0x00..0x0B */
    u8 pad_0C[0x14];             /* 0x0C..0x1F */
    f32 plane_d;                 /* 0x20 */
    u8 pad_24[0x18];             /* 0x24..0x3B */
    struct AiRoomMeta *room_meta;/* 0x3C */
    u8 pad_40[0x11];             /* 0x40..0x50 */
    u8 surface_material;         /* 0x51 */
    u8 pad_52[0x0A];             /* 0x52..0x5B */
    u32 tri_flags;               /* 0x5C */
} AiCollisionTri;
AI_ASSERT_32_OFFSET(AiCollisionTri, plane_d, 0x20, "AiCollisionTri plane_d");
AI_ASSERT_32_OFFSET(AiCollisionTri, room_meta, 0x3C, "AiCollisionTri room_meta");
AI_ASSERT_32_OFFSET(AiCollisionTri, surface_material, 0x51, "AiCollisionTri surface_material");
AI_ASSERT_32_OFFSET(AiCollisionTri, tri_flags, 0x5C, "AiCollisionTri tri_flags");

/* Room metadata attached to a room node or collision triangle. */
typedef struct AiRoomMeta {
    u8 pad_00[0x20];             /* 0x00..0x1F */
    f32 water_height;            /* 0x20 */
    u8 pad_24[0x23];             /* 0x24..0x46 */
    u8 surface_sound_id;         /* 0x47 */
    u8 pad_48[0x10];             /* 0x48..0x57 */
    u32 room_flags;              /* 0x58 */
    f32 floor_height;            /* 0x5C */
} AiRoomMeta;
STATIC_ASSERT(offsetof(AiRoomMeta, water_height) == 0x20, "AiRoomMeta water_height");
STATIC_ASSERT(offsetof(AiRoomMeta, surface_sound_id) == 0x47, "AiRoomMeta surface_sound_id");
STATIC_ASSERT(offsetof(AiRoomMeta, room_flags) == 0x58, "AiRoomMeta room_flags");
STATIC_ASSERT(offsetof(AiRoomMeta, floor_height) == 0x5C, "AiRoomMeta floor_height");

/* Room node structure (actor->room). */
typedef struct AiRoomNode {
    struct AiActor *actor_head;  /* 0x00 */
    struct AiRoomNode *next;     /* 0x04 */
    struct AiRoomNode *portal_next; /* 0x08 */
    u8 pad_0C[0x14];             /* 0x0C..0x1F */
    AiRoomMeta *meta;            /* 0x20 */
} AiRoomNode;
AI_ASSERT_32_OFFSET(AiRoomNode, meta, 0x20, "AiRoomNode meta");

/* Actor rig/visual descriptor (actor->rig, +0x70). */
typedef struct AiActorRig {
    u8 pad_00[0x30];             /* 0x00..0x2F */
    u32 rig_flags;               /* 0x30 */
} AiActorRig;
STATIC_ASSERT(offsetof(AiActorRig, rig_flags) == 0x30, "AiActorRig rig_flags");

/* Actor model bounds/aim skeleton header referenced via anim_state->locators / muzzle_locs. */
typedef struct AiActorModelBounds {
    u8 pad_00[0x1C];             /* 0x00..0x1B */
    f32 body_min_y;              /* 0x1C */
    u8 pad_20[0x20];             /* 0x20..0x3F */
    f32 body_max_y;              /* 0x40 */
    u8 pad_44[0x14];             /* 0x44..0x57 */
    f32 aim_min_y;               /* 0x58 */
    u8 pad_5C[0x4C];             /* 0x5C..0xA7 */
    Vec3f aim_target_pos;        /* 0xA8..0xB3 (0xAC = aim_max_y) */
} AiActorModelBounds;
STATIC_ASSERT(offsetof(AiActorModelBounds, body_min_y) == 0x1C, "AiActorModelBounds body_min_y");
STATIC_ASSERT(offsetof(AiActorModelBounds, body_max_y) == 0x40, "AiActorModelBounds body_max_y");
STATIC_ASSERT(offsetof(AiActorModelBounds, aim_min_y) == 0x58, "AiActorModelBounds aim_min_y");
STATIC_ASSERT(offsetof(AiActorModelBounds, aim_target_pos) == 0xA8, "AiActorModelBounds aim_target_pos");

/* Actor animation / motion state (actor->anim_state, +0x68). */
typedef struct AiActorAnimState {
    AiModelLocator *locators;    /* 0x00 */
    AiModelLocator *muzzle_locs; /* 0x04 */
    f32 ground_y;                /* 0x08 */
    u16 motion_flags;            /* 0x0C */
    s8 current_weapon;           /* 0x0E */
    s8 pending_weapon;           /* 0x0F */
    s8 previous_weapon;          /* 0x10 */
    u8 footstep_surface;         /* 0x11 */
    u8 team_id;                  /* 0x12 */
    u8 pad_13;                   /* 0x13 */
    u32 clip_flags;              /* 0x14 */
    u8 pad_18[0x08];             /* 0x18..0x1F */
    f32 tilt_angle;              /* 0x20 */
    u8 pad_24[0x0C];             /* 0x24..0x2F */
    s32 clip_frame_timer;        /* 0x30 */
    f32 clip_speed;              /* 0x34 */
    f32 step_height;             /* 0x38 */
    u8 pad_3C[0x38];             /* 0x3C..0x73 */
    s32 left_hand_model;         /* 0x74 */
    s32 right_hand_model;        /* 0x78 */
    u8 pad_7C[0x16];             /* 0x7C..0x91 */
    u16 fire_anim_id;            /* 0x92 */
    s16 cur_anim_id;             /* 0x94 */
    u8 pad_96[0x0C];             /* 0x96..0xA1 */
    s16 clip_id;                 /* 0xA2 */
    u8 pad_A4[0x0D];             /* 0xA4..0xB0 */
    u8 char_preset_id;           /* 0xB1 */
    u8 pad_B2;                   /* 0xB2 */
    s8 collider_count;           /* 0xB3 */
} AiActorAnimState;
AI_ASSERT_32_OFFSET(AiActorAnimState, current_weapon, 0x0E, "AiActorAnimState current_weapon");
AI_ASSERT_32_OFFSET(AiActorAnimState, pending_weapon, 0x0F, "AiActorAnimState pending_weapon");
AI_ASSERT_32_OFFSET(AiActorAnimState, previous_weapon, 0x10, "AiActorAnimState previous_weapon");
AI_ASSERT_32_OFFSET(AiActorAnimState, clip_flags, 0x14, "AiActorAnimState clip_flags");
AI_ASSERT_32_OFFSET(AiActorAnimState, left_hand_model, 0x74, "AiActorAnimState left_hand_model");
AI_ASSERT_32_OFFSET(AiActorAnimState, right_hand_model, 0x78, "AiActorAnimState right_hand_model");
AI_ASSERT_32_OFFSET(AiActorAnimState, clip_id, 0xA2, "AiActorAnimState clip_id");
AI_ASSERT_32_OFFSET(AiActorAnimState, collider_count, 0xB3, "AiActorAnimState collider_count");

/* 2D HUD overlay / text element node. */
typedef struct AiOverlayElem {
    struct AiOverlayElem *next;  /* 0x00 */
    struct AiOverlayElem *prev;  /* 0x04 */
    void *data_buf;              /* 0x08 */
    u32 asset_id;                /* 0x0C */
    u32 rgba_top;                /* 0x10 */
    u32 rgba_bottom;             /* 0x14 */
    char *text_ptr;              /* 0x18 */
    s16 text_len;                /* 0x1C */
    u16 draw_flags;              /* 0x1E */
    s16 pos_x;                   /* 0x20 */
    s16 pos_y;                   /* 0x22 */
    s16 width;                   /* 0x24 */
    s16 scale_x;                 /* 0x26 */
    u8 height_or_stride;         /* 0x28 */
    u8 scale_y;                  /* 0x29 */
    u8 pad_2A;                   /* 0x2A */
    u8 render_mode;              /* 0x2B */
} AiOverlayElem;
AI_ASSERT_32_OFFSET(AiOverlayElem, rgba_top, 0x10, "AiOverlayElem rgba_top");
AI_ASSERT_32_OFFSET(AiOverlayElem, text_ptr, 0x18, "AiOverlayElem text_ptr");
AI_ASSERT_32_OFFSET(AiOverlayElem, draw_flags, 0x1E, "AiOverlayElem draw_flags");
AI_ASSERT_32_OFFSET(AiOverlayElem, pos_y, 0x22, "AiOverlayElem pos_y");
AI_ASSERT_32_OFFSET(AiOverlayElem, scale_x, 0x26, "AiOverlayElem scale_x");
AI_ASSERT_32_OFFSET(AiOverlayElem, scale_y, 0x29, "AiOverlayElem scale_y");

/* Per-weapon static definition entry (stride 0xE8 at &gAi_WeaponDef). */
typedef struct AiWeaponDef {
    u16 flags;                   /* 0x00 */
    u16 category;                /* 0x02 */
    u8 pad_04[0x0C];             /* 0x04..0x0F */
    f32 move_speed_scale;        /* 0x10 */
    u8 pellets_per_shot;         /* 0x14 */
    u8 pad_15[0x03];             /* 0x15..0x17 */
    f32 fire_rate_scale;         /* 0x18 */
    f32 recoil_pitch_scale;      /* 0x1C */
    u32 pad_20;                  /* 0x20 */
    u16 fire_mode_clip[4];       /* 0x24..0x2B */
    u16 mode_label_ids[2];       /* 0x2C..0x2F */
    s32 fire_delay;              /* 0x30 */
    s16 burst_limit;             /* 0x34 */
    u8 reload_duration;          /* 0x36 */
    u8 pad_37;                   /* 0x37 */
    s16 hud_model_id;            /* 0x38 */
    s16 hud_anim_id;             /* 0x3A */
    u8 pad_3C[0x04];             /* 0x3C..0x3F */
    s32 model_bank_id;           /* 0x40 */
    u8 pad_44[0x04];             /* 0x44..0x47 */
    s16 viewmodel_entry_id;      /* 0x48 */
    s16 third_person_entry_id;   /* 0x4A */
    u16 pad_4C;                  /* 0x4C */
    u16 mode_loop_sfx[2];        /* 0x4E..0x51 */
    u16 pad_52;                  /* 0x52 */
    u16 reload_sfx_id;           /* 0x54 */
    u16 dry_fire_sfx_id;         /* 0x56 */
    u16 loop_fire_sfx_id;        /* 0x58 */
    u8 pad_5A[0x04];             /* 0x5A..0x5D */
    u8 sound_radius;             /* 0x5E */
    u8 pad_5F;                   /* 0x5F */
    u32 behavior_flags;          /* 0x60 */
    u32 projectile_flags;        /* 0x64 */
    u8 pad_68[0x0C];             /* 0x68..0x73 */
    f32 bob_scale;               /* 0x74 */
    void *fire_meta;             /* 0x78 */
    u8 pad_7C[0x04];             /* 0x7C..0x7F */
    u8 is_auto_mode;             /* 0x80 */
    u8 ammo_type;                /* 0x81 */
    u8 recoil_type;              /* 0x82 */
    u8 pad_83;                   /* 0x83 */
    u8 rumble_strength;          /* 0x84 */
    u8 pad_85[0x03];             /* 0x85..0x87 */
    f32 pitch_kick;              /* 0x88 */
    f32 recoil_impulse;          /* 0x8C */
    u16 muzzle_locator_idx;      /* 0x90 */
    u16 fire_anim_id;            /* 0x92 */
    u16 reload_anim_id;          /* 0x94 */
    u16 shoot_anim_id;           /* 0x96 */
    u16 idle_anim_id;            /* 0x98 */
    u16 equip_anim_id;           /* 0x9A */
    u8 pad_9C[0x02];             /* 0x9C..0x9D */
    u8 has_model_override;       /* 0x9E */
    u8 pad_9F;                   /* 0x9F */
    Vec3f hold_offset_sp;        /* 0xA0..0xAB */
    Vec3f hold_offset_mp;        /* 0xAC..0xB7 */
    u8 pad_B8[0x18];             /* 0xB8..0xCF */
    AiWeaponFireCallback on_fire_cb; /* 0xD0 */
    u8 pad_D4[0x14];             /* 0xD4..0xE7 */
} AiWeaponDef;
AI_ASSERT_32_SIZE(AiWeaponDef, 0xE8, "AiWeaponDef size");
AI_ASSERT_32_OFFSET(AiWeaponDef, behavior_flags, 0x60, "AiWeaponDef behavior_flags");
AI_ASSERT_32_OFFSET(AiWeaponDef, ammo_type, 0x81, "AiWeaponDef ammo_type");
AI_ASSERT_32_OFFSET(AiWeaponDef, equip_anim_id, 0x9A, "AiWeaponDef equip_anim_id");
AI_ASSERT_32_OFFSET(AiWeaponDef, hold_offset_sp, 0xA0, "AiWeaponDef hold_offset_sp");
AI_ASSERT_32_OFFSET(AiWeaponDef, on_fire_cb, 0xD0, "AiWeaponDef on_fire_cb");

/* Per-slot weapon equip descriptor (0x10-byte stride at &gAi_WeaponSlotTable). */
typedef struct AiWeaponSlotEntry {
    s16 weapon_id;               /* 0x00 */
    u8 pad_02[0x0E];             /* 0x02..0x0F */
} AiWeaponSlotEntry;
STATIC_ASSERT(sizeof(AiWeaponSlotEntry) == 0x10, "AiWeaponSlotEntry size");

/* Per-weapon player inventory slot (8 bytes, starting at AiPlayerData + 0x1FC). */
typedef struct AiWeaponInventorySlot {
    u8 unlocked;                 /* 0x00 (0x1FC + id*8) */
    u8 fire_mode;                /* 0x01 (0x1FD + id*8) */
    u8 variant_offset;           /* 0x02 (0x1FE + id*8) */
    s8 ammo_count;               /* 0x03 (0x1FF + id*8) */
    u8 pad_04[0x04];             /* 0x04..0x07 */
} AiWeaponInventorySlot;
STATIC_ASSERT(sizeof(AiWeaponInventorySlot) == 0x08, "AiWeaponInventorySlot size");

/* Multiplayer team descriptor attached to player_data->team_info (+0xB4). */
typedef struct AiTeamInfo {
    u8 pad_00[0x08];             /* 0x00..0x07 */
    AiOverlayElem *flag_overlay; /* 0x08 */
    u8 pad_0C[0x04];             /* 0x0C..0x0F */
    u8 state_flag;               /* 0x10 */
    u8 team_flag;                /* 0x11 */
    u8 team_id;                  /* 0x12 */
    u8 pad_13;                   /* 0x13 */
} AiTeamInfo;
AI_ASSERT_32_OFFSET(AiTeamInfo, flag_overlay, 0x08, "AiTeamInfo flag_overlay");
AI_ASSERT_32_OFFSET(AiTeamInfo, team_flag, 0x11, "AiTeamInfo team_flag");
AI_ASSERT_32_OFFSET(AiTeamInfo, team_id, 0x12, "AiTeamInfo team_id");

/* Guard AI state block referenced by Player_CheckActorCollision (guard->data, +0x6C). */
typedef struct AiGuardAiData {
    u8 pad_00[0x88];             /* 0x00..0x87 */
    u32 behavior_flags;          /* 0x88 */
} AiGuardAiData;
STATIC_ASSERT(offsetof(AiGuardAiData, behavior_flags) == 0x88, "AiGuardAiData behavior_flags");

/* Per-player state block (actor->player_data, +0x6C). */
typedef struct AiPlayerData {
    s32 player_actor_ptr;        /* 0x00 */
    struct AiActor *attacker_actor; /* 0x04 */
    s32 active_voice_handle;     /* 0x08 */
    u8 pad_0C[0x04];             /* 0x0C..0x0F */
    s32 burst_remaining;         /* 0x10 */
    f32 ladder_top_y;            /* 0x14 */
    f32 ladder_bottom_y;         /* 0x18 */
    f32 turret_aim_x;            /* 0x1C */
    f32 pitch_rad;               /* 0x20 */
    f32 crosshair_x;             /* 0x24 */
    f32 crosshair_y;             /* 0x28 */
    s32 pad_2C;                  /* 0x2C */
    u8 pad_30[0x04];             /* 0x30..0x33 */
    f32 lean_pitch;              /* 0x34 */
    f32 lean_target_pitch;       /* 0x38 */
    f32 view_pitch_offset;       /* 0x3C */
    f32 view_yaw_offset;         /* 0x40 */
    f32 view_roll_offset;        /* 0x44 */
    f32 turn_rate;               /* 0x48 */
    f32 move_forward_speed;      /* 0x4C */
    f32 move_strafe_speed;       /* 0x50 */
    u8 pad_54[0x04];             /* 0x54..0x57 */
    f32 footstep_phase;          /* 0x58 */
    f32 swim_pitch_speed;        /* 0x5C */
    f32 armor_points;            /* 0x60 */
    f32 hud_armor_display;       /* 0x64 */
    f32 hud_health_display;      /* 0x68 */
    u8 pad_6C[0x04];             /* 0x6C..0x6F */
    f32 viewmodel_recoil_y;      /* 0x70 */
    f32 viewmodel_recoil_z;      /* 0x74 */
    f32 viewmodel_pitch;         /* 0x78 */
    f32 viewmodel_sway;          /* 0x7C */
    f32 aim_yaw_speed;           /* 0x80 */
    u8 pad_84[0x08];             /* 0x84..0x8B */
    f32 prev_move_speed;         /* 0x8C */
    f32 ladder_yaw;              /* 0x90 */
    f32 crouch_speed_mult;       /* 0x94 */
    f32 crouch_eye_offset;       /* 0x98 */
    u8 pad_9C[0x0C];             /* 0x9C..0xA7 */
    struct AiActor *viewmodel;   /* 0xA8 */
    struct AiActor *left_hand;   /* 0xAC */
    struct AiActor *right_hand;  /* 0xB0 */
    AiTeamInfo *team_info;       /* 0xB4 */
    struct AiActor *mount_actor; /* 0xB8 (ski walker / vehicle) */
    struct AiActor *turret_actor;/* 0xBC */
    u8 pad_C0[0x04];             /* 0xC0..0xC3 */
    struct AiActor *grapple_hook;/* 0xC4 */
    u8 pad_C8[0x04];             /* 0xC8..0xCB */
    f32 vertical_velocity;       /* 0xCC */
    f32 head_bob_phase;          /* 0xD0 */
    u8 pad_D4[0x10];             /* 0xD4..0xE3 */
    f32 ground_snap_y;           /* 0xE4 */
    u8 pad_E8[0x04];             /* 0xE8..0xEB */
    Vec3f grapple_start_pos;     /* 0xEC..0xF7 */
    Vec3f grapple_end_pos;       /* 0xF8..0x103 */
    Vec3f knockback_vel;         /* 0x104..0x10F */
    u8 pad_110[0x0C];            /* 0x110..0x11B */
    Vec3f move_delta;            /* 0x11C..0x127 */
    Vec3f prev_world_pos;        /* 0x128..0x133 */
    u16 saved_weapon_slot;       /* 0x134 */
    u8 pad_136[0x02];            /* 0x136..0x137 */
    u16 item_entries[0x1E];      /* 0x138..0x173 */
    u16 equipped_slot_index;     /* 0x174 */
    s16 fire_cooldown;           /* 0x176 */
    s16 burst_timer;             /* 0x178 */
    u16 clip_ammo_remaining;     /* 0x17A */
    u8 pad_17C[0x02];            /* 0x17C..0x17D */
    s8 lean_state;               /* 0x17E */
    u8 underwater_hurt_timer;    /* 0x17F */
    s8 death_fade_state;         /* 0x180 */
    s8 ladder_substate;          /* 0x181 */
    s8 player_index;             /* 0x182 */
    u8 pad_183;                  /* 0x183 */
    u8 gadget_overlay_id;        /* 0x184 */
    u8 zoom_active;              /* 0x185 */
    u8 hazard_cooldown;          /* 0x186 */
    u8 death_fade_ticks;         /* 0x187 */
    s8 weapon_lock_timer;        /* 0x188 */
    u8 pad_189;                  /* 0x189 */
    u8 mounted_substate;         /* 0x18A */
    u8 saved_hud_flag;           /* 0x18B */
    u8 hud_alpha_dirty;          /* 0x18C */
    u8 hud_bars_dirty;           /* 0x18D */
    u8 hit_zone_nibble;          /* 0x18E */
    u8 pad_18F[0x06];            /* 0x18F..0x194 */
    u8 move_anim_bucket;         /* 0x195 */
    u8 land_sfx_cooldown;        /* 0x196 */
    s8 health_regen_timer;       /* 0x197 */
    s8 damage_flash_ticks;       /* 0x198 */
    u8 submerged_flag;           /* 0x199 */
    s8 dry_fire_sfx_timer;       /* 0x19A */
    u8 lean_delay_ticks;         /* 0x19B */
    s8 grapple_input_ready;      /* 0x19C */
    u8 pad_19D[0x03];            /* 0x19D..0x19F */
    Vec3f hit_origin;            /* 0x1A0..0x1AB */
    u8 pad_1AC[0x04];            /* 0x1AC..0x1AF */
    f32 pending_damage;          /* 0x1B0 */
    s32 door_crush_timer;        /* 0x1B4 */
    s32 killer_id;               /* 0x1B8 */
    s16 ammo_counts[0x20];       /* 0x1BC..0x1FB */
    AiWeaponInventorySlot weapons[0x1B]; /* 0x1FC..0x2D3 */
    u8 camera_gadget_state;      /* 0x2D4 */
    u8 pad_2D5[0x32];            /* 0x2D5..0x306 */
    s8 display_health;           /* 0x307 */
    u8 pad_308[0x0F];            /* 0x308..0x316 */
    s8 target_health;            /* 0x317 */
    u8 pad_318[0xBC];            /* 0x318..0x3D3 */
    AiOverlayElem *hud_text_slots[4]; /* 0x3D4..0x3E3 */
    AiOverlayElem *scope_quad_slots[4]; /* 0x3E4..0x3F3 */
    u8 pad_3F4[0x08];            /* 0x3F4..0x3FB */
    AiOverlayElem *weapon_icon_main; /* 0x3FC */
    AiOverlayElem *weapon_icon_alt;  /* 0x400 */
    AiOverlayElem *flash_overlay_a;  /* 0x404 */
    AiOverlayElem *flash_overlay_b;  /* 0x408 */
    AiOverlayElem *flash_overlay_c;  /* 0x40C */
    AiOverlayElem *crosshair_elem;   /* 0x410 */
    AiOverlayElem *hit_dir_elem;     /* 0x414 */
    AiOverlayElem *hud_label_slots[5]; /* 0x418..0x42B */
    u8 pad_42C[0x0C];            /* 0x42C..0x437 */
    char hud_text_buffers[4][0x10];/* 0x438..0x477 */
    AiOverlayElem *health_bar_elem;  /* 0x478 */
    AiOverlayElem *armor_bar_elem;   /* 0x47C */
    u8 pad_480[0x08];            /* 0x480..0x487 */
    AiOverlayElem *armor_bg_elem;    /* 0x488 */
    struct AiActor *hud_weapon_actor;/* 0x48C */
    AiOverlayElem *weapon_name_elem; /* 0x490 */
    char weapon_name_buf[0x80];  /* 0x494..0x513 */
    AiOverlayElem *scanner_elem;     /* 0x514 */
    f32 scanner_phase;           /* 0x518 */
    f32 scanner_sweep_pos;       /* 0x51C */
    u16 zoom_fov_step;           /* 0x520 */
    u16 scanner_heights[64];     /* 0x522..0x5A1 */
    u8 pad_5A2[0x02];            /* 0x5A2..0x5A3 */
    u8 *scanner_tex_buf;         /* 0x5A4 */
    u8 scanner_state;            /* 0x5A8 */
    u8 pad_5A9[0x03];            /* 0x5A9..0x5AB */
} AiPlayerData;
AI_ASSERT_32_OFFSET(AiPlayerData, crosshair_x, 0x24, "AiPlayerData crosshair_x");
AI_ASSERT_32_OFFSET(AiPlayerData, viewmodel, 0xA8, "AiPlayerData viewmodel");
AI_ASSERT_32_OFFSET(AiPlayerData, vertical_velocity, 0xCC, "AiPlayerData vertical_velocity");
AI_ASSERT_32_OFFSET(AiPlayerData, player_index, 0x182, "AiPlayerData player_index");
AI_ASSERT_32_OFFSET(AiPlayerData, ammo_counts, 0x1BC, "AiPlayerData ammo_counts");
AI_ASSERT_32_OFFSET(AiPlayerData, weapons, 0x1FC, "AiPlayerData weapons");
AI_ASSERT_32_OFFSET(AiPlayerData, hud_text_slots, 0x3D4, "AiPlayerData hud_text_slots");
AI_ASSERT_32_OFFSET(AiPlayerData, hud_label_slots, 0x418, "AiPlayerData hud_label_slots");
AI_ASSERT_32_OFFSET(AiPlayerData, hud_text_buffers, 0x438, "AiPlayerData hud_text_buffers");
AI_ASSERT_32_OFFSET(AiPlayerData, scanner_state, 0x5A8, "AiPlayerData scanner_state");

/* Sub-state for tracer beam entities (actor->player_data when type == 28). */
typedef struct AiBeamData {
    Vec3f velocity;              /* 0x00..0x0B */
    s32 life_ticks;              /* 0x0C */
    s32 pad_10;                  /* 0x10 */
    s32 pad_14;                  /* 0x14 */
    void *tex_table_buf;         /* 0x18 */
    void *dl_buf;                /* 0x1C */
    Vec3f pad_vec_20;            /* 0x20..0x2B */
    u8 pad_2C[0x58];             /* 0x2C..0x83 */
} AiBeamData;
AI_ASSERT_32_OFFSET(AiBeamData, life_ticks, 0x0C, "AiBeamData life_ticks");
AI_ASSERT_32_OFFSET(AiBeamData, tex_table_buf, 0x18, "AiBeamData tex_table_buf");
AI_ASSERT_32_OFFSET(AiBeamData, dl_buf, 0x1C, "AiBeamData dl_buf");

/* Beam visual rig payload allocated at actor->rig (+0x70, 0x4C bytes). */
typedef struct AiBeamRig {
    void *dl_ptr;                /* 0x00 */
    u8 pad_04[0x30];             /* 0x04..0x33 */
    s32 pad_34;                  /* 0x34 */
    u8 pad_38[0x08];             /* 0x38..0x3F */
    s16 prim_flags;              /* 0x40 */
    s16 tri_count;               /* 0x42 */
    u8 pad_44[0x08];             /* 0x44..0x4B */
} AiBeamRig;
AI_ASSERT_32_SIZE(AiBeamRig, 0x4C, "AiBeamRig size");
AI_ASSERT_32_OFFSET(AiBeamRig, pad_34, 0x34, "AiBeamRig pad_34");
AI_ASSERT_32_OFFSET(AiBeamRig, tri_count, 0x42, "AiBeamRig tri_count");

/* Temporary 0x3C-byte build buffer passed to Render_BuildMaterialDisplayList in Beam_SpawnTracer. */
typedef struct AiBeamVertexBuildBuf {
    s16 uv[6];                   /* 0x00..0x0B */
    Vec3f verts[3];              /* 0x0C..0x2F */
    u8 rgba[12];                 /* 0x30..0x3B */
} AiBeamVertexBuildBuf;
STATIC_ASSERT(sizeof(AiBeamVertexBuildBuf) == 0x3C, "AiBeamVertexBuildBuf size");

/* 36-byte (9-float) tracer beam vertex payload (position, uv, rgba). */
typedef struct AiBeamVertex {
    Vec3f pos;                   /* 0x00..0x0B */
    f32 u;                       /* 0x0C */
    f32 v;                       /* 0x10 */
    f32 r;                       /* 0x14 */
    f32 g;                       /* 0x18 */
    f32 b;                       /* 0x1C */
    f32 a;                       /* 0x20 */
} AiBeamVertex;
STATIC_ASSERT(sizeof(AiBeamVertex) == 0x24, "AiBeamVertex size");

/* Hit object / decal surface descriptor passed to Decal_PlaceSurfaceMark and Decal_PlaceOrientedMark. */
typedef struct AiDecalModel {
    u8 pad_00[0x1E];             /* 0x00..0x1D */
    u8 model_kind;               /* 0x1E */
    u8 pad_1F[0x11];             /* 0x1F..0x2F */
    u32 bank_tag;                /* 0x30 */
    u8 pad_34[0x10];             /* 0x34..0x43 */
    u8 surface_alpha;            /* 0x44 */
    u8 pad_45[0x03];             /* 0x45..0x47 */
} AiDecalModel;
STATIC_ASSERT(offsetof(AiDecalModel, model_kind) == 0x1E, "AiDecalModel model_kind");
STATIC_ASSERT(offsetof(AiDecalModel, bank_tag) == 0x30, "AiDecalModel bank_tag");
STATIC_ASSERT(offsetof(AiDecalModel, surface_alpha) == 0x44, "AiDecalModel surface_alpha");

/* Impact node descriptor passed to Decal_SpawnImpactEffect. */
typedef struct AiImpactHitInfo {
    u8 pad_00[0x04];             /* 0x00..0x03 */
    AiCollisionTri *tri;         /* 0x04 */
    AiRoomNode *room;            /* 0x08 */
    u8 pad_0C[0x14];             /* 0x0C..0x1F */
    struct AiImpactHitInfo *pair_info; /* 0x20 */
    u8 pad_24[0x02];             /* 0x24..0x25 */
    u16 hit_flags_26;            /* 0x26 */
} AiImpactHitInfo;
AI_ASSERT_32_OFFSET(AiImpactHitInfo, pair_info, 0x20, "AiImpactHitInfo pair_info");
AI_ASSERT_32_OFFSET(AiImpactHitInfo, hit_flags_26, 0x26, "AiImpactHitInfo hit_flags_26");

/* Countdown timer spawn definition passed to Mission_SpawnCountdownTimer. */
typedef struct AiTimerSpawnDef {
    u8 pad_00[0x24];             /* 0x00..0x23 */
    AiDecalModel *model_ref;     /* 0x24 */
    u8 pad_28[0x04];             /* 0x28..0x2B */
    s16 digits[9];               /* 0x2C..0x3D */
    u8 pad_3E[0x02];             /* 0x3E..0x3F */
    s16 flag_slot;               /* 0x40 */
} AiTimerSpawnDef;
AI_ASSERT_32_OFFSET(AiTimerSpawnDef, digits, 0x2C, "AiTimerSpawnDef digits");
AI_ASSERT_32_OFFSET(AiTimerSpawnDef, flag_slot, 0x40, "AiTimerSpawnDef flag_slot");

/* Objective status definition entry passed to Hud_ShowObjectiveStatus. */
typedef struct AiObjectiveItemDef {
    s32 voice_or_flags;          /* 0x00 */
    s8 alignment_flag;           /* 0x04 */
    u8 pad_05;                   /* 0x05 */
    u16 string_id;               /* 0x06 */
} AiObjectiveItemDef;
STATIC_ASSERT(sizeof(AiObjectiveItemDef) == 0x08, "AiObjectiveItemDef size");

/* Mission prompt spawn descriptor passed to Hud_SpawnMissionPrompt. */
typedef struct AiMissionPromptDef {
    u8 pad_00[0x2C];             /* 0x00..0x2B */
    u16 prompt_id;               /* 0x2C */
    u16 pad_2E;                  /* 0x2E */
} AiMissionPromptDef;
STATIC_ASSERT(offsetof(AiMissionPromptDef, prompt_id) == 0x2C, "AiMissionPromptDef prompt_id");

/* Briefing string ROM index slot (8 bytes, loaded in Mission_LoadBriefingStrings). */
typedef struct AiBriefingSlot {
    u16 text_id;                 /* 0x00 */
    u16 byte_len;                /* 0x02 */
    s32 rom_offset;              /* 0x04 */
} AiBriefingSlot;
STATIC_ASSERT(sizeof(AiBriefingSlot) == 0x08, "AiBriefingSlot size");

/* Directional damage indicator sprite entry (8 bytes at gAi_HitDirectionOverlayEntries). */
typedef struct AiHitOverlaySlot {
    s32 tex_id;                  /* 0x00 */
    u32 draw_flags;              /* 0x04 */
} AiHitOverlaySlot;
STATIC_ASSERT(sizeof(AiHitOverlaySlot) == 0x08, "AiHitOverlaySlot size");

/* Sub-state for mission countdown timer entities (Mission_SpawnCountdownTimer / Mission_UpdateCountdownTimer). */
typedef struct AiCountdownData {
    u8 pad_00[0x04];             /* 0x00..0x03 */
    u8 digits[9];                /* 0x04..0x0C */
    u8 pad_0D[0x03];             /* 0x0D..0x0F */
    u8 flag_slot;                /* 0x10 */
    u8 trigger_value;            /* 0x11 */
} AiCountdownData;
STATIC_ASSERT(offsetof(AiCountdownData, digits) == 0x04, "AiCountdownData digits");
STATIC_ASSERT(offsetof(AiCountdownData, trigger_value) == 0x11, "AiCountdownData trigger_value");

/* Sub-state for HUD subtitle/rocket text entities (0x138 bytes). */
typedef struct AiHudMessageData {
    s32 model_entry;             /* 0x00 */
    AiOverlayElem *overlay;      /* 0x04 */
    Vec3f world_pos;             /* 0x08..0x13 */
    f32 fade_step;               /* 0x14 */
    s32 color_rgba;              /* 0x18 */
    u32 render_flags;            /* 0x1C */
    s32 room_ptr;                /* 0x20 */
    s32 priority;                /* 0x24 */
    f32 min_dist;                /* 0x28 */
    s32 style_param;             /* 0x2C */
    s16 duration_ticks;          /* 0x30 */
    u8 alignment_flag;           /* 0x32 */
    u8 player_idx;               /* 0x33 */
    u8 color_slot;               /* 0x34 */
    u8 channel;                  /* 0x35 */
    char text[0xFE];             /* 0x36..0x133 */
    u8 pad_134;                  /* 0x134 */
    u8 visibility_flag;          /* 0x135 */
    u8 block_input_flag;         /* 0x136 */
    u8 pad_137;                  /* 0x137 */
} AiHudMessageData;
AI_ASSERT_32_OFFSET(AiHudMessageData, overlay, 0x04, "AiHudMessageData overlay");
AI_ASSERT_32_OFFSET(AiHudMessageData, text, 0x36, "AiHudMessageData text");
AI_ASSERT_32_OFFSET(AiHudMessageData, visibility_flag, 0x135, "AiHudMessageData visibility_flag");
AI_ASSERT_32_OFFSET(AiHudMessageData, block_input_flag, 0x136, "AiHudMessageData block_input_flag");

/* Sub-state for pause banner entities. */
typedef struct AiPauseBannerData {
    AiOverlayElem *overlay;      /* 0x00 */
    f32 anim_phase;              /* 0x04 */
    s32 alpha_val;               /* 0x08 */
    s32 pad_0C;                  /* 0x0C */
    s16 timer_ticks;             /* 0x10 */
} AiPauseBannerData;
AI_ASSERT_32_OFFSET(AiPauseBannerData, timer_ticks, 0x10, "AiPauseBannerData timer_ticks");

/* Generic actor node used across AI, weapons, beams, decals, and HUD entities. */
typedef struct AiActor {
    struct AiActor *room_next;   /* 0x00 */
    struct AiActor *room_prev;   /* 0x04 */
    struct AiActor *all_next;    /* 0x08 */
    struct AiActor *all_prev;    /* 0x0C */
    struct AiActor *list_next;   /* 0x10 */
    struct AiActor *list_prev;   /* 0x14 */
    struct AiActor *owner;       /* 0x18 */
    struct AiActor *target;      /* 0x1C */
    AiRoomNode *room;            /* 0x20 */
    Vec3f pos;                   /* 0x24..0x2F */
    Vec3f prev_pos;              /* 0x30..0x3B */
    Vec3f rot;                   /* 0x3C..0x47 */
    Vec3f prev_rot;              /* 0x48..0x53 */
    f32 anim_time;               /* 0x54 */
    u32 model_flags;             /* 0x58 */
    s32 scale_fixed;             /* 0x5C */
    u32 flags;                   /* 0x60 */
    f32 anim_rate;               /* 0x64 */
    AiActorAnimState *anim_state;/* 0x68 */
    void *data;                  /* 0x6C */
    AiActorRig *rig;             /* 0x70 */
    f32 health;                  /* 0x74 */
    u16 type;                    /* 0x78 */
    s16 lifecycle_state;         /* 0x7A */
    s16 action_mode;             /* 0x7C */
    s8 team_or_slot;             /* 0x7E */
    u8 hand_side_flags;          /* 0x7F */
    u8 variant_id;               /* 0x80 */
    u8 hit_reaction_mode;        /* 0x81 */
    u8 alpha_byte;               /* 0x82 */
    u8 pad_83;                   /* 0x83 */
} AiActor;
AI_ASSERT_32_OFFSET(AiActor, room, 0x20, "AiActor room");
AI_ASSERT_32_OFFSET(AiActor, pos, 0x24, "AiActor pos");
AI_ASSERT_32_OFFSET(AiActor, rot, 0x3C, "AiActor rot");
AI_ASSERT_32_OFFSET(AiActor, anim_state, 0x68, "AiActor anim_state");
AI_ASSERT_32_OFFSET(AiActor, data, 0x6C, "AiActor data");
AI_ASSERT_32_OFFSET(AiActor, health, 0x74, "AiActor health");
AI_ASSERT_32_OFFSET(AiActor, type, 0x78, "AiActor type");
AI_ASSERT_32_OFFSET(AiActor, lifecycle_state, 0x7A, "AiActor lifecycle_state");
AI_ASSERT_32_OFFSET(AiActor, action_mode, 0x7C, "AiActor action_mode");

/* Camera state descriptor (gAi_CameraArray[player_idx]). */
typedef struct AiCameraState {
    u8 pad_00[0x10];             /* 0x00..0x0F */
    Vec3f world_pos;             /* 0x10..0x1B */
    u8 pad_1C[0x0C];             /* 0x1C..0x27 */
    Vec3f focus_pos;             /* 0x28..0x33 */
    f32 yaw_rad;                 /* 0x34 */
    f32 pitch_rad;               /* 0x38 */
    f32 roll_rad;                /* 0x3C */
    u8 pad_40[0x0C];             /* 0x40..0x4B */
    f32 fov_y;                   /* 0x4C */
    f32 aim_bias_x;              /* 0x50 */
    f32 aim_half_w;              /* 0x54 */
    f32 aim_bias_y;              /* 0x58 */
    f32 aim_half_h;              /* 0x5C */
    f32 view_scale_x;            /* 0x60 */
    f32 view_scale_y;            /* 0x64 */
    f32 aspect_x;                /* 0x68 */
    f32 aspect_y;                /* 0x6C */
    u8 pad_70[0x08];             /* 0x70..0x77 */
    f32 center_x;                /* 0x78 */
    f32 center_y;                /* 0x7C */
    f32 aspect_ratio;            /* 0x80 */
    u32 pad_84;                  /* 0x84 */
    f32 view_mat[9];             /* 0x88..0xAB */
    Vec3f view_trans;            /* 0xAC..0xB7 */
    u8 pad_B8[0x3C];             /* 0xB8..0xF3 */
    AiRoomNode *room;            /* 0xF4 */
    u8 pad_F8[0x04];             /* 0xF8..0xFB */
    s32 gadget_mode;             /* 0xFC */
    u32 cam_flags;               /* 0x100 */
    Vec3f autoaim_world_pos;     /* 0x104..0x10F */
    f32 autoaim_screen_x;        /* 0x110 */
    f32 autoaim_screen_y;        /* 0x114 */
    f32 pad_118;                 /* 0x118 */
    f32 autoaim_best_dist;       /* 0x11C */
    f32 shake_intensity;         /* 0x120 */
    f32 hurt_vignette;           /* 0x124 */
    u8 pad_128[0x04];            /* 0x128..0x12B */
    f32 death_zoom_dist;         /* 0x12C */
    f32 zoom_blend;              /* 0x130 */
    u32 pad_134;                 /* 0x134 */
    AiActor *owner_player;       /* 0x138 */
    u8 pad_13C[0x04];            /* 0x13C..0x13F */
    s16 viewport_slot;           /* 0x140 */
    u8 radar_mode;               /* 0x142 */
    u8 pad_143;                  /* 0x143 */
} AiCameraState;
AI_ASSERT_32_OFFSET(AiCameraState, yaw_rad, 0x34, "AiCameraState yaw_rad");
AI_ASSERT_32_OFFSET(AiCameraState, fov_y, 0x4C, "AiCameraState fov_y");
AI_ASSERT_32_OFFSET(AiCameraState, aim_half_w, 0x54, "AiCameraState aim_half_w");
AI_ASSERT_32_OFFSET(AiCameraState, aim_half_h, 0x5C, "AiCameraState aim_half_h");
AI_ASSERT_32_OFFSET(AiCameraState, center_x, 0x78, "AiCameraState center_x");
AI_ASSERT_32_OFFSET(AiCameraState, view_mat, 0x88, "AiCameraState view_mat");
AI_ASSERT_32_OFFSET(AiCameraState, view_trans, 0xAC, "AiCameraState view_trans");
AI_ASSERT_32_OFFSET(AiCameraState, cam_flags, 0x100, "AiCameraState cam_flags");
AI_ASSERT_32_OFFSET(AiCameraState, autoaim_world_pos, 0x104, "AiCameraState autoaim_world_pos");
AI_ASSERT_32_OFFSET(AiCameraState, autoaim_best_dist, 0x11C, "AiCameraState autoaim_best_dist");
AI_ASSERT_32_OFFSET(AiCameraState, shake_intensity, 0x120, "AiCameraState shake_intensity");
AI_ASSERT_32_OFFSET(AiCameraState, death_zoom_dist, 0x12C, "AiCameraState death_zoom_dist");
AI_ASSERT_32_OFFSET(AiCameraState, zoom_blend, 0x130, "AiCameraState zoom_blend");
AI_ASSERT_32_OFFSET(AiCameraState, owner_player, 0x138, "AiCameraState owner_player");
AI_ASSERT_32_OFFSET(AiCameraState, viewport_slot, 0x140, "AiCameraState viewport_slot");
AI_ASSERT_32_OFFSET(AiCameraState, radar_mode, 0x142, "AiCameraState radar_mode");

/* 12-byte crosshair element layout entry (gAi_CrosshairSlots). */
typedef struct AiCrosshairSlotDesc {
    s16 offset_x;                /* 0x00 */
    s16 offset_y;                /* 0x02 */
    u32 color_rgba;              /* 0x04 */
    u16 draw_flags;              /* 0x08 */
    u16 pad_0A;                  /* 0x0A */
} AiCrosshairSlotDesc;
STATIC_ASSERT(sizeof(AiCrosshairSlotDesc) == 0x0C, "AiCrosshairSlotDesc size");

/* 36-byte HUD icon/slot descriptor (4 entries starting at &gAi_HudWeaponIconDescs - 0x20). */
typedef struct AiHudWeaponIconDesc {
    u8 pad_00[0x12];             /* 0x00..0x11 */
    u8 icon_variant;             /* 0x12 */
    u8 pad_13[0x0D];             /* 0x13..0x1F */
    s16 model_id;                /* 0x20 */
    s16 pad_22;                  /* 0x22 */
} AiHudWeaponIconDesc;
STATIC_ASSERT(sizeof(AiHudWeaponIconDesc) == 0x24, "AiHudWeaponIconDesc size");

/* 12-byte mission prompt descriptor entry (gAi_MissionPrompts). */
typedef struct AiMissionPromptEntry {
    u8 check_type;               /* 0x00 */
    u8 triggered_flag;           /* 0x01 */
    u8 pad_02[2];                /* 0x02..0x03 */
    s32 *objective_ids[2];       /* 0x04..0x0B */
} AiMissionPromptEntry;
AI_ASSERT_32_SIZE(AiMissionPromptEntry, 0x0C, "AiMissionPromptEntry size");

/* 4-screen-quadrant coordinate pack (gAi_CopyScreenQuads). */
typedef struct AiScreenQuadTable {
    s16 x[4];                    /* 0x00..0x07 */
    s16 y[4];                    /* 0x08..0x0F */
} AiScreenQuadTable;
STATIC_ASSERT(sizeof(AiScreenQuadTable) == 0x10, "AiScreenQuadTable size");

/* 8-byte objective status record table entry (gAi_MpPlayerSlots). */
typedef struct AiObjectiveRecord {
    void *objective_def;         /* 0x00 */
    s8 status_code;              /* 0x04 */
    u8 pad_05[3];                /* 0x05..0x07 */
} AiObjectiveRecord;
AI_ASSERT_32_SIZE(AiObjectiveRecord, 0x08, "AiObjectiveRecord size");

/* 24-byte player briefing record slot (gAi_PlayerSessionSlots). */
typedef struct AiPlayerSessionSlot {
    u32 character_id;            /* 0x00 */
    u8 max_health_byte;          /* 0x04 (801001A0) */
    u8 pad_05[0x13];             /* 0x05..0x17 */
} AiPlayerSessionSlot;
STATIC_ASSERT(sizeof(AiPlayerSessionSlot) == 0x18, "AiPlayerSessionSlot size");

/* 12-byte character preset flags entry (gAi_CharHealthTier). */
typedef struct AiCharacterPresetEntry {
    u16 preset_flags;            /* 0x00 */
    u8 pad_02[0x0A];             /* 0x02..0x0B */
} AiCharacterPresetEntry;
STATIC_ASSERT(sizeof(AiCharacterPresetEntry) == 0x0C, "AiCharacterPresetEntry size");

/* 32-byte per-player HUD/radar slot block (gAi_MissionHudBlock, stride 0xA0). */
typedef struct AiPlayerMissionHudBlock {
    u8 hide_hud_flag;            /* 0x00 (8011508B) */
    u8 show_crosshair;           /* 0x01 (8011508C) */
    u8 show_health_bars;         /* 0x02 (8011508D) */
    u8 pad_03;                   /* 0x03 (8011508E) */
    u8 show_ammo;                /* 0x04 (8011508F) */
    u8 pad_05;                   /* 0x05 (80115090) */
    u8 prompt_mode;              /* 0x06 (80115091) */
    u8 pad_07[0x99];             /* 0x07..0x9F */
} AiPlayerMissionHudBlock;
STATIC_ASSERT(sizeof(AiPlayerMissionHudBlock) == 0xA0, "AiPlayerMissionHudBlock size");

/* 16-byte radar/viewport slot entry (gStageMenu_PrimaryCameraSlot, gMenu_QueueHudMsg, etc.). */
typedef struct AiHudColorTable {
    s32 colors[4][7];            /* 0x1C bytes per player */
} AiHudColorTable;

/* === Typed inline ABI & global accessors (keeps all pointer/rodata casts out of .c) === */

/* Ladder mount volume descriptor returned in out_room by Collision_MoveActorWithCollision. */
typedef struct AiLadderVolume {
    u8 pad_00[0x24];             /* 0x00..0x23 */
    Vec3f pos;                   /* 0x24..0x2F */
    u8 pad_30[0x04];             /* 0x30..0x33 */
    f32 facing_yaw_rad;          /* 0x34 */
    u8 pad_38[0x0C];             /* 0x38..0x43 */
    f32 center_y;                /* 0x44 */
    u8 pad_48[0x04];             /* 0x48..0x4B */
    f32 half_height;             /* 0x4C */
} AiLadderVolume;
STATIC_ASSERT(offsetof(AiLadderVolume, pos) == 0x24, "AiLadderVolume pos");
STATIC_ASSERT(offsetof(AiLadderVolume, facing_yaw_rad) == 0x34, "AiLadderVolume facing_yaw_rad");
STATIC_ASSERT(offsetof(AiLadderVolume, center_y) == 0x44, "AiLadderVolume center_y");
STATIC_ASSERT(offsetof(AiLadderVolume, half_height) == 0x4C, "AiLadderVolume half_height");

/* Shared 32-bit word union for collision ground plane buffers passed to s32 or void pointer APIs. */
typedef union AiPlaneWord {
    f32 f;
    s32 i;
} AiPlaneWord;

/* Ski/vehicle mount state attached to AiPlayerData::mount_actor (+0xB8). */
typedef struct AiSkiMount {
    u8 pad_00[0x30];             /* 0x00..0x2F */
    f32 ground_plane[4];         /* 0x30..0x3F */
    u8 pad_40[0x0C];             /* 0x40..0x4B */
    f32 speed;                   /* 0x4C */
    u8 pad_50[0x44];             /* 0x50..0x93 */
    s16 mount_flags;             /* 0x94 */
    u8 pad_96[0x02];             /* 0x96..0x97 */
} AiSkiMount;
AI_ASSERT_32_OFFSET(AiSkiMount, ground_plane, 0x30, "AiSkiMount ground_plane");
AI_ASSERT_32_OFFSET(AiSkiMount, speed, 0x4C, "AiSkiMount speed");
AI_ASSERT_32_OFFSET(AiSkiMount, mount_flags, 0x94, "AiSkiMount mount_flags");

/* Dropped weapon pickup physics payload (dropped_actor->data, +0x6C). */
typedef struct AiDroppedWeaponData {
    u8 pad_00[0x0C];             /* 0x00..0x0B */
    Vec3f vel;                   /* 0x0C..0x17 */
    s32 lifetime_ticks;          /* 0x18 */
    u8 pad_1C[0x11];             /* 0x1C..0x2C */
    u8 despawn_flag;             /* 0x2D */
    u8 pad_2E;                   /* 0x2E */
    u8 bounce_flag;              /* 0x2F */
    s16 spin_timer;              /* 0x30 */
    u8 pad_32[0x02];             /* 0x32..0x33 */
} AiDroppedWeaponData;
STATIC_ASSERT(offsetof(AiDroppedWeaponData, vel) == 0x0C, "AiDroppedWeaponData vel");
STATIC_ASSERT(offsetof(AiDroppedWeaponData, spin_timer) == 0x30, "AiDroppedWeaponData spin_timer");

/* Door/switch sub-state payload (room_actor->data when type is DOOR or SWITCH). */
typedef struct AiDoorOrSwitchData {
    u8 pad_00[0x2C];             /* 0x00..0x2B */
    u32 interact_flags;          /* 0x2C */
    u8 pad_30[0x04];             /* 0x30..0x33 */
    u16 lock_state;              /* 0x34 */
    u8 pad_36[0x14];             /* 0x36..0x49 */
    u8 door_behavior;            /* 0x4A */
    u8 pad_4B;                   /* 0x4B */
} AiDoorOrSwitchData;
STATIC_ASSERT(offsetof(AiDoorOrSwitchData, interact_flags) == 0x2C, "AiDoorOrSwitchData interact_flags");
STATIC_ASSERT(offsetof(AiDoorOrSwitchData, lock_state) == 0x34, "AiDoorOrSwitchData lock_state");
STATIC_ASSERT(offsetof(AiDoorOrSwitchData, door_behavior) == 0x4A, "AiDoorOrSwitchData door_behavior");

static inline AiDoorOrSwitchData *Ai_AsDoorData(void *ptr) {
    return (AiDoorOrSwitchData *)ptr;
}

static inline AiDroppedWeaponData *Ai_AsDroppedWeaponData(void *ptr) {
    return (AiDroppedWeaponData *)ptr;
}

static inline AiWeaponDef *Ai_AimPtrAsWeaponDef(f32 *ptr) {
    return (AiWeaponDef *)(void *)ptr;
}

static inline f32 *Ai_WeaponDefAsAimPtr(AiWeaponDef *def) {
    return (f32 *)(void *)def;
}

static inline s32 Ai_PtrAsS32Val(const void *ptr) {
    return (s32)(uintptr_t)ptr;
}

static inline AiSkiMount *Ai_AsSkiMount(void *ptr) {
    return (AiSkiMount *)ptr;
}

static inline Vec3f *Ai_GetAimCachePos(s32 player_idx) {
    return (Vec3f *)((u8 *)&gAimCachePos + (player_idx * 0xC));
}

static inline u16 **Ai_GetMountTrackWalkerPtr(AiPlayerData *data) {
    return (u16 **)(void *)&data->mount_actor;
}

static inline AiCameraState *Ai_AsCamera(void *ptr) {
    return (AiCameraState *)ptr;
}

static inline AiGuardAiData *Ai_AsGuardAiData(void *ptr) {
    return (AiGuardAiData *)ptr;
}

static inline AiBeamRig *Ai_AsBeamRig(void *ptr) {
    return (AiBeamRig *)ptr;
}

static inline AiDecalModel *Ai_AsDecalModel(void *ptr) {
    return (AiDecalModel *)ptr;
}

static inline AiImpactHitInfo *Ai_AsImpactHitInfo(void *ptr) {
    return (AiImpactHitInfo *)ptr;
}

static inline AiTimerSpawnDef *Ai_AsTimerSpawnDef(void *ptr) {
    return (AiTimerSpawnDef *)ptr;
}

static inline AiObjectiveItemDef *Ai_AsObjectiveDef(void *ptr) {
    return (AiObjectiveItemDef *)ptr;
}

static inline AiMissionPromptDef *Ai_AsMissionPromptDef(void *ptr) {
    return (AiMissionPromptDef *)ptr;
}

static inline AiWeaponInventorySlot *Ai_GetWeaponSlot(AiPlayerData *player_data, s32 weapon_id) {
    u8 *base = (u8 *)&player_data->weapons[0];
    return (AiWeaponInventorySlot *)(base + (weapon_id * (s32)sizeof(AiWeaponInventorySlot)));
}

static inline AiActor *Ai_AsActor(void *ptr) {
    return (AiActor *)ptr;
}

static inline AiPlayerData *Ai_AsPlayerData(void *ptr) {
    return (AiPlayerData *)ptr;
}

static inline AiOverlayElem *Ai_AsOverlay(void *ptr) {
    return (AiOverlayElem *)ptr;
}

static inline AiRoomNode *Ai_AsRoomNode(void *ptr) {
    return (AiRoomNode *)ptr;
}

static inline AiBeamData *Ai_AsBeamData(void *ptr) {
    return (AiBeamData *)ptr;
}

static inline AiCountdownData *Ai_AsCountdownData(void *ptr) {
    return (AiCountdownData *)ptr;
}

static inline AiHudMessageData *Ai_AsHudMessageData(void *ptr) {
    return (AiHudMessageData *)ptr;
}

static inline AiPauseBannerData *Ai_AsPauseBannerData(void *ptr) {
    return (AiPauseBannerData *)ptr;
}

static inline AiWeaponDef *Ai_GetWeaponDef(s32 weapon_id) {
    AiWeaponDef *table = (AiWeaponDef *)&gAi_WeaponDef;
    return &table[weapon_id];
}

static inline AiWeaponSlotEntry *Ai_GetWeaponSlotTable(void) {
    return (AiWeaponSlotEntry *)&gAi_WeaponSlotTable;
}

static inline AiCameraState **Ai_GetCameraArray(void) {
    return (AiCameraState **)&gAi_CameraArray;
}

static inline AiCameraState *Ai_GetCamera(s32 player_idx) {
    return Ai_GetCameraArray()[player_idx];
}

static inline AiCollisionTri *Ai_GetHitTri(void) {
    return (AiCollisionTri *)(uintptr_t)gAi_HitTri;
}

static inline AiActor *Ai_GetGrappleTargetActor(void) {
    return (AiActor *)(uintptr_t)gAi_GrappleTargetActor;
}

static inline AiActor *Ai_GetMainPlayerActor(void) {
    return (AiActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline AiActor *Ai_GetRemoteHazardActor(void) {
    return (AiActor *)(uintptr_t)gAi_RemoteHazardActor;
}

static inline AiActor *Ai_GetGuardListSlot(s32 index) {
    AiActor **slots = (AiActor **)&gAi_GuardListSlot;
    return slots[index];
}

static inline AiOverlayElem **Ai_GetProjectileHudSlots(void) {
    return (AiOverlayElem **)&gAi_ProjectileHudSlots;
}

static inline AiCrosshairSlotDesc *Ai_GetCrosshairSlots(void) {
    return (AiCrosshairSlotDesc *)&gAi_CrosshairSlots;
}

static inline AiHudWeaponIconDesc *Ai_GetHudWeaponIconDescs(void) {
    return (AiHudWeaponIconDesc *)((u8 *)&gAi_HudWeaponIconDescs - 0x20);
}

static inline u8 *Ai_GetHudWeaponIconVariantByte(void) {
    return (u8 *)&gAi_HudWeaponIconVariantByte;
}

static inline AiMissionPromptEntry *Ai_GetMissionPrompts(void) {
    return (AiMissionPromptEntry *)&gAi_MissionPrompts;
}

static inline AiPlayerMissionHudBlock *Ai_GetMissionHudBlock(s32 player_idx) {
    AiPlayerMissionHudBlock *blocks = (AiPlayerMissionHudBlock *)&gAi_MissionHudBlock;
    return &blocks[player_idx];
}

static inline s16 *Ai_GetMoveAnimClipTable(void) {
    return (s16 *)&gAi_MoveAnimClipTable;
}

static inline u8 *Ai_GetWeaponDisplayIconIds(void) {
    return (u8 *)&gAi_WeaponDisplayIconIds;
}

static inline u16 *Ai_GetHudTextSlotFlags(void) {
    return (u16 *)&gAi_HudTextSlotFlags;
}

static inline AiHitOverlaySlot *Ai_GetHitDirectionOverlayEntries(void) {
    return (AiHitOverlaySlot *)&gAi_HitDirectionOverlayEntries;
}

static inline u8 *Ai_GetSurfaceDamageTable(void) {
    return (u8 *)&gAi_SurfaceDamageTable;
}

static inline u32 *Ai_GetRocketHudColors(void) {
    return (u32 *)&gAi_RocketHudColors;
}

static inline u32 *Ai_GetRocketHudBlinkColors(void) {
    return (u32 *)&gAi_RocketHudBlinkColors;
}

static inline s16 *Ai_GetRocketStatusPalette(void) {
    return &gAi_RocketStatusPalette;
}

static inline AiOverlayElem *Ai_GetRocketHudDesc(void) {
    return (AiOverlayElem *)((u8 *)&gAi_RocketStatusPalette - 0x20);
}

static inline f32 *Ai_GetGlobalVec3(u32 *base) {
    return (f32 *)base;
}

static inline f32 Ai_GetConstF32(const char *sym) {
    f32 val;
    memcpy(&val, sym, sizeof(f32));
    return val;
}

static inline f32 Ai_GetCameraFovScale(void) {
    return Ai_GetConstF32(kStr_C_0740);
}

static inline void Ai_SetCameraFovScale(f32 val) {
    memcpy((void *)(uintptr_t)kStr_C_0740, &val, sizeof(f32));
}

static inline void Ai_WriteDecalSurfaceWord(u32 val) {
    memcpy(gAi_DecalSurfaceWord, &val, sizeof(u32));
}

static inline f32 Ai_S32ToF32(s32 val) {
    f32 f;
    memcpy(&f, &val, sizeof(f32));
    return f;
}

static inline f32 Ai_GetTurretYaw(const AiPlayerData *data) {
    return Ai_S32ToF32(data->burst_remaining);
}

static inline void Ai_SetOverlayLayerMode(AiOverlayElem *elem, u32 mode_bits) {
    u32 word;
    memcpy(&word, &elem->height_or_stride, sizeof(u32));
    word = (word & ~0xFCU) | mode_bits;
    memcpy(&elem->height_or_stride, &word, sizeof(u32));
}

static inline s32 Ai_Strlen(const void *s) {
    return (s32)strlen((const char *)s);
}

static inline void Ai_Strcpy(void *dst, const void *src) {
    strcpy((char *)dst, (const char *)src);
}

static inline void Ai_Strcat(void *dst, const void *src) {
    strcat((char *)dst, (const char *)src);
}

static inline void Ai_Memcpy(void *dst, const void *src, size_t n) {
    memcpy(dst, src, n);
}

static inline void Ai_Memset(void *dst, s32 c, size_t n) {
    memset(dst, c, n);
}

static inline void Ai_Strupr(void *s) {
    char *p = (char *)s;
    while (*p != '\0') {
        *p = (char)toupper((u8)*p);
        p += 1;
    }
}

static inline u8 *Ai_GetStringCharTypeTable(void) {
    return (u8 *)(uintptr_t)gAi_StringCharTypeTable;
}

static inline AiBriefingSlot **Ai_GetBriefingBankPtrs(void) {
    return (AiBriefingSlot **)(void *)&gAi_BriefingBankPtrs;
}

static inline s32 *Ai_GetBriefingRomTables(void) {
    return &gAi_BriefingRomTables;
}

static inline s32 Ai_GetRomBaseAddr(void) {
    return (s32)(uintptr_t)&gRom_AiDataBankStart;
}

static inline void Ai_SetMissionHudTeamColor(u8 player_idx, s32 color_slot, s32 rgba) {
    s32 *base = (s32 *)&gAi_HudTeamColor;
    base[player_idx * 7 + color_slot] = rgba;
}

static inline void Ai_IncrementMissionHudCounter(u8 player_idx, s32 color_slot) {
    s32 *base = (s32 *)&gAi_HudTeamColor;
    base[player_idx * 7 + color_slot] += 1;
}

static inline void Ai_IncrementRadarCounter(u8 player_idx, s32 color_slot) {
    s32 *base = (s32 *)&gAi_RadarTeamColor;
    base[player_idx * 7 + color_slot] += 1;
}

static inline AiActor **Ai_GetActiveGuardsSlotBase(void) {
    return (AiActor **)&gAi_GuardListSlot;
}

static inline AiActor **Ai_GetMpPlayerSlots(void) {
    return (AiActor **)&gAi_MpPlayerSlots;
}

static inline s8 *Ai_GetMpPlayerResultFlags(void) {
    return (s8 *)&gAi_MpPlayerResultFlags;
}

static inline void Ai_MaskCameraVisFlags(s32 index_offset, u8 mask) {
    u8 *base = gAi_MaskCameraVisFlags;
    base[index_offset] &= mask;
}

static inline void Ai_SetCameraVisFlags(s32 index_offset, u8 bits) {
    u8 *base = gAi_MaskCameraVisFlags;
    base[index_offset] |= bits;
}

static inline s32 *Ai_GetExplosionPlayerBits(void) {
    return (s32 *)gAi_ExplosionPlayerBits;
}

static inline s32 Ai_F32ToS32(f32 f) {
    s32 v;
    memcpy(&v, &f, sizeof(s32));
    return v;
}

static inline void *Ai_F32ToPtr(f32 f) {
    u32 bits;
    memcpy(&bits, &f, sizeof(u32));
    return (void *)(uintptr_t)bits;
}

static inline f32 Ai_PtrToF32(const void *ptr) {
    u32 bits = (u32)(uintptr_t)ptr;
    f32 f;
    memcpy(&f, &bits, sizeof(f32));
    return f;
}

static inline s8 Ai_PtrToS8Flag(const void *ptr) {
    return (ptr != NULL) ? (s8)(uintptr_t)ptr : 0;
}

static inline u16 *Ai_Vec3AsU16Pos(Vec3f *pos) {
    return (u16 *)(void *)pos;
}

static inline void **Ai_RoomAsActorSlotPtr(AiRoomNode *room) {
    return (void **)room;
}

static inline void **Ai_RoomPtrAsDoublePtr(AiRoomNode **room) {
    return (void **)room;
}

static inline void **Ai_ActorPtrAsVoidPtrAddr(AiActor **actor) {
    return (void **)actor;
}

static inline void **Ai_AsVoidPtrSlot(void *ptr) {
    return (void **)ptr;
}

static inline s32 *Ai_F32ToS32Ptr(f32 f) {
    u32 bits;
    memcpy(&bits, &f, sizeof(u32));
    return (s32 *)(uintptr_t)bits;
}

static inline void **Ai_S32ToVoidPtrPtr(s32 v) {
    return (void **)(uintptr_t)(u32)v;
}

static inline void **Ai_GetHitTriVoidAddr(void) {
    return (void **)&gAi_HitTri;
}

static inline u32 Ai_GetPlayerHitZone(const AiPlayerData *pd) {
    return (u32)((pd->hit_zone_nibble >> 4) & 0xFU);
}

static inline void Ai_SetPlayerHitZone(AiPlayerData *pd, u32 zone) {
    pd->hit_zone_nibble = (u8)((pd->hit_zone_nibble & 0x0FU) | ((zone & 0xFU) << 4));
}

static inline void Ai_SetHitTri(AiCollisionTri *tri) {
    gAi_HitTri = (u32)(uintptr_t)tri;
}

static inline AiActorModelBounds *Ai_AsModelBounds(void *ptr) {
    return (AiActorModelBounds *)ptr;
}

static inline AiActor *Ai_GetCrushDoorActor(void) {
    return (AiActor *)(OpaquePtr)(uintptr_t)(u32)(gAi_CrushDoorActor);
}

static inline f32 Ai_GetAutoAimMinDist(void) {
    return Ai_GetConstF32(kStr_A_7C98);
}

static inline f32 Ai_GetAutoAimMaxRange(void) {
    return kConstFloat_Player_7C9C;
}

static inline Vec3f *Ai_GetZeroVec3Const(void) {
    return (Vec3f *)&gAi_ZeroVec3Const;
}

static inline AiLadderVolume *Ai_AsLadderVolume(void *ptr) {
    return (AiLadderVolume *)ptr;
}

static inline AiBeamVertex *Ai_AsBeamVertex(void *ptr) {
    return (AiBeamVertex *)ptr;
}

static inline AiBeamVertex *Ai_BeamF32AsVertex(f32 *ptr) {
    return (AiBeamVertex *)(void *)ptr;
}

static inline u8 *Ai_GetMissionFlagTable(void) {
    return (u8 *)&gAi_MissionFlagTable;
}

static inline AiPlayerSessionSlot *Ai_GetPlayerSessionSlots(void) {
    return (AiPlayerSessionSlot *)&gAi_PlayerSessionSlots;
}

static inline AiCameraState *Ai_GetMainHudCam(void) {
    return (AiCameraState *)(OpaquePtr)(uintptr_t)(u32)((s32)gAi_MainHudCam);
}

static inline u8 *Ai_GetSubtitleFallbackText(void) {
    return (u8 *)&gAi_SubtitleFallbackText;
}

static inline const char *Ai_GetSubtitleJoinStr(void) {
    return (const char *)&gAi_SubtitleJoinStr;
}

static inline const char *Ai_GetHudBlankSpaceStr(void) {
    return (const char *)&gAi_HudBlankSpaceStr;
}

static inline u16 *Ai_GetDecalCmdStream(void) {
    return (u16 *)&gAi_DecalCmdStream;
}

static inline void *Ai_GetWorldRootPtr(void) {
    return (OpaquePtr)(uintptr_t)(u32)(gAi_WorldRootPtr);
}

static inline AiObjectiveRecord *Ai_GetObjectiveRecords(void) {
    return (AiObjectiveRecord *)&gAi_MpPlayerSlots;
}

static inline u8 Ai_GetCharHealthTier(s32 player_idx) {
    u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)player_idx);
    AiPlayerSessionSlot *slots = (AiPlayerSessionSlot *)&gAi_PlayerSessionSlots;
    const u8 *preset_bytes = (const u8 *)&gAi_CharHealthTier;
    return preset_bytes[slots[remapped].character_id * (u32)sizeof(AiCharacterPresetEntry)];
}

static inline void Ai_SetCamSlot(s32 slot_idx, AiCameraState *cam) {
    Ai_GetCameraArray()[slot_idx] = cam;
}

static inline s8 *Ai_AsS8Ptr(void *ptr) {
    return (s8 *)ptr;
}

static inline u8 *Ai_AsU8Ptr(void *ptr) {
    return (u8 *)ptr;
}

static inline char *Ai_AsCharPtr(void *ptr) {
    return (char *)ptr;
}

static inline s32 *Ai_AsS32Ptr(void *ptr) {
    return (s32 *)ptr;
}

static inline void Ai_FormatInt(char *dst, s32 val) {
    sprintf(dst, "%d", val);
}

static inline void Ai_FormatStr(char *dst, void *str_ptr) {
    sprintf(dst, "%s", (const char *)str_ptr);
}

static inline u16 *Ai_GetBuildBufVertsU16(AiBeamVertexBuildBuf *buf) {
    return (u16 *)(void *)&buf->verts[0];
}

static inline u16 *Ai_GetBuildBufColorsU16(AiBeamVertexBuildBuf *buf) {
    return (u16 *)(void *)&buf->rgba[0];
}

static inline u16 *Ai_GetBuildBufBaseU16(AiBeamVertexBuildBuf *buf) {
    return (u16 *)(void *)buf;
}

static inline void Ai_ResetActorClipAndStart(AiActor *actor, u16 clip_id) {
    actor->anim_state->clip_id = 0;
    Anim_StartActorClip(actor, (s16)clip_id);
}

static inline void Ai_CopyScreenQuads(AiScreenQuadTable *dst) {
    const AiScreenQuadTable *src = (const AiScreenQuadTable *)&gAi_CopyScreenQuads;
    *dst = *src;
}

static inline s32 Ai_GetCharPresetFlags(s32 player_idx) {
    u16 remapped = (u16)TwineStageLookup_RemapIndex((u16)player_idx);
    AiPlayerSessionSlot *slots = (AiPlayerSessionSlot *)&gAi_PlayerSessionSlots;
    AiCharacterPresetEntry *presets = (AiCharacterPresetEntry *)&gAi_CharHealthTier;
    return (s32)presets[slots[remapped].character_id].preset_flags;
}

static inline s32 Ai_GetHudTeamColor(u8 player_idx, u8 color_slot) {
    s32 *base = (s32 *)&gAi_HudTeamColor;
    return base[player_idx * 7 + color_slot];
}

static inline s32 Ai_GetRadarTeamColor(u8 player_idx, u8 color_slot) {
    s32 *base = (s32 *)&gAi_RadarTeamColor;
    return base[player_idx * 7 + color_slot];
}

static inline void Ai_PlayWeaponSfx(AiActor *actor, u16 sfx_id) {
    if (actor->type == AI_ACTOR_KIND_GUARD) {
        Sfx_PlayAtPosById((s32)sfx_id, Ai_Vec3AsU16Pos(&actor->pos));
    } else {
        Sfx_PlayUiSound((s32)sfx_id);
    }
}

static inline s32 Ai_ClampS32(s32 value, s32 min_val, s32 max_val) {
    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }
    return value;
}

static inline f32 Ai_ClampF32(f32 value, f32 min_val, f32 max_val) {
    if (value < min_val) {
        return min_val;
    }
    if (value > max_val) {
        return max_val;
    }
    return value;
}


/* Shared internal helpers/state across split subsystem modules. */
void Ai_StopVoiceIfActive(AiPlayerData *player_data);
void Ai_TriggerInstantKill(AiActor *actor);
f32 Ai_ClampStickAxis(f32 value, f32 limit);
s32 Ai_IsNearZeroInput(f32 val);
f32 Ai_ApplyStickyAxisStep(f32 target_val, f32 cur_val, f32 rate, f32 deadzone, f32 clamp_limit);
void Ai_ApplyCollisionStep(void *room, AiActor *actor, s32 step_flags, s32 *out_a, void **out_b, void **out_c, s32 *out_surface_flags, void **out_hit_tri);

#endif /* AI_GUARD_AI_AND_GADGETS_H */
