#ifndef LEVEL_STAGE_ACTORS_H
#define LEVEL_STAGE_ACTORS_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

typedef struct StageLookupEntry StageLookupEntry;
typedef struct StageLookupTableHeader StageLookupTableHeader;
typedef struct StageMenuOverlayNode StageMenuOverlayNode;
typedef struct StageMenuPromptDef StageMenuPromptDef;
typedef struct StageMenuEntry StageMenuEntry;
typedef struct StageMenuPageDef StageMenuPageDef;
typedef struct StageMenuController StageMenuController;
typedef struct StageActorObject StageActorObject;
typedef struct IndexedContainerElement IndexedContainerElement;
typedef struct IndexedContainer IndexedContainer;
typedef struct MenuPageGroup MenuPageGroup;
typedef struct StageTimeCounter StageTimeCounter;
typedef struct WeaponRegistryEntry WeaponRegistryEntry;
typedef struct WeaponModelBankEntry WeaponModelBankEntry;
typedef struct BitStreamContext BitStreamContext;
typedef struct TitleMenuActorStateData TitleMenuActorStateData;
typedef struct PauseOverlayActorStateData PauseOverlayActorStateData;
typedef struct MissionTextRef MissionTextRef;
typedef struct MissionObjective MissionObjective;
typedef struct MissionBriefingInfo MissionBriefingInfo;
typedef struct MissionFormattedText MissionFormattedText;
typedef struct TriggerZoneData TriggerZoneData;
typedef struct TriggerZonePropDef TriggerZonePropDef;
typedef struct TriggerZoneTemplate TriggerZoneTemplate;
typedef struct StageCameraView StageCameraView;
typedef struct StageCameraRoomSlot StageCameraRoomSlot;
typedef struct StageMultiplayerSlotConfig StageMultiplayerSlotConfig;
typedef struct StagePlayerSaveRecord StagePlayerSaveRecord;
typedef struct StageSaveSlotBackup StageSaveSlotBackup;
typedef struct StageSaveTimeRecord StageSaveTimeRecord;
typedef struct StageOverlayLayoutDesc StageOverlayLayoutDesc;
typedef struct StageSparklePaletteEntry StageSparklePaletteEntry;
typedef struct StageOscillatorState StageOscillatorState;
typedef struct StagePlayerHeadBackup StagePlayerHeadBackup;
typedef struct StageSaveHeaderBuffer StageSaveHeaderBuffer;

typedef void (*StageMenuVoidFn)(void);
typedef void (*StageMenuPageEnterFn)(StageMenuController *controller);
typedef void (*IndexedContainerDrawFn)(IndexedContainerElement *element, s32 is_visible, s32 is_selected, s32 pos_y);
typedef void (*IndexedContainerFreeFn)(IndexedContainerElement *element);
typedef void *(*PrintfCopyCallbackFn)(void *dst, void *src, s32 len);
typedef s32 (*StageActorsPrintfImplFn)(PrintfCopyCallbackFn cb, void *dst, const void *fmt, s32 *args);

/* Remapped menu item identifiers in StageLookup_RemapMenuItemId (0..27). */
typedef enum StageLookupMenuItemId {
    STAGE_MENU_ITEM_0 = 0,
    STAGE_MENU_ITEM_1 = 1,
    STAGE_MENU_ITEM_2 = 2,
    STAGE_MENU_ITEM_3 = 3,
    STAGE_MENU_ITEM_4 = 4,
    STAGE_MENU_ITEM_5 = 5,
    STAGE_MENU_ITEM_6 = 6,
    STAGE_MENU_ITEM_7 = 7,
    STAGE_MENU_ITEM_8 = 8,
    STAGE_MENU_ITEM_9 = 9,
    STAGE_MENU_ITEM_10 = 10,
    STAGE_MENU_ITEM_11 = 11,
    STAGE_MENU_ITEM_12 = 12,
    STAGE_MENU_ITEM_13 = 13,
    STAGE_MENU_ITEM_14 = 14,
    STAGE_MENU_ITEM_15 = 15,
    STAGE_MENU_ITEM_16 = 16,
    STAGE_MENU_ITEM_17 = 17,
    STAGE_MENU_ITEM_18 = 18,
    STAGE_MENU_ITEM_19 = 19,
    STAGE_MENU_ITEM_20 = 20,
    STAGE_MENU_ITEM_21 = 21,
    STAGE_MENU_ITEM_22 = 22,
    STAGE_MENU_ITEM_23 = 23,
    STAGE_MENU_ITEM_24 = 24,
    STAGE_MENU_ITEM_25 = 25,
    STAGE_MENU_ITEM_26 = 26,
    STAGE_MENU_ITEM_27 = 27
} StageLookupMenuItemId;

/* Remapped stage identifiers in StageLookup_RemapLevelId (0..41). */
typedef enum StageLookupLevelRemapId {
    STAGE_REMAP_LEVEL_00 = 0,
    STAGE_REMAP_LEVEL_01 = 1,
    STAGE_REMAP_LEVEL_04 = 4,
    STAGE_REMAP_LEVEL_07 = 7,
    STAGE_REMAP_LEVEL_09 = 9,
    STAGE_REMAP_LEVEL_11 = 11,
    STAGE_REMAP_LEVEL_12 = 12,
    STAGE_REMAP_LEVEL_16 = 16,
    STAGE_REMAP_LEVEL_18 = 18,
    STAGE_REMAP_LEVEL_19 = 19,
    STAGE_REMAP_LEVEL_20 = 20,
    STAGE_REMAP_LEVEL_21 = 21,
    STAGE_REMAP_LEVEL_22 = 22,
    STAGE_REMAP_LEVEL_23 = 23,
    STAGE_REMAP_LEVEL_24 = 24,
    STAGE_REMAP_LEVEL_25 = 25,
    STAGE_REMAP_LEVEL_26 = 26,
    STAGE_REMAP_LEVEL_28 = 28,
    STAGE_REMAP_LEVEL_29 = 29,
    STAGE_REMAP_LEVEL_31 = 31,
    STAGE_REMAP_LEVEL_32 = 32,
    STAGE_REMAP_LEVEL_33 = 33,
    STAGE_REMAP_LEVEL_34 = 34,
    STAGE_REMAP_LEVEL_38 = 38,
    STAGE_REMAP_LEVEL_39 = 39,
    STAGE_REMAP_LEVEL_40 = 40,
    STAGE_REMAP_LEVEL_41 = 41
} StageLookupLevelRemapId;

/* Stage menu state machine codes stored in StageActorObject::state_code (+0x7A). */
typedef enum StageMenuActorState {
    STAGE_MENU_STATE_IDLE = 0,
    STAGE_MENU_STATE_SAVE_PROMPT = 1,
    STAGE_MENU_STATE_PROMPT_HOLD_2 = 2,
    STAGE_MENU_STATE_PROMPT_HOLD_3 = 3,
    STAGE_MENU_STATE_PROMPT_HOLD_4 = 4,
    STAGE_MENU_STATE_PROMPT_HOLD_5 = 5,
    STAGE_MENU_STATE_PROMPT_HOLD_6 = 6,
    STAGE_MENU_STATE_PROMPT_HOLD_7 = 7,
    STAGE_MENU_STATE_PROMPT_HOLD_8 = 8,
    STAGE_MENU_STATE_TRANSITION_SUBMENU = 9,
    STAGE_MENU_STATE_OVERLAY_INPUT = 10,
    STAGE_MENU_STATE_ENTER_PAUSE = 11,
    STAGE_MENU_STATE_ENTER_BRIEFING = 12,
    STAGE_MENU_STATE_FADE_IN = 13,
    STAGE_MENU_STATE_FADE_OUT = 14,
    STAGE_MENU_STATE_EXIT_GAMEPLAY = 15,
    STAGE_MENU_STATE_RUN_CALLBACK = 16,
    STAGE_MENU_STATE_CONFIRM = 17,
    STAGE_MENU_STATE_POLL_SAVE = 18,
    STAGE_MENU_STATE_HANDLE_CANCEL = 19,
    STAGE_MENU_STATE_TICK_ACTIVE_PAGE = 20,
    STAGE_MENU_STATE_TICK_PAGE_ACTION = 21,
    STAGE_MENU_STATE_PAK_CHECK = 22,
    STAGE_MENU_STATE_MAIN_MENU_INPUT = 23,
    STAGE_MENU_STATE_MEMCARD_RESULT = 24
} StageMenuActorState;

/* Menu font alignment modes packed into StageMenuEntry::layout_flags & 0x3. */
typedef enum StageMenuFontMode {
    STAGE_MENU_FONT_SMALL = 0,
    STAGE_MENU_FONT_NORMAL = 1,
    STAGE_MENU_FONT_LARGE = 2,
    STAGE_MENU_FONT_TITLE = 3
} StageMenuFontMode;

/* Main menu page indices dispatched by StageMenu_TickMainMenuInput (1..16). */
typedef enum StageMenuMainPageIndex {
    STAGE_MAIN_PAGE_01 = 1,
    STAGE_MAIN_PAGE_02 = 2,
    STAGE_MAIN_PAGE_03 = 3,
    STAGE_MAIN_PAGE_04 = 4,
    STAGE_MAIN_PAGE_05 = 5,
    STAGE_MAIN_PAGE_06 = 6,
    STAGE_MAIN_PAGE_07 = 7,
    STAGE_MAIN_PAGE_08 = 8,
    STAGE_MAIN_PAGE_09 = 9,
    STAGE_MAIN_PAGE_10 = 10,
    STAGE_MAIN_PAGE_11 = 11,
    STAGE_MAIN_PAGE_12 = 12,
    STAGE_MAIN_PAGE_13 = 13,
    STAGE_MAIN_PAGE_14 = 14,
    STAGE_MAIN_PAGE_15 = 15,
    STAGE_MAIN_PAGE_RETURN_TITLE = 16
} StageMenuMainPageIndex;

/* Submenu entry modes checked in StageMenu_TransitionToSubmenu. */
typedef enum StageMenuSubmenuEntryMode {
    STAGE_SUBMENU_ENTRY_DEFAULT = 0,
    STAGE_SUBMENU_ENTRY_MAIN_DIRECT = 31
} StageMenuSubmenuEntryMode;

/* Option list directional filter modes in StageMenu_PopulateOptionList. */
typedef enum StageMenuOptionFilterMode {
    STAGE_OPT_FILTER_LR_TRIGGERS = 0,
    STAGE_OPT_FILTER_DPAD_UPDOWN = 1
} StageMenuOptionFilterMode;

/* Controller Pak state codes handled in SaveData_RefreshSlotsAndState. */
typedef enum SaveDataPakStatusCode {
    SAVE_PAK_STATUS_OK = 0,
    SAVE_PAK_STATUS_READY = 15,
    SAVE_PAK_STATUS_REMOVED = 16,
    SAVE_PAK_STATUS_CHANGED = 0x94
} SaveDataPakStatusCode;

/* Cutscene spline traversal directions in CutsceneSpline_Update. */
typedef enum CutsceneSplineDirection {
    CUTSCENE_SPLINE_DIR_FORWARD = 0,
    CUTSCENE_SPLINE_DIR_REVERSE = 1
} CutsceneSplineDirection;

/* Weapon unlock batch categories in WeaponRegistry_DispatchWeaponAction (0..10). */
typedef enum WeaponUnlockCategory {
    WEAPON_UNLOCK_CAT_NONE = 0,
    WEAPON_UNLOCK_CAT_PISTOLS = 1,
    WEAPON_UNLOCK_CAT_SMGS = 2,
    WEAPON_UNLOCK_CAT_RIFLES = 3,
    WEAPON_UNLOCK_CAT_HEAVY = 4,
    WEAPON_UNLOCK_CAT_SPECIAL_A = 5,
    WEAPON_UNLOCK_CAT_SPECIAL_B = 6,
    WEAPON_UNLOCK_CAT_GADGETS = 7,
    WEAPON_UNLOCK_CAT_EXPLOSIVES = 8,
    WEAPON_UNLOCK_CAT_EXTRA = 9,
    WEAPON_UNLOCK_CAT_MP_PACK = 10
} WeaponUnlockCategory;

/* Difficulty preset indices decoded by SaveData_DecodeProfileBitStream (2..7). */
typedef enum SaveProfileDifficultyPreset {
    SAVE_DIFF_PRESET_2 = 2,
    SAVE_DIFF_PRESET_3 = 3,
    SAVE_DIFF_PRESET_4 = 4,
    SAVE_DIFF_PRESET_5 = 5,
    SAVE_DIFF_PRESET_6 = 6,
    SAVE_DIFF_PRESET_7 = 7
} SaveProfileDifficultyPreset;

/* Overlay actor type identifiers checked in TitleMenuActor_Update / Destroy. */
typedef enum StageOverlayActorType {
    STAGE_ACTOR_TYPE_TRIGGER_ZONE = 0x1B,
    STAGE_ACTOR_TYPE_STAGE_MENU = 0x25,
    STAGE_ACTOR_TYPE_PAUSE_OVERLAY_A = 0x37,
    STAGE_ACTOR_TYPE_PAUSE_OVERLAY_B = 0x38,
    STAGE_ACTOR_TYPE_TITLE_MENU = 0x39,
    STAGE_ACTOR_TYPE_CUTSCENE_SPLINE = 0x56
} StageOverlayActorType;

/* Title menu actor states in TitleMenuActor_UpdateState (0..11). */
typedef enum TitleMenuActorState {
    TITLE_MENU_STATE_FADE_IN = 0,
    TITLE_MENU_STATE_FADE_OUT_TO_WAIT = 1,
    TITLE_MENU_STATE_WAIT_A = 2,
    TITLE_MENU_STATE_ENTER_FADE_OUT = 3,
    TITLE_MENU_STATE_ADVANCE_SPLASH = 4,
    TITLE_MENU_STATE_TICK_INTRO_PROMPT = 5,
    TITLE_MENU_STATE_FADE_OUT_INTRO = 6,
    TITLE_MENU_STATE_CYCLE_BANNER = 7,
    TITLE_MENU_STATE_OPEN_MAIN_MENU = 8,
    TITLE_MENU_STATE_HOLD_AND_RESET = 9,
    TITLE_MENU_STATE_WAIT_B = 10,
    TITLE_MENU_STATE_START_MISSION = 11
} TitleMenuActorState;

/* Pause overlay actor states in PauseOverlayActor_Update (0..4). */
typedef enum PauseOverlayActorState {
    PAUSE_OVERLAY_STATE_INIT = 0,
    PAUSE_OVERLAY_STATE_FADE_OUT = 1,
    PAUSE_OVERLAY_STATE_HIDDEN = 2,
    PAUSE_OVERLAY_STATE_FADE_IN = 3,
    PAUSE_OVERLAY_STATE_VISIBLE = 4
} PauseOverlayActorState;

/* Mission outcome codes handled by MissionState_SetOutcome (4..9). */
typedef enum MissionOutcomeCode {
    MISSION_OUTCOME_FAILED = 4,
    MISSION_OUTCOME_COMPLETE = 5,
    MISSION_OUTCOME_IN_PROGRESS = 6,
    MISSION_OUTCOME_ABORTED = 7,
    MISSION_OUTCOME_EVALUATE = 8,
    MISSION_OUTCOME_COMPLETE_ALT = 9
} MissionOutcomeCode;

/* Mission briefing text fields queried by MissionState_GetBriefingParam / GetObjectiveText. */
typedef enum MissionBriefingField {
    MISSION_BRIEFING_OBJECTIVE_COUNT = 0,
    MISSION_BRIEFING_BACKGROUND = 1,
    MISSION_BRIEFING_Q_BRANCH = 2,
    MISSION_BRIEFING_MI6 = 3
} MissionBriefingField;

/* Trigger zone state machine phases in StageActor_UpdateTriggerZone. */
typedef enum TriggerZoneState {
    TRIGGER_ZONE_SWEEP_CW = 0,
    TRIGGER_ZONE_HOLD_CW = 1,
    TRIGGER_ZONE_SWEEP_CCW = 2,
    TRIGGER_ZONE_HOLD_CCW = 3
} TriggerZoneState;

struct StageLookupEntry {
    u16 entry_id;
    u8 payload[0x26];
};

struct StageLookupTableHeader {
    StageLookupEntry *entries;
    u8 pad_04;
    u8 entry_count;
    u16 pad_06;
};

struct StageMenuOverlayNode {
    StageMenuOverlayNode *next;
    StageMenuOverlayNode *prev;
    void *pixel_buf;
    u32 pad_0C;
    s32 color_rgba;
    s32 pos_y_or_flags;
    void *text_ptr;
    s16 text_len;
    u16 text_flags;
    u16 coord_x;
    s16 coord_y;
    u16 default_width;
    u16 width;
    u32 style_flags;
};

struct StageMenuPromptDef {
    u8 mode_byte;
    u8 next_state_id;
    u16 text_flags;
    u16 icon_x;
    u16 icon_y;
    s32 icon_color;
    s32 icon_param;
    s32 sprite_packed;
    u16 text_id;
    u16 text_x;
    u16 text_y;
    u16 pad_1A;
};

struct StageMenuEntry {
    u16 text_id;
    u16 pad_02;
    StageMenuVoidFn on_tick;
    StageMenuOverlayNode *overlay;
    u16 style_flags;
    u16 pad_0E;
    void *value_ptr;
    u32 param_14;
    u16 pos_x;
    u16 pos_y;
    u8 layout_flags;
    u8 pad_1D[3];
    u32 sprite_packed;
    s8 nav_targets[4];
};

struct StageMenuPageDef {
    StageMenuEntry *entries;
    u8 default_entry_idx;
    u8 entry_count;
    u16 parent_page_id;
    StageMenuPageEnterFn on_enter;
    StageMenuVoidFn on_exit;
    StageMenuVoidFn on_tick;
};

struct StageMenuController {
    StageMenuOverlayNode *title_overlay;
    u8 player_idx;
    u8 pickup_count;
    u8 audio_slot;
    u8 prev_entry_idx;
    u8 cur_entry_idx;
    u8 pad_09[3];
    StageMenuPageDef *page_table;
    StageMenuPageDef *current_page;
    u16 current_page_id;
    u16 prev_page_id;
    StageMenuEntry *current_entry;
    StageMenuOverlayNode *cursor_overlay;
    StageActorObject *bg_actor;
    StageMenuOverlayNode *prompt_icon;
    u8 repeat_delay;
    s8 input_step_ready;
    u16 active_dir_button;
    u8 confirm_toggled;
    s8 value_changed;
    u8 selection_changed;
    u8 sub_step_handled;
    u8 master_alpha;
    u8 pad_31;
    u16 scroll_anim_step;
};

struct StageActorObject {
    struct StageActorObject *room_next;
    struct StageActorObject *room_prev;
    void *child_next;
    struct StageActorObject *global_prev;
    void *room;
    void *alt_room;
    u8 pad_18[8];
    void *room_or_visual;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f vel;
    f32 scale;
    u32 flags_58;
    u32 flags_5C;
    u32 state_flags;
    f32 radius;
    void *skeleton;
    void *ext_data;
    void *prop_def;
    f32 health;
    u16 actor_type;
    s16 state_code;
    s16 duration_ticks;
    u8 move_flags;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 alpha_byte;
    u8 pad_83;
};

struct IndexedContainerElement {
    void *item_ptr;
    u16 pos_x;
    s16 pos_y;
    s8 item_type;
    u8 row_span;
    u16 pad_0A;
};

struct IndexedContainer {
    IndexedContainerElement *elements;
    IndexedContainerDrawFn on_draw;
    IndexedContainerFreeFn on_free;
    f32 scroll_scale;
    f32 scroll_pos;
    s16 scroll_anim_y;
    u16 default_pos_x;
    u8 selected_idx;
    u8 element_count;
    u8 max_elements;
    u8 visible_rows;
    u8 pad_1C;
    u8 scroll_row;
    u8 wrap_or_mode;
    u8 scroll_enabled;
    u8 pos_y;
    u8 row_height;
    u16 pad_22;
};

struct MenuPageGroup {
    StageMenuEntry *entries;
    StageMenuEntry *active_entry;
    StageMenuOverlayNode *overlay;
    u8 active_flag;
    s8 page_id;
    u8 entry_count;
    u8 dismissed_flag;
};

struct StageTimeCounter {
    s32 major_units;
    s16 sub_ticks;
    s8 minor_units;
    s8 ticks_per_unit;
};

struct WeaponRegistryEntry {
    u16 name_text_id;
    u16 primary_damage;
    u8 range_or_speed;
    u8 weapon_id;
    u16 flags;
    u32 pad_08;
};

struct WeaponModelBankEntry {
    s16 *bank_id_ptr;
    u32 pad_04;
    u32 pad_08;
};

struct BitStreamContext {
    u8 *byte_ptr;
    s32 bit_offset;
    s32 total_bits_processed;
    s32 bit_capacity;
    s8 mode;
    u8 pad_11[3];
};

struct TitleMenuActorStateData {
    StageMenuOverlayNode *backdrop_overlay;
    StageMenuOverlayNode *sparkle_overlays[9];
    void *unused_28;
    StageMenuOverlayNode *title_logo_overlay;
    StageActorObject *bond_model_actor;
    StageMenuOverlayNode *sparkle_emitter_overlay;
    StageMenuOverlayNode *legal_overlay;
    StageMenuOverlayNode *press_start_overlay;
    u16 sparkle_step_counter;
    u16 sparkle_active_flag;
    s16 menu_slot;
    u16 pad_46;
};

struct PauseOverlayActorStateData {
    u32 pad_00;
    StageMenuOverlayNode *bg_overlay;
    StageMenuOverlayNode *unused_overlay;
    StageMenuOverlayNode *header_overlay;
    StageMenuOverlayNode *panel_overlays[4];
    StageMenuOverlayNode *sub_overlays[2];
};

struct MissionTextRef {
    u16 text_id;
    u16 line_count;
};

struct MissionObjective {
    s16 visible_index;
    u16 flags;
    u16 desc_text_id;
    u16 name_text_id;
};

struct MissionBriefingInfo {
    s32 active_flags;
    u16 reward_flags;
    u16 pad_06;
    MissionTextRef *briefing_text_a;
    MissionTextRef *briefing_text_b;
    MissionTextRef *briefing_text_c;
    MissionObjective *objectives;
    u16 stage_id;
    u16 level_and_type;
    u8 objective_count;
    u8 pad_1D[3];
};

struct MissionFormattedText {
    s8 *text;
    s16 length;
    u16 pad_06;
};

struct TriggerZoneData {
    u16 proximity_timer;
    u8 sweep_timer;
    u8 active_flag_idx;
    u8 gate_flag_idx;
    u8 gate_expected_val;
    u8 triggered_flag_idx;
    u8 pad_07;
};

struct TriggerZonePropDef {
    u8 pad_00[0x14];
    f32 radius;
    u8 pad_18[0x2D];
    u8 sub_flags;
};

struct TriggerZoneTemplate {
    u8 pad_00[0x2C];
    u16 active_flag_idx;
    u16 pad_2E;
    u16 gate_expected_val;
    u16 gate_flag_idx;
    u16 triggered_flag_idx;
};

struct StageCameraView {
    u8 pad_00[0x10];
    Vec3f pos;
    u8 pad_1C[0x18];
    Vec3f rot_rad;
    u8 pad_40[0xC0];
    u32 flags;
    u8 pad_104[0x28];
    f32 scale_12C;
    u8 pad_130[0x24];
    void *room_list;
};

struct StageCameraRoomSlot {
    u8 pad_00[0xF4];
    void **room_head;
};

struct StageMultiplayerSlotConfig {
    u8 team_or_skin;
    u8 pad_01[3];
    s32 weapon_slot;
    u8 handicap;
    u8 auto_aim;
    u8 costume;
    u8 pad_0B;
    s8 player_name[12];
};

struct StageSaveTimeRecord {
    StageTimeCounter times[3];
};

struct StagePlayerSaveRecord {
    u8 skin_flags[6];
    u8 flag_6;
    u8 flag_7;
    u8 option_a;
    u8 option_b;
    u8 pad_0A[0x96];
};

struct StageSaveSlotBackup {
    u8 game_flags[0x40];
    s32 sfx_enabled;
    u8 sfx_volume;
    u8 music_volume;
    u8 audio_mode;
    u8 stereo_flag;
    StageMultiplayerSlotConfig mp_slots[11];
    u8 pad_150[0x38];
    u8 session_state[0x50];
    u8 profile_flags[0x20];
    u8 mp_packed_slots[4][10];
};

struct StageOverlayLayoutDesc {
    s32 pos_x;
    s32 pos_y;
    u32 align_packed;
    u16 text_flags;
    u16 coord_x;
    u8 coord_y;
    u8 pad_11;
    u16 width;
    u8 alpha;
    u8 blend_nibble_pair;
    u16 string_id;
    u16 pad_18;
    s16 entry_index;
    s16 bank_index;
    u8 pad_1E[2];
    s16 menu_slot;
    u16 pad_22;
};

struct StageSparklePaletteEntry {
    u8 bytes[12];
};

struct StageOscillatorState {
    u16 step;
    u16 level;
};

struct StagePlayerHeadBackup {
    s32 words[4];
};

struct StageSaveHeaderBuffer {
    u16 pad_00;
    u16 magic_version;
    u8 payload[0x1FC];
};

/* Clean typed inline accessors for globals declared as raw scalars in twine_globals.h. */
static inline StageMenuController *StageActors_GetMenuController(void) {
    return (StageMenuController *)(uintptr_t)gCamera_HudAlphaState;
}

static inline void StageActors_SetMenuController(StageMenuController *ctrl) {
    gCamera_HudAlphaState = (s32)(uintptr_t)ctrl;
}

static inline StageActorObject *StageActors_GetMenuActor(void) {
    return (StageActorObject *)(uintptr_t)gCore_PauseMenuActor;
}

static inline void StageActors_SetMenuActor(StageActorObject *actor) {
    gCore_PauseMenuActor = (s32)(uintptr_t)actor;
}

static inline StageMenuPageDef *StageActors_GetActiveMenuPage(void) {
    return (StageMenuPageDef *)(uintptr_t)gStage_ActiveMenuPage;
}

static inline void StageActors_SetActiveMenuPage(StageMenuPageDef *page) {
    gStage_ActiveMenuPage = (s32)(uintptr_t)page;
}

static inline StageMenuPageDef *StageActors_GetMainMenuPageTable(void) {
    return (StageMenuPageDef *)(uintptr_t)&gStage_MainMenuPageTable;
}

static inline StageMenuPageDef *StageActors_GetPauseSpPageTable(void) {
    return (StageMenuPageDef *)(uintptr_t)&gStage_PauseSpPageTable;
}

static inline StageMenuPageDef *StageActors_GetPauseMpPageTable(void) {
    return (StageMenuPageDef *)(uintptr_t)&gStage_PauseMpPageTable;
}

static inline StageMenuPageDef *StageActors_GetAltMenuPageTable(void) {
    return (StageMenuPageDef *)(uintptr_t)&gStage_AltMenuPageTable;
}

static inline StageMenuPromptDef *StageActors_GetPromptDefs(void) {
    return (StageMenuPromptDef *)(uintptr_t)&gStage_PromptDefs;
}

static inline StageMenuPromptDef *StageActors_GetBriefingPromptDef(void) {
    return (StageMenuPromptDef *)(uintptr_t)&gStage_BriefingPromptDef;
}

static inline s32 *StageActors_GetMenuColorTable(void) {
    return (s32 *)(uintptr_t)&gCamera_HudTextColorTable;
}

static inline void **StageActors_GetPlayerActors(void) {
    return (void **)(uintptr_t)&gAi_MainPlayerActor;
}

static inline StageActorObject *StageActors_GetPrimaryPlayerActor(void) {
    return (StageActorObject *)(uintptr_t)gAi_MainPlayerActor;
}

static inline StageCameraView *StageActors_GetCameraSlot0(void) {
    return (StageCameraView *)(uintptr_t)gAi_CameraArray;
}

static inline StageCameraRoomSlot **StageActors_GetCameraSlots(void) {
    return (StageCameraRoomSlot **)(uintptr_t)&gAi_CameraArray;
}

static inline StageCameraView *StageActors_GetSecondaryCamera(void) {
    return (StageCameraView *)(uintptr_t)gCamera_PlayerState;
}

static inline void StageActors_SetSecondaryCamera(StageCameraView *cam) {
    gCamera_PlayerState = (s32)(uintptr_t)cam;
}

static inline u8 *StageActors_GetMenuNavBackupBytes(void) {
    return (u8 *)(uintptr_t)&gStage_MenuNavBackupBytes;
}

static inline StagePlayerHeadBackup *StageActors_GetSavedHeadBackup(void) {
    return (StagePlayerHeadBackup *)(uintptr_t)&gStage_SavedHeadBackup;
}

static inline StagePlayerHeadBackup *StageActors_GetActiveHeadConfig(void) {
    return (StagePlayerHeadBackup *)(uintptr_t)&gStage_ActiveHeadConfig;
}

static inline u8 *StageActors_GetHeadColorsArray(void) {
    return (u8 *)(uintptr_t)&gStage_HeadColorsArray;
}

static inline u8 *StageActors_GetSavedPlayerModelIds(void) {
    return (u8 *)(uintptr_t)&gStage_SavedPlayerModelIds;
}

static inline u8 *StageActors_GetSavedSkinIndices(void) {
    return (u8 *)(uintptr_t)&gStage_SavedSkinIndices;
}

static inline MenuPageGroup *StageActors_GetActivePageGroup(void) {
    return (MenuPageGroup *)(uintptr_t)(*(u32 *)(uintptr_t)&gCore_MissionSelectEntry);
}

static inline void StageActors_SetActivePageGroup(MenuPageGroup *group) {
    *(u32 *)(uintptr_t)&gCore_MissionSelectEntry = (u32)(uintptr_t)group;
}

static inline StageActorObject *StageActors_GetCutsceneSplineActor(void) {
    return (StageActorObject *)(uintptr_t)gStage_CutsceneSplineActor;
}

static inline void StageActors_SetCutsceneSplineActor(StageActorObject *actor) {
    gStage_CutsceneSplineActor = (u32)(uintptr_t)actor;
}

static inline StageActorObject *StageActors_GetCutsceneSplineTargetActor(void) {
    return (StageActorObject *)(uintptr_t)gStage_CutsceneSplineTargetActor;
}

static inline void StageActors_SetCutsceneSplineTargetActor(StageActorObject *actor) {
    gStage_CutsceneSplineTargetActor = (u32)(uintptr_t)actor;
}

static inline f32 StageActors_GetCutsceneSplineParam(void) {
    return *(f32 *)(uintptr_t)&kConstFloat_Level_F5C4;
}

static inline void StageActors_SetCutsceneSplineParam(f32 val) {
    *(f32 *)(uintptr_t)&kConstFloat_Level_F5C4 = val;
}

static inline Vec3f *StageActors_GetCutsceneSplineControlPoints(void) {
    return (Vec3f *)(uintptr_t)&gStage_CutsceneSplineControlPoints;
}

static inline Vec3f *StageActors_GetSplineEvalOutput(void) {
    return (Vec3f *)(uintptr_t)&gStage_SplineEvalOutput;
}

static inline Vec3f *StageActors_GetSplineFallbackVec(void) {
    return (Vec3f *)(uintptr_t)&kConstFloat_Global_F5B0;
}

static inline WeaponRegistryEntry *StageActors_GetWeaponRegistry(void) {
    return (WeaponRegistryEntry *)(uintptr_t)&gCore_WeaponEntries;
}

static inline WeaponRegistryEntry *StageActors_GetActiveWeaponEntry(void) {
    return (WeaponRegistryEntry *)(uintptr_t)(u32)gStage_ActiveWeaponEntry;
}

static inline void StageActors_SetActiveWeaponEntry(WeaponRegistryEntry *entry) {
    gStage_ActiveWeaponEntry = (u16)(uintptr_t)entry;
}

static inline WeaponModelBankEntry *StageActors_GetWeaponModelBankEntries(void) {
    return (WeaponModelBankEntry *)(uintptr_t)&gCore_WeaponBankTable;
}

static inline u8 *StageActors_GetWeaponUnlockFlags(void) {
    return (u8 *)(uintptr_t)&gStage_WeaponUnlockFlags;
}

static inline s8 *StageActors_GetTimeFormatBuffer(void) {
    return (s8 *)(uintptr_t)&gStage_TimeFormatBuffer;
}

static inline s16 *StageActors_GetVirtualKeyboardTable(void) {
    return (s16 *)(uintptr_t)&gStage_VirtualKeyboardTable;
}

static inline char *StageActors_GetSaveSlotNameBuf(void) {
    return (char *)(uintptr_t)&gStage_SaveSlotNameBuf;
}

static inline StageSaveHeaderBuffer *StageActors_GetSaveHeaderBuf(void) {
    return (StageSaveHeaderBuffer *)(uintptr_t)((u8 *)(uintptr_t)&gStage_SaveHeaderBuf - 2);
}

static inline BitStreamContext *StageActors_GetSaveBitStream(void) {
    return (BitStreamContext *)(uintptr_t)&gStage_SaveBitStream;
}

static inline StageSaveSlotBackup *StageActors_GetConfigBackupBlock(void) {
    return (StageSaveSlotBackup *)(uintptr_t)&gStage_ConfigBackupBlock;
}

static inline u8 *StageActors_GetLiveGameFlags(void) {
    return (u8 *)(uintptr_t)&gStage_LiveGameFlags;
}

static inline StageMultiplayerSlotConfig *StageActors_GetMultiplayerSlots(void) {
    return (StageMultiplayerSlotConfig *)(uintptr_t)&gStage_MultiplayerSlots;
}

static inline u8 *StageActors_GetLiveSessionState(void) {
    return (u8 *)(uintptr_t)&gStage_LiveSessionState;
}

static inline u8 *StageActors_GetLiveProfileFlags(void) {
    return (u8 *)(uintptr_t)&gStage_LiveProfileFlags;
}

static inline StagePlayerSaveRecord *StageActors_GetPlayerSaveRecords(void) {
    return (StagePlayerSaveRecord *)(uintptr_t)&gStage_PlayerSaveRecords;
}

static inline u8 *StageActors_GetProfileDifficultyState(void) {
    return (u8 *)(uintptr_t)&gStage_ProfileDifficultyState;
}

static inline u8 *StageActors_GetProfileSlotStats(void) {
    return (u8 *)(uintptr_t)&gStage_ProfileSlotStats;
}

static inline StageTimeCounter *StageActors_GetProfileTimerA(void) {
    return (StageTimeCounter *)(uintptr_t)&gStage_ProfileTimerA;
}

static inline StageTimeCounter *StageActors_GetProfileTimerB(void) {
    return (StageTimeCounter *)(uintptr_t)&gStage_ProfileTimerB;
}

static inline StageTimeCounter *StageActors_GetBestStageTimeCounters(void) {
    return (StageTimeCounter *)(uintptr_t)&gStage_BestStageTimeCounters;
}

static inline StageSaveTimeRecord *StageActors_GetLevelTimeRecords(void) {
    return (StageSaveTimeRecord *)(uintptr_t)&gStage_LevelTimeRecords;
}

static inline StageSaveTimeRecord *StageActors_GetTargetTimeRecords(void) {
    return (StageSaveTimeRecord *)(uintptr_t)((u8 *)(uintptr_t)&gStage_LevelTimeRecords + 0x150);
}

static inline u16 *StageActors_GetTargetTimePresets(void) {
    return (u16 *)(uintptr_t)&gStage_TargetTimePresets;
}

static inline u8 *StageActors_GetStageCompletionFlags(void) {
    return (u8 *)(uintptr_t)&gStageCompletionFlags;
}

static inline u8 *StageActors_GetUnlockedCheatsA(void) {
    return (u8 *)(uintptr_t)&gStage_UnlockedCheatsA;
}

static inline u8 *StageActors_GetUnlockedCheatsB(void) {
    return (u8 *)(uintptr_t)&gCore_DifficultyFlag7F;
}

static inline u8 *StageActors_GetUnlockedCheatsC(void) {
    return (u8 *)(uintptr_t)&gStage_UnlockedCheatsC;
}

static inline u16 *StageActors_GetPakSlotValidFlagsA3(void) {
    return (u16 *)(uintptr_t)&gInput_ContPakDetected;
}

static inline u16 *StageActors_GetPakSlotValidFlagsA5(void) {
    return (u16 *)(uintptr_t)&gInput_ContActiveFlags;
}

static inline u16 *StageActors_GetPakSlotValidFlagsA6(void) {
    return (u16 *)(uintptr_t)&gInput_ContUnusedTimers;
}

static inline u16 *StageActors_GetDifficultyPresetTable(s32 preset) {
    switch (preset) {
    case SAVE_DIFF_PRESET_2:
    case SAVE_DIFF_PRESET_3:
    case SAVE_DIFF_PRESET_4:
        return (u16 *)(uintptr_t)&gStage_DifficultyPresetTable_2;
    case SAVE_DIFF_PRESET_5:
    case SAVE_DIFF_PRESET_6:
        return (u16 *)(uintptr_t)&gStage_DifficultyPresetTable_3;
    case SAVE_DIFF_PRESET_7:
        return (u16 *)(uintptr_t)&gStage_DifficultyPresetTable_4;
    default:
        return (u16 *)(uintptr_t)&gStage_DifficultyPresetTable_1;
    }
}

static inline u16 *StageActors_GetEnemyHealthPresetPtr(void) {
    return (u16 *)(uintptr_t)gCore_EnemyHealthPresets;
}

static inline void StageActors_SetEnemyHealthPresetPtr(u16 *ptr) {
    gCore_EnemyHealthPresets = (s32)(uintptr_t)ptr;
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleLegalDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleLegalDesc - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleMainLogoDescs(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_TitleMainLogoDescs;
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleExtraDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleExtraDesc - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleWorkingLogoDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_TitleWorkingLogoDesc;
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleSubDescs(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleSubDescs - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleSubAltDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_TitleSubAltDesc;
}

static inline StageOverlayLayoutDesc *StageActors_GetTitlePressStartDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_TitleSubAltDesc;
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleSparkleDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleSparkleDesc - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleBackdropDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleBackdropDesc - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetTitleCopyrightDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_TitleCopyrightDesc - 0x20);
}

static inline StageOverlayLayoutDesc *StageActors_GetPausePanelDescs(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_PausePanelDescs;
}

static inline StageOverlayLayoutDesc *StageActors_GetPauseSubDescs(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)&gStage_PauseSubDescs;
}

static inline StageOverlayLayoutDesc *StageActors_GetPauseHeaderDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_PauseHeaderDesc - 8);
}

static inline StageOverlayLayoutDesc *StageActors_GetPauseBgDesc(void) {
    return (StageOverlayLayoutDesc *)(uintptr_t)((u8 *)(uintptr_t)&gStage_PauseBgDesc - 8);
}

static inline StageSparklePaletteEntry *StageActors_GetSparklePalette(void) {
    return (StageSparklePaletteEntry *)(uintptr_t)&gStage_SparklePalette;
}

static inline StageOscillatorState *StageActors_GetPromptPulseState(void) {
    return (StageOscillatorState *)(uintptr_t)&gStage_PromptPulseState;
}

static inline StageMenuOverlayNode *StageActors_GetIntroPromptOverlay(void) {
    return (StageMenuOverlayNode *)(uintptr_t)gStage_IntroPromptOverlay;
}

static inline void StageActors_SetIntroPromptOverlay(StageMenuOverlayNode *node) {
    gStage_IntroPromptOverlay = (u32)(uintptr_t)node;
}

static inline StageTimeCounter *StageActors_GetTitleIdleTimer(void) {
    return (StageTimeCounter *)(uintptr_t)&gStage_TitleIdleTimer;
}

static inline StageTimeCounter *StageActors_GetMissionTimer(void) {
    return (StageTimeCounter *)(uintptr_t)&gStage_MissionTimer;
}

static inline MissionBriefingInfo *StageActors_GetCurrentMissionBriefing(void) {
    return (MissionBriefingInfo *)(uintptr_t)gStage_CurrentMissionBriefing;
}

static inline void StageActors_SetCurrentMissionBriefing(MissionBriefingInfo *info) {
    gStage_CurrentMissionBriefing = (u32)(uintptr_t)info;
}

static inline MissionObjective *StageActors_GetCurrentMissionObjectives(void) {
    return (MissionObjective *)(uintptr_t)gStage_CurrentMissionObjectives;
}

static inline void StageActors_SetCurrentMissionObjectives(MissionObjective *objs) {
    gStage_CurrentMissionObjectives = (u32)(uintptr_t)objs;
}

static inline MissionBriefingInfo *StageActors_GetMissionBriefingTable(void) {
    return (MissionBriefingInfo *)(uintptr_t)&gStage_MissionBriefingTable;
}

static inline MissionFormattedText *StageActors_GetFormattedObjectiveText(void) {
    return (MissionFormattedText *)(uintptr_t)&gStage_FormattedObjectiveText;
}

static inline s8 *StageActors_GetObjectiveLabelBuffer(void) {
    return (s8 *)(uintptr_t)&gStage_ObjectiveLabelBuffer;
}

static inline u8 *StageActors_GetTriggerFlagArray(void) {
    return (u8 *)(uintptr_t)&gAi_MissionFlagTable;
}

static inline void *StageActors_GetDefaultWorldRoomList(void) {
    return *(void **)(uintptr_t)gAi_WorldRootPtr;
}

static inline void *StageActors_GetWorldRootPtr(void) {
    return (void *)(uintptr_t)gAi_WorldRootPtr;
}

static inline s16 StageActors_PtrToS16(const void *ptr) {
    return (s16)(intptr_t)ptr;
}

static inline void *StageActors_S16ToPtr(s16 val) {
    return (void *)(uintptr_t)(u32)(s32)val;
}

static inline void *StageActors_OffsetPtr(void *base, s32 offset) {
    return (u8 *)base + offset;
}

static inline void *StageActors_ConstStrPtr(const char *str) {
    return (void *)(uintptr_t)str;
}

static inline u8 StageMenuOverlay_GetSpriteHeight(const StageMenuOverlayNode *node) {
    return (u8)((node->style_flags >> 24) & 0xFFU);
}

static inline u8 StageMenuOverlay_GetHeightByte(const StageMenuOverlayNode *node) {
    return (u8)((node->style_flags >> 16) & 0xFFU);
}

static inline void StageMenuOverlay_SetHeightByte(StageMenuOverlayNode *node, u8 val) {
    node->style_flags = (node->style_flags & ~0x00FF0000U) | ((u32)val << 16);
}

static inline u8 StageMenuOverlay_GetAlphaByte(const StageMenuOverlayNode *node) {
    return (u8)(node->color_rgba & 0xFF);
}

static inline void StageMenuOverlay_SetAlphaByte(StageMenuOverlayNode *node, u8 alpha) {
    node->color_rgba = (s32)(((u32)node->color_rgba & ~0xFFU) | alpha);
}

static inline u8 *StageActors_GetOverlaySlotValueU8(const StageMenuEntry *entry) {
    return (u8 *)entry->value_ptr;
}

static inline s32 *StageActors_GetOverlaySlotValueS32(const StageMenuEntry *entry) {
    return (s32 *)entry->value_ptr;
}

static inline f32 *StageActors_GetOverlaySlotValueF32(const StageMenuEntry *entry) {
    return (f32 *)entry->value_ptr;
}

static inline StageMenuEntry *StageActors_GetEntryAtIndex(StageMenuPageDef *page, s32 index) {
    return &page->entries[index];
}

static inline s8 *StageActors_GetObjectiveTextBytes(void *str_ptr) {
    return (s8 *)str_ptr;
}

static inline void StageActors_CallPrintf(void *dst, const void *fmt, s32 *args) {
    StageActorsPrintfImplFn printf_fn = (StageActorsPrintfImplFn)_Printf;
    s32 len = printf_fn(Mem_CopyAndAdvance, dst, fmt, args);
    if (len >= 0) {
        ((u8 *)dst)[len] = 0;
    }
}

static inline u8 *StageActors_ToHudTextPtr(void *ptr) {
    return (u8 *)ptr;
}

static inline char *StageActors_ToCharPtr(s8 *ptr) {
    return (char *)ptr;
}

static inline u16 *StageActors_ToU16PosPtr(Vec3f *vec) {
    return (u16 *)vec;
}

static inline void **StageActors_GetSecondaryCamPtrPtr(void) {
    return (void **)(uintptr_t)&gCamera_PlayerState;
}

static inline u16 *StageActors_SaveHeaderToU16Ptr(StageSaveHeaderBuffer *buf) {
    return (u16 *)buf;
}

static inline void **StageActors_ToVoidRoomListPtr(void *room_list) {
    return (void **)room_list;
}

static inline void StageActors_RestoreEntryNavTargets(StageMenuEntry *entry) {
    u8 *backup = StageActors_GetMenuNavBackupBytes();
    s32 i;
    for (i = 0; i < 4; i++) {
        entry->nav_targets[i] = (s8)backup[i];
    }
}

static inline s32 StageActors_ReadPakExtByte(s32 slot_index) {
    return (s32)(*(const s8 *)Pak_GetSlotNoteExt(slot_index));
}

static inline StageMenuPageDef *StageActors_GetPendingMenuPage(void) {
    return (StageMenuPageDef *)(uintptr_t)gStage_ActiveMenuPage;
}

static inline void StageActors_SetPendingMenuPage(StageMenuPageDef *page) {
    gStage_ActiveMenuPage = (s32)(uintptr_t)page;
}

static inline StageLookupTableHeader *StageActors_PageAsLookupHeader(StageMenuPageDef *page) {
    return (StageLookupTableHeader *)page;
}

static inline StageMenuEntry *StageActors_LookupEntryAsMenuEntry(void *entry) {
    return (StageMenuEntry *)entry;
}

static inline StageMenuOverlayNode *StageActors_S8ToOverlayNode(s8 *ptr) {
    return (StageMenuOverlayNode *)(void *)ptr;
}

static inline void StageActors_CallS32Callback(StageMenuVoidFn fn) {
    fn();
}

static inline s32 StageActors_MulU32High(u32 a, u32 b) {
    return (s32)(((u64)a * (u64)b) >> 32);
}

static inline u8 *StageActors_GetMultiplayerSlotsBytes(void) {
    return (u8 *)(uintptr_t)&gStage_MultiplayerSlots;
}

static inline s8 *StageActors_GetSaveHeaderPayloadS8(void) {
    return (s8 *)StageActors_GetSaveHeaderBuf()->payload;
}

static inline void BitStream_SetWriterBuffer(BitStreamContext *stream, s8 *buffer) {
    stream->byte_ptr = (u8 *)buffer;
    buffer[0] = 0;
}

static inline void BitStream_SetReaderBuffer(BitStreamContext *stream, s32 buffer_addr) {
    stream->byte_ptr = (u8 *)(uintptr_t)(u32)buffer_addr;
}

static inline u8 *StageActors_GetStageOverlayPixelBytes(StageMenuOverlayNode *node) {
    return (u8 *)node->pixel_buf;
}

static inline s8 *StageActors_GetStageOverlayPixelS8(StageMenuOverlayNode *node) {
    return (s8 *)node->pixel_buf;
}

static inline void **StageActors_CastSlotAddr(StageMenuOverlayNode **slot) {
    return (void **)slot;
}

static inline void **StageActors_CastPageToSlots(StageMenuPageDef *page) {
    return (void **)page;
}

static inline u8 *StageActors_GetBackupMpBytes(StageSaveSlotBackup *backup) {
    return (u8 *)backup->mp_slots;
}

static inline StageOverlayLayoutDesc *StageActors_OffsetOverlayDesc(StageOverlayLayoutDesc *base, s32 index) {
    return &base[index];
}

static inline StageActorObject *StageActors_OffsetActorBytes(void *ptr) {
    return (StageActorObject *)ptr;
}

static inline void StageActors_SetStageOverlayRgba(StageMenuOverlayNode *node, u32 rgba) {
    node->color_rgba = (s32)rgba;
}

static inline s8 *StageActors_GetConstFmtS8(const char *str) {
    return (s8 *)(uintptr_t)str;
}

#endif /* LEVEL_STAGE_ACTORS_H */
