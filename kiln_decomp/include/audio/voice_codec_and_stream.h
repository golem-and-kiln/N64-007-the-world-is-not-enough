#ifndef AUDIO_VOICE_CODEC_AND_STREAM_H
#define AUDIO_VOICE_CODEC_AND_STREAM_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_globals.h"
#include "game_api.h"

#define AUDIO_MAX_SFX_ENTRIES        0x800
#define AUDIO_MAX_TRACK_ENTRIES      0x100
#define AUDIO_MAX_PATCH_ENTRIES      0x800
#define AUDIO_MAX_SAMPLE_TABLES      8
#define AUDIO_MAX_MAP_GROUPS         0x80
#define AUDIO_MAX_INSTR_ENTRIES      0x800
#define AUDIO_INSTR_BUCKET_COUNT     0x200
#define AUDIO_MAX_HANDLES            32
#define AUDIO_MAX_VOICES             32
#define AUDIO_MAX_BUSES              256
#define AUDIO_SEQ_MAX_OPS_PER_TICK   0x21
#define AUDIO_ROM_STREAM_QUEUE_CAP   4
#define AUDIO_VOICE_FRAME_SAMPLES    0xA0
#define AUDIO_VOICE_SUBFRAME_SAMPLES 0x28
#define AUDIO_VOICE_RPE_PULSES       0xD

typedef void (*AudioVoidFn)(void);
typedef s32 (*AudioCompareFn)(u16 *entry_a, u16 *entry_b);
typedef void (*VoiceStreamReadFn)(s32 rom_addr, void *dst_buf, s32 byte_size, void *mq);

typedef enum AudioSampleMode {
    AUDIO_SAMPLE_MODE_DIRECT = 0,
    AUDIO_SAMPLE_MODE_INV_VOL = 1,
    AUDIO_SAMPLE_MODE_VOL_SCALE = 2
} AudioSampleMode;

typedef enum AudioCtrlOp {
    AUDIO_CTRL_OP_ADD = 0,
    AUDIO_CTRL_OP_SUB = 1,
    AUDIO_CTRL_OP_MUL = 2,
    AUDIO_CTRL_OP_DIV = 3,
    AUDIO_CTRL_OP_ADD_IMM = 4
} AudioCtrlOp;

typedef enum AudioCtrlCmpOp {
    AUDIO_CTRL_CMP_EQ = 0,
    AUDIO_CTRL_CMP_LT = 1
} AudioCtrlCmpOp;

typedef enum AudioSeqOpcode {
    AUDIO_SEQ_OP_STOP = 0x00,
    AUDIO_SEQ_OP_RETURN = 0x01,
    AUDIO_SEQ_OP_JUMP_NOTE_GE = 0x02,
    AUDIO_SEQ_OP_JUMP_VOL_GE = 0x03,
    AUDIO_SEQ_OP_WAIT_TICKS = 0x04,
    AUDIO_SEQ_OP_WAIT_RANDOM = 0x05,
    AUDIO_SEQ_OP_CALL_SUB = 0x06,
    AUDIO_SEQ_OP_WAIT_RAW_TICKS = 0x07,
    AUDIO_SEQ_OP_PLAY_SUB_NOTE = 0x08,
    AUDIO_SEQ_OP_MARK_MATCHING = 0x09,
    AUDIO_SEQ_OP_JUMP_MOD_GE = 0x0A,
    AUDIO_SEQ_OP_SET_PAN = 0x0B,
    AUDIO_SEQ_OP_SET_LOOP_RANGE = 0x0C,
    AUDIO_SEQ_OP_SCALE_VOLUME = 0x0D,
    AUDIO_SEQ_OP_SET_PAN_SLIDE = 0x0E,
    AUDIO_SEQ_OP_START_ENV_VOL = 0x0F,
    AUDIO_SEQ_OP_SET_SAMPLE = 0x10,
    AUDIO_SEQ_OP_TRIGGER_RELEASE = 0x11,
    AUDIO_SEQ_OP_SET_HOLD_FLAG = 0x12,
    AUDIO_SEQ_OP_JUMP_RAND_GE = 0x13,
    AUDIO_SEQ_OP_START_ENV_ZERO = 0x14,
    AUDIO_SEQ_OP_SET_VOL_RAND = 0x17,
    AUDIO_SEQ_OP_SET_TRANSPOSE = 0x18,
    AUDIO_SEQ_OP_SET_NOTE_ABS = 0x19,
    AUDIO_SEQ_OP_SET_NOTE_REL = 0x1A,
    AUDIO_SEQ_OP_SET_ENV_OR_BANK = 0x1B,
    AUDIO_SEQ_OP_START_LOOP = 0x1C,
    AUDIO_SEQ_OP_SET_PITCH_LFO = 0x1D,
    AUDIO_SEQ_OP_SET_VOL_LFO = 0x1E,
    AUDIO_SEQ_OP_PORTAMENTO = 0x1F,
    AUDIO_SEQ_OP_SET_BRANCH = 0x28,
    AUDIO_SEQ_OP_CLEAR_BRANCH = 0x29,
    AUDIO_SEQ_OP_ADD_TEMPO = 0x30,
    AUDIO_SEQ_OP_SET_TEMPO = 0x31,
    AUDIO_SEQ_OP_SET_GROUP_VOL = 0x32,
    AUDIO_SEQ_OP_SET_MOD_DELAY = 0x33,
    AUDIO_SEQ_OP_SET_ENV_SCALE = 0x34,
    AUDIO_SEQ_OP_SET_FLAG_40000 = 0x35,
    AUDIO_SEQ_OP_SET_BUS_ABS = 0x36,
    AUDIO_SEQ_OP_SET_BUS_REL = 0x37,
    AUDIO_SEQ_OP_SET_TEMPO_SCALE = 0x38,
    AUDIO_SEQ_OP_SCALE_TEMPO = 0x39,
    AUDIO_SEQ_OP_MOD_SLOT_0 = 0x40,
    AUDIO_SEQ_OP_MOD_SLOT_1 = 0x41,
    AUDIO_SEQ_OP_MOD_SLOT_3 = 0x42,
    AUDIO_SEQ_OP_MOD_SLOT_5 = 0x43,
    AUDIO_SEQ_OP_MOD_SLOT_6 = 0x44,
    AUDIO_SEQ_OP_MOD_SLOT_7 = 0x45,
    AUDIO_SEQ_OP_MOD_SLOT_8 = 0x46,
    AUDIO_SEQ_OP_MOD_SLOT_2 = 0x47,
    AUDIO_SEQ_OP_MOD_SLOT_4 = 0x48,
    AUDIO_SEQ_OP_SET_SUB_TIMER = 0x50,
    AUDIO_SEQ_OP_CTRL_ADD = 0x60,
    AUDIO_SEQ_OP_CTRL_SUB = 0x61,
    AUDIO_SEQ_OP_CTRL_MUL = 0x62,
    AUDIO_SEQ_OP_CTRL_DIV = 0x63,
    AUDIO_SEQ_OP_CTRL_ADD_IMM = 0x64,
    AUDIO_SEQ_OP_CTRL_SET = 0x65,
    AUDIO_SEQ_OP_CTRL_CMP_EQ = 0x70,
    AUDIO_SEQ_OP_CTRL_CMP_LT = 0x71
} AudioSeqOpcode;

typedef enum VoiceCodecStateId {
    VOICE_STATE_IDLE = 0,
    VOICE_STATE_BUFFERING = 1,
    VOICE_STATE_READY = 2,
    VOICE_STATE_PLAYING = 3,
    VOICE_STATE_STOPPED = 4
} VoiceCodecStateId;

typedef enum VoiceCodecBlendMode {
    VOICE_BLEND_QUARTER = 0,
    VOICE_BLEND_HALF = 1,
    VOICE_BLEND_THREE_QUARTER = 2,
    VOICE_BLEND_FULL = 3
} VoiceCodecBlendMode;

typedef struct AudioIdRefEntry {
    s32 data_ptr;
    u16 id;
    u16 ref_count;
} AudioIdRefEntry;

typedef struct AudioTrackRegEntry {
    s32 data_ptr;
    u16 id;
    u16 flags;
    u16 ref_count;
    u16 pad_0A;
} AudioTrackRegEntry;

typedef struct AudioSampleEntry {
    u16 sample_id;
    u16 ref_count;
    s32 rom_offset;
    s32 mapped_addr;
    s32 base_ptr;
    u32 rate_and_flags;
    s32 loop_info;
    s32 predictor_info;
} AudioSampleEntry;

typedef struct AudioSampleTableReg {
    AudioSampleEntry *entries;
    s32 base_offset;
    s32 entry_count;
} AudioSampleTableReg;

typedef struct AudioSampleInfoOut {
    s32 base_ptr;
    s32 mapped_addr;
    s32 zero_field;
    s32 rate_masked;
    s32 loop_info;
    s32 predictor_info;
    u8 codec_flags;
    u8 pad_19[3];
} AudioSampleInfoOut;

typedef struct AudioSampleTemp {
    s32 base_and_key;
    s32 loop_info;
    s32 mapped_addr;
    s32 sample_length;
} AudioSampleTemp;

typedef struct VoiceAudioMapEntry {
    u16 map_id;
    u8 pad_02[7];
    s8 bus_state;
    u16 pad_0A;
} VoiceAudioMapEntry;

typedef struct AudioMapGroupReg {
    s16 group_id;
    s16 entry_count;
    VoiceAudioMapEntry *entries;
} AudioMapGroupReg;

typedef struct AudioInstrBucket {
    u16 count;
    u16 start_idx;
} AudioInstrBucket;

typedef struct AudioHandleNode {
    struct AudioHandleNode *next;
    struct AudioHandleNode *prev;
    u32 handle_id;
    s32 voice_idx;
} AudioHandleNode;

typedef struct AudioVoiceSlotLink {
    u8 prev_idx;
    u8 next_idx;
    u16 active;
} AudioVoiceSlotLink;

typedef struct AudioBusPriorityLink {
    u16 next_bus;
    u16 prev_bus;
} AudioBusPriorityLink;

typedef struct AudioSeqCmd {
    u32 w0;
    u32 w1;
} AudioSeqCmd;

typedef struct VoiceAudioModEntry {
    u8 ctrl_id;
    u8 param;
    s16 scale;
} VoiceAudioModEntry;

typedef struct AudioModBank {
    VoiceAudioModEntry entries[4];
    u8 count;
    u8 pad_11;
} AudioModBank;

typedef struct AudioSubTimer {
    u32 timer_val;
    u32 timer_dur;
    s16 timer_flag;
    u16 pad_0A;
} AudioSubTimer;

typedef struct AudioVoice {
    s32 seq_base;
    s32 seq_pc;
    s32 saved_seq_base;
    s32 saved_seq_pc;
    s32 next_child_voice;
    s32 prev_parent_voice;
    AudioHandleNode *handle_node;
    s32 branch_seq_base;
    s32 branch_seq_pc;
    u32 flags;
    u32 tempo_fixed;
    u16 tempo_scale;
    u8 priority;
    u8 release_rate;
    u32 volume_fixed;
    u32 base_volume_fixed;
    s32 pan_fixed;
    s32 pan_step;
    s32 mod_depth_or_bend;
    s32 mod_rate_or_scale;
    u8 pitch_mod_depth;
    u8 vol_mod_depth;
    u8 midi_channel;
    u8 midi_bank;
    u8 is_sfx_or_midi;
    u8 pad_4D;
    s16 base_note;
    s16 current_note;
    u8 init_volume;
    u8 init_pan;
    u8 init_channel;
    u8 init_bank;
    u8 init_release_rate;
    u8 pad_57;
    s32 sample_loop_info;
    u32 sample_base_and_key;
    s32 voice_handle_id;
    s16 root_instr_id;
    u16 pad_66;
    u16 wait_random_counter;
    u8 mod_delay_a;
    u8 mod_delay_b;
    u32 loop_counter;
    u32 loop_duration;
    u32 pad_74;
    s8 loop_count;
    s8 loop_step;
    u16 pad_7A;
    s32 pitch_lfo_depth;
    s32 vol_lfo_depth;
    s32 env_step;
    u32 env_target;
    u32 env_accum;
    u32 gate_time;
    u32 pad_94;
    u8 env_mode;
    u8 env_attack_scale;
    u8 env_decay_scale;
    u8 pad_9B;
    u32 wait_until_tick;
    u32 prev_tick;
    u32 current_tick;
    u32 lfo_speed;
    s32 lfo_phase;
    u8 lfo_param_a;
    u8 lfo_param_b;
    u16 pad_B2;
    s32 env_duration;
    u16 pitch_bend_center;
    u16 group_mask;
    u8 pad_BC;
    u8 is_sub_note;
    u8 sub_note_flags;
    u8 init_flags;
    s8 fine_tune;
    u8 channel_program;
    u16 tail_clear_flags;
    AudioModBank mod_banks[9];
    u16 pad_166;
    AudioSubTimer sub_timers[2];
    s16 local_vars[16];
} AudioVoice;

typedef struct AudioMemoryCallbacks {
    u32 entries[8];
} AudioMemoryCallbacks;

typedef struct AudioRomStreamReq {
    s32 ram_addr;
    s32 rom_addr;
    s32 aligned_size;
} AudioRomStreamReq;

typedef struct AudioDmaTask {
    s32 aligned_size;
    s32 ram_addr;
    s32 rom_addr;
} AudioDmaTask;

typedef struct VoiceCodecState {
    s16 ltp_history[160];
    s32 qmf_state[8];
    s32 pad_160;
    s16 deemph_state;
    s16 prev_pitch_lag;
    s16 lar_prev[2][8];
    s16 lar_buf_idx;
    s16 silence_repeat_count;
    s16 zero_repeat_count;
    u16 pad_18E;
    VoiceStreamReadFn stream_cb;
    s32 stream_ctx;
    s32 output_buf;
    s32 output_buf_size;
    u32 bitstream_buf[0x400];
    u16 frames_remaining;
    s16 stream_flags;
    u32 words_remaining;
    s32 drain_samples_left;
    TwineMesgQueue dma_mq;
    void *dma_msg_buf;
    u32 bit_offset;
    s32 read_word_offset;
    s32 dma_byte_offset;
    u32 playback_samples;
    u32 decoded_samples;
    s8 dma_busy;
    s8 state;
    s8 max_frames_per_tick;
    u8 pad_11DF;
} VoiceCodecState;

typedef struct VoiceCodecSynthCtx {
    s16 *src_samples;
    s16 *dst_samples;
    s32 sample_count;
    s32 qmf_state[8];
    s16 deemph_state;
    s16 rp[8];
    s32 blend_mode;
    s32 prev_lar;
    s32 curr_lar;
    s16 packed_rp;
} VoiceCodecSynthCtx;

static inline AudioIdRefEntry *Audio_GetSfxTable(void) {
    return (AudioIdRefEntry *)(uintptr_t)&gAudio_SfxTable;
}

static inline AudioTrackRegEntry *Audio_GetTrackTable(void) {
    return (AudioTrackRegEntry *)(uintptr_t)&gAudio_TrackTable;
}

static inline AudioIdRefEntry *Audio_GetPatchTable(void) {
    return (AudioIdRefEntry *)(uintptr_t)&gAudio_PatchTable;
}

static inline AudioSampleTableReg *Audio_GetSampleTables(void) {
    return (AudioSampleTableReg *)(uintptr_t)&gAudio_SampleTables;
}

static inline AudioMapGroupReg *Audio_GetMapGroups(void) {
    return (AudioMapGroupReg *)(uintptr_t)&gAudio_MapGroups;
}

static inline AudioInstrBucket *Audio_GetInstrBuckets(void) {
    return (AudioInstrBucket *)(uintptr_t)&gAudio_InstrBuckets;
}

static inline AudioIdRefEntry *Audio_GetInstrTable(void) {
    return (AudioIdRefEntry *)(uintptr_t)&gAudio_InstrTable;
}

static inline AudioIdRefEntry *Audio_GetInstrSearchKey(void) {
    return (AudioIdRefEntry *)((u8 *)(uintptr_t)&gAudio_InstrSearchKey - 4);
}

static inline AudioIdRefEntry *Audio_GetPatchSearchKey(void) {
    return (AudioIdRefEntry *)((u8 *)(uintptr_t)&gAudio_PatchSearchKey - 4);
}

static inline AudioIdRefEntry *Audio_GetSfxSearchKey(void) {
    return (AudioIdRefEntry *)((u8 *)(uintptr_t)&gAudio_SfxSearchKey - 4);
}

static inline AudioTrackRegEntry *Audio_GetTrackSearchKey(void) {
    return (AudioTrackRegEntry *)((u8 *)(uintptr_t)&gAudio_TrackSearchKey - 4);
}

static inline AudioHandleNode *Audio_GetHandlePool(void) {
    return (AudioHandleNode *)(uintptr_t)&gAudio_HandlePool;
}

static inline AudioHandleNode *Audio_GetActiveHandlesHead(void) {
    return (AudioHandleNode *)(uintptr_t)gAudio_ActiveHandlesHead;
}

static inline void Audio_SetActiveHandlesHead(AudioHandleNode *node) {
    gAudio_ActiveHandlesHead = (u32)(uintptr_t)node;
}

static inline AudioHandleNode *Audio_GetFreeHandlesHead(void) {
    return (AudioHandleNode *)(uintptr_t)gAudio_FreeHandlesHead;
}

static inline void Audio_SetFreeHandlesHead(AudioHandleNode *node) {
    gAudio_FreeHandlesHead = (u32)(uintptr_t)node;
}

static inline AudioVoiceSlotLink *Audio_GetBusLinks(void) {
    return (AudioVoiceSlotLink *)(uintptr_t)&gAudio_BusLinks;
}

static inline u8 *Audio_GetBusHeadVoices(void) {
    return (u8 *)(uintptr_t)&gAudio_BusHeadVoices;
}

static inline AudioBusPriorityLink *Audio_GetBusPriorityLinks(void) {
    return (AudioBusPriorityLink *)(uintptr_t)&gAudio_BusPriorityLinks;
}

static inline AudioVoiceSlotLink *Audio_GetFreeVoiceLinks(void) {
    return (AudioVoiceSlotLink *)(uintptr_t)&gAudio_FreeVoiceLinks;
}

static inline AudioVoice *Audio_GetVoices(void) {
    return (AudioVoice *)(uintptr_t)&gAudio_VoiceTable;
}

static inline AudioVoice *Audio_S32ToVoice(s32 voice_ptr) {
    return (AudioVoice *)(uintptr_t)(u32)voice_ptr;
}

static inline u8 *Audio_GetSingleChannelAliasTable(void) {
    return (u8 *)(uintptr_t)&gAudio_SingleChannelAliasTable;
}

static inline s8 *Audio_GetGroupChannelAliasTable(void) {
    return &gAudio_GroupChannelAliasTable[0];
}

static inline s16 *Audio_GetGroupVolumeTable(void) {
    return (s16 *)(uintptr_t)&gAudio_GroupVolumeTable;
}

static inline AudioSampleTemp *Audio_GetSampleTemp(void) {
    return (AudioSampleTemp *)(uintptr_t)&gAudio_SampleTemp;
}

static inline AudioSeqCmd *Audio_GetCurrentSeqCmd(void) {
    return (AudioSeqCmd *)(uintptr_t)&gAudio_CurrentSeqCmd;
}

static inline AudioSeqCmd *Audio_U32ToSeqCmd(u32 *cmd_words) {
    return (AudioSeqCmd *)cmd_words;
}

static inline const u16 *Audio_GetSemitoneRatioTable(void) {
    return (const u16 *)(uintptr_t)&gAudio_SemitoneRatioTable;
}

static inline AudioMemoryCallbacks *Audio_GetMemoryCallbacks(void) {
    return (AudioMemoryCallbacks *)(uintptr_t)&gAudio_MemoryCallbacks;
}

static inline AudioRomStreamReq *Audio_GetRomStreamQueue(void) {
    return (AudioRomStreamReq *)(uintptr_t)&gAudio_RomStreamQueue;
}

static inline TwineMesgQueue *Audio_GetRomStreamMesgQueue(void) {
    return (TwineMesgQueue *)(uintptr_t)&gAudio_RomStreamMesgQueue;
}

static inline void **Audio_GetRomStreamMesgBuf(void) {
    return (void **)(uintptr_t)&gAudio_RomStreamMesgBuf;
}

static inline AudioDmaTask *Audio_GetDmaTaskList(void) {
    return (AudioDmaTask *)(uintptr_t)gAudio_DmaTaskList;
}

static inline void Audio_SetStreamServiceCb(AudioVoidFn fn) {
    gMath_AudioFrameCallback = (s32)(uintptr_t)fn;
}

static inline void VoiceCodec_SetStreamCb(VoiceCodecState *state, s32 fn_addr) {
    state->stream_cb = (VoiceStreamReadFn)(uintptr_t)(u32)fn_addr;
}

static inline s16 *Audio_S32ToS16Ptr(s32 addr_val) {
    return (s16 *)(uintptr_t)(u32)addr_val;
}

static inline u8 *Audio_EntryPlusOffset(void *entry_ptr, s32 byte_off) {
    return ((u8 *)entry_ptr) + byte_off;
}

static inline s32 Audio_CompareIdStub(AudioCompareFn fn, u16 *a, u16 *b) {
    return fn(a, b);
}


/* Shared internal helpers/state across split subsystem modules. */
void AudioSeq_AddModSlot(AudioVoice *voice, s32 bank_idx, u32 flag_bit, AudioSeqCmd *cmd);
void AudioSeq_HandleCondInstrJump(AudioVoice *voice, u32 threshold, u32 actual, AudioSeqCmd *cmd);
void AudioVoice_WriteLocalOrGlobalVar(AudioVoice *voice, u32 idx, s16 value);

#endif /* AUDIO_VOICE_CODEC_AND_STREAM_H */
