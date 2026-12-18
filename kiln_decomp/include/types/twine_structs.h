#ifndef TWINE_STRUCTS_H
#define TWINE_STRUCTS_H

#include "common.h"

#define TWINE_VISUAL_RENDER_MASK 0xF0U
#define TWINE_TIME_TICKS_PER_UNIT 60U
#define TWINE_ACTOR_SPECIAL_STATE 0x18U
#define TWINE_ANIM_MODE_MASK 0x3U
#define TWINE_OVERLAY_PRIMARY_MODE 0x1000U
#define TWINE_OVERLAY_BLEND_KEEP_MASK 0x03U
#define TWINE_OVERLAY_BLEND_SET_BITS 0x1CU
#define TWINE_PLAYER_SPECIAL_ACTION 4U
#define TWINE_ACTION_DEFAULT_DURATION 0x78

typedef struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
} Vec3f;

typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

typedef struct TwineMatrix4f {
    f32 m[4][4];
} TwineMatrix4f;

typedef struct TwineListNode {
    struct TwineListNode *next;
    struct TwineListNode *prev;
    u32 pad_08[6];
    void *owner;
} TwineListNode;

typedef struct TwineStageActor {
    u8 leading_bytes[0x7A];
    s16 state_code;
} TwineStageActor;

typedef struct TwineIndexedElement {
    u32 values[3];
} TwineIndexedElement;

typedef struct TwineIndexedContainer {
    TwineIndexedElement *elements;
    u8 reserved_bytes[0x14];
    u8 element_index;
} TwineIndexedContainer;

typedef struct TwineTimeCounter {
    s32 major_units;
    u16 reserved_halfword;
    s8 minor_offset;
    u8 alignment_byte;
} TwineTimeCounter;

typedef struct TwineMotionMetrics {
    u8 leading_bytes[0x48];
    u32 primary_channels[6];
    u8 middle_bytes[0x74];
    u32 secondary_channels[3];
} TwineMotionMetrics;

typedef struct TwineVisualComponent {
    u8 leading_bytes[0x58];
    u32 render_flags;
    u8 middle_bytes[0x10];
    TwineMotionMetrics *motion_metrics;
} TwineVisualComponent;

typedef struct TwinePriorityNode {
    struct TwinePriorityNode *next;
    s32 priority;
    struct TwinePriorityNode *queue_head;
} TwinePriorityNode;

typedef struct TwineMesgQueue {
    void *mtqueue;
    void *fullqueue;
    s32 valid_count;
    s32 first_index;
    s32 msg_count;
    void **msg_buffer;
} TwineMesgQueue;

typedef struct TwineSessionDetail {
    u8 leading_bytes[0xA2];
    s16 reset_value;
} TwineSessionDetail;

typedef struct TwineSessionRecord {
    u8 leading_bytes[0x68];
    TwineSessionDetail *detail;
} TwineSessionRecord;

typedef struct TwineLookupPayload {
    u32 reserved_words[4];
} TwineLookupPayload;

typedef struct TwineLookupEnvelope {
    u8 leading_bytes[0x28];
    TwineLookupPayload payload;
} TwineLookupEnvelope;

typedef struct TwineAnimTrackInfo {
    u32 reserved_word;
    u32 track_data;
} TwineAnimTrackInfo;

typedef struct TwineAnimFrameInfo {
    u8 mode_flags;
    u8 padding_byte;
    u16 duration_base;
    u8 reserved_byte;
    u8 step_count_base;
    u16 reserved_halfword;
    u32 primary_value;
} TwineAnimFrameInfo;

typedef struct TwineAnimBank {
    u8 leading_bytes[0x10];
    TwineAnimTrackInfo *track_table;
    u32 reserved_word;
    TwineAnimFrameInfo *frame_table;
} TwineAnimBank;

typedef struct TwineAnimBankSlot {
    TwineAnimBank *bank;
    u32 reserved_words[3];
} TwineAnimBankSlot;

typedef struct TwineAnimTarget {
    u8 leading_bytes[0x8];
    u32 primary_value;
    u32 track_data;
    u8 middle_bytes[0x14];
    u16 active_duration;
    u16 max_duration;
    u8 current_step;
    u8 total_steps;
    u16 mode_word;
} TwineAnimTarget;

typedef struct TwineOverlayElement {
    struct TwineOverlayElement *next;
    struct TwineOverlayElement *prev;
    u8 leading_bytes[0x16];
    u16 mode_halfword;
    u16 coord_x;
    u16 coord_y;
    u16 width;
    u16 height_padding;
    u8 alpha_byte;
    u8 padding_bytes[2];
    u8 blend_flags;
} TwineOverlayElement;

typedef struct TwineStagePlayer {
    u8 leading_bytes[0x7A];
    s16 state_code;
    s16 duration_ticks;
} TwineStagePlayer;

typedef struct TwineActionDescriptor {
    u8 mode_byte;
    u8 next_state_id;
    u8 body_bytes[26];
} TwineActionDescriptor;

typedef struct TwineChannelSlot {
    u8 active_flag;
    u8 reserved_bytes[0x67];
} TwineChannelSlot;

#endif /* TWINE_STRUCTS_H */
