#ifndef FRONTEND_MENUS_H
#define FRONTEND_MENUS_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "types/twine_sdk.h"

/* Named enums for frontend and multiplayer switch statements */

typedef enum FrontendBriefingTab {
    FRONTEND_TAB_OBJECTIVES = 0,
    FRONTEND_TAB_BRIEFING   = 1,
    FRONTEND_TAB_Q_BRANCH   = 2,
    FRONTEND_TAB_DOSSIER    = 3
} FrontendBriefingTab;

typedef enum FrontendBriefingRowKind {
    FRONTEND_ROW_DIFFICULTY = 0,
    FRONTEND_ROW_TARGET_TIME = 1,
    FRONTEND_ROW_BEST_TIME = 2,
    FRONTEND_ROW_MISSION_STATUS = 3,
    FRONTEND_ROW_SHOTS_FIRED = 4,
    FRONTEND_ROW_ACCURACY = 5,
    FRONTEND_ROW_ENEMIES_KILLED = 6,
    FRONTEND_ROW_CIVILIANS_HIT = 7
} FrontendBriefingRowKind;

typedef enum FrontendMissionType {
    FRONTEND_MISSION_COURIER       = 0x01,
    FRONTEND_MISSION_THAMES_CHASE  = 0x02,
    FRONTEND_MISSION_SUBWAY        = 0x0B,
    FRONTEND_MISSION_SOLAR_PLANT   = 0x12,
    FRONTEND_MISSION_AIRCRAFT      = 0x14,
    FRONTEND_MISSION_VALENTINE     = 0x19,
    FRONTEND_MISSION_FLASHBACK     = 0x1C,
    FRONTEND_MISSION_BUNKER        = 0x1D,
    FRONTEND_MISSION_CITY_STREETS  = 0x21,
    FRONTEND_MISSION_SKI_RESORT    = 0x22,
    FRONTEND_MISSION_NIGHT_CLUB    = 0x26,
    FRONTEND_MISSION_SUBMARINE     = 0x28,
    FRONTEND_MISSION_SILO          = 0x29
} FrontendMissionType;

typedef enum FrontendBotSkillLevel {
    FRONTEND_BOT_SKILL_ROOKIE  = 1,
    FRONTEND_BOT_SKILL_AGENT   = 2,
    FRONTEND_BOT_SKILL_SECRET  = 3,
    FRONTEND_BOT_SKILL_00_AGENT = 4,
    FRONTEND_BOT_SKILL_ELITE   = 5
} FrontendBotSkillLevel;

typedef enum FrontendTargetActorType {
    FRONTEND_TARGET_WEAPON_PICKUP = 0x28,
    FRONTEND_TARGET_FLAG_ITEM     = 0x29,
    FRONTEND_TARGET_OBJ_CRATE     = 0x41,
    FRONTEND_TARGET_TEAM_BASE     = 0x42,
    FRONTEND_TARGET_UPLINK_TERM   = 0x45,
    FRONTEND_TARGET_ARMOR_PICKUP  = 0x55
} FrontendTargetActorType;

typedef enum FrontendBotAiState {
    FRONTEND_BOT_STATE_IDLE            = 0,
    FRONTEND_BOT_STATE_ROAM            = 1,
    FRONTEND_BOT_STATE_SEEK_TARGET     = 2,
    FRONTEND_BOT_STATE_RETREAT         = 3,
    FRONTEND_BOT_STATE_NAV_TO_WAYPOINT = 4,
    FRONTEND_BOT_STATE_NAV_TO_NEXT     = 5,
    FRONTEND_BOT_STATE_DEAD            = 6,
    FRONTEND_BOT_STATE_INTERACT        = 7,
    FRONTEND_BOT_STATE_STRAFE_CHECK    = 8,
    FRONTEND_BOT_STATE_STRAFE_LEFT     = 9,
    FRONTEND_BOT_STATE_STRAFE_RIGHT    = 10
} FrontendBotAiState;

typedef enum FrontendRadarBlipOwner {
    FRONTEND_BLIP_TEAM_RED  = 0,
    FRONTEND_BLIP_TEAM_BLUE = 1,
    FRONTEND_BLIP_NEUTRAL   = 2
} FrontendRadarBlipOwner;

typedef enum FrontendMatchMode {
    FRONTEND_MODE_DEATHMATCH     = 1,
    FRONTEND_MODE_CAPTURE_FLAG   = 2,
    FRONTEND_MODE_UPLINK         = 3,
    FRONTEND_MODE_KING_OF_HILL   = 4,
    FRONTEND_MODE_GOLDEN_GUN     = 5,
    FRONTEND_MODE_KING_CHALLENGE = 6,
    FRONTEND_MODE_LAST_AGENT     = 7,
    FRONTEND_MODE_CROWN_HOLD     = 8
} FrontendMatchMode;

typedef enum FrontendStatusBannerFlag {
    FRONTEND_BANNER_PRIMARY   = 1,
    FRONTEND_BANNER_SECONDARY = 2,
    FRONTEND_BANNER_TERTIARY  = 4
} FrontendStatusBannerFlag;

typedef enum FrontendWeaponBonusPreset {
    FRONTEND_BONUS_SLOT_A = 0,
    FRONTEND_BONUS_SLOT_B = 1,
    FRONTEND_BONUS_SLOT_C = 2,
    FRONTEND_BONUS_SLOT_D = 3,
    FRONTEND_BONUS_SLOT_E = 4,
    FRONTEND_BONUS_SLOT_F = 5,
    FRONTEND_BONUS_SLOT_G = 6,
    FRONTEND_BONUS_SLOT_H = 7,
    FRONTEND_BONUS_SLOT_I = 8,
    FRONTEND_BONUS_SLOT_J = 9
} FrontendWeaponBonusPreset;

typedef enum FrontendHudSlotIndex {
    FRONTEND_HUD_SLOT_AMMO     = 0,
    FRONTEND_HUD_SLOT_WEAPON   = 1,
    FRONTEND_HUD_SLOT_FIREMODE = 2
} FrontendHudSlotIndex;

typedef enum FrontendCrownTimerTier {
    FRONTEND_CROWN_3_PLAYERS = 3,
    FRONTEND_CROWN_4_PLAYERS = 4,
    FRONTEND_CROWN_5_PLAYERS = 5,
    FRONTEND_CROWN_6_PLAYERS = 6,
    FRONTEND_CROWN_7_PLAYERS = 7,
    FRONTEND_CROWN_8_PLAYERS = 8
} FrontendCrownTimerTier;

typedef enum FrontendRankPlacement {
    FRONTEND_RANK_FIRST  = 1,
    FRONTEND_RANK_SECOND = 2,
    FRONTEND_RANK_THIRD  = 3,
    FRONTEND_RANK_FOURTH = 4
} FrontendRankPlacement;

/* Typedef'd callbacks */

typedef void (*FrontendVoidFn)(void);
typedef void (*FrontendRowDrawFn)(void *row_item, s32 row_index, s32 is_selected);
typedef void (*FrontendBonusApplyFn)(void *actor);

/* Overlay and menu data structures (zero unk* fields) */

typedef struct FrontendOverlayElement {
    struct FrontendOverlayElement *next;
    struct FrontendOverlayElement *prev;
    u32 pad_08;
    u16 *palette_words;
    u32 rgba_color;
    u32 pad_14;
    s8 *text_ptr;
    u16 text_len;
    u16 draw_flags;
    u16 pos_x;
    u16 pos_y;
    u16 pad_24;
    u16 meter_val;
    u32 render_flags;
} FrontendOverlayElement;

typedef struct FrontendRowPair {
    FrontendOverlayElement *left;
    FrontendOverlayElement *right;
} FrontendRowPair;

typedef struct FrontendMenuListItem {
    FrontendRowPair *pair;
    s16 pos_x;
    s16 pos_y;
    u8 entry_tag;
    u8 line_count;
    u16 pad_0A;
} FrontendMenuListItem;

typedef struct FrontendIndexedContainer {
    FrontendMenuListItem *items;
    u8 pad_04[0x15];
    u8 item_count;
    u8 pad_1A[0xE];
} FrontendIndexedContainer;

typedef struct FrontendStageWidget {
    s16 widget_id;
    u16 pad_02;
    FrontendVoidFn on_update;
    FrontendOverlayElement *overlay;
    u16 flags;
    u16 pad_0E;
    void *data_ptr;
    s32 param;
    s32 extra_data;
    u8 state_flags;
    u8 pad_1D[3];
    s32 display_color;
    u8 nav_up;
    u8 nav_down;
    u8 nav_left;
    u8 nav_right;
} FrontendStageWidget;

typedef struct FrontendMenuPage {
    FrontendStageWidget *widgets;
    u8 active_slot;
    u8 pad_05;
    s16 page_mode;
} FrontendMenuPage;

typedef struct FrontendMenuContext {
    u8 pad_00[0x10];
    FrontendMenuPage *current_page;
    u32 pad_14;
    FrontendStageWidget *active_widget;
    FrontendOverlayElement *cursor_overlay;
    u8 pad_20[0x09];
    u8 repeat_dir;
    u16 nav_button;
    u8 confirm_flag;
    u8 dirty_flag;
    u8 locked_flag;
    u8 refresh_flag;
    u8 text_alpha;
} FrontendMenuContext;

typedef struct FrontendMissionSlot {
    s32 item_id;
    u8 health_scale;
    u8 team_or_ready;
    u8 radar_mode;
    u8 variant_idx;
    s8 label[16];
} FrontendMissionSlot;

typedef struct FrontendObjectiveTextDesc {
    u8 *text_ptr;
    u32 text_len;
} FrontendObjectiveTextDesc;

typedef struct FrontendActorSkeleton {
    u8 pad_00[0x9C];
    Vec3f world_pos;
} FrontendActorSkeleton;

typedef struct FrontendActorAnimState {
    FrontendOverlayElement *overlay_ref;
    FrontendActorSkeleton *skeleton;
    u8 pad_08[0x04];
    u16 anim_flags;
    s8 active_weapon_id;
    u8 pad_0F[0x05];
    u32 status_flags;
    u8 pad_18[0x1C];
    f32 playback_speed;
    f32 crouch_eye_offset;
} FrontendActorAnimState;

typedef struct FrontendRoomBounds {
    u8 pad_00[0x18];
    f32 min_x;
    f32 max_x;
    u8 pad_20[0x08];
    f32 min_z;
    f32 max_z;
} FrontendRoomBounds;

typedef struct FrontendMpPlayerStats {
    u8 timer_bytes[8];
    s32 counter_state;
    u16 score_kills;
    u16 score_deaths;
    u8 crown_flag;
    u8 lives_or_tags;
    u8 team_id;
    u8 pad_13;
} FrontendMpPlayerStats;

typedef struct FrontendWeaponInventorySlot {
    u8 owned;
    u8 fire_mode;
    u8 weapon_delta;
    u8 clip_ammo;
    u32 slot_flags;
} FrontendWeaponInventorySlot;

struct FrontendActor;

typedef struct FrontendPlayerData {
    u32 entity_flags;
    s32 owner_id;
    u8 pad_08[0x2C];
    f32 aim_pitch;
    u8 pad_38[0x04];
    u16 target_type;
    u16 target_weapon_id;
    u8 pad_40[0x08];
    u32 view_bob_x;
    u32 view_bob_y;
    u8 pad_50[0x10];
    f32 armor;
    u8 pad_64[0x1C];
    f32 move_speed;
    f32 dist_to_waypoint;
    f32 dist_to_next_waypoint;
    u8 pad_8C[0x18];
    u32 attack_cooldown;
    struct FrontendActor *self_actor;
    u8 pad_AC[0x08];
    FrontendMpPlayerStats *mp_stats;
    u8 pad_B8[0x08];
    struct FrontendActor *ai_target_actor;
    u8 pad_C4[0x40];
    Vec3f nav_waypoint;
    Vec3f nav_next_waypoint;
    u8 pad_11C[0x18];
    s8 saved_weapon_id;
    u8 pad_135[0x41];
    u16 combat_flags;
    u8 pad_178[0x0A];
    s8 player_slot;
    s8 room_slot;
    u8 pad_184[0x08];
    u32 hit_zone_flags;
    u8 pad_190[0x08];
    s8 hurt_cooldown;
    u8 pad_199[0x07];
    Vec3f death_pos;
    u8 pad_1AC[0x04];
    f32 pending_damage;
    s32 last_attacker_weapon;
    s32 last_attacker_id;
    union {
        u16 ammo_counts[32];
        struct {
            u8 pad_1BC[0x1C];
            s16 flag_bonus_timer;
        } bonus;
    } ammo;
    FrontendWeaponInventorySlot weapon_slots[38];
    u8 match_won_flag;
    u8 pad_32D[0x02];
    u8 hand_item_state;
    u8 pad_330[0xE8];
    FrontendOverlayElement *hud_elems[3];
    u8 pad_424[0x14];
    u8 hud_ammo_state[0x10];
    u8 hud_weapon_state[0x10];
    u8 hud_firemode_state[0x20];
    FrontendOverlayElement *health_bar_elem;
    FrontendOverlayElement *armor_bar_elem;
    u8 pad_480[0x128];
    u8 action_state;
} FrontendPlayerData;

typedef struct FrontendActor {
    struct FrontendActor *next;
    struct FrontendActor *prev;
    u8 pad_08[0x08];
    struct FrontendActor *room_next;
    u8 pad_14[0x0C];
    void **room_list_head;
    Vec3f pos;
    Vec3f prev_pos;
    union {
        Vec3f rot;
        FrontendRoomBounds *bounds;
    } xform;
    u8 pad_48[0x0C];
    f32 scale;
    u32 flags;
    u32 render_flags;
    u32 state_flags;
    u32 pad_64;
    FrontendActorAnimState *anim_state;
    void *ext_data;
    u32 pad_70;
    f32 health;
    u16 type_id;
    s16 sub_state;
    s16 owner_or_timer;
    u8 draw_layer;
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 alpha_or_layer;
} FrontendActor;

typedef struct FrontendNavNode {
    struct FrontendNavNode *next;
    struct FrontendNavNode *prev;
    struct FrontendNavNode *parent;
    f32 path_cost;
    Vec3f *pos;
    struct FrontendNavNode *neighbors[16];
    void *room_ptr;
} FrontendNavNode;

typedef struct FrontendNavHeader {
    u32 nodes_offset;
    u32 nodes_bytes;
    u32 edges_offset;
    u32 edges_bytes;
} FrontendNavHeader;

typedef struct FrontendNavEdge {
    s16 node_a;
    s16 node_b;
    u16 pad_04;
} FrontendNavEdge;

typedef struct FrontendNavStageRomEntry {
    s16 stage_id;
    s16 pad_02;
    u32 rom_offset;
} FrontendNavStageRomEntry;

typedef struct FrontendWeaponDef {
    u16 pad_00;
    u16 base_slot;
    u8 pad_04[0x28];
    u16 fire_mode_text_ids[4];
    u8 pad_34[0x4C];
    u8 ammo_type;
    u8 pad_81;
    u8 clip_size;
    u8 pad_83[0x65];
} FrontendWeaponDef;

typedef struct FrontendAmmoCapEntry {
    u16 pad_00;
    u16 max_ammo;
} FrontendAmmoCapEntry;

typedef struct FrontendBotPresetDef {
    u16 flags;
    u8 weapon_table_idx;
    u8 ai_flags;
    u32 pad_04[2];
} FrontendBotPresetDef;

typedef struct FrontendCameraRoomSlot {
    u8 pad_00[0x08];
    FrontendActor **room_actor_head;
    u8 pad_0C[0x04];
    u8 room_query_ctx[0x40];
    u8 pad_50[0xE0];
    f32 crouch_offset;
} FrontendCameraRoomSlot;

typedef struct FrontendAlertStateNode {
    u8 pad_00[0x51];
    u8 instant_kill_bits;
    u8 pad_52[0x0A];
    u32 status_5C;
} FrontendAlertStateNode;

typedef struct FrontendMpHudBlock {
    u8 pad_00[0x02];
    u8 overlay_active;
    u8 pad_03[0x9D];
} FrontendMpHudBlock;

typedef struct FrontendOverlayLayoutDesc {
    s32 color_a;
    s32 color_b;
    u32 align_packed;
    u16 text_flags;
    u16 coord_x;
    u8 coord_y;
    u8 pad_11;
    u16 width;
    u8 alpha;
    u8 blend_nibble_pair;
    u16 string_id;
    s32 entry_index;
    s32 bank_index;
    s16 slot_index;
    s16 pad_22;
} FrontendOverlayLayoutDesc;

typedef struct FrontendMissionStatsBlock {
    union {
        u32 shots_fired;
        struct {
            u16 hi;
            u16 lo;
        } shots_parts;
    } shots;
    u32 shots_hit;
    u16 enemies_killed;
    u16 civilians_hit;
    s16 extra_stat;
} FrontendMissionStatsBlock;

typedef struct FrontendTextPtrSlot {
    u8 *text_ptr;
} FrontendTextPtrSlot;

typedef struct FrontendNavRomStageTable {
    FrontendNavStageRomEntry entries[15];
} FrontendNavRomStageTable;

typedef struct FrontendMissionOutcomeState {
    u8 mode;
    u8 team_play;
    u8 active_mode;
    u8 winner_team;
    u8 pad_04[0x10];
    s32 king_target_limit;
} FrontendMissionOutcomeState;

/* Helper wrappers for typed pointer/integer conversions */

/* Typed accessors for engine globals and overlay buffers */

static inline FrontendMenuContext *Frontend_GetMenuContext(void) {
    return (FrontendMenuContext *)(uintptr_t)gCamera_HudAlphaState;
}

static inline FrontendMenuPage *Frontend_GetPrimaryMenuPage(void) {
    return (FrontendMenuPage *)(uintptr_t)&gMenu_PrimaryMenuPage;
}

static inline FrontendMenuPage *Frontend_GetBriefingTabsPage(void) {
    return (FrontendMenuPage *)((u8 *)(uintptr_t)&gMenu_PrimaryMenuPage + 0x14);
}

static inline FrontendActor *Frontend_GetBackdropActor(void) {
    return (FrontendActor *)(uintptr_t)gCore_BackdropActor;
}

static inline void Frontend_SetBackdropActor(FrontendActor *actor) {
    gCore_BackdropActor = (u32)(uintptr_t)actor;
}

static inline FrontendActor *Frontend_GetPauseMenuActor(void) {
    return (FrontendActor *)(uintptr_t)gCore_PauseMenuActor;
}

static inline FrontendMissionSlot *Frontend_GetMissionSlots(void) {
    return (FrontendMissionSlot *)(uintptr_t)&gAi_PlayerSessionSlots;
}

static inline FrontendRowPair *Frontend_GetFrontendRowPairs(void) {
    return (FrontendRowPair *)(uintptr_t)&gMenu_FrontendRowPairs;
}

static inline FrontendOverlayElement **Frontend_GetBriefingRowElems(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gCore_StageOptionOverlays;
}

static inline FrontendRowPair *Frontend_GetBriefingRowPairs(void) {
    return (FrontendRowPair *)(uintptr_t)&gStageMenu_ArenaRowPairs;
}

static inline FrontendOverlayElement **Frontend_GetOptionsRowElems(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_OptionsRowElems;
}

static inline FrontendIndexedContainer *Frontend_GetMissionListContainer(void) {
    return (FrontendIndexedContainer *)(uintptr_t)&gMenu_MissionListContainer;
}

static inline FrontendIndexedContainer *Frontend_GetBriefingContainer(void) {
    return (FrontendIndexedContainer *)(uintptr_t)&gMenu_BriefingContainer;
}

static inline FrontendIndexedContainer *Frontend_GetOptionsContainer(void) {
    return (FrontendIndexedContainer *)(uintptr_t)&gMenu_OptionsContainer;
}

static inline FrontendIndexedContainer *Frontend_GetDossierContainer(void) {
    return (FrontendIndexedContainer *)(uintptr_t)&gMenu_DossierContainer;
}

static inline u16 *Frontend_GetWeaponBankEntry(s32 slot_idx) {
    u32 *entries = (u32 *)(uintptr_t)&gCore_WeaponBankTable;
    return (u16 *)(uintptr_t)entries[slot_idx * 3];
}

static inline s16 *Frontend_GetStageSelectWeaponSlots(void) {
    return (s16 *)(uintptr_t)&gCore_StageSelectWeaponSlots;
}

static inline void **Frontend_GetRoomSlotHead(void) {
    return (void **)(uintptr_t)gAi_WorldRootPtr;
}

static inline u8 *Frontend_GetWeaponPaletteBytes(void) {
    return (u8 *)(uintptr_t)&gMenu_WeaponPaletteBytes;
}

static inline FrontendMissionStatsBlock *Frontend_GetMissionStats(void) {
    return (FrontendMissionStatsBlock *)(uintptr_t)&gMenu_MissionStats;
}

static inline u8 *Frontend_GetStageCompletionTimes(void) {
    return (u8 *)(uintptr_t)&gStage_LevelTimeRecords;
}

static inline u8 *Frontend_GetParTimes(void) {
    return (u8 *)(uintptr_t)&gStage_BestStageTimeCounters;
}

static inline u8 *Frontend_GetBestLevelTimes(void) {
    return (u8 *)(uintptr_t)&gStageMenu_ParStageTimes;
}

static inline u16 *Frontend_GetFailedObjectiveIds(void) {
    return (u16 *)(uintptr_t)&gStageMenu_RewardBannerA;
}

static inline s32 Frontend_GetSelectedMissionLevelId(void) {
    return gMenu_SelectedMissionLevelId;
}

static inline FrontendMissionOutcomeState *Frontend_GetOutcomeState(void) {
    return (FrontendMissionOutcomeState *)(uintptr_t)gStage_ProfileDifficultyState;
}

static inline s8 *Frontend_GetCharacterNameText(s32 slot_id) {
    u32 word = *(const u32 *)(uintptr_t)((const u8 *)(uintptr_t)&gAi_CharHealthTier + (slot_id * 12));
    (void)word;
    return Text_GetStringPtr(*(const u16 *)(uintptr_t)((const u8 *)(uintptr_t)&gCore_WeaponBankTable + 0), NULL);
}

static inline s8 *Frontend_GetWeaponDisplayNameText(s32 weapon_slot) {
    typedef s8 *(*WeaponNameLookupFn)(s32);
    WeaponNameLookupFn fn = (WeaponNameLookupFn)(uintptr_t)&WeaponRegistry_GetNameText;
    return fn(weapon_slot);
}

static inline void Frontend_StartCutsceneWithId(u8 cutscene_id) {
    typedef void (*CutscenePlayIntroParamFn)(u8);
    CutscenePlayIntroParamFn fn = (CutscenePlayIntroParamFn)(uintptr_t)&Cutscene_PlayIntro;
    fn(cutscene_id);
}

static inline FrontendActor **Frontend_GetPlayerActors(void) {
    return (FrontendActor **)(uintptr_t)&gAi_MainPlayerActor;
}

static inline FrontendPlayerData **Frontend_GetPlayerDataTable(void) {
    return (FrontendPlayerData **)(uintptr_t)&gStageMenu_ActivePlayerActors;
}

static inline FrontendActor *Frontend_GetActiveActorListHead(void) {
    return (FrontendActor *)(uintptr_t)gCore_ActiveActorListHead;
}

static inline FrontendCameraRoomSlot **Frontend_GetCameraRoomSlots(void) {
    return (FrontendCameraRoomSlot **)(uintptr_t)&gAi_CameraArray;
}

static inline FrontendWeaponDef *Frontend_GetWeaponDefs(void) {
    return (FrontendWeaponDef *)(uintptr_t)&gAi_WeaponDef;
}

static inline FrontendAmmoCapEntry *Frontend_GetAmmoCaps(void) {
    return (FrontendAmmoCapEntry *)(uintptr_t)&gMenu_AmmoCaps - 1;
}

static inline u16 Frontend_GetMaxAmmoByType(u16 ammo_type) {
    return *(const u16 *)(uintptr_t)((const u8 *)(uintptr_t)&gMenu_AmmoCaps + (ammo_type * 4));
}

static inline u8 Frontend_GetWeaponAmmoType(s32 weapon_id) {
    return *(const u8 *)(uintptr_t)((const u8 *)(uintptr_t)&gMenu_WeaponAmmoType + (weapon_id * 0xE8));
}

static inline u16 Frontend_GetWeaponBaseSlot(s32 weapon_id) {
    return *(const u16 *)(uintptr_t)((const u8 *)(uintptr_t)&gStageMenu_WeaponPreviewTable + (weapon_id * 0xE8));
}

static inline FrontendBotPresetDef *Frontend_GetBotPresets(void) {
    return (FrontendBotPresetDef *)(uintptr_t)&gAi_CharHealthTier;
}

static inline u8 *Frontend_GetHitZoneMultipliers(void) {
    return (u8 *)(uintptr_t)&gAi_SurfaceDamageTable;
}

static inline FrontendBonusApplyFn Frontend_GetWeaponBonusCallback(s32 preset_idx) {
    u32 *table = (u32 *)(uintptr_t)&gMenu_WeaponBonusCallback;
    return (FrontendBonusApplyFn)(uintptr_t)table[preset_idx * 4];
}

static inline FrontendAlertStateNode *Frontend_GetAlertStateA(void) {
    return (FrontendAlertStateNode *)(uintptr_t)gAi_HitTri;
}

static inline FrontendAlertStateNode *Frontend_GetAlertStateB(void) {
    return (FrontendAlertStateNode *)(uintptr_t)gAi_GrappleTargetActor;
}

static inline FrontendMpHudBlock *Frontend_GetMpHudBlocks(void) {
    return (FrontendMpHudBlock *)(uintptr_t)((u8 *)(uintptr_t)&gMenu_MpHudBlocks - 2);
}

static inline FrontendNavNode *Frontend_GetNavNodes(void) {
    return (FrontendNavNode *)(uintptr_t)gMenu_NavNodes;
}

static inline void Frontend_SetNavNodes(FrontendNavNode *nodes) {
    gMenu_NavNodes = (s32)(uintptr_t)nodes;
}

static inline FrontendNavNode *Frontend_GetNavOpenHead(void) {
    return (FrontendNavNode *)(uintptr_t)gMenu_NavOpenHead;
}

static inline void Frontend_SetNavOpenHead(FrontendNavNode *node) {
    gMenu_NavOpenHead = (u32)(uintptr_t)node;
}

static inline FrontendNavNode *Frontend_GetNavListAnchor(void) {
    return (FrontendNavNode *)(uintptr_t)&gMenu_NavListAnchor;
}

static inline s32 Frontend_GetNavRomBase(void) {
    return (s32)(uintptr_t)&gRom_FrontendNavDataStart;
}

static inline FrontendNavStageRomEntry *Frontend_GetNavStageRomTable(void) {
    return (FrontendNavStageRomEntry *)(uintptr_t)&gMenu_NavStageRomTable;
}

static inline u8 **Frontend_GetBotWeaponPriorityTables(void) {
    return (u8 **)(uintptr_t)&gMenu_BotWeaponPriorityTables;
}

static inline s32 *Frontend_GetObjectiveAlertSfxHandles(void) {
    return (s32 *)(uintptr_t)&gMenu_ObjectiveAlertSfxHandles;
}

static inline Vec3f *Frontend_GetKingFlagOrigin(void) {
    return (Vec3f *)(uintptr_t)&gMenu_KingFlagOrigin;
}

static inline Vec3f *Frontend_GetObjectiveCratePositions(void) {
    return (Vec3f *)(uintptr_t)&gMenu_ObjectiveCratePositions;
}

static inline FrontendActor **Frontend_GetObjectiveCrateActors(void) {
    return (FrontendActor **)(uintptr_t)&gMenu_ObjectiveCrateActors;
}

static inline s16 *Frontend_GetTeamMatchScores(void) {
    return (s16 *)(uintptr_t)&gMenu_TeamMatchScores;
}

static inline Vec3f **Frontend_GetTeamBasePositions(void) {
    return (Vec3f **)(uintptr_t)&gMenu_TeamBasePositions;
}

static inline u8 *Frontend_GetFlagAtBaseFlags(void) {
    return (u8 *)(uintptr_t)&gMenu_FlagAtBaseFlags;
}

static inline s16 *Frontend_GetBotCarriedTargetSlot(void) {
    return (s16 *)(uintptr_t)&gMenu_BotCarriedTargetSlot;
}

static inline s32 *Frontend_GetTeamFlagDropCooldowns(void) {
    return (s32 *)(uintptr_t)&gMenu_TeamFlagDropCooldowns;
}

static inline FrontendActor **Frontend_GetTeamFlagCarriers(void) {
    return (FrontendActor **)(uintptr_t)&gMenu_TeamFlagCarriers;
}

static inline FrontendOverlayElement **Frontend_GetTeamFlagHudIcons(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_TeamFlagHudIcons;
}

static inline s32 *Frontend_GetTeamFlagAlarmVoices(void) {
    return (s32 *)(uintptr_t)&gMenu_TeamFlagAlarmVoices;
}

static inline Vec3f *Frontend_GetTeamUplinkBasePositions(void) {
    return (Vec3f *)(uintptr_t)&gMenu_TeamUplinkBasePositions;
}

static inline FrontendActor **Frontend_GetTeamUplinkActors(void) {
    return (FrontendActor **)(uintptr_t)&gMenu_TeamUplinkActors;
}

static inline FrontendActor **Frontend_GetTeamFlagStandActors(void) {
    return (FrontendActor **)(uintptr_t)&gMenu_TeamFlagStandActors;
}

static inline s8 *Frontend_GetRankStringsBase(void) {
    return (s8 *)(uintptr_t)&gMenu_RankStringsBase;
}

static inline s8 *Frontend_GetScoreStringsBase(void) {
    return (s8 *)(uintptr_t)&gMenu_ScoreStringsBase;
}

static inline FrontendOverlayElement **Frontend_GetRadarBlipGrid(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_RadarBlipGrid;
}

static inline FrontendOverlayElement **Frontend_GetRadarDotGrid(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_RadarDotGrid;
}

static inline FrontendOverlayElement **Frontend_GetPlayerRadarCenterElems(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_PlayerRadarCenterElems;
}

static inline FrontendOverlayElement **Frontend_GetHudTopTextSlots(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_HudTopTextSlots;
}

static inline FrontendOverlayElement **Frontend_GetScoreTextElems(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_ScoreTextElems;
}

static inline s16 *Frontend_GetRankTimers(void) {
    return (s16 *)(uintptr_t)&gMenu_RankTimers;
}

static inline FrontendOverlayElement **Frontend_GetRankElems(void) {
    return (FrontendOverlayElement **)(uintptr_t)&gMenu_RankElems;
}

static inline s16 *Frontend_GetRadarViewportCenterX(void) {
    return (s16 *)(uintptr_t)&gMenu_RadarViewportCenterX;
}

static inline s16 *Frontend_GetRadarViewportCenterY(void) {
    return (s16 *)(uintptr_t)&gMenu_RadarViewportCenterY;
}

static inline FrontendOverlayLayoutDesc *Frontend_GetTeamBaseIconDescs(void) {
    return (FrontendOverlayLayoutDesc *)(uintptr_t)&gMenu_TeamBaseIconDescs;
}

static inline FrontendOverlayLayoutDesc *Frontend_GetHudStatusDescs(void) {
    return (FrontendOverlayLayoutDesc *)(uintptr_t)&gMenu_HudStatusDescs;
}

static inline FrontendOverlayLayoutDesc *Frontend_GetBannerDescs(void) {
    return (FrontendOverlayLayoutDesc *)((u8 *)(uintptr_t)&gMenu_HudStatusDescs - 0x6C);
}

static inline s16 *Frontend_GetBannerOwnerSlots(void) {
    return &gMenu_BannerOwnerSlots;
}

static inline s16 *Frontend_GetRadarCoordX(void) {
    return (s16 *)((u8 *)(uintptr_t)&gMenu_RadarCoordX + 4);
}

static inline s16 *Frontend_GetRadarCoordY(void) {
    return (s16 *)((u8 *)(uintptr_t)&gMenu_RadarCoordX + 12);
}

static inline FrontendNavNode *Frontend_AsNavNode(void *ptr) {
    return ptr;
}

static inline FrontendActor *Frontend_AsActor(void *ptr) {
    return ptr;
}

static inline FrontendPlayerData *Frontend_AsPlayerData(void *ptr) {
    return ptr;
}

static inline FrontendOverlayElement *Frontend_AsOverlayElem(void *ptr) {
    return ptr;
}

static inline FrontendMenuListItem *Frontend_AsMenuListItem(void *ptr) {
    return ptr;
}

static inline Vec3f *Frontend_AsVec3f(void *ptr) {
    return ptr;
}

static inline s32 *Frontend_AsS32Ptr(void *ptr) {
    return ptr;
}

static inline char *Frontend_AsCStr(void *ptr) {
    return (char *)ptr;
}

static inline u16 Frontend_Strlen(void *str) {
    return (u16)strlen((const char *)str);
}

static inline s8 *Frontend_AsS8Ptr(void *ptr) {
    return (s8 *)ptr;
}

static inline void Frontend_OverlaySetText(FrontendOverlayElement *elem, void *text, s16 flags) {
    OverlayElement_SetTextPtr(elem, (s32)(uintptr_t)text, flags);
}

static inline void Frontend_StageFormatText(FrontendStageWidget *widget, const char *fmt, void *arg) {
    StageMenu_FormatEntryText(widget, (void *)fmt, (s32)(uintptr_t)arg, 0);
}

static inline s32 Frontend_AddWeaponToPlayer(FrontendPlayerData *player, s32 weapon_id, s32 ammo_flags) {
    return Inventory_AddWeapon((s32)(uintptr_t)player, weapon_id, ammo_flags);
}

static inline s32 Frontend_SetPlayerItemFlag(FrontendPlayerData *player, s32 item_id, s32 flag_value) {
    return Inventory_SetItemFlag((s32)(uintptr_t)player, item_id, flag_value);
}

static inline FrontendActor *Frontend_AllocActor(void) {
    return Actor_AllocAndInsertHead(0, 0, 0);
}

static inline FrontendActor *Frontend_AllocActorAt(Vec3f *pos, void *rot) {
    return Actor_AllocAndInsertHead(0, (s32)(uintptr_t)pos, (s32)(uintptr_t)rot);
}

static inline void Frontend_DmaRead(void *dst, s32 rom_addr, u32 size) {
    Dma_RomReadAligned((s32)(uintptr_t)dst, rom_addr, size);
}

static inline void *Frontend_MemAlloc(s32 size, s32 tag_id) {
    return (void *)(uintptr_t)Memory_AllocTagged(size, tag_id);
}

static inline f32 *Frontend_S32ToFloatPtr(s32 val) {
    return (f32 *)(uintptr_t)val;
}

static inline void Frontend_StepBotCollision(
    void *room_head,
    FrontendActor *bot,
    s32 step_flags,
    s32 *out_hit,
    Vec3f *out_pos,
    FrontendActor **out_actor,
    void *out_extra_a,
    void *out_extra_b
) {
    typedef void (*StepCollisionFn)(void *, void *, s32, void *, void *, void *, void *, void *);
    StepCollisionFn fn = (StepCollisionFn)(uintptr_t)&Player_ApplyDamage;
    fn(room_head, bot, step_flags, out_hit, out_pos, out_actor, out_extra_a, out_extra_b);
}

static inline void Frontend_UpdateBotWeaponCombat(FrontendActor *bot, s8 is_firing) {
    typedef void (*WeaponCombatFn)(void *, s32);
    WeaponCombatFn fn = (WeaponCombatFn)(uintptr_t)&Player_UpdateWeaponCombat;
    fn(bot, (s32)is_firing);
}

static inline void Frontend_PlayBotSfxReload(FrontendActor *bot, s32 param, s32 flag) {
    typedef void (*BotSfxFn)(void *, s32, s32);
    BotSfxFn fn = (BotSfxFn)(uintptr_t)&Sfx_PlayWeaponReload;
    fn(bot, param, flag);
}

static inline void Frontend_PlayBotSfxDryFire(FrontendActor *bot, s32 param, s32 flag) {
    typedef void (*BotSfxFn)(void *, s32, s32);
    BotSfxFn fn = (BotSfxFn)(uintptr_t)&Sfx_PlayWeaponDryFire;
    fn(bot, param, flag);
}

static inline FrontendPlayerData *Frontend_S32ToPlayerData(s32 ptr_val) {
    return (FrontendPlayerData *)(uintptr_t)ptr_val;
}

static inline u8 *Frontend_GetCaptureCounters(void) {
    return (u8 *)(uintptr_t)&gStageMenu_ExtraModeTimeTable;
}

static inline void Frontend_QueueHudMsg(s32 channel, s8 *text, s32 duration, s32 style) {
    Hud_QueueTextMessage(
        channel,
        (void *)(uintptr_t)gMenu_QueueHudMsg,
        (u8 *)text,
        -1,
        -1,
        1,
        0,
        0,
        duration,
        0,
        style
    );
}

static inline void Frontend_IncrementOverlayElemTextLen(FrontendOverlayElement *elem, void *str) {
    elem->text_len = (u16)strlen((const char *)str);
}


/* Shared internal helpers/state across split subsystem modules. */
extern f32 sOvl01_MapRadarSpan;

#endif /* FRONTEND_MENUS_H */
