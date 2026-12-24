#ifndef TWINE_OVERLAYS_MISSIONS_LATE_H
#define TWINE_OVERLAYS_MISSIONS_LATE_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"

/* Actor types used by late mission overlays (ovl_08..ovl_15). */
typedef enum OvlLateActorType {
    OVL_LATE_TYPE_NONE = 0,
    OVL_LATE_TYPE_GUARD = 1,
    OVL_LATE_TYPE_PLAYER = 2,
    OVL_LATE_TYPE_BOSS_TARGET = 3,
    OVL_LATE_TYPE_ROTOR_ANCHOR = 0x1F,
    OVL_LATE_TYPE_SKI_RIDER_A = 0x2E,
    OVL_LATE_TYPE_SKI_RIDER_B = 0x2F,
    OVL_LATE_TYPE_SMOKE_TRAIL = 0x31,
    OVL_LATE_TYPE_SPLINE_VEHICLE = 0x3E,
    OVL_LATE_TYPE_REACTOR_TIMER = 0x58,
    OVL_LATE_TYPE_ESCAPE_SUB = 0x59,
    OVL_LATE_TYPE_VALVE_CONTROLLER = 0x62,
    OVL_LATE_TYPE_GUNSHIP = 0x67
} OvlLateActorType;

/* Actor main state values across late mission overlays (ovl_08..ovl_15). */
typedef enum OvlLateActorState {
    OVL_LATE_STATE_IDLE = 0x00,
    OVL_LATE_STATE_ACTIVE = 0x01,
    OVL_LATE_STATE_DONE = 0x02,
    OVL_LATE_STATE_EXIT = 0x03,
    OVL_LATE_STATE_INTERACT_4 = 0x04,
    OVL_LATE_STATE_TRIGGER_21 = 0x15,
    OVL_LATE_STATE_TRIGGER_22 = 0x16,
    OVL_LATE_STATE_TRIGGER_26 = 0x1A,
    OVL_LATE_STATE_DIFFICULTY_TRIGGER = 0x1B,
    OVL_LATE_STATE_MOUNT_READY = 0x28,
    OVL_LATE_STATE_MOUNT_SLOT_A = 0x29,
    OVL_LATE_STATE_MOUNT_SLOT_B = 0x2A,
    OVL_LATE_STATE_VENT_UPDATE_A = 0x2B,
    OVL_LATE_STATE_VENT_UPDATE_B = 0x2C,
    OVL_LATE_STATE_SCRIPTED_45 = 0x2D,
    OVL_LATE_STATE_ELEVATOR_WAIT = 0x78,
    OVL_LATE_STATE_HATCH_ACTIVE = 0x79,
    OVL_LATE_STATE_ELEVATOR_ARMED = 0x7A,
    OVL_LATE_STATE_ELEVATOR_HOLD = 0x7B,
    OVL_LATE_STATE_TRIGGER_133 = 0x85,
    OVL_LATE_STATE_FINAL_DONE = 0x89
} OvlLateActorState;

/* Gunship rocket salvo sub-states (OvlGunshipData::rocket_phase). */
typedef enum OvlGunshipRocketPhase {
    OVL_ROCKET_PHASE_WAIT_NEXT = 0,
    OVL_ROCKET_PHASE_FIRE_LEFT = 1,
    OVL_ROCKET_PHASE_WAIT_RIGHT = 2,
    OVL_ROCKET_PHASE_FIRE_RIGHT = 3
} OvlGunshipRocketPhase;

/* Gunship steering target tracking states (OvlGunshipData::track_mode). */
typedef enum OvlGunshipTrackMode {
    OVL_GUNSHIP_TRACK_SCAN = 0,
    OVL_GUNSHIP_TRACK_LOCKED = 1
} OvlGunshipTrackMode;

/* Gunship hover weapon target selection modes. */
typedef enum OvlGunshipHoverTargetMode {
    OVL_HOVER_TARGET_NOSE = 0,
    OVL_HOVER_TARGET_LEFT_POD = 1,
    OVL_HOVER_TARGET_RIGHT_POD = 2
} OvlGunshipHoverTargetMode;

/* Smoke trail physics phases (Ovl12_Mission_TickSmokeTrail). */
typedef enum OvlSmokeTrailState {
    OVL_SMOKE_FALLING = 0,
    OVL_SMOKE_GROUNDED = 1
} OvlSmokeTrailState;

/* Skier body animation sub-states (OvlTrackWalker::anim_state). */
typedef enum OvlSkiAnimState {
    OVL_SKI_ANIM_CRUISE = 0,
    OVL_SKI_ANIM_CROUCH_TRANS = 1,
    OVL_SKI_ANIM_CROUCH_HOLD = 2,
    OVL_SKI_ANIM_FLIP = 3,
    OVL_SKI_ANIM_RESET = 4
} OvlSkiAnimState;

/* Skier airborne jump states (OvlTrackWalker::air_state). */
typedef enum OvlSkiAirState {
    OVL_SKI_AIR_GROUNDED = 0,
    OVL_SKI_AIR_ASCEND = 1,
    OVL_SKI_AIR_FREEFALL = 2
} OvlSkiAirState;

/* Reactor timer voice warning countdown frame thresholds. */
typedef enum OvlReactorVoiceTick {
    OVL_TIMER_VOICE_5SEC = 0x96,
    OVL_TIMER_VOICE_15SEC = 0x1C2,
    OVL_TIMER_VOICE_30SEC = 0x384,
    OVL_TIMER_VOICE_60SEC = 0x708
} OvlReactorVoiceTick;

/* Ski mount vehicle role IDs (OvlActor::actor_type in SpawnChaseVehicle). */
typedef enum OvlChaseVehicleKind {
    OVL_CHASE_VEHICLE_SNOWMOBILE = 0x12,
    OVL_CHASE_VEHICLE_PARAGLIDER = 0x13
} OvlChaseVehicleKind;

/* Forward declarations. */
struct OvlLateActor;
struct OvlLateRoom;

typedef struct LateOvlRoomMeta {
    u8 pad_00[0x30];
    u32 room_flags;
} LateOvlRoomMeta;

typedef struct OvlLateRoom {
    struct OvlLateActor *first_actor;
    u8 pad_04[0x38];
    LateOvlRoomMeta *meta;
} OvlLateRoom;

typedef struct OvlCollisionBox {
    u8 pad_00[0x08];
    f32 ground_y;
    u16 flags_c;
    s16 contact_id;
    u32 pad_10;
    u32 contact_flags;
} OvlCollisionBox;

typedef struct OvlLateActor {
    struct OvlLateActor *next_room_actor;
    u8 pad_04[0x0C];
    struct OvlLateActor *next_global_actor;
    u8 pad_14[0x0C];
    OvlLateRoom *room;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f prev_rot;
    f32 scale;
    u32 phys_flags;
    u32 render_flags;
    u32 state_flags;
    f32 bounding_radius;
    OvlCollisionBox *collision;
    void *data;
    u32 pad_70;
    f32 health;
    u16 actor_type;
    s16 main_state;
    s16 sub_state;
    u8 pad_7E;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
} OvlLateActor;

typedef struct OvlHudElem {
    u8 pad_00[0x10];
    u32 color_rgba;
    u32 alpha;
    void *text_ptr;
    s16 text_len;
    u16 flags;
    s16 pos_x;
    s16 pos_y;
    s16 pad_24;
    s16 width;
    u8 attr_28;
    u8 bar_style;
    u8 attr_2A;
    u8 blend_flags;
} OvlHudElem;

typedef struct OvlGlobalViewState {
    u8 pad_00[0x124];
    f32 fade_alpha;
} OvlGlobalViewState;

typedef struct OvlSpawnPointDesc {
    u16 asset_entry;
    u16 pad_02;
    u16 duration;
    u8 pad_06[0x22];
    s16 *bank_ptr;
    u16 param_2c;
    u16 param_2e;
    u16 param_30;
    u16 param_32;
    u16 param_34;
    u16 param_36;
    u16 param_38;
} OvlSpawnPointDesc;

typedef struct OvlPathNode {
    Vec3f pos;
    Vec3f rot;
} OvlPathNode;

typedef struct OvlSplineState {
    OvlPathNode *points;
    f32 progress;
    f32 speed;
    s16 point_count;
    s16 point_index;
} OvlSplineState;

typedef struct OvlLoopSound {
    s32 voice_handle;
    f32 ref_dist;
    f32 max_dist;
    f32 volume;
    f32 pitch;
    u16 sound_id;
    u8 loop_param_a;
    u8 loop_param_b;
    u8 loop_param_c;
    u8 alpha;
    u8 active;
    u8 pad_83;
} OvlLoopSound;

typedef struct OvlParticleVisual {
    u8 pad_00[0x20];
    Vec3f offset;
    u32 pad_2c;
    Vec3f rot;
    u8 pad_3C;
} OvlParticleVisual;

typedef struct OvlParticleSlot {
    u8 pad_00[0x20];
    Vec3f offset;
    u32 pad_2c;
    f32 spin_x;
    f32 spin_y;
    u32 visual_flags;
} OvlParticleSlot;

typedef struct OvlActorExtData {
    u8 pad_00[0x40];
    OvlLateActor *linked_actor;
    u8 pad_44[0x0C];
    Vec3f hit_origin;
    u32 pad_5C;
    f32 hit_damage;
    f32 hit_impulse;
    u32 guard_flags;
    u8 pad_6C[0x08];
    s16 switch_param;
    u8 pad_76[0x0C];
    u8 variant_id;
    u8 pad_83[0x05];
    u32 ai_flags;
    u8 pad_8C[0x2C];
    void *ski_walker;
    u8 pad_BC[0xD0];
    u32 boss_ai_flags;
    u8 pad_190[0x10];
    Vec3f boss_hit_origin;
    u32 pad_1AC;
    f32 boss_hit_damage;
    f32 boss_hit_impulse;
} OvlActorExtData;

typedef struct OvlGunshipData {
    OvlLateActor *rotor_anchor;
    OvlParticleSlot *main_rotor;
    OvlParticleSlot *tail_rotor;
    u32 pad_0C;
    f32 barrel_spin;
    s32 burst_active;
    s32 burst_cooldown;
    s32 burst_shots_left;
    s32 rocket_phase;
    s32 rocket_timer;
    s32 chase_target_active;
    Vec3f aim_pos;
    OvlLateActor *aim_actor;
    s32 track_mode;
    Vec3f nose_gun_pos;
    Vec3f left_pod_pos;
    Vec3f right_pod_pos;
    f32 spline_step;
    OvlLoopSound main_sfx;
    OvlSplineState spline;
    u16 trigger_point_idx;
    s16 damage_cooldown;
    u8 start_flag_idx;
    u8 end_flag_idx;
    u8 pad_9A[0x12];
    f32 explosion_damage;
    u32 pad_B0;
    u32 hit_mask;
} OvlGunshipData;

typedef struct OvlSalvoData {
    OvlLoopSound sfx_a;
    OvlLoopSound sfx_b;
    OvlSplineState spline;
    f32 spline_step;
    OvlParticleSlot *rotor_a;
    OvlParticleSlot *rotor_b;
    u8 start_flag_idx;
    u8 wp_a_idx;
    u8 wp_a_flag;
    u8 wp_b_idx;
    u8 wp_b_flag;
    u8 wp_c_idx;
    u8 wp_c_flag;
    u8 pad_5B;
} OvlSalvoData;

typedef struct OvlTrackNode {
    Vec3f pos;
    u8 pad_0C[0x0C];
} OvlTrackNode;

typedef struct OvlTrackSegment {
    OvlTrackNode *left_nodes;
    OvlTrackNode *right_nodes;
    s16 left_count;
    s16 right_count;
} OvlTrackSegment;

typedef struct OvlTrackLink {
    s16 src_track;
    s16 src_seg;
    s16 dst_track;
    s16 dst_seg;
    u16 pad_08[4];
} OvlTrackLink;

typedef struct OvlTrackWalker {
    f32 p0_x;
    f32 pad_04;
    f32 p0_z;
    f32 p1_x;
    f32 pad_10;
    f32 p1_z;
    f32 p2_x;
    f32 pad_1C;
    f32 p2_z;
    f32 p3_x;
    f32 pad_28;
    f32 p3_z;
    Vec3f heading_dir;
    f32 blend_speed;
    f32 lane_pos;
    f32 seg_t;
    f32 track_yaw;
    f32 speed;
    f32 height_history[3];
    u32 pad_5C;
    u32 pad_60;
    f32 yaw_history[4];
    u32 pad_74;
    f32 jump_anim_blend;
    s16 track_idx;
    s16 seg_idx;
    s16 node_tracks[4];
    s16 node_segs[4];
    s16 prev_track_idx;
    s16 prev_seg_idx;
    u16 brake_frames;
    s16 air_state;
    s16 anim_state;
    s16 queued_anim_state;
    s16 flip_frame;
    u16 pad_9E;
} OvlTrackWalker;

typedef struct OvlSkiGuardData {
    Vec3f knockback_vel;
    u8 pad_0C[0x28];
    f32 active_time;
    f32 air_time;
    f32 boost_cooldown;
    u8 pad_40[0x08];
    f32 slope_pitch;
    u8 pad_4C[0x20];
    OvlTrackWalker *walker;
    u32 pad_70;
    u16 smoke_timer;
    u8 pad_76[0x09];
    u8 fall_flag;
    u8 pad_80;
    u8 saved_profile;
    u8 mount_role;
} OvlSkiGuardData;

typedef struct OvlChaseVehicleData {
    OvlLoopSound engine_sfx;
    OvlSplineState spline;
    OvlLateActor *driver;
    OvlLateActor *passenger;
    OvlTrackWalker *walker;
    f32 vel_y;
    f32 target_speed;
    f32 spline_step;
    u32 gun_flags;
} OvlChaseVehicleData;

typedef struct OvlSmokeTrailData {
    Vec3f vel;
    s32 lifetime;
    f32 vel_y;
    f32 floor_y;
} OvlSmokeTrailData;

typedef struct OvlValveControllerData {
    OvlLoopSound stream_sfx;
    OvlSplineState spline;
    f32 spline_step;
    u8 start_flag_idx;
    u8 end_flag_idx;
    s8 loop_mode;
    u8 pad_33;
    OvlLateActor *vent_a;
    OvlLateActor *vent_b;
} OvlValveControllerData;

typedef struct OvlReactorTimerData {
    s32 ticks_left;
    f32 pressure_a;
    f32 pressure_b;
    OvlHudElem *timer_text;
    OvlHudElem *bars[4];
    u16 end_flag_idx;
    u16 spawn_param_22;
    s32 alarm_voice;
    u8 objective_shown;
    char text_buf[11];
} OvlReactorTimerData;

typedef struct OvlEscapeSubData {
    u16 start_flag_idx;
} OvlEscapeSubData;

typedef struct OvlReactorBarConfig {
    s16 offset_x;
    s16 offset_y;
    u16 width;
    u16 bar_style;
    u32 base_color;
    u32 blend_mode;
} OvlReactorBarConfig;

typedef struct OvlObjectiveEntry {
    void *def_ptr;
    s8 status_code;
} OvlObjectiveEntry;

typedef struct OvlClipEntryHeader {
    s16 frame_count;
} OvlClipEntryHeader;

typedef struct OvlTransform3x3 {
    f32 m[3][3];
} OvlTransform3x3;

extern s32 gOvl12_TickSkiPhysicsInternal_State;

/* Function pointer adapters for engine functions whose game_api.h signatures differ from the N64 ABI. */
typedef void (*OvlCutscenePlayFn)(s32 cutscene_id);
typedef s32 (*OvlSfxPlayUiHandleFn)(s32 sfx_id);
typedef s32 (*OvlActorResetAndStartClipFn)(void * actor, s32 clip_id);
typedef s32 (*OvlSfxPlayPosFn)(s32 sfx_id, void * world_pos);
typedef void (*OvlSfxPlayIdPosFn)(void * world_pos, u16 sfx_id);
typedef void (*OvlSfxPlayAlarmFn)(void * world_pos);

static inline void Ovl_CutscenePlayIntro(s32 cutscene_id) {
    ((OvlCutscenePlayFn)(uintptr_t)Cutscene_PlayIntro)(cutscene_id);
}

static inline void Ovl_CutscenePlayIntroFromMenu(s32 cutscene_id) {
    ((OvlCutscenePlayFn)(uintptr_t)Cutscene_PlayIntroFromMenu)(cutscene_id);
}

static inline void Ovl_CutscenePlayOutro(s32 cutscene_id) {
    ((OvlCutscenePlayFn)(uintptr_t)Cutscene_PlayOutro)(cutscene_id);
}

static inline void Ovl_CutscenePlayOutroFromMenu(s32 cutscene_id) {
    ((OvlCutscenePlayFn)(uintptr_t)Cutscene_PlayOutroFromMenu)(cutscene_id);
}

static inline s32 Ovl_SfxPlayUiSound(s32 sfx_id) {
    return ((OvlSfxPlayUiHandleFn)(uintptr_t)Sfx_PlayUiSound)(sfx_id);
}

static inline s32 Ovl_ActorResetAndStartClip(void * actor, s32 clip_id) {
    return ((OvlActorResetAndStartClipFn)(uintptr_t)TwineSessionRecord_ResetAndUpdate)(actor, clip_id);
}

static inline s32 Ovl_SfxPlayAtPosById(s32 sfx_id, void * world_pos) {
    return ((OvlSfxPlayPosFn)(uintptr_t)Sfx_PlayAtPosById)(sfx_id, world_pos);
}

static inline void Ovl_SfxPlayIdAtWorldPos(void * world_pos, u16 sfx_id) {
    ((OvlSfxPlayIdPosFn)(uintptr_t)Sfx_PlayIdAtWorldPos)(world_pos, sfx_id);
}

static inline void Ovl_SfxPlayMissionAlarm(void * world_pos) {
    ((OvlSfxPlayAlarmFn)(uintptr_t)Sfx_PlayMissionAlarm)(world_pos);
}

/* Typed global and pointer accessors so missions_late.c remains free of inline casts. */
static inline OvlLateActor *Ovl_ActorFromVoid(void * actor) {
    return (OvlLateActor *)actor;
}

static inline OvlLateActor *Ovl_PlayerActor(void) {
    return (OvlLateActor *)(uintptr_t)gAi_MainPlayerActor;
}

static inline OvlGlobalViewState *Ovl_GlobalViewState(void) {
    return (OvlGlobalViewState *)(uintptr_t)gAi_CameraArray;
}

static inline OvlLateActor *Ovl_LevelTargetActor(void) {
    return (OvlLateActor *)(uintptr_t)gAi_GrappleTargetActor;
}

static inline OvlLateActor *Ovl_ActorListHead(void) {
    return (OvlLateActor *)(uintptr_t)Actor_GetListHead();
}

static inline OvlLateRoom *Ovl_DefaultRoomPtr(void) {
    return (OvlLateRoom *)(uintptr_t)gAi_WorldRootPtr;
}

static inline OvlLateActor *Ovl_AllocActor(s32 extra_size, void * pos, void * rot) {
    return (OvlLateActor *)Actor_AllocAndInsertHead(extra_size, (s32)(uintptr_t)pos, (s32)(uintptr_t)rot);
}

static inline OvlLateActor *Ovl_AllocActorFromVal(s32 extra_size, s32 pos_val, void * rot) {
    return (OvlLateActor *)Actor_AllocAndInsertHead(extra_size, pos_val, (s32)(uintptr_t)rot);
}

static inline void Ovl_InitWalker(OvlLateActor * actor, OvlTrackWalker ** walker_out) {
    Ovl12_Mission_InitTrackWalker(actor, (u16 **)walker_out);
}

static inline OvlPathNode *Ovl_PathNodesFromInt(s32 path_ptr) {
    return (OvlPathNode *)(uintptr_t)path_ptr;
}

static inline OvlHudElem *Ovl_PopOverlayElem(void) {
    return (OvlHudElem *)OverlayPool_PopFreeNode();
}

static inline OvlHudElem *Ovl_GetHudElemSlot(u32 * slot) {
    return (OvlHudElem *)(uintptr_t)(*slot);
}

static inline void Ovl_SetHudElemSlot(u32 * slot, OvlHudElem * elem) {
    *slot = (u32)(uintptr_t)elem;
}

static inline OvlParticleSlot *Ovl_AllocParticleSlot(void) {
    return (OvlParticleSlot *)Particle_AllocNode();
}

static inline OvlClipEntryHeader *Ovl_LoadClipEntry(s16 clip_id) {
    return (OvlClipEntryHeader *)Anim_LoadClipEntry(clip_id);
}

static inline OvlActorExtData *Ovl_ActorExt(OvlLateActor * actor) {
    return (OvlActorExtData *)actor->data;
}

static inline OvlGunshipData *Ovl_GunshipData(OvlLateActor * actor) {
    return (OvlGunshipData *)actor->data;
}

static inline OvlSalvoData *Ovl_SalvoData(OvlLateActor * actor) {
    return (OvlSalvoData *)actor->data;
}

static inline OvlSkiGuardData *Ovl_SkiGuardData(OvlLateActor * actor) {
    return (OvlSkiGuardData *)actor->data;
}

static inline OvlChaseVehicleData *Ovl_ChaseVehicleData(OvlLateActor * actor) {
    return (OvlChaseVehicleData *)actor->data;
}

static inline OvlSmokeTrailData *Ovl_SmokeTrailData(OvlLateActor * actor) {
    return (OvlSmokeTrailData *)actor->data;
}

static inline OvlValveControllerData *Ovl_ValveData(OvlLateActor * actor) {
    return (OvlValveControllerData *)actor->data;
}

static inline OvlReactorTimerData *Ovl_ReactorTimerData(OvlLateActor * actor) {
    return (OvlReactorTimerData *)actor->data;
}

static inline OvlEscapeSubData *Ovl_EscapeSubData(OvlLateActor * actor) {
    return (OvlEscapeSubData *)actor->data;
}

static inline OvlTrackWalker *Ovl_PlayerTrackWalker(void) {
    return (OvlTrackWalker *)Ovl_ActorExt(Ovl_PlayerActor())->ski_walker;
}

static inline OvlSpawnPointDesc *Ovl_SpawnDesc(void * ptr) {
    return (OvlSpawnPointDesc *)ptr;
}

static inline OvlPathNode *Ovl_PathNodes(void * ptr) {
    return (OvlPathNode *)ptr;
}

static inline OvlTransform3x3 *Ovl_Matrix3x3(void * ptr) {
    return (OvlTransform3x3 *)ptr;
}

static inline Vec3f *Ovl_Vec3f(void * ptr) {
    return (Vec3f *)ptr;
}

static inline OvlTrackWalker *Ovl_TrackWalker(void * ptr) {
    return (OvlTrackWalker *)ptr;
}

static inline u8 *Ovl_MissionFlags(void) {
    return (u8 *)&gAi_MissionFlagTable;
}

static inline u8 Ovl_GetDifficulty(void) {
    return gOvl_Difficulty[0];
}

static inline u16 *Ovl_Stage9Timers(void) {
    return (u16 *)&gOvl_Stage9Timers;
}

static inline OvlObjectiveEntry *Ovl_Stage9Objectives(void) {
    return (OvlObjectiveEntry *)&gOvl_Stage9Objectives;
}

static inline u8 *Ovl_Stage11ByteTable(u32 * base_word) {
    return (u8 *)(uintptr_t)base_word;
}

static inline Vec3f *Ovl_GunshipBeamOffsets(void) {
    return (Vec3f *)&gOvl_GunshipBeamOffsets;
}

static inline Vec3f *Ovl_GunshipRotorOrigin(void) {
    return (Vec3f *)&gOvl_GunshipRotorOrigin;
}

static inline void *Ovl_ProjectileWeaponDef(s32 weapon_index) {
    return (void *)(((u8 *)&gAi_WeaponDef) + (weapon_index * 0xE8));
}

static inline OvlTrackSegment *Ovl_GetTrackSegments(void) {
    return (OvlTrackSegment *)(uintptr_t)(*(u32 *)&gOvl_TrackSegments);
}

static inline void Ovl_SetTrackSegments(OvlTrackSegment * table) {
    *(u32 *)&gOvl_TrackSegments = (u32)(uintptr_t)table;
}

static inline OvlTrackLink *Ovl_GetTrackLinks(void) {
    return (OvlTrackLink *)(uintptr_t)(*(u32 *)&gOvl_TrackLinks);
}

static inline void Ovl_SetTrackLinks(OvlTrackLink * links) {
    *(u32 *)&gOvl_TrackLinks = (u32)(uintptr_t)links;
}

static inline OvlTrackSegment *Ovl_TrackSegFromNodePtr(s32 node_ptr) {
    return (OvlTrackSegment *)(uintptr_t)node_ptr;
}

static inline OvlTrackNode *Ovl_TrackNodeFromPtr(s32 node_ptr) {
    return (OvlTrackNode *)(uintptr_t)node_ptr;
}

static inline void Ovl_StoreTrackWalkerOut(u16 ** out_walker, OvlTrackWalker * walker) {
    *out_walker = (u16 *)walker;
}

static inline const char *Ovl_TimerFormatStr(s32 str_addr) {
    return (const char *)(uintptr_t)str_addr;
}

static inline OvlReactorBarConfig *Ovl_ReactorBarConfigs(void) {
    return (OvlReactorBarConfig *)&gOvl_ReactorBarConfigs;
}

static inline u16 *Ovl_ReactorMusicIds(void) {
    return (u16 *)&gOvl_ReactorMusicIds;
}

static inline void Ovl_LinkHudElem(OvlHudElem * elem) {
    ListNode_InsertBefore(elem, (void *)(uintptr_t)gAi_CameraArray);
}

static inline void Ovl_ApplyHudBankEntry(OvlHudElem * elem, s32 entry_index, s32 bank_index) {
    TwineAnimObject_ApplyBankEntry(elem, entry_index, bank_index);
}

static inline void Ovl_InsertActorInRoom(OvlLateActor * actor, OvlLateRoom * room) {
    ListNode_InsertIntoRoomList(actor, (void **)room);
}

static inline s32 Ovl_AssignActorToDefaultRoom(OvlLateActor * actor) {
    OvlLateRoom * head = Ovl_DefaultRoomPtr();
    void * root = (head != NULL) ? (void *)head->first_actor : NULL;
    return WorldRoom_AssignActorToRoom(root, actor, 1);
}

static inline s32 Ovl_NotifyRoomRadius(OvlLateRoom * room, s32 event_type, s32 flags, void * origin, f32 radius, s32 sender) {
    Actor_NotifyRadius((void **)room, event_type, flags, origin, radius, sender);
    return 0;
}

static inline void Ovl_ApplyBlastInRoom(OvlLateRoom * room, f32 * center_pos, f32 radius, f32 damage) {
    Ovl11_Mission_ApplyBlastDamage((void **)room, center_pos, radius, damage);
}

static inline u8 Ovl_GetVehicleMountFlagsByte(OvlGunshipData * data) {
    return (u8)(data->chase_target_active & 0xFF);
}

static inline u8 Ovl_GetGunShotCharge(OvlChaseVehicleData * data) {
    return (u8)((data->gun_flags >> 8) & 0x3F);
}

static inline void Ovl_SetGunShotCharge(OvlChaseVehicleData * data, u32 charge) {
    data->gun_flags = (data->gun_flags & ~0x3F00U) | ((charge & 0x3FU) << 8);
}

static inline u32 Ovl_GetGunBurstCount(OvlChaseVehicleData * data) {
    return (data->gun_flags >> 14) & 3U;
}

static inline void Ovl_SetGunBurstCount(OvlChaseVehicleData * data, u32 burst_count) {
    data->gun_flags = (data->gun_flags & 0xFFFF3FFFU) | ((burst_count & 3U) << 14);
}

static inline u8 Ovl_GetVehicleStartFlag(OvlChaseVehicleData * data) {
    return (u8)(data->gun_flags & 0xFFU);
}

/* Shared internal helpers/state across split overlay modules. */
s16 Ovl12_ClampTrackSeg(s32 seg_idx, s16 seg_count);
void Ovl12_EvalEdgeSplines(OvlTrackSegment * segs, OvlTrackWalker * walker, Vec3f * out_left, Vec3f * out_right);
void Ovl12_Mission_TickSkiPhysicsInternal(void * actor_ptr, void * walker_ptr, f32 target_speed, f32 steer_bias, s32 flags, u8 mode);

#endif
