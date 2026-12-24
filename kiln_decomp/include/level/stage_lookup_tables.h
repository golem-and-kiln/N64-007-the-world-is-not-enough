#ifndef LEVEL_STAGE_LOOKUP_TABLES_H
#define LEVEL_STAGE_LOOKUP_TABLES_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"

typedef void (*StageMenuCallbackFn)(void);
typedef void (*StageMenuWidgetActionFn)(void *menu_ctx);
typedef void (*StageMenuMpActionFn)(void *player_actor);
typedef void *(*StageSaveProbeFn)(s32 slot_index);
typedef void (*StageSaveBuildHeaderFn)(const char *game_title);
typedef void (*StageMenuRowDrawFn)(void *row_data, s32 visible_flag, s32 selected_flag);
typedef void (*StageMenuRowFreeFn)(void **row_ptr);

typedef enum StageMissionUnlockId {
    STAGE_UNLOCK_COURIER = 1,
    STAGE_UNLOCK_KING_RANSOM = 2,
    STAGE_UNLOCK_THAMES_CHASE = 11,
    STAGE_UNLOCK_UNDERGROUND_LAIR = 16,
    STAGE_UNLOCK_COLD_RECEPTION = 18,
    STAGE_UNLOCK_NIGHT_WATCH = 20,
    STAGE_UNLOCK_MASQUERADE = 25,
    STAGE_UNLOCK_CITY_WALKWAYS_1 = 28,
    STAGE_UNLOCK_CITY_WALKWAYS_2 = 29,
    STAGE_UNLOCK_TURNCOAT = 33,
    STAGE_UNLOCK_FALLING_OUT = 34,
    STAGE_UNLOCK_MIDNIGHT_DEPARTURE = 38,
    STAGE_UNLOCK_MELTDOWN = 40,
    STAGE_UNLOCK_A_NEW_DAY = 41
} StageMissionUnlockId;

typedef enum StageBriefingCheatMode {
    STAGE_CHEAT_UNLOCK_A = 7,
    STAGE_CHEAT_UNLOCK_B = 8,
    STAGE_CHEAT_UNLOCK_C = 9
} StageBriefingCheatMode;

typedef enum StageQWatchInputKey {
    STAGE_QWATCH_KEY_LEFT = 30,
    STAGE_QWATCH_KEY_RIGHT = 31,
    STAGE_QWATCH_KEY_UP = 32,
    STAGE_QWATCH_KEY_DOWN = 33
} StageQWatchInputKey;

typedef enum StageAudioOutputMode {
    STAGE_AUDIO_STEREO = 0,
    STAGE_AUDIO_MONO = 1,
    STAGE_AUDIO_HEADPHONES = 2
} StageAudioOutputMode;

typedef enum StageSecretCheatIndex {
    STAGE_SECRET_CHEAT_17 = 17,
    STAGE_SECRET_CHEAT_20 = 20,
    STAGE_SECRET_CHEAT_22 = 22,
    STAGE_SECRET_CHEAT_27 = 27
} StageSecretCheatIndex;

typedef enum StageMpSlotOptionCategory {
    STAGE_MP_OPT_SCENARIO = 0,
    STAGE_MP_OPT_WEAPON_SET = 1,
    STAGE_MP_OPT_CHARACTER = 2
} StageMpSlotOptionCategory;

typedef enum StageMpSubmenuMode {
    STAGE_MP_LIST_WEAPON_SET = 0,
    STAGE_MP_LIST_CHARACTER = 1,
    STAGE_MP_LIST_RULES = 3
} StageMpSubmenuMode;

typedef enum StageMpRulesCategory {
    STAGE_MP_RULES_BASIC = 0,
    STAGE_MP_RULES_EXTENDED_A = 1,
    STAGE_MP_RULES_EXTENDED_B = 2
} StageMpRulesCategory;

typedef enum StageArenaRowType {
    STAGE_ARENA_ROW_LOCKED_A = 0x80,
    STAGE_ARENA_ROW_LOCKED_B = 0x81,
    STAGE_ARENA_ROW_SPACER = 0xFE,
    STAGE_ARENA_ROW_HEADER = 0xFF
} StageArenaRowType;

typedef enum StageToggleRowMode {
    STAGE_TOGGLE_TEAM_ALPHA = 0,
    STAGE_TOGGLE_TEAM_BETA = 1,
    STAGE_TOGGLE_SUMMARY_HEADER = 0xFF
} StageToggleRowMode;

typedef enum PakMenuSlotAction {
    PAK_ACTION_LOAD = 1,
    PAK_ACTION_SAVE = 2,
    PAK_ACTION_DELETE = 3
} PakMenuSlotAction;

typedef enum PakMenuErrorFlag {
    PAK_ERR_FLAG_NONE = 0,
    PAK_ERR_FLAG_EXECUTE = 0x2000,
    PAK_ERR_FLAG_CONFIRM = 0x4000,
    PAK_ERR_FLAG_REFRESH = 0x8000
} PakMenuErrorFlag;

typedef enum PakVirtualKeyboardState {
    PAK_VK_STATE_IDLE = 0,
    PAK_VK_STATE_WAIT_COUNTDOWN = 1,
    PAK_VK_STATE_ACTIVE = 2,
    PAK_VK_STATE_COMPLETE = 0xFF
} PakVirtualKeyboardState;

typedef enum PakVirtualKeyboardMode {
    PAK_VK_MODE_CLOSE = 0,
    PAK_VK_MODE_PROMPT_1 = 1,
    PAK_VK_MODE_PROMPT_3 = 3,
    PAK_VK_MODE_PROMPT_4 = 4,
    PAK_VK_MODE_PAK_INIT_F = 15,
    PAK_VK_MODE_PAK_CHECK_10 = 16,
    PAK_VK_MODE_PAK_FORMAT_12 = 18,
    PAK_VK_MODE_PAK_READY_20 = 32,
    PAK_VK_MODE_PAK_FULL_21 = 33,
    PAK_VK_MODE_PAK_RETRY_22 = 34,
    PAK_VK_MODE_PAK_SAVE_24 = 36,
    PAK_VK_MODE_PAK_NAME_25 = 37,
    PAK_VK_MODE_PAK_WRITE_30 = 48,
    PAK_VK_MODE_KEYBOARD_40 = 0x40,
    PAK_VK_MODE_KEYBOARD_41 = 0x41,
    PAK_VK_MODE_PAK_CONFIRM_60 = 0x60,
    PAK_VK_MODE_PAK_PROMPT_62 = 0x62,
    PAK_VK_MODE_PAK_PROMPT_63 = 0x63,
    PAK_VK_MODE_PAK_CORRUPT_94 = 0x94,
    PAK_VK_MODE_CONFIRM_END_MP = 0x108,
    PAK_VK_MODE_CONFIRM_EXIT = 0x109,
    PAK_VK_MODE_CONFIRM_10A = 0x10A,
    PAK_VK_MODE_CONFIRM_10B = 0x10B,
    PAK_VK_MODE_CONFIRM_10C = 0x10C,
    PAK_VK_MODE_CONFIRM_DELETE = 0x10D,
    PAK_VK_MODE_CONFIRM_OVERWRITE = 0x10E,
    PAK_VK_MODE_CONFIRM_QUIT = 0x111
} PakVirtualKeyboardMode;

typedef enum PakPromptResult {
    PAK_PROMPT_RES_YES = 1,
    PAK_PROMPT_RES_NO = 2
} PakPromptResult;

typedef enum PakNameEntryStep {
    PAK_NAME_STEP_CHECK = 3,
    PAK_NAME_STEP_ADVANCE = 4
} PakNameEntryStep;

typedef struct StageTableOverlayNode {
    struct StageTableOverlayNode *next;
    struct StageTableOverlayNode *prev;
    u32 pad_08[2];
    s32 color_rgba;
    s32 pos_y_or_flags;
    char *text_ptr;
    s16 text_len;
    u16 text_flags;
    u16 coord_x;
    u16 coord_y;
    u16 default_width;
    s16 width;
    u32 style_flags;
} StageTableOverlayNode;

typedef struct StageMenuOverlayPair {
    StageTableOverlayNode *left;
    StageTableOverlayNode *right;
} StageMenuOverlayPair;

typedef struct StageMenuBriefingTriple {
    StageTableOverlayNode *left;
    StageTableOverlayNode *right;
    u32 pad_08;
} StageMenuBriefingTriple;

typedef struct StageMenuListRow {
    void *item_ptr;
    u16 pos_x;
    u16 pos_y;
    u8 item_id;
    u8 pad_09[3];
} StageMenuListRow;

typedef struct StageMenuWidget {
    u16 text_id;
    u16 pad_02;
    StageMenuWidgetActionFn on_update;
    StageTableOverlayNode *overlay;
    u16 flags;
    u16 pad_0E;
    void *data_ptr;
    s32 param;
    u16 pos_x_or_value;
    u8 pos_y_hi;
    u8 color_idx;
    u8 state_flags;
    u8 pad_1D[7];
    s8 nav_up;
    s8 nav_down;
    s8 nav_left;
    s8 nav_right;
} StageMenuWidget;

typedef struct StageMenuPage {
    StageMenuWidget *widgets;
    u8 focused_index;
    u8 pad_05;
    u16 return_page_id;
    StageMenuCallbackFn on_open;
    StageMenuCallbackFn on_close;
} StageMenuPage;

typedef struct StageMenuContext {
    StageTableOverlayNode *root_overlay;
    u32 pad_04;
    u8 cursor_dirty;
    u8 pad_09[3];
    StageMenuPage *prev_page;
    StageMenuPage *current_page;
    u16 page_id;
    u16 return_page_id;
    StageMenuWidget *active_widget;
    StageTableOverlayNode *cursor_overlay;
    void *backdrop_actor;
    u32 pad_24;
    u8 repeat_delay;
    s8 repeat_dir;
    u16 nav_button;
    u8 confirm_flag;
    u8 dirty_flag;
    u8 locked_flag;
    u8 refresh_flag;
    u8 text_alpha;
    u8 pad_31[3];
} StageMenuContext;

typedef struct StageMenuActor {
    u8 pad_00[0x24];
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f prev_rot;
    f32 scale;
    u32 flags;
    u32 render_flags;
    u32 state_flags;
    f32 preview_model_scale;
    void *anim_state;
    void *ext_data;
    s32 model_handle;
    s32 pad_74;
    u16 type_id;
    s16 state_code;
    u16 state_timer;
    u16 state_duration;
    s8 draw_layer;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 tint_a;
    u8 pad_85[3];
} StageMenuActor;

typedef struct StageMenuVisualComponent {
    u8 pad_00[0x20];
    TwineMotionMetrics *motion_metrics;
    u8 pad_24[0x3C];
} StageMenuVisualComponent;

typedef struct StageMenuMotionExt {
    u8 pad_00[0x50];
    u32 primary_slot;
    u32 pad_54;
    u32 secondary_slot;
} StageMenuMotionExt;

typedef struct StagePlayerConfigSlot {
    u8 control_style;
    u8 pad_01[3];
    s32 character_id;
    u8 pad_08;
    u8 team_index;
    u8 pad_0A[2];
    char player_name[12];
} StagePlayerConfigSlot;

typedef struct StagePlayerProfile {
    u8 auto_aim;
    u8 look_invert;
    u8 look_ahead;
    u8 pad_03;
    u8 crouch_toggle;
    u8 aim_mode;
    u8 sight_visible;
    u8 weapon_switch;
    u8 radar_visible;
    u8 control_style;
    u8 pad_0A[0x96];
} StagePlayerProfile;

typedef struct StagePlayerWeaponSlot {
    u8 unlocked;
    u8 pad_01;
    u8 slot_param;
    u8 pad_03[5];
} StagePlayerWeaponSlot;

typedef struct StagePlayerHeadConfig {
    u8 pad_00[0x0E];
    s8 head_id;
} StagePlayerHeadConfig;

typedef struct StagePlayerStats {
    u8 pad_00[0x0C];
    s16 kills;
    s16 deaths;
    u8 pad_10;
    u8 eliminated_flag;
} StagePlayerStats;

typedef struct StagePlayerExt {
    u8 pad_00[0xB4];
    StagePlayerStats *stats;
    u8 pad_B8[0xBC];
    u8 selected_character_slot;
    u8 character_index;
    u8 pad_176[0x86];
    StagePlayerWeaponSlot weapon_slots[40];
    u8 pad_33C;
} StagePlayerExt;

typedef struct StagePlayerBodySlot {
    u8 pad_00[0x68];
    StagePlayerHeadConfig *head_config;
    StagePlayerExt *player_ext;
} StagePlayerBodySlot;

typedef struct StageMpCharacterEntry {
    s16 preview_model;
    s16 preview_anim;
    u32 pad_04;
    StageMenuMpActionFn on_select;
    u32 pad_0C;
} StageMpCharacterEntry;

typedef struct StageWeaponPreviewEntry {
    u16 header_pad;
    u16 weapon_category;
    u8 pad_04[0x38];
    s16 preview_model;
    s16 preview_anim;
    u8 pad_40[0x52];
    u16 clip_id;
    u8 pad_94[0x0A];
    u8 character_id;
    u8 pad_9F[0x39];
    f32 preview_pos_x;
    f32 preview_pos_y;
    f32 preview_scale;
    f32 preview_yaw_deg;
} StageWeaponPreviewEntry;

typedef struct StageMpRuleLabelEntry {
    u8 pad_00[6];
    u16 text_id;
} StageMpRuleLabelEntry;

typedef struct StageMpOptionGroupDesc {
    StageMpRuleLabelEntry *entries;
    u8 count;
    u8 pad_05[3];
} StageMpOptionGroupDesc;

typedef struct StageSelectTextEntry {
    StageMenuWidget *widgets_base;
    StageMenuWidget *selected_widget;
    StageTableOverlayNode *cursor_overlay;
    u8 pad_0C;
    u8 edit_active;
    u8 pad_0E;
    u8 submit_flag;
} StageSelectTextEntry;

typedef struct StageSelectTextEntryBox {
    StageSelectTextEntry *entry;
} StageSelectTextEntryBox;

typedef struct StageIndexedContainerView {
    u8 pad_00[0x18];
    s8 selected_index;
} StageIndexedContainerView;

typedef struct StageCameraSlot {
    u8 pad_00[0xF4];
    void *room_list;
    s32 pad_F8;
    s32 override_active;
    u32 flags;
} StageCameraSlot;

typedef struct StageLevelSessionHeader {
    u8 level_id;
    u8 difficulty;
} StageLevelSessionHeader;

typedef struct StageMenuBootConfig {
    s32 multiplayer_active;
    u8 pad_04;
    u8 pal_flag;
} StageMenuBootConfig;

typedef struct StageOverlayDesc {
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
    s16 layer_id;
    u16 pad_22;
} StageOverlayDesc;

typedef struct PakVirtualKeyboardCtx {
    u16 state;
    u16 delay_frames;
    s16 active_mode;
    u16 name_entry_step;
} PakVirtualKeyboardCtx;

typedef struct StageOverlaySlotDesc {
    u16 pad_00;
    u16 layer_id;
    u8 layer_byte;
    u8 pad_05[3];
} StageOverlaySlotDesc;

typedef struct StageUiBox {
    s32 value;
} StageUiBox;

typedef struct StageUiU16Box {
    u16 value;
} StageUiU16Box;

typedef struct StageUiU8Box {
    u8 value;
} StageUiU8Box;

static inline StageMenuContext *StageMenu_GetContext(void) {
    return (StageMenuContext *)(uintptr_t)gCamera_HudAlphaState;
}

static inline StageMenuActor *StageMenu_GetPauseActor(void) {
    return (StageMenuActor *)(uintptr_t)gCore_PauseMenuActor;
}

static inline StageLevelSessionHeader *StageMenu_GetLevelSessionHeader(void) {
    return (StageLevelSessionHeader *)(uintptr_t)&gStageMenu_LevelSessionHeader;
}

static inline StagePlayerConfigSlot *StageMenu_GetPlayerConfigSlots(void) {
    return (StagePlayerConfigSlot *)(uintptr_t)&gStage_MultiplayerSlots;
}

static inline StagePlayerProfile *StageMenu_GetPlayerProfiles(void) {
    return (StagePlayerProfile *)(uintptr_t)&gStage_PlayerSaveRecords;
}

static inline StagePlayerBodySlot **StageMenu_GetPlayerBodySlots(void) {
    return (StagePlayerBodySlot **)(uintptr_t)&gAi_MainPlayerActor;
}

static inline StagePlayerBodySlot **StageMenu_GetActivePlayerActors(void) {
    return (StagePlayerBodySlot **)(uintptr_t)&gStageMenu_ActivePlayerActors;
}

static inline StageMenuBootConfig *StageMenu_GetBootConfig(void) {
    return (StageMenuBootConfig *)(uintptr_t)&gStageMenu_BootConfig;
}

static inline StageSelectTextEntry *StageMenu_GetSelectTextEntry(void) {
    return ((StageSelectTextEntryBox *)(uintptr_t)&gCore_MissionSelectEntry)->entry;
}

static inline PakVirtualKeyboardCtx *StageMenu_GetVirtualKeyboardCtx(void) {
    return (PakVirtualKeyboardCtx *)(uintptr_t)&gStageMenu_VirtualKeyboardCtx;
}

static inline StageTableOverlayNode *StageMenu_GetPrimaryOverlay(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_PrimaryOverlay;
}

static inline void StageMenu_SetPrimaryOverlay(StageTableOverlayNode *node) {
    gStageMenu_PrimaryOverlay = (u32)(uintptr_t)node;
}

static inline StageTableOverlayNode *StageMenu_GetSecondaryOverlay(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_SecondaryOverlay;
}

static inline void StageMenu_SetSecondaryOverlay(StageTableOverlayNode *node) {
    gStageMenu_SecondaryOverlay = (u32)(uintptr_t)node;
}

static inline StageTableOverlayNode *StageMenu_GetOverlayTextSlot(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_OverlayTextSlot;
}

static inline void StageMenu_SetOverlayTextSlot(StageTableOverlayNode *node) {
    gStageMenu_OverlayTextSlot = (u32)(uintptr_t)node;
}

static inline StageTableOverlayNode *StageMenu_GetPakHeaderPrimary(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_PakHeaderPrimary;
}

static inline void StageMenu_SetPakHeaderPrimary(StageTableOverlayNode *node) {
    gStageMenu_PakHeaderPrimary = (u32)(uintptr_t)node;
}

static inline StageTableOverlayNode *StageMenu_GetPakHeaderSecondary(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_PakHeaderSecondary;
}

static inline void StageMenu_SetPakHeaderSecondary(StageTableOverlayNode *node) {
    gStageMenu_PakHeaderSecondary = (u32)(uintptr_t)node;
}

static inline StageTableOverlayNode **StageMenu_GetOverlayLayerTable(void) {
    return (StageTableOverlayNode **)(uintptr_t)&gCore_StageOptionOverlays;
}

static inline StageTableOverlayNode **StageMenu_GetMpRuleOverlayTable(void) {
    return (StageTableOverlayNode **)(uintptr_t)&gStageMenu_MpRuleOverlayTable;
}

static inline StageTableOverlayNode **StageMenu_GetMpWeaponOverlayTable(void) {
    return (StageTableOverlayNode **)(uintptr_t)&gStageMenu_MpWeaponOverlayTable;
}

static inline StageMenuOverlayPair *StageMenu_GetPakSlotPairs(void) {
    return (StageMenuOverlayPair *)(uintptr_t)&gStageMenu_PakSlotPairs;
}

static inline StageMenuOverlayPair *StageMenu_GetArenaRowPairs(void) {
    return (StageMenuOverlayPair *)(uintptr_t)&gStageMenu_ArenaRowPairs;
}

static inline StageMenuBriefingTriple *StageMenu_GetBriefingTriples(void) {
    return (StageMenuBriefingTriple *)(uintptr_t)&gStageMenu_BriefingTriples;
}

static inline StageMenuOverlayPair *StageMenu_GetBriefingSummaryPair(void) {
    return (StageMenuOverlayPair *)(uintptr_t)&gStageMenu_BriefingSummaryPair;
}

static inline StageTableOverlayNode *StageMenu_GetBriefingSummaryLabel(void) {
    return (StageTableOverlayNode *)(uintptr_t)gStageMenu_BriefingSummaryLabel;
}

static inline void StageMenu_SetBriefingSummaryLabel(StageTableOverlayNode *node) {
    gStageMenu_BriefingSummaryLabel = (u32)(uintptr_t)node;
}

static inline StageMenuActor *StageMenu_GetPreviewActor(void) {
    return (StageMenuActor *)(uintptr_t)gStageMenu_PreviewActor;
}

static inline void StageMenu_SetPreviewActor(StageMenuActor *actor) {
    gStageMenu_PreviewActor = (u32)(uintptr_t)actor;
}

static inline StageMenuVisualComponent *StageMenu_GetPreviewCameraVisual(void) {
    return (StageMenuVisualComponent *)(uintptr_t)gStageMenu_PreviewCameraVisual;
}

static inline void StageMenu_SetPreviewCameraVisual(StageMenuVisualComponent *visual) {
    gStageMenu_PreviewCameraVisual = (u32)(uintptr_t)visual;
}

static inline StageCameraSlot *StageMenu_GetPrimaryCameraSlot(void) {
    return (StageCameraSlot *)(uintptr_t)gStageMenu_PrimaryCameraSlot;
}

static inline void *StageMenu_GetCurrentOptionContainer(void) {
    return (void *)(uintptr_t)gStageMenu_CurrentOptionContainer;
}

static inline void StageMenu_SetCurrentOptionContainer(void *container) {
    gStageMenu_CurrentOptionContainer = (u32)(uintptr_t)container;
}

static inline StageIndexedContainerView *StageMenu_GetOptionContainerView(void) {
    return (StageIndexedContainerView *)(uintptr_t)gStageMenu_CurrentOptionContainer;
}

static inline StageMpCharacterEntry *StageMenu_GetMpCharacterTable(void) {
    return (StageMpCharacterEntry *)(uintptr_t)&gStageMenu_MpCharacterTable;
}

static inline StageWeaponPreviewEntry *StageMenu_GetWeaponPreviewTable(void) {
    return (StageWeaponPreviewEntry *)((uintptr_t)&gStageMenu_WeaponPreviewTable - 2U);
}

static inline StageMpRuleLabelEntry *StageMenu_GetMpRulesBasicTable(void) {
    return (StageMpRuleLabelEntry *)(uintptr_t)&gStageMenu_MpRulesBasicTable;
}

static inline StageMpRuleLabelEntry *StageMenu_GetMpRulesExtendedTable(void) {
    return (StageMpRuleLabelEntry *)(uintptr_t)&gStageMenu_MpRulesExtendedTable;
}

static inline StageMpOptionGroupDesc *StageMenu_GetMpOptionGroups(void) {
    return (StageMpOptionGroupDesc *)(uintptr_t)&gAi_MpPlayerSlots;
}

static inline u16 *StageMenu_GetWeaponBankTable(s32 slot_idx) {
    u32 *entries = (u32 *)(uintptr_t)&gCore_WeaponBankTable;
    return (u16 *)(uintptr_t)entries[slot_idx * 3];
}

static inline u16 *StageMenu_GetStageSelectWeaponSlots(void) {
    return (u16 *)(uintptr_t)&gCore_StageSelectWeaponSlots;
}

static inline s32 *StageMenu_GetPaletteColors(void) {
    return (s32 *)(uintptr_t)&gCamera_HudTextColorTable;
}

static inline s32 *StageMenu_GetQWatchSequence(void) {
    return (s32 *)(uintptr_t)&gStageMenu_QWatchSequence;
}

static inline TwineTimeCounter *StageMenu_GetBestStageTimes(void) {
    return (TwineTimeCounter *)(uintptr_t)&gStage_LevelTimeRecords;
}

static inline TwineTimeCounter *StageMenu_GetTotalBestTimes(void) {
    return (TwineTimeCounter *)(uintptr_t)&gStage_BestStageTimeCounters;
}

static inline TwineTimeCounter *StageMenu_GetParStageTimes(void) {
    return (TwineTimeCounter *)(uintptr_t)&gStageMenu_ParStageTimes;
}

static inline TwineTimeCounter *StageMenu_GetExtraModeTimeTable(void) {
    return (TwineTimeCounter *)(uintptr_t)&gStageMenu_ExtraModeTimeTable;
}

static inline u8 *StageMenu_GetUnlockedDiffPerStage(void) {
    return (u8 *)(uintptr_t)&gStageCompletionFlags;
}

static inline s16 *StageMenu_GetMpPlayerScores(void) {
    return (s16 *)(uintptr_t)&gStageMenu_MpPlayerScores;
}

static inline s16 *StageMenu_GetMpTeamScores(void) {
    return (s16 *)(uintptr_t)&gStageMenu_MpTeamScores;
}

static inline s16 *StageMenu_GetMpCharacterSelection(void) {
    return (s16 *)(uintptr_t)&gStageMenu_MpCharacterSelection;
}

static inline s16 *StageMenu_GetMpWeaponSelection(void) {
    return (s16 *)(uintptr_t)&gStageMenu_MpWeaponSelection;
}

static inline u8 *StageMenu_GetMissionSlotByte7B(void) {
    return (u8 *)(uintptr_t)&gStage_UnlockedCheatsA[0];
}

static inline u8 *StageMenu_GetMissionSlotByte7F(void) {
    return (u8 *)(uintptr_t)&gCore_DifficultyFlag7F;
}

static inline u8 *StageMenu_GetMissionSlotByte80(void) {
    return (u8 *)(uintptr_t)&gCore_DifficultyFlag80;
}

static inline u8 *StageMenu_GetMissionSlotByte81(void) {
    return (u8 *)(uintptr_t)&gCore_DifficultyFlag81;
}

static inline u16 *StageMenu_GetRewardBannerA(void) {
    return (u16 *)(uintptr_t)&gStageMenu_RewardBannerA;
}

static inline u16 *StageMenu_GetRewardBannerB(void) {
    return (u16 *)(uintptr_t)&gStageMenu_RewardBannerB;
}

static inline u16 *StageMenu_GetRewardBannerC(void) {
    return (u16 *)(uintptr_t)&gStageMenu_RewardBannerC;
}

static inline u32 *StageMenu_GetHiResModeWords(void) {
    return (u32 *)(uintptr_t)&gStageMenu_HiResModeWords;
}

static inline StageOverlayDesc *StageMenu_GetPakOverlayDescs(void) {
    return (StageOverlayDesc *)((uintptr_t)&gStageMenu_PakOverlayDescs - 0x6C);
}

static inline StageOverlayDesc *StageMenu_GetOverlaySlotDesc(void) {
    return (StageOverlayDesc *)((uintptr_t)&gStageMenu_OverlaySlotDesc - 0x20);
}

static inline StageOverlaySlotDesc *StageMenu_GetOverlayPromptDesc(void) {
    return (StageOverlaySlotDesc *)(uintptr_t)&gStageMenu_OverlayPromptDesc;
}

static inline void *StageMenu_OffsetPtr(void *base, s32 byte_offset) {
    return (void *)((u8 *)base + byte_offset);
}

static inline u16 StageMenu_PtrToU16Arg(const void *ptr) {
    return (u16)(uintptr_t)ptr;
}

static inline StageMenuWidget *StageMenu_U16ArgToWidget(u16 raw_arg) {
    return (StageMenuWidget *)(uintptr_t)raw_arg;
}

static inline s32 StageMenu_WidgetGetDataAsS32(const StageMenuWidget *widget) {
    return (s32)(intptr_t)widget->data_ptr;
}

static inline u8 *StageMenu_WidgetGetDataAsU8Ptr(const StageMenuWidget *widget) {
    return (u8 *)widget->data_ptr;
}

static inline s8 *StageMenu_WidgetGetDataAsS8Ptr(const StageMenuWidget *widget) {
    return (s8 *)widget->data_ptr;
}

static inline s32 *StageMenu_WidgetGetDataAsS32Ptr(const StageMenuWidget *widget) {
    return (s32 *)widget->data_ptr;
}

static inline void **StageMenu_VisualAsVoidPtrPtr(StageMenuVisualComponent *visual) {
    return (void **)visual;
}

static inline s16 StageMenu_WidgetGetParamLo(const StageMenuWidget *widget) {
    return (s16)(widget->param & 0xFFFF);
}

static inline u32 StageMenu_PackWidgetStyleParam(s32 value, s32 base_bits) {
    return (u32)(((value & 0xFFFF) << 16) | base_bits);
}

static inline void StageMenu_OverlaySetBlendBits(StageTableOverlayNode *node, u32 blend_bits) {
    node->style_flags = (node->style_flags & ~0xFCU) | (blend_bits & 0xFCU);
}

static inline void StageMenu_OverlaySetColorWithAlpha(StageTableOverlayNode *node, s32 base_color, u8 alpha) {
    node->color_rgba = (s32)(((u32)base_color & ~0xFFU) | alpha);
}

static inline void StageMenu_OverlaySetByte28(StageTableOverlayNode *node, u8 top_byte) {
    node->style_flags = (node->style_flags & ~0xFF000000U) | ((u32)top_byte << 24);
}

static inline void StageMenu_OverlaySetByte29(StageTableOverlayNode *node, s8 byte29) {
    node->style_flags = (node->style_flags & ~0x00FF0000U) | ((u32)(u8)byte29 << 16);
}

static inline void *StageMenu_ProbePakNote(s32 slot_index) {
    StageSaveProbeFn fn = (StageSaveProbeFn)(uintptr_t)SaveData_ProbePak;
    return fn(slot_index);
}

static inline void StageMenu_BuildPakSlotHeader(const char *game_title) {
    StageSaveBuildHeaderFn fn = (StageSaveBuildHeaderFn)(uintptr_t)SaveData_BuildSlotHeader;
    fn(game_title);
}

static inline void *StageMenu_StrArg(const char *str) {
    return (void *)(uintptr_t)str;
}

static inline void *StageMenu_DataArg(const u32 *data) {
    return (void *)(uintptr_t)data;
}

static inline s32 StageMenu_GetHighlightFromPtr(const void *ptr) {
    return (s32)(intptr_t)ptr;
}

static inline s32 StageMenu_PairToS32(const StageMenuOverlayPair *pair) {
    return (s32)(intptr_t)pair;
}

static inline StageMenuOverlayPair *StageMenu_GetPairFromRow(const StageMenuListRow *row) {
    return (StageMenuOverlayPair *)row->item_ptr;
}

static inline StageTableOverlayNode *StageMenu_GetNodeFromRow(const StageMenuListRow *row) {
    return (StageTableOverlayNode *)row->item_ptr;
}

static inline StageMenuOverlayPair *StageMenu_GetPairFromPtrSlot(void **slot_ptr) {
    return (StageMenuOverlayPair *)(*slot_ptr);
}

static inline StageTableOverlayNode *StageMenu_GetNodeFromS32Slot(s32 *slot_ptr) {
    return (StageTableOverlayNode *)(uintptr_t)(u32)(*slot_ptr);
}

static inline StageMenuListRow *StageMenu_GetRowFromEntry(s32 raw_entry) {
    return (StageMenuListRow *)(uintptr_t)(u32)raw_entry;
}

static inline StageMenuListRow *StageMenu_GetSelectedRow(void *container) {
    return (StageMenuListRow *)TwineIndexedContainer_GetSelectedElement(container);
}

static inline u8 StageMenu_GetRowLowY(const StageMenuListRow *row) {
    return (u8)(row->pos_y & 0xFFU);
}

static inline void StageMenu_CopyWidgetNavToBackup(const StageMenuWidget *widget) {
    gStage_MenuNavBackupBytes[0] = widget->nav_up;
    gStage_MenuNavBackupBytes[1] = widget->nav_down;
    gStage_MenuNavBackupBytes[2] = widget->nav_left;
    gStage_MenuNavBackupBytes[3] = widget->nav_right;
}

#endif /* LEVEL_STAGE_LOOKUP_TABLES_H */
