#ifndef CORE_LISTS_AND_POOLS_H
#define CORE_LISTS_AND_POOLS_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

typedef void (*TwineVoidFn)(void);
typedef void (*TwineActorUpdateFn)(void *actor);
typedef s32 (*TwineStruprFn)(char *str);

typedef enum TwineActorType {
    TWINE_ACTOR_TYPE_NONE = 0,
    TWINE_ACTOR_TYPE_GUARD = 1,
    TWINE_ACTOR_TYPE_PLAYER = 2,
    TWINE_ACTOR_TYPE_PARTNER = 3,
    TWINE_ACTOR_TYPE_RESERVED_4 = 4,
    TWINE_ACTOR_TYPE_RESERVED_5 = 5,
    TWINE_ACTOR_TYPE_RESERVED_6 = 6,
    TWINE_ACTOR_TYPE_RESERVED_7 = 7,
    TWINE_ACTOR_TYPE_PICKUP = 0xB,
    TWINE_ACTOR_TYPE_PROP = 0x1F,
    TWINE_ACTOR_TYPE_PROJECTILE = 0x24,
    TWINE_ACTOR_TYPE_STAGE_MENU = 0x25,
    TWINE_ACTOR_TYPE_VEHICLE = 0x30,
    TWINE_ACTOR_TYPE_DOOR = 0x3B,
    TWINE_ACTOR_TYPE_HOMING_MISSILE = 0x3D,
    TWINE_ACTOR_TYPE_EFFECT = 0x46,
    TWINE_ACTOR_TYPE_SCRIPTED_GUARD = 0x4C,
    TWINE_ACTOR_TYPE_MP_PLAYER = 0x4D,
    TWINE_ACTOR_TYPE_TURRET = 0x50,
    TWINE_ACTOR_TYPE_ITEM_PICKUP = 0x5A,
    TWINE_ACTOR_TYPE_CUTSCENE_PLAYER = 0x61
} TwineActorType;

typedef enum TwinePickupSubState {
    TWINE_PICKUP_STATE_IDLE = 0,
    TWINE_PICKUP_STATE_COLLECTED = 1,
    TWINE_PICKUP_STATE_DONE = 2
} TwinePickupSubState;

typedef enum TwinePickupKind {
    TWINE_PICKUP_KIND_AMMO = 4,
    TWINE_PICKUP_KIND_ARMOR = 5,
    TWINE_PICKUP_KIND_KEYCARD = 10,
    TWINE_PICKUP_KIND_WEAPON = 11,
    TWINE_PICKUP_KIND_GADGET = 12,
    TWINE_PICKUP_KIND_OBJECTIVE_ITEM = 13,
    TWINE_PICKUP_KIND_HEALTH = 16,
    TWINE_PICKUP_KIND_BRIEFCASE = 17
} TwinePickupKind;

typedef enum TwineFontId {
    TWINE_FONT_SMALL = 0,
    TWINE_FONT_STANDARD = 1,
    TWINE_FONT_LARGE = 2,
    TWINE_FONT_TITLE = 3,
    TWINE_FONT_MONO = 4
} TwineFontId;

typedef enum TwineFontFlagMask {
    TWINE_FONT_FLAG_MASK = 0x840,
    TWINE_FONT_FLAG_SMALL = 0x40,
    TWINE_FONT_FLAG_LARGE = 0x800,
    TWINE_FONT_FLAG_TITLE = 0x840
} TwineFontFlagMask;

typedef enum TwineGlyphControlCode {
    TWINE_GLYPH_CTRL_01 = 1,
    TWINE_GLYPH_CTRL_02 = 2,
    TWINE_GLYPH_WRAP_WIDTH_3 = 3,
    TWINE_GLYPH_WRAP_WIDTH_4 = 4,
    TWINE_GLYPH_CTRL_05 = 5,
    TWINE_GLYPH_CTRL_06 = 6,
    TWINE_GLYPH_CTRL_07 = 7,
    TWINE_GLYPH_TAB = 9,
    TWINE_GLYPH_NEWLINE = 10,
    TWINE_GLYPH_SPACE = 32
} TwineGlyphControlCode;

typedef enum TwineProjectileFlightState {
    TWINE_MISSILE_STATE_ALIGN_ONLY = 0,
    TWINE_MISSILE_STATE_ARMING = 1,
    TWINE_MISSILE_STATE_START_BURN_A = 2,
    TWINE_MISSILE_STATE_CRUISE_A = 3,
    TWINE_MISSILE_STATE_FLARE_A = 4,
    TWINE_MISSILE_STATE_RESET = 5,
    TWINE_MISSILE_STATE_START_BURN_B = 6,
    TWINE_MISSILE_STATE_CRUISE_B = 7,
    TWINE_MISSILE_STATE_REARM = 8
} TwineProjectileFlightState;

typedef enum TwineMenuStageOptionCode {
    TWINE_MENU_OPT_0 = 0,
    TWINE_MENU_OPT_1 = 1,
    TWINE_MENU_OPT_2 = 2,
    TWINE_MENU_OPT_3 = 3,
    TWINE_MENU_OPT_4 = 4,
    TWINE_MENU_OPT_5 = 5,
    TWINE_MENU_OPT_10 = 10,
    TWINE_MENU_OPT_15 = 15,
    TWINE_MENU_OPT_20 = 20,
    TWINE_MENU_OPT_25 = 25
} TwineMenuStageOptionCode;

typedef enum TwineDifficultyIndex {
    TWINE_DIFF_007 = 0,
    TWINE_DIFF_AGENT = 1,
    TWINE_DIFF_SECRET_AGENT = 2,
    TWINE_DIFF_UNLOCK_A = 3,
    TWINE_DIFF_CLASSIC = 4,
    TWINE_DIFF_UNLOCK_B = 5,
    TWINE_DIFF_SPECIAL_A = 6,
    TWINE_DIFF_SPECIAL_B = 7,
    TWINE_DIFF_UNLOCK_C = 8
} TwineDifficultyIndex;

typedef enum TwineMenuTimerPreset {
    TWINE_TIMER_OFF_0 = 0,
    TWINE_TIMER_OFF_1 = 1,
    TWINE_TIMER_OFF_2 = 2,
    TWINE_TIMER_OFF_3 = 3,
    TWINE_TIMER_OFF_4 = 4,
    TWINE_TIMER_OFF_5 = 5,
    TWINE_TIMER_10 = 6,
    TWINE_TIMER_15 = 7,
    TWINE_TIMER_20 = 8,
    TWINE_TIMER_25 = 9,
    TWINE_TIMER_30 = 10
} TwineMenuTimerPreset;

typedef enum TwineMissionSlotStatus {
    TWINE_SLOT_STATUS_0 = 0,
    TWINE_SLOT_STATUS_1 = 1,
    TWINE_SLOT_STATUS_2 = 2,
    TWINE_SLOT_STATUS_3 = 3,
    TWINE_SLOT_STATUS_4 = 4,
    TWINE_SLOT_STATUS_5 = 5
} TwineMissionSlotStatus;

typedef enum TwineStageSetupMode {
    TWINE_STAGE_MODE_SINGLE = 0,
    TWINE_STAGE_MODE_DUAL = 1
} TwineStageSetupMode;

typedef enum TwineStageId {
    TWINE_STAGE_COURIER = 1,
    TWINE_STAGE_KING_RANSOM = 2,
    TWINE_STAGE_THAMES_CHASE = 11,
    TWINE_STAGE_UNDERGROUND_LAIR = 16,
    TWINE_STAGE_COLD_RECEPTION = 18,
    TWINE_STAGE_NIGHT_WATCH = 20,
    TWINE_STAGE_MASQUERADE = 25,
    TWINE_STAGE_CITY_OF_WALKWAYS_1 = 28,
    TWINE_STAGE_CITY_OF_WALKWAYS_2 = 29,
    TWINE_STAGE_TURNCOAT = 33,
    TWINE_STAGE_FALLING_OUT = 34,
    TWINE_STAGE_MIDNIGHT_DEPARTURE = 38,
    TWINE_STAGE_MELTDOWN = 40,
    TWINE_STAGE_A_NEW_DAY = 41
} TwineStageId;

typedef enum TwinePauseDiffMode {
    TWINE_PAUSE_DIFF_EASY = 2,
    TWINE_PAUSE_DIFF_MEDIUM = 3,
    TWINE_PAUSE_DIFF_HARD = 4,
    TWINE_PAUSE_DIFF_EXTRA_A = 5,
    TWINE_PAUSE_DIFF_EXTRA_B = 6,
    TWINE_PAUSE_DIFF_SPECIAL = 7
} TwinePauseDiffMode;

typedef struct TwineOverlayNode {
    struct TwineOverlayNode *next;
    struct TwineOverlayNode *prev;
    u32 pad_08[2];
    s32 color_or_state;
    s32 pos_y_or_flags;
    s32 text_ptr;
    s16 text_len;
    u16 text_flags;
    u16 coord_x;
    s16 coord_y;
    u16 default_width;
    u16 width;
    u32 style_flags;
} TwineOverlayNode;

typedef struct TwineOverlayLayoutDesc {
    s32 pos_x;
    s32 pos_y;
    u32 align_packed;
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
} TwineOverlayLayoutDesc;

typedef struct TwinePairListNode {
    struct TwinePairListNode *next;
    struct TwinePairListNode *prev;
} TwinePairListNode;

typedef struct TwineActorAnimState {
    u8 pad_00[0x34];
    f32 playback_speed;
    u8 pad_38[0x6A];
    s16 queued_clip;
} TwineActorAnimState;

typedef struct TwineRoomPortal {
    struct TwineRoomPortal *next;
    u32 pad_04;
    struct TwineRoomActorList *room_actors;
} TwineRoomPortal;

typedef struct TwineRoomInfo {
    u8 pad_00[0x58];
    TwineRoomPortal *portals;
    u32 pad_5C;
    u16 visit_stamp;
} TwineRoomInfo;

typedef struct TwineRoomActorList {
    struct TwineActor *head;
    u8 pad_04[0x1C];
    TwineRoomInfo *room_info;
} TwineRoomActorList;

typedef struct TwineCollisionHit {
    u8 pad_00[0x08];
    TwineRoomActorList *target_room_actors;
    u8 pad_0C[0x1A];
    u16 hit_flags;
    u8 alert_id;
    u8 gate_id;
} TwineCollisionHit;

typedef struct TwineActor {
    struct TwineActor *room_next;
    struct TwineActor *room_prev;
    struct TwineActor *child_next;
    struct TwineActor *child_prev;
    struct TwineActor *global_next;
    struct TwineActor *global_prev;
    struct TwineActor *owner;
    s32 owner_tag;
    TwineRoomActorList *room_head;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f prev_rot;
    f32 scale;
    u32 flags;
    u32 render_flags;
    u32 state_flags;
    s32 extra_flags;
    TwineActorAnimState *anim_state;
    void *ext_data;
    s32 model_handle;
    s32 pad_74;
    u16 type_id;
    s16 sub_state;
    u16 state_timer;
    s8 draw_layer;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 tint_a;
    u8 pad_83;
} TwineActor;

typedef struct TwineParticleNode {
    u32 pad_00[2];
    struct TwineParticleNode *sub_next;
    struct TwineParticleNode *sub_prev;
    struct TwineParticleNode *list_next;
    struct TwineParticleNode *list_prev;
    s32 owner_slot;
    s32 owner_id;
    Vec3f pos;
    Vec3f vel;
    u8 active_flag;
    u8 pad_39[3];
} TwineParticleNode;

typedef struct TwineGuardExt {
    u8 pad_00[0x50];
    Vec3f alert_pos;
    u32 pad_5C;
    f32 alert_level;
    s32 alert_timer;
    u8 pad_68[0x20];
    u32 ai_flags;
} TwineGuardExt;

typedef struct TwinePlayerExt {
    u8 pad_00[0x182];
    s8 player_index;
    u8 pad_183[0x09];
    u32 alert_flags;
    u8 pad_190[0x10];
    Vec3f alert_pos;
    u32 pad_1AC;
    f32 alert_level;
    s32 alert_timer;
} TwinePlayerExt;

typedef struct TwinePickupExt {
    u8 pad_00[0x34];
    u16 collected_flag;
    u8 pad_36[0x14];
    u8 pickup_kind;
} TwinePickupExt;

typedef struct TwineProjectileExt {
    Vec3f target_pos;
    f32 target_pitch;
    f32 target_yaw;
    s32 target_roll;
    s32 voice_handle;
    u8 room_alert_id;
    u8 pad_1D[3];
} TwineProjectileExt;

typedef struct TwineVec3Words {
    u32 x;
    u32 y;
    u32 z;
} TwineVec3Words;

typedef struct TwinePickupSpawnPoint {
    Vec3f pos;
    Vec3f rot;
} TwinePickupSpawnPoint;

typedef struct TwineActorSpawnDesc {
    u16 model_entry_index;
    u8 pad_02[0x26];
    s16 *bank_id_ptr;
    u16 sp_item;
    u16 unused_item;
    u16 mp_item;
} TwineActorSpawnDesc;

typedef struct TwineCameraRoomSlot {
    u8 pad_00[0xF4];
    TwineRoomActorList *room_actors;
    u8 pad_F8[0x04];
    s32 disable_tracking;
} TwineCameraRoomSlot;

typedef struct TwineActorUpdatePair {
    TwineActorUpdateFn sp_update;
    TwineActorUpdateFn mp_update;
} TwineActorUpdatePair;

typedef struct TwineFontGlyph {
    u8 tex_x;
    u8 tex_y;
    u8 advance;
    u8 width;
    u8 height;
} TwineFontGlyph;

typedef struct TwineFontKernPair {
    u8 match_char;
    s8 kern_delta;
} TwineFontKernPair;

typedef struct TwineFontKernEntry {
    TwineFontKernPair *pairs;
    u8 pair_count;
    u8 pad_05[3];
} TwineFontKernEntry;

typedef struct TwineFontMetricsBlob {
    u8 pad_00[0x148];
    u8 line_height;
} TwineFontMetricsBlob;

typedef struct TwineFontTable {
    u32 pad_00[2];
    TwineFontGlyph *glyphs;
    TwineFontKernEntry *kerning_table;
    u8 space_width;
    s8 tracking;
} TwineFontTable;

typedef struct TwineStageWidget {
    u16 text_id;
    u16 pad_02;
    TwineVoidFn on_update;
    TwineOverlayNode *overlay;
    u16 flags;
    u16 pad_0E;
    void *data_ptr;
    s32 param;
    s32 extra_data;
    u8 state_flags;
    u8 pad_1D[7];
    s8 nav_up;
    s8 nav_down;
    s8 nav_left;
    s8 nav_right;
} TwineStageWidget;

typedef struct TwineMenuPage {
    TwineStageWidget *widgets;
    TwineStageWidget *focused_widget;
    TwineVoidFn on_open;
    TwineVoidFn on_close;
} TwineMenuPage;

typedef struct TwineMenuContext {
    u8 pad_00[0x08];
    u8 cursor_dirty;
    u8 pad_09[0x07];
    TwineMenuPage *current_page;
    u32 pad_14;
    TwineStageWidget *active_widget;
    TwineOverlayNode *cursor_overlay;
    u8 pad_20[0x08];
    u8 repeat_delay;
    s8 repeat_dir;
    u16 nav_button;
    u8 confirm_flag;
    u8 dirty_flag;
    u8 locked_flag;
    u8 refresh_flag;
    u8 text_alpha;
} TwineMenuContext;

typedef struct TwineMissionSlot {
    s32 item_id;
    u8 timer_val;
    u8 completed_flag;
    u8 status_code;
    u8 variant_idx;
    char label[16];
} TwineMissionSlot;

typedef struct TwineTextEntry {
    TwineStageWidget *widgets_base;
    TwineStageWidget *selected_widget;
    TwineOverlayNode *cursor_overlay;
    u8 pad_0C;
    u8 edit_active;
    u8 pad_0E;
    u8 submit_flag;
} TwineTextEntry;

typedef struct TwineTextEntryPtrBox {
    TwineTextEntry *entry;
} TwineTextEntryPtrBox;

typedef struct TwineMenuRowData {
    TwineOverlayNode *label_overlay;
    u16 coord_x;
    u16 coord_y;
    u8 mode_byte;
} TwineMenuRowData;

typedef struct TwineWeaponEntry {
    u16 name_text_id;
    u16 pad_02;
    u16 pad_04;
    u16 pad_06;
    u8 reward_weight;
    u8 status_bits;
    u16 extra_flags;
} TwineWeaponEntry;

typedef struct TwineRewardItem {
    u16 title_text_id;
    u16 weapon_id;
} TwineRewardItem;

typedef struct TwineContainerSelection {
    u32 pad_00[2];
    u8 item_index;
} TwineContainerSelection;

typedef struct TwineIntBox {
    s32 value;
} TwineIntBox;

typedef struct TwineU16Box {
    u16 value;
} TwineU16Box;

typedef struct TwineU8Box {
    u8 value;
} TwineU8Box;

typedef struct TwineStatusIdQuad {
    u16 ids[4];
} TwineStatusIdQuad;

typedef struct TwineLevelRoomRoot {
    void *default_room_list;
} TwineLevelRoomRoot;

static inline TwineMenuContext *Core_GetMenuContext(void) {
    return (TwineMenuContext *)(uintptr_t)gCamera_HudAlphaState;
}

static inline TwineTextEntry *Core_GetMissionSelectEntry(void) {
    return ((TwineTextEntryPtrBox *)(uintptr_t)&gCore_MissionSelectEntry)->entry;
}

static inline TwineMissionSlot *Core_GetMissionSlots(void) {
    return (TwineMissionSlot *)(uintptr_t)&gAi_PlayerSessionSlots;
}

static inline TwineWeaponEntry *Core_GetWeaponEntries(void) {
    return (TwineWeaponEntry *)(uintptr_t)&gCore_WeaponEntries;
}

static inline TwineActor *Core_GetBackdropActor(void) {
    return (TwineActor *)(uintptr_t)gCore_BackdropActor;
}

static inline void Core_SetBackdropActor(TwineActor *actor) {
    gCore_BackdropActor = (u32)(uintptr_t)actor;
}

static inline TwineActor *Core_GetPauseMenuActor(void) {
    return (TwineActor *)(uintptr_t)gCore_PauseMenuActor;
}

static inline TwineActor **Core_GetPlayerActorTable(void) {
    return (TwineActor **)(uintptr_t)&gAi_MainPlayerActor;
}

static inline TwineActor *Core_GetActiveActorListHead(void) {
    return (TwineActor *)(uintptr_t)gCore_ActiveActorListHead;
}

static inline TwineParticleNode *Core_GetActiveParticleListHead(void) {
    return (TwineParticleNode *)(uintptr_t)gCore_ActiveParticleListHead;
}

static inline TwineCameraRoomSlot **Core_GetCameraSlots(void) {
    return (TwineCameraRoomSlot **)(uintptr_t)&gAi_CameraArray;
}

static inline TwineActorUpdateFn Core_GetActorUpdateFn(u16 type_id, s32 is_mp) {
    TwineActorUpdatePair *table = (TwineActorUpdatePair *)(uintptr_t)&gCore_ActorUpdateFn;
    return is_mp ? table[type_id].mp_update : table[type_id].sp_update;
}

static inline u16 *Core_GetWeaponBankTable(s32 slot_idx) {
    u32 *entries = (u32 *)(uintptr_t)&gCore_WeaponBankTable;
    return (u16 *)(uintptr_t)entries[slot_idx * 3];
}

static inline u16 *Core_GetStageSelectWeaponSlots(void) {
    return (u16 *)(uintptr_t)&gCore_StageSelectWeaponSlots;
}

static inline u16 Core_GetMissileFireSfxId(void) {
    return ((TwineU16Box *)(uintptr_t)&gCore_MissileFireSfxId)->value;
}

static inline u8 Core_GetDifficultyFlag7F(void) {
    return ((TwineU8Box *)(uintptr_t)&gCore_DifficultyFlag7F)->value;
}

static inline u8 Core_GetDifficultyFlag80(void) {
    return ((TwineU8Box *)(uintptr_t)&gCore_DifficultyFlag80)->value;
}

static inline u8 Core_GetDifficultyFlag81(void) {
    return ((TwineU8Box *)(uintptr_t)&gCore_DifficultyFlag81)->value;
}

static inline u16 *Core_GetEnemyHealthPresets(void) {
    return (u16 *)(uintptr_t)gCore_EnemyHealthPresets;
}

static inline void Core_SetEnemyHealthPresetPtr(u32 *preset_ptr) {
    gCore_EnemyHealthPresets = (s32)(uintptr_t)preset_ptr;
}

static inline void **Core_GetStageOptionOverlays(void) {
    return (void **)(uintptr_t)&gCore_StageOptionOverlays;
}

static inline void *Core_GetDefaultRoomList(void) {
    TwineLevelRoomRoot *root = (TwineLevelRoomRoot *)(uintptr_t)gAi_WorldRootPtr;
    return root->default_room_list;
}

static inline void *Core_GetStringArgPtr(const char *str) {
    return (void *)(uintptr_t)str;
}

static inline void Core_StrToUpper(char *str) {
    TwineStruprFn fn = (TwineStruprFn)strupr;
    fn(str);
}

static inline void **Core_RoomActorsArg(TwineRoomActorList *room) {
    return (void **)room;
}

static inline s32 Core_PlaySfxAtPos(u16 sfx_id, Vec3f *pos) {
    return Sfx_PlayAtPosById((s32)sfx_id, (u16 *)pos);
}


/* Shared internal helpers/state across split subsystem modules. */
void Core_ResetActorQueuedClipAndLoop(TwineActor *actor, s16 clip_id);
void *Core_GetWeaponNameText(s32 weapon_slot);
void Core_PreloadAndInitActorWeapon(TwineActor *actor, s32 weapon_slot, s32 preset_id, u32 flags);

#endif /* CORE_LISTS_AND_POOLS_H */
