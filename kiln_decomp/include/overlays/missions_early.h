#ifndef OVERLAYS_MISSIONS_EARLY_H
#define OVERLAYS_MISSIONS_EARLY_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"

struct OvlActor;
struct OvlRoomNode;
struct OvlRoomPortal;

/* Actor main state machine codes used across early mission overlays (ovl_02..ovl_07). */
typedef enum OvlActorMainState {
    OVL_STATE_IDLE = 0x00,
    OVL_STATE_STAND_WATCH = 0x01,
    OVL_STATE_BEAM_DONE = 0x02,
    OVL_STATE_DEAD = 0x03,
    OVL_STATE_STAND_READY = 0x04,
    OVL_STATE_WAIT_TURRET = 0x09,
    OVL_STATE_RUN_TO_ALARM = 0x0F,
    OVL_STATE_PRESS_ALARM = 0x10,
    OVL_STATE_PATROL_ROUTE = 0x15,
    OVL_STATE_DEAD_ALT_22 = 0x16,
    OVL_STATE_PATROL_STOP = 0x17,
    OVL_STATE_CROUCH_IDLE = 0x1A,
    OVL_STATE_FLINCH_REACT = 0x1B,
    OVL_STATE_KNOCKBACK = 0x1C,
    OVL_STATE_FALLING_DEAD = 0x1D,
    OVL_STATE_SCRIPTED_45 = 0x2D,
    OVL_STATE_GUARD_POST = 0x42,
    OVL_STATE_SENTRY_SCAN = 0x43,
    OVL_STATE_SENTRY_FIRE = 0x44,
    OVL_STATE_RADIO_CALL = 0x45,
    OVL_STATE_VIP2_ALERT = 0x4C,
    OVL_STATE_VIP2_GREET = 0x4D,
    OVL_STATE_VIP2_WAIT = 0x4E,
    OVL_STATE_VIP2_FOLLOW_START = 0x4F,
    OVL_STATE_VIP2_FOLLOW_WALK = 0x50,
    OVL_STATE_VIP2_FOLLOW_A = 0x51,
    OVL_STATE_VIP2_FOLLOW_B = 0x52,
    OVL_STATE_VIP2_SEARCH_PORTAL = 0x53,
    OVL_STATE_VIP2_APPROACH_PORTAL = 0x54,
    OVL_STATE_VIP2_DOOR_OPEN = 0x55,
    OVL_STATE_VIP2_DOOR_CLEAR = 0x56,
    OVL_STATE_VIP2_DOOR_PASS = 0x57,
    OVL_STATE_DOOR_TRIGGER_WAIT = 0x58,
    OVL_STATE_ALLY_IDLE = 0x59,
    OVL_STATE_ALLY_GREET = 0x5A,
    OVL_STATE_ALLY_WAIT = 0x5B,
    OVL_STATE_ALLY_ESCORT_TARGET = 0x5C,
    OVL_STATE_ALLY_REACHED_TARGET = 0x5D,
    OVL_STATE_ALLY_FOLLOW_A = 0x5E,
    OVL_STATE_ALLY_FOLLOW_B = 0x5F,
    OVL_STATE_ALLY_SEARCH_PORTAL = 0x60,
    OVL_STATE_ALLY_APPROACH_PORTAL = 0x61,
    OVL_STATE_ALLY_DOOR_OPEN = 0x62,
    OVL_STATE_ALLY_DOOR_CLEAR = 0x63,
    OVL_STATE_ALLY_DOOR_PASS = 0x64,
    OVL_STATE_GUARD_WOUNDED = 0x65,
    OVL_STATE_VIP7_WAIT_PLAYER = 0x66,
    OVL_STATE_VIP7_CHECK_ROOM = 0x68,
    OVL_STATE_VIP7_FOLLOW_A = 0x69,
    OVL_STATE_VIP7_FOLLOW_B = 0x6A,
    OVL_STATE_VIP7_SEARCH_PORTAL = 0x6B,
    OVL_STATE_VIP7_APPROACH_PORTAL = 0x6C,
    OVL_STATE_VIP7_DOOR_OPEN = 0x6D,
    OVL_STATE_VIP7_DOOR_CLEAR = 0x6E,
    OVL_STATE_VIP7_DOOR_PASS = 0x6F,
    OVL_STATE_VIP7_EXIT_PATH = 0x70,
    OVL_STATE_SUPPRESS_TICK = 0x75,
    OVL_STATE_PANEL_STAGE_A = 0x7C,
    OVL_STATE_PANEL_STAGE_B = 0x7D,
    OVL_STATE_SWITCH_TRIGGER = 0x7E,
    OVL_STATE_DOOR_TRIGGER_DONE = 0x82,
    OVL_STATE_DIALOG_REACT = 0x83,
    OVL_STATE_VIP2_ESCORT_DONE = 0x84,
    OVL_STATE_DEAD_ALT_85 = 0x85,
    OVL_STATE_ALERT_HOSTILE = 0x88,
    OVL_STATE_ESCORT_IDLE = 0x8A,
    OVL_STATE_ESCORT_STAND = 0x8B,
    OVL_STATE_ESCORT_WAIT = 0x8C,
    OVL_STATE_ESCORT_FOLLOW_A = 0x8D,
    OVL_STATE_ESCORT_FOLLOW_B = 0x8E,
    OVL_STATE_ESCORT_SEARCH_PORTAL = 0x8F,
    OVL_STATE_ESCORT_APPROACH_PORTAL = 0x90,
    OVL_STATE_ESCORT_DOOR_OPEN = 0x91,
    OVL_STATE_ESCORT_DOOR_CLEAR = 0x92,
    OVL_STATE_ESCORT_DOOR_PASS = 0x93,
    OVL_STATE_ESCORT_SCRIPTED_HOLD = 0x95,
    OVL_STATE_ESCORT_REACT = 0x96,
    OVL_STATE_VAULT_INIT = 0x97,
    OVL_STATE_VAULT_WALK = 0x98,
    OVL_STATE_VAULT_WORK = 0x99,
    OVL_STATE_VAULT_GUARD = 0x9A,
    OVL_STATE_SAFE_WAIT_INTERACT = 0x9B,
    OVL_STATE_SAFE_OPENING = 0x9C,
    OVL_STATE_SAFE_WAIT_FLAG = 0x9D,
    OVL_STATE_VAULT_WAIT_PLAYER = 0x9E,
    OVL_STATE_SAFE_TIMER_ACTIVE = 0x9F,
    OVL_STATE_ESCORT_PATH_DONE = 0xA0,
    OVL_STATE_ESCORT_TALK = 0xA1,
    OVL_STATE_ESCORT_RESUME = 0xA5,
    OVL_STATE_ESCORT_CHECK_DONE = 0xAC
} OvlActorMainState;

/* Random two-way dialog selection indices. */
typedef enum OvlDialogVariant {
    OVL_DIALOG_VARIANT_A = 0,
    OVL_DIALOG_VARIANT_B = 1
} OvlDialogVariant;

/* Sequential dialog and interaction sub-states stored in OvlGuardAi::dialog_stage (+0x81). */
typedef enum OvlDialogStage {
    OVL_DIALOG_STAGE_INIT = 0,
    OVL_DIALOG_STAGE_SPOKEN = 1,
    OVL_DIALOG_STAGE_ACTIVE = 2,
    OVL_DIALOG_STAGE_COOLDOWN = 3,
    OVL_DIALOG_STAGE_COMPLETE = 4
} OvlDialogStage;

typedef struct OvlPatrolPoint {
    Vec3f pos;
    Vec3f rot;
} OvlPatrolPoint;

typedef struct OvlRoomBounds {
    u8 pad_00[0x30];
    u32 room_id_flags;
} OvlRoomBounds;

typedef struct OvlPortalPropDef {
    u8 pad_00[0x20];
    f32 min_y;
    f32 max_y;
} OvlPortalPropDef;

typedef struct OvlPortalProp {
    u8 pad_00[0x3C];
    OvlPortalPropDef *prop_def;
    Vec3f pos;
    f32 radius;
} OvlPortalProp;

typedef struct OvlRoomPortal {
    struct OvlRoomPortal *next;
    OvlPortalProp *bounds_prop;
    struct OvlRoomNode *target_room;
    Vec3f normal;
    u32 pad_18;
    struct OvlActor *door_actor;
    u8 pad_20[0x06];
    u16 portal_flags;
} OvlRoomPortal;

typedef struct OvlRoomMeta {
    u8 pad_00[0x58];
    OvlRoomPortal *portals_head;
} OvlRoomMeta;

typedef struct OvlRoomNode {
    struct OvlActor *actors_head;
    u8 pad_04[0x1C];
    OvlRoomMeta *room_meta;
    u8 pad_24[0x18];
    OvlRoomBounds *col_bounds;
    Vec3f spawn_pos;
} OvlRoomNode;

typedef struct OvlActorProfile {
    u8 pad_00[0x9C];
    Vec3f pickup_spawn_pos;
} OvlActorProfile;

typedef struct OvlActorRig {
    OvlActorProfile *profile;
    u8 pad_04[0x0A];
    s8 weapon_slot;
    u8 weapon_id;
    u8 pad_10[0x04];
    u32 render_flags;
    u8 pad_18[0x8A];
    s16 model_clip_id;
} OvlActorRig;

typedef struct OvlGuardAi {
    u8 pad_00[0x18];
    Vec3f dest_pos;
    Vec3f waypoint_pos;
    struct OvlActor *door_target;
    f32 door_approach_dist;
    f32 dest_dist;
    f32 waypoint_dist;
    struct OvlActor *target_actor;
    OvlPatrolPoint *patrol_path;
    u8 pad_48[0x20];
    u32 damage_source_flags;
    u8 pad_6C[0x08];
    s16 damage_cooldown;
    u16 wait_timer;
    u8 pad_78[0x07];
    u8 anim_substate;
    u8 pad_80;
    u8 dialog_stage;
    u8 behavior_mode;
    u8 alert_counter;
    u8 pad_84[0x02];
    s8 waypoint_index;
    s8 waypoint_count;
    u32 ai_flags;
} OvlGuardAi;

typedef struct OvlTimerHudElem {
    u8 pad_00[0x10];
    u32 color_rgba;
    u32 flags_14;
    char *text_ptr;
    u16 text_len;
    u16 scale_flags;
    u16 pos_x;
    u16 pos_y;
    u32 pad_24;
    u32 layer_flags;
} OvlTimerHudElem;

typedef struct OvlBombTimerState {
    s32 ticks_remaining;
    u8 pad_04[0x08];
    OvlTimerHudElem *hud_elem;
    u8 pad_10[0x19];
    char text_buf[11];
} OvlBombTimerState;

typedef struct OvlLaserSpline {
    void *points;
    f32 progress;
    f32 speed;
    s16 point_count;
    u16 segment_index;
} OvlLaserSpline;

typedef struct OvlLaserEmitterState {
    s32 sound_handle;
    f32 max_dist_a;
    f32 max_dist_b;
    f32 param_c;
    f32 param_10;
    u16 sfx_id;
    u8 sfx_param_a;
    u8 sfx_param_b;
    u8 sfx_param_c;
    u8 sfx_gain;
    u8 sfx_active;
    u8 pad_1b;
    struct OvlActor *beam_parts[7];
    f32 range_38;
    f32 scale_3c;
    OvlLaserSpline spline;
} OvlLaserEmitterState;

typedef struct OvlActor {
    struct OvlActor *next;
    u8 pad_04[0x14];
    struct OvlActor *owner;
    u32 pad_1C;
    OvlRoomNode *room;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    u8 pad_48[0x10];
    u32 render_flags;
    u32 state_flags;
    u32 spawn_flags;
    u32 pad_64;
    OvlActorRig *rig;
    void *ai;
    u8 pad_70[0x08];
    u16 kind;
    s16 main_state;
    s16 alert_type;
    u8 pad_7E;
    u8 sub_flag_7f;
    u8 sub_flag_80;
    u8 sub_flag_81;
    u8 alpha_or_scale;
} OvlActor;

typedef struct OvlMatrix3x3 {
    f32 m[3][3];
} OvlMatrix3x3;

STATIC_ASSERT(sizeof(OvlPatrolPoint) == 0x18, "OvlPatrolPoint size");
STATIC_ASSERT(offsetof(OvlRoomBounds, room_id_flags) == 0x30, "OvlRoomBounds::room_id_flags");
STATIC_ASSERT(offsetof(OvlPortalPropDef, min_y) == 0x20, "OvlPortalPropDef::min_y");
STATIC_ASSERT(offsetof(OvlPortalPropDef, max_y) == 0x24, "OvlPortalPropDef::max_y");
STATIC_ASSERT(offsetof(OvlActorProfile, pickup_spawn_pos) == 0x9C, "OvlActorProfile::pickup_spawn_pos");

#if UINTPTR_MAX == 0xFFFFFFFFU
STATIC_ASSERT(offsetof(OvlPortalProp, prop_def) == 0x3C, "OvlPortalProp::prop_def");
STATIC_ASSERT(offsetof(OvlPortalProp, pos) == 0x40, "OvlPortalProp::pos");
STATIC_ASSERT(offsetof(OvlPortalProp, radius) == 0x4C, "OvlPortalProp::radius");
STATIC_ASSERT(offsetof(OvlRoomPortal, door_actor) == 0x1C, "OvlRoomPortal::door_actor");
STATIC_ASSERT(offsetof(OvlRoomPortal, portal_flags) == 0x26, "OvlRoomPortal::portal_flags");
STATIC_ASSERT(offsetof(OvlRoomMeta, portals_head) == 0x58, "OvlRoomMeta::portals_head");
STATIC_ASSERT(offsetof(OvlRoomNode, room_meta) == 0x20, "OvlRoomNode::room_meta");
STATIC_ASSERT(offsetof(OvlRoomNode, col_bounds) == 0x3C, "OvlRoomNode::col_bounds");
STATIC_ASSERT(offsetof(OvlRoomNode, spawn_pos) == 0x40, "OvlRoomNode::spawn_pos");
STATIC_ASSERT(offsetof(OvlActorRig, weapon_slot) == 0x0E, "OvlActorRig::weapon_slot");
STATIC_ASSERT(offsetof(OvlActorRig, weapon_id) == 0x0F, "OvlActorRig::weapon_id");
STATIC_ASSERT(offsetof(OvlActorRig, render_flags) == 0x14, "OvlActorRig::render_flags");
STATIC_ASSERT(offsetof(OvlActorRig, model_clip_id) == 0xA2, "OvlActorRig::model_clip_id");
STATIC_ASSERT(offsetof(OvlGuardAi, dest_pos) == 0x18, "OvlGuardAi::dest_pos");
STATIC_ASSERT(offsetof(OvlGuardAi, waypoint_pos) == 0x24, "OvlGuardAi::waypoint_pos");
STATIC_ASSERT(offsetof(OvlGuardAi, door_target) == 0x30, "OvlGuardAi::door_target");
STATIC_ASSERT(offsetof(OvlGuardAi, dest_dist) == 0x38, "OvlGuardAi::dest_dist");
STATIC_ASSERT(offsetof(OvlGuardAi, waypoint_dist) == 0x3C, "OvlGuardAi::waypoint_dist");
STATIC_ASSERT(offsetof(OvlGuardAi, target_actor) == 0x40, "OvlGuardAi::target_actor");
STATIC_ASSERT(offsetof(OvlGuardAi, patrol_path) == 0x44, "OvlGuardAi::patrol_path");
STATIC_ASSERT(offsetof(OvlGuardAi, damage_source_flags) == 0x68, "OvlGuardAi::damage_source_flags");
STATIC_ASSERT(offsetof(OvlGuardAi, damage_cooldown) == 0x74, "OvlGuardAi::damage_cooldown");
STATIC_ASSERT(offsetof(OvlGuardAi, wait_timer) == 0x76, "OvlGuardAi::wait_timer");
STATIC_ASSERT(offsetof(OvlGuardAi, anim_substate) == 0x7F, "OvlGuardAi::anim_substate");
STATIC_ASSERT(offsetof(OvlGuardAi, dialog_stage) == 0x81, "OvlGuardAi::dialog_stage");
STATIC_ASSERT(offsetof(OvlGuardAi, behavior_mode) == 0x82, "OvlGuardAi::behavior_mode");
STATIC_ASSERT(offsetof(OvlGuardAi, alert_counter) == 0x83, "OvlGuardAi::alert_counter");
STATIC_ASSERT(offsetof(OvlGuardAi, waypoint_index) == 0x86, "OvlGuardAi::waypoint_index");
STATIC_ASSERT(offsetof(OvlGuardAi, waypoint_count) == 0x87, "OvlGuardAi::waypoint_count");
STATIC_ASSERT(offsetof(OvlGuardAi, ai_flags) == 0x88, "OvlGuardAi::ai_flags");
STATIC_ASSERT(offsetof(OvlTimerHudElem, text_ptr) == 0x18, "OvlTimerHudElem::text_ptr");
STATIC_ASSERT(offsetof(OvlTimerHudElem, text_len) == 0x1C, "OvlTimerHudElem::text_len");
STATIC_ASSERT(offsetof(OvlTimerHudElem, scale_flags) == 0x1E, "OvlTimerHudElem::scale_flags");
STATIC_ASSERT(offsetof(OvlTimerHudElem, layer_flags) == 0x28, "OvlTimerHudElem::layer_flags");
STATIC_ASSERT(sizeof(OvlBombTimerState) == 0x34, "OvlBombTimerState size");
STATIC_ASSERT(offsetof(OvlBombTimerState, hud_elem) == 0x0C, "OvlBombTimerState::hud_elem");
STATIC_ASSERT(offsetof(OvlBombTimerState, text_buf) == 0x29, "OvlBombTimerState::text_buf");
STATIC_ASSERT(sizeof(OvlLaserEmitterState) == 0x50, "OvlLaserEmitterState size");
STATIC_ASSERT(offsetof(OvlLaserEmitterState, beam_parts) == 0x1C, "OvlLaserEmitterState::beam_parts");
STATIC_ASSERT(offsetof(OvlLaserEmitterState, spline) == 0x40, "OvlLaserEmitterState::spline");
STATIC_ASSERT(offsetof(OvlActor, room) == 0x20, "OvlActor::room");
STATIC_ASSERT(offsetof(OvlActor, pos) == 0x24, "OvlActor::pos");
STATIC_ASSERT(offsetof(OvlActor, rot) == 0x3C, "OvlActor::rot");
STATIC_ASSERT(offsetof(OvlActor, spawn_flags) == 0x60, "OvlActor::spawn_flags");
STATIC_ASSERT(offsetof(OvlActor, rig) == 0x68, "OvlActor::rig");
STATIC_ASSERT(offsetof(OvlActor, ai) == 0x6C, "OvlActor::ai");
STATIC_ASSERT(offsetof(OvlActor, kind) == 0x78, "OvlActor::kind");
STATIC_ASSERT(offsetof(OvlActor, main_state) == 0x7A, "OvlActor::main_state");
STATIC_ASSERT(offsetof(OvlActor, alert_type) == 0x7C, "OvlActor::alert_type");
STATIC_ASSERT(offsetof(OvlActor, alpha_or_scale) == 0x82, "OvlActor::alpha_or_scale");
#endif

/* Overlay/stage globals not yet declared in twine_globals.h. */
extern u32 gOvl04_UpdateSecondaryVip_HudObjectivePrompt_1;
extern u32 gOvl04_UpdateAllyAi_HudObjectivePrompt_1;
extern u32 gOvl04_UpdateAllyAi_HudObjectivePrompt_2;
extern u32 gOvl04_UpdateAllyAi_HudObjectivePrompt_3;
extern u32 gOvl04_UpdateSecondaryVip_HudObjectivePrompt_2;
extern u32 gOvl04_UpdateSecondaryVip_HudObjectivePrompt_3;
extern u32 gOvl04_UpdateSecondaryVip_HudObjectivePrompt_4;
extern u32 gOvl07_UpdateVipHostage_HudObjectivePrompt_1;
extern u32 gOvl07_UpdateVipHostage_HudObjectivePrompt_2;
extern u32 gOvl05_UpdateTargetNpc_HudObjectivePrompt_1;
extern u32 gOvl05_UpdateTargetNpc_HudObjectivePrompt_2;
extern u32 gOvl05_UpdateTargetNpc_HudObjectivePrompt_3;
extern u32 gOvl02_UpdateSecurityChief_HudObjectivePrompt_1;
extern u32 gOvl02_UpdateSecurityChief_HudObjectivePrompt_2;
extern u32 gOvl02_UpdateAlarmGuard_HudObjectivePrompt_1;
extern u32 gOvl02_UpdateAlarmGuard_HudObjectivePrompt_2;
extern u32 gOvl02_UpdateAlarmGuard_HudObjectivePrompt_3;
extern u32 gOvl02_UpdateEscortTarget_HudObjectivePrompt_1;
extern u32 gOvl02_UpdateEscortTarget_HudObjectivePrompt_2;
extern u32 gOvl02_UpdateEscortTarget_HudObjectivePrompt_3;
extern u32 gOvl02_UpdateEscortTarget_HudObjectivePrompt_4;
extern u8 gOvl02_UpdateEscortTarget_Flag;
extern u8 gOvl04_UpdateSecondaryVip_State;
extern u8 gOvl03_UpdateEscortVip_Flag;
extern Vec3f gOvl07_UpdateVipHostage_State;
extern s8 gOvl04_UpdateAllyAi_State;
extern s8 gOvl04_UpdateAllyAi_Flag_2;
extern s8 gOvl04_UpdateSecondaryVip_Ptr_1;
extern s8 gOvl04_UpdateSecondaryVip_Ptr_2;

typedef void (*OvlCutsceneByIdFn)(s32 cutscene_id);

static inline void OvlMission_PlayIntroFromMenu(s32 cutscene_id) {
    OvlCutsceneByIdFn fn = (OvlCutsceneByIdFn)(uintptr_t)Cutscene_PlayIntroFromMenu;
    fn(cutscene_id);
}

static inline void OvlMission_PlayOutro(s32 cutscene_id) {
    OvlCutsceneByIdFn fn = (OvlCutsceneByIdFn)(uintptr_t)Cutscene_PlayOutro;
    fn(cutscene_id);
}

static inline void OvlMission_PlayOutroFromMenu(s32 cutscene_id) {
    OvlCutsceneByIdFn fn = (OvlCutsceneByIdFn)(uintptr_t)Cutscene_PlayOutroFromMenu;
    fn(cutscene_id);
}

static inline OvlActor *OvlMission_GetPlayerActor(void) {
    return (OvlActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline OvlRoomNode *OvlMission_GetStageRoomHead(void) {
    return (OvlRoomNode *)(uintptr_t)gAi_WorldRootPtr;
}

static inline void *OvlMission_GetStageRoomRootPtr(void) {
    OvlRoomNode *head = OvlMission_GetStageRoomHead();
    return (head != NULL) ? (void *)head->actors_head : NULL;
}

static inline void OvlMission_DetonateByOwner(const void *owner) {
    Projectile_DetonateByOwner((s32)(uintptr_t)(owner));
}

static inline OvlActor *OvlMission_AllocActor(s32 extra_size, const void *pos_ptr, const void *rot_or_room_ptr) {
    return Actor_AllocAndInsertHead(extra_size, (s32)(uintptr_t)(pos_ptr), (s32)(uintptr_t)(rot_or_room_ptr));
}

static inline const char *OvlMission_GetCountdownFormat(s32 pad_zero) {
    s32 raw = (pad_zero != 0) ? gOvlMission_CountdownFormat_1 : gOvlMission_CountdownFormat_2;
    return (const char *)(uintptr_t)raw;
}

static inline void OvlMission_PlaySfxAtPos(s32 sfx_id, Vec3f *pos) {
    Sfx_PlayAtPosById(sfx_id, (u16 *)(uintptr_t)pos);
}

static inline void OvlMission_NotifyRoomRadius(OvlRoomNode *room, s32 event_type, s32 flags, Vec3f *origin, f32 radius, s32 sender) {
    Actor_NotifyRadius((void **)(uintptr_t)room, event_type, flags, origin, radius, sender);
}

static inline void OvlMission_DestroyGuardsInRoom(void *room_ptr) {
    Entity_DestroyAllGuardsInRoom((void **)(uintptr_t)room_ptr);
}

static inline void OvlMission_SpawnPickupAtPos(Vec3f *pos, u16 model_id, s32 anim_id, u16 item_category, u16 item_id, u16 ammo_count, u16 diff_a, u16 diff_b, u16 diff_c) {
    Pickup_SpawnWorldItem(&pos->x, NULL, model_id, anim_id, item_category, item_id, ammo_count, diff_a, diff_b, diff_c, 0, 0, 0, 0);
}

static inline const Vec3f *OvlMission_GetLaserOffsets(void) {
    return (const Vec3f *)(uintptr_t)&gOvlMission_LaserOffsets;
}

static inline const f32 *OvlMission_GetLaserSpinSpeeds(void) {
    return (const f32 *)(uintptr_t)&gOvlMission_LaserSpinSpeeds;
}

static inline void *OvlMission_GetTimerQueueHead(void) {
    return (void *)(uintptr_t)gAi_CameraArray;
}

static inline void OvlMission_SetSwitchTriggerActor(OvlActor *actor) {
    gInput_CutsceneTriggerActor = (s32)(uintptr_t)(actor);
}


/* Shared internal helpers/state across split subsystem modules. */
void OvlMission_SteerThroughDoorPortal(OvlActor *actor, OvlActor *player, s32 has_excluded_room, u32 excluded_room_tag, s16 door_pass_state, s16 wait_state);
void OvlMission_HandlePortalDoorInteract(OvlActor *actor, OvlGuardAi *ai, u16 idle_anim, s16 clear_state);

#endif /* OVERLAYS_MISSIONS_EARLY_H */
