#ifndef PORTAL_AND_COLLISION_H
#define PORTAL_AND_COLLISION_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"

#define PROJ_SPARK_COLOR_OUTER ((0x80U << 24) | 0x10U)

typedef struct WorldRoom WorldRoom;
typedef struct RoomPortal RoomPortal;
typedef struct RoomCollisionHeader RoomCollisionHeader;
typedef struct RoomCollisionCell RoomCollisionCell;
typedef struct RoomNeighborNode RoomNeighborNode;
typedef struct PortalStaticProp PortalStaticProp;
typedef struct RoomStaticPropDef RoomStaticPropDef;
typedef struct WorldActor WorldActor;
typedef struct WorldVisual WorldVisual;
typedef struct MeshCollisionData MeshCollisionData;
typedef struct SurfaceDecalNode SurfaceDecalNode;
typedef struct WorldCamera WorldCamera;

typedef s32 (*CollisionTriTestFn)(f32 * seg_start, f32 * seg_end, Vec3f * vtx_a, Vec3f * vtx_b, Vec3f * vtx_c, f32 * out_t);
typedef s32 (*ProjectileImpactCallbackFn)(void * unused_ctx, void * projectile, void * hit_pos);
typedef void (*ProjectileHitCallbackFn)(void * actor, Vec3f * hit_normal, Vec3f * hit_pos);

typedef enum CollisionActorSpecialType {
    COL_ACTOR_SPECIAL_PLAYER_OR_GUARD = 0x19
} CollisionActorSpecialType;

typedef enum ProjectileDefType {
    PROJ_TYPE_BULLET = 0x00,
    PROJ_TYPE_SILENCED = 0x01,
    PROJ_TYPE_SHOTGUN = 0x02,
    PROJ_TYPE_LASER = 0x03,
    PROJ_TYPE_FLASH_DEFAULT = 0x04,
    PROJ_TYPE_NO_FLASH_5 = 0x05,
    PROJ_TYPE_GRENADE = 0x07,
    PROJ_TYPE_NO_FLASH_B = 0x0B,
    PROJ_TYPE_NO_FLASH_C = 0x0C,
    PROJ_TYPE_ROCKET = 0x10,
    PROJ_TYPE_NO_FLASH_16 = 0x16,
    PROJ_TYPE_NO_FLASH_1E = 0x1E,
    PROJ_TYPE_NO_FLASH_1F = 0x1F,
    PROJ_TYPE_NO_FLASH_20 = 0x20,
    PROJ_TYPE_COUNT = 0x21
} ProjectileDefType;

typedef enum SurfaceMaterialDecalIndex {
    SURFACE_MAT_IDX_CONCRETE = 0,
    SURFACE_MAT_IDX_METAL = 1,
    SURFACE_MAT_IDX_WOOD = 2,
    SURFACE_MAT_IDX_GLASS = 3,
    SURFACE_MAT_IDX_DIRT = 4,
    SURFACE_MAT_IDX_WATER_OR_TILE = 5,
    SURFACE_MAT_IDX_SNOW = 6,
    SURFACE_MAT_IDX_CARPET = 7,
    SURFACE_MAT_IDX_PLASTER = 8
} SurfaceMaterialDecalIndex;

typedef enum MoverPropSubTypeOffset {
    MOVER_SUBTYPE_DOOR_A = 0x9F,
    MOVER_SUBTYPE_DOOR_B = 0xA0,
    MOVER_SUBTYPE_GATE_A = 0xA1,
    MOVER_SUBTYPE_GATE_B = 0xA2,
    MOVER_SUBTYPE_HATCH_A = 0xA3,
    MOVER_SUBTYPE_HATCH_B = 0xA4,
    MOVER_SUBTYPE_DOOR_C = 0xA5,
    MOVER_SUBTYPE_DOOR_D = 0xA6,
    MOVER_SUBTYPE_ELEVATOR_A = 0xA7,
    MOVER_SUBTYPE_ELEVATOR_B = 0xA8,
    MOVER_SUBTYPE_AIRLOCK_A = 0xA9,
    MOVER_SUBTYPE_AIRLOCK_B = 0xAA,
    MOVER_SUBTYPE_AIRLOCK_C = 0xAB,
    MOVER_SUBTYPE_AIRLOCK_D = 0xAC
} MoverPropSubTypeOffset;

typedef enum MoverBehaviorMode {
    MOVER_MODE_LINEAR_PINGPONG = 0,
    MOVER_MODE_SMOOTH_PINGPONG = 1,
    MOVER_MODE_DOOR_SWITCH_A = 2,
    MOVER_MODE_DOOR_SWITCH_B = 3,
    MOVER_MODE_TIMED_TRIGGER_4 = 4,
    MOVER_MODE_TIMED_TRIGGER_5 = 5,
    MOVER_MODE_ONEWAY_TRIGGERED = 6,
    MOVER_MODE_SMOOTH_LOOP = 7,
    MOVER_MODE_IDLE_NOOP = 8,
    MOVER_MODE_OSCILLATING = 9,
    MOVER_MODE_TIMED_TRIGGER_10 = 10,
    MOVER_MODE_TIMED_TRIGGER_11 = 11,
    MOVER_MODE_TIMED_TRIGGER_12 = 12,
    MOVER_MODE_TIMED_TRIGGER_13 = 13,
    MOVER_MODE_ELEVATOR_SWITCH_A = 14,
    MOVER_MODE_ELEVATOR_SWITCH_B = 15,
    MOVER_MODE_TIMED_TRIGGER_16 = 16,
    MOVER_MODE_TIMED_TRIGGER_17 = 17,
    MOVER_MODE_ACTIVE_NOTIFY = 18,
    MOVER_MODE_FLAG_WAIT_UNLINK = 19,
    MOVER_MODE_LOCKED_MESSAGE = 20
} MoverBehaviorMode;

typedef enum MoverTriggerState {
    MOVER_TRIG_STATE_WAIT_START = 0,
    MOVER_TRIG_STATE_ADVANCING = 1,
    MOVER_TRIG_STATE_HOLD_OPEN = 2,
    MOVER_TRIG_STATE_RETURNING = 3,
    MOVER_TRIG_STATE_DONE = 4,
    MOVER_TRIG_STATE_WAIT_CLOSE = 5,
    MOVER_TRIG_STATE_CLOSING = 6,
    MOVER_TRIG_STATE_RESET_OR_HOLD = 7
} MoverTriggerState;

typedef enum MoverDoorState {
    MOVER_DOOR_STATE_IDLE_CLOSED = 0,
    MOVER_DOOR_STATE_CHECK_LOCK = 1,
    MOVER_DOOR_STATE_OPENING_A = 2,
    MOVER_DOOR_STATE_OPENING_B = 3,
    MOVER_DOOR_STATE_HOLD_OPEN = 4,
    MOVER_DOOR_STATE_WAIT_TRIGGER = 5,
    MOVER_DOOR_STATE_CLOSING_A = 6,
    MOVER_DOOR_STATE_CLOSING_B = 7,
    MOVER_DOOR_STATE_HOLD_CLOSED_DELAY = 8,
    MOVER_DOOR_STATE_UNLOCKED_HOLD = 9
} MoverDoorState;

typedef enum ProjectileSubState {
    PROJ_STATE_SPAWN = 0,
    PROJ_STATE_FLIGHT = 1,
    PROJ_STATE_EXPIRED = 2,
    PROJ_STATE_STICK = 3
} ProjectileSubState;

typedef enum MoverOnewayState {
    MOVER_ONEWAY_ALLOC = 0,
    MOVER_ONEWAY_ROLL_DELAY = 1,
    MOVER_ONEWAY_WAIT_DELAY = 2,
    MOVER_ONEWAY_MOVE = 3
} MoverOnewayState;

typedef struct Plane4f {
    f32 nx;
    f32 ny;
    f32 nz;
    f32 d;
} Plane4f;

typedef struct Matrix3x3 {
    f32 m[3][3];
} Matrix3x3;

typedef struct CollisionSphere {
    Vec3f center;
    f32 radius;
} CollisionSphere;

typedef struct CollisionAabb {
    Vec3f min;
    Vec3f max;
} CollisionAabb;

typedef struct CollisionAxisBounds {
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 min_z;
    f32 max_z;
} CollisionAxisBounds;

typedef struct RoomBoundsBox {
    u8 pad_00[0x18];
    CollisionAxisBounds bounds;
} RoomBoundsBox;

typedef struct ActorHitZoneEntry {
    s8 bone_primary;
    s8 bone_secondary;
    s8 zone_flags;
    u8 pad_03;
    f32 radius_scale;
} ActorHitZoneEntry;

typedef struct ActorHitZonePosPair {
    Vec3f pos_a;
    Vec3f pos_b;
} ActorHitZonePosPair;

typedef struct RoomMeshVertex {
    Vec3f pos;
} RoomMeshVertex;

typedef struct RoomCollisionTriangle {
    u16 v0;
    u16 v1;
    u16 v2;
    u16 surface_flags;
} RoomCollisionTriangle;

struct RoomCollisionHeader {
    u8 pad_00[0x08];
    s32 grid_cols;
    s32 grid_rows;
    f32 grid_origin_x;
    f32 grid_origin_z;
    f32 cell_size_x;
    f32 cell_size_z;
    RoomCollisionCell * cells;
    u8 pad_24[0x10];
    Vec3f * vertices;
    u8 pad_38[0x20];
    RoomNeighborNode * neighbor_rooms;
    f32 water_height;
    u16 frame_stamp;
    u16 pad_62;
    u8 pad_64[0x04];
    RoomCollisionTriangle * triangles;
    u16 tri_count;
    u16 pad_6E;
};

struct RoomCollisionCell {
    u16 * tri_indices;
    u16 tri_count;
    u16 pad_06;
};

struct RoomPortal {
    Vec3f vertices[4];
    WorldRoom * target_room;
    u32 flags;
};

typedef struct PortalStepHit {
    u8 pad_00[0x08];
    WorldRoom * room;
    u8 pad_0C[0x04];
    f32 surface_y_or_t;
    u8 pad_14[0x12];
    u16 surface_flags;
} PortalStepHit;

struct RoomNeighborNode {
    RoomNeighborNode * next;
    PortalStaticProp * bounds_prop;
    WorldRoom * room;
    Plane4f plane;
    u8 pad_1C[0x0A];
    u16 flags_26;
};

typedef union RoomPropCursor {
    WorldRoom * room;
    PortalStaticProp * prop;
} RoomPropCursor;

struct WorldRoom {
    WorldActor * actors_head;
    void * pad_04;
    WorldRoom * parent_room;
    u8 pad_0C[0x08];
    PortalStaticProp * props_head;
    WorldRoom * next_room;
    u8 pad_1C[0x04];
    RoomCollisionHeader * mesh_hdr;
    u8 pad_24[0x10];
    RoomPortal * portals;
    s16 portal_count;
    s16 room_id;
    RoomBoundsBox * col_bounds;
    u8 pad_40[0x18];
    u32 room_flags_58;
    u32 room_flags;
    u8 pad_60[0x04];
    u16 frame_stamp;
    u16 pad_66;
};

struct MeshCollisionData {
    u8 pad_00[0x08];
    Vec3f bounds_min;
    Vec3f bounds_max;
    u8 pad_20[0x14];
    Vec3f * vertices;
    u8 pad_38[0x04];
    void * indices;
    u16 tri_count;
    u16 pad_42;
    u8 pad_44[0x04];
    u8 flags;
    u8 pad_49[0x03];
};

typedef struct VisualTintNode {
    struct VisualTintNode * next;
    u8 pad_04[0x24];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2B;
} VisualTintNode;

struct WorldVisual {
    u8 pad_00[0x04];
    void * model_asset;
    u8 pad_08[0x2C];
    MeshCollisionData * col_mesh;
    u8 pad_38[0x14];
    f32 scale;
    VisualTintNode * tint_nodes;
    u8 pad_54[0x08];
    s16 scale_or_rot;
    u8 pad_5E[0x06];
    u8 tint_r;
    u8 tint_g;
    u8 tint_b;
    u8 pad_67;
    u8 pad_68[0x08];
};

typedef struct ModelBankDesc {
    s16 bank_id;
    u16 pad_02;
} ModelBankDesc;

typedef struct PropModelDesc {
    u8 pad_00[0x0E];
    u16 sub_type;
    u8 pad_10[0x0E];
    u8 mover_subtype;
    u8 pad_1F;
} PropModelDesc;

typedef struct MoverPropDef {
    u16 model_id;
    u8 pad_02[0x22];
    PropModelDesc * model_desc;
    ModelBankDesc * bank_desc;
    u16 trigger_start;
    u8 pad_2E;
    u8 trigger_activated;
    u16 trigger_done;
    u16 open_sfx_or_trigger;
    u16 wait_ticks_or_trigger;
    u16 close_sfx_id;
    u16 interact_mask;
    u8 pad_3A[0x02];
    u32 flags_3C;
    u16 lock_trigger_id;
    u16 pad_42;
} MoverPropDef;

typedef struct ActorVisualBounds {
    u8 pad_00[0x0E];
    s8 bounds_index;
    u8 pad_0F[0x29];
    f32 ground_offset;
} ActorVisualBounds;

typedef struct ActorSkeletonState {
    Vec3f * bone_positions_a;
    Vec3f * bone_positions_b;
} ActorSkeletonState;

struct RoomStaticPropDef {
    u8 pad_00[0x14];
    f32 radius;
    CollisionAxisBounds bounds;
    u32 packed_model_id;
    Vec3f * vertices;
    u16 * tri_cell_masks;
    void * indices;
    u16 tri_count;
    u16 pad_42;
    u8 pad_44[0x03];
    u8 surface_material;
    u8 mesh_flags;
    u8 pad_49[0x1F];
    PropModelDesc * model_desc;
};

typedef struct PropModelBoundsEntry {
    u8 pad_00[0x02];
    u16 shard_kind;
    u8 pad_04[0xB4];
    Vec3f min_extents;
    Vec3f max_extents;
    u8 pad_D0[0x18];
} PropModelBoundsEntry;

struct PortalStaticProp {
    u8 pad_00[0x08];
    SurfaceDecalNode * decal_list;
    u8 pad_0C[0x08];
    PortalStaticProp * next;
    WorldRoom * room;
    u8 pad_1C[0x08];
    Vec3f origin;
    Vec3f rot_rad;
    RoomStaticPropDef * prop_def;
    Vec3f pos;
    f32 radius;
    u32 flags;
    f32 health;
    u8 pad_58[0x04];
    u32 flags_5C;
};

typedef struct ActorPoseState {
    u8 pad_00[0x04];
    s32 shooter_or_filter;
    u8 pad_08[0x2C];
    f32 look_pitch;
    u8 pad_38[0x12];
    u8 state_4A;
    u8 pad_4B[0x05];
    Vec3f bone_world_pos;
    u8 pad_5C[0x04];
    f32 blast_damage_60;
    s32 hit_sub_id_64;
    void * blast_attacker_68;
    u8 pad_6C[0x1C];
    u32 hit_zone_flags_88;
    u8 pad_8C[0x0C];
    f32 eye_height;
    Vec3f impact_rot_9C;
    WorldActor * actor_A8;
    f32 impact_radius_AC;
    s32 impact_sub_id_B0;
    s32 impact_flags_B4;
    u8 pad_B8[0x34];
    Vec3f hit_pos_EC;
    Vec3f eye_pos_F8;
    u8 pad_104[0x7E];
    s8 player_slot_182;
    u8 pad_183[0x09];
    u32 hit_zone_flags_18C;
    u8 pad_190[0x0C];
    u8 hit_flag_19C;
    u8 pad_19D[0x03];
    Vec3f blast_pos_1A0;
    u8 pad_1AC[0x04];
    f32 blast_damage_1B0;
    s32 blast_sub_id_1B4;
    void * blast_attacker_1B8;
} ActorPoseState;

typedef struct ProjectileDef {
    u16 type;
    u8 pad_02[0x06];
    f32 damage;
    f32 blast_radius;
    u8 pad_10[0x08];
    f32 lifetime;
    f32 speed;
    f32 spread;
    u8 pad_24[0x1C];
    s16 model_bank;
    u8 pad_42[0x0A];
    s16 model_id;
    u8 pad_4E[0x04];
    u16 sfx_id;
    u8 pad_54[0x0A];
    u8 alert_actor_type;
    u8 pad_5F;
    u32 flags_60;
    u32 flags_64;
    u8 pad_68[0x6C];
    ProjectileHitCallbackFn impact_cb;
} ProjectileDef;

typedef struct ProjectileState {
    Vec3f dir;
    Vec3f prev_pos;
    f32 timer;
    f32 distance_traveled;
    f32 speed;
    u32 flags_24;
    u32 flags_28;
    ProjectileDef * def;
    WorldActor * tracer_camera_actor;
    s16 player_slot;
    s16 life_ticks;
    u8 splash_count;
    u8 pad_39[0x03];
    s32 sfx_handle;
    f32 sfx_param_40;
    f32 sfx_param_44;
    f32 sfx_param_48;
    f32 sfx_param_4C;
    u16 sound_id;
    u8 sfx_state_52;
    u8 sfx_state_53;
    u8 sfx_state_54;
    u8 sfx_state_55;
    u8 sfx_state_56;
    u8 pad_57;
    u16 owner_actor_type;
    u16 pad_5A;
} ProjectileState;

typedef struct FadeControllerState {
    WorldActor * target_actor;
} FadeControllerState;

typedef struct DebrisShardState {
    f32 floor_y;
    Vec3f vel;
    Vec3f angular_vel;
    s16 life_ticks;
    u16 pad_1E;
} DebrisShardState;

typedef struct PlatformWaypoint {
    Vec3f pos;
    Vec3f rot;
} PlatformWaypoint;

typedef struct PlatformState {
    void * hud_or_sfx_handle;
    PlatformWaypoint * waypoints;
    f32 phase;
    f32 duration;
    Vec3f step_vel;
    Vec3f step_rot_vel;
    s32 loop_sfx_handle;
    u8 pad_2C[0x08];
    u16 trigger_start;
    u16 trigger_activated;
    u16 trigger_done;
    u16 open_sfx_or_trigger;
    u16 wait_ticks_or_trigger;
    u16 close_sfx_id;
    u16 interact_mask;
    u16 lock_trigger_id;
    u16 move_duration;
    s16 active_duration;
    s16 text_id;
    u8 behavior_mode;
    s8 current_waypoint;
    s8 max_waypoint_index;
    s8 reverse_flag;
    u8 saved_byte_7E;
    u8 fade_flags_4F;
} PlatformState;

struct WorldActor {
    WorldActor * next_in_room;
    WorldActor * prev_in_room;
    SurfaceDecalNode * decal_list;
    WorldActor * prev_global;
    WorldRoom * room;
    WorldRoom * alt_room;
    WorldActor * owner_actor;
    u8 pad_1C[0x04];
    WorldVisual * visual;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f rot;
    Vec3f vel;
    f32 height;
    u32 flags_58;
    u32 flags_5C;
    u32 state_flags;
    f32 radius;
    union {
        ActorSkeletonState * skeleton;
        ActorVisualBounds * visual_bounds;
    };
    void * extra_state;
    RoomStaticPropDef * prop_def;
    f32 health;
    s16 actor_type;
    s16 sub_state;
    s16 homing_locked;
    u8 byte_7E;
    u8 visual_r_7F;
    u8 visual_g_80;
    u8 visual_b_81;
    u8 pad_82[0x12];
    s32 team_or_owner_flags;
    u8 pad_98[0x10];
};

struct SurfaceDecalNode {
    u8 pad_00[0x08];
    SurfaceDecalNode * next;
    u8 pad_0C[0x10];
    void * target_actor;
    Vec3f pos;
    f32 pitch;
    f32 yaw;
    s32 flags;
};

struct WorldCamera {
    u8 pad_00[0x08];
    WorldRoom * room;
    u8 pad_0C[0x04];
    Vec3f pos;
    u8 pad_1C[0x0C];
    Vec3f prev_pos;
    Vec3f rot_rad;
    u8 pad_40[0x10];
    f32 clip_left;
    f32 clip_right;
    f32 clip_top;
    f32 clip_bottom;
    f32 viewport_x;
    f32 viewport_y;
    f32 proj_scale_x;
    f32 proj_scale_y;
    void * view_param_70;
    f32 view_param_74;
    f32 half_width;
    f32 half_height;
    f32 aspect_ratio;
    f32 fov_y;
    u8 pad_88[0x6C];
    WorldRoom * tracked_room;
    u8 pad_F8[0x08];
    u32 flags;
    u8 pad_104[0x3C];
    s16 player_slot;
    u16 pad_142;
};

/* Typed inline accessors over canonical globals in types/twine_globals.h */
extern ActorHitZoneEntry gActorHitZoneTable[];

static inline WorldRoom * Level_GetDefaultWorldRoom(void) {
    return (WorldRoom *)(uintptr_t)gAi_WorldRootPtr;
}
static inline WorldCamera ** Level_GetCameraSlots(void) {
    return (WorldCamera **)(uintptr_t)&gAi_CameraArray;
}
static inline WorldCamera * Level_GetPlayerCamera2(void) {
    return (WorldCamera *)(uintptr_t)gCamera_PlayerState;
}
static inline WorldActor * Level_GetCollisionHitActor(void) {
    return (WorldActor *)(uintptr_t)gAi_GrappleTargetActor;
}
static inline void Level_SetCollisionHitActor(WorldActor * actor) {
    gAi_GrappleTargetActor = (s32)(uintptr_t)actor;
}
static inline void Level_SetCollisionSolidActor(WorldActor * actor) {
    gAi_RemoteHazardActor = (u32)(uintptr_t)actor;
}
static inline PortalStaticProp * Level_GetCollisionHitProp(void) {
    return (PortalStaticProp *)(uintptr_t)gAi_HitTri;
}
static inline void Level_SetCollisionHitProp(PortalStaticProp * prop) {
    gAi_HitTri = (s32)(uintptr_t)prop;
}
static inline void Level_SetCollisionFloorProp(PortalStaticProp * prop) {
    gVfx_SpawnDustCloud_Ptr = (s32)(uintptr_t)prop;
}
static inline void Level_SetLastProjectileHitOwner(WorldActor * actor) {
    gPlayer_ActiveGuardTarget = (u32)(uintptr_t)actor;
}
static inline void Level_SetActiveMoverActor(WorldActor * actor) {
    gAi_CrushDoorActor = (s32)(uintptr_t)actor;
}
static inline WorldActor ** Level_GetPlayerActorSlots(void) {
    return (WorldActor **)(uintptr_t)&gAi_MainPlayerActor;
}
static inline Vec3f * Level_GetPlayerAimTargetPos(void) {
    return (Vec3f *)(uintptr_t)&gAimCachePos;
}
static inline u8 * Level_GetLevelTriggerFlags(void) {
    return (u8 *)(uintptr_t)&gAi_MissionFlagTable;
}
static inline const s8 * Level_GetPlatformSineLut(void) {
    return (const s8 *)(uintptr_t)&gCamera_VisorWobbleTable;
}
static inline const u8 * Level_GetSurfaceMaterialColorLut(void) {
    return (const u8 *)(uintptr_t)&gInput_SfxMinDistTable;
}
static inline const u8 * Level_GetSurfaceMaterialSpecLut(void) {
    return (const u8 *)(uintptr_t)&gInput_SfxMaxDistTable;
}
static inline PropModelBoundsEntry * Level_GetPropModelBoundsTable(void) {
    return (PropModelBoundsEntry *)(uintptr_t)&gAi_WeaponDef;
}

/* Shared internal helpers/state across split subsystem modules. */
void * Portal_PackFlagsAsPtr(u32 flags);
void Collision_GetPropTriVertices(RoomStaticPropDef * def, s32 tri_idx, Vec3f ** out_v0, Vec3f ** out_v1, Vec3f ** out_v2);
void Collision_ApplyPropConveyorDelta(PortalStaticProp * prop, Vec3f * out_delta);
void Collision_ComputeActorCarryDelta(WorldActor * actor, Vec3f * local_hit_offset, Vec3f * out_carry_delta, Vec3f * out_rot_delta);
s32 Collision_TestActorVerticalTris(
    WorldActor * actor,
    f32 * start_pos,
    Vec3f * ray_end,
    f32 dir_y_sign,
    f32 * best_dist,
    Vec3f * out_local_hit_offset
);
s32 Collision_TestPropStaticSegment(
    PortalStaticProp * prop,
    f32 * start_pos,
    Vec3f * ray_end,
    f32 dir_y_sign,
    f32 * best_dist,
    Vec3f * out_water_pos,
    Plane4f * out_plane,
    s32 allow_special_plane,
    s32 use_segment_for_unrotated
);
s32 Collision_CheckSphereAabbBounds(RoomStaticPropDef * def, Vec3f * local_pos, f32 radius);
void Projectile_StepFlight(WorldActor * proj_actor, ProjectileState * proj);

#endif /* PORTAL_AND_COLLISION_H */
