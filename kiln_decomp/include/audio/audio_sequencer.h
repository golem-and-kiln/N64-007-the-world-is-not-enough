#ifndef AUDIO_AUDIO_SEQUENCER_H
#define AUDIO_AUDIO_SEQUENCER_H

#include "common.h"
#include "types/twine_structs.h"
#include "types/twine_sdk.h"
#include "types/twine_globals.h"
#include "game_api.h"

/* Audio driver & sequencer limits and fixed-point constants. */
#define AUDIO_MAX_CHANNELS               32
#define AUDIO_MAX_VOICES                 32
#define AUDIO_MAX_BUSES                  32
#define AUDIO_MAX_SEQ_PLAYERS            8
#define AUDIO_MAX_TRACKS                 64
#define AUDIO_MAX_MIDI_CHANNELS          16
#define AUDIO_MAX_CUE_NODES              256
#define AUDIO_MAX_LOADED_BANKS           128
#define AUDIO_MAX_3D_GROUPS              32
#define AUDIO_MAX_3D_RANKED              32
#define AUDIO_MAX_3D_PENDING             32
#define AUDIO_SFX_MASTER_BUS             21
#define AUDIO_MUSIC_MASTER_BUS           22
#define AUDIO_SEQ_BUS_BASE               23
#define AUDIO_BUS_INVALID                31
#define AUDIO_GROUP_DEFAULT              0xFFU
#define AUDIO_ENV_SUSTAIN_SCALE          0.000244140625
#define AUDIO_U32_TO_F64_OFFSET          4294967296.0
#define AUDIO_S32_OVERFLOW_F32           2147483648.0f
#define AUDIO_PAN_SCALE_FACTOR           23195.76f
#define AUDIO_PAN_FULL_SCALE             32767.0f
#define AUDIO_Q16_INV_SCALE              0.000015258789f
#define AUDIO_Q22_INV_SCALE              0.00000023841858f
#define AUDIO_VOL_BYTE_INV_SCALE         0.007874016f
#define AUDIO_FRAME_DT_SEC               0.016666668f
#define AUDIO_SAMPLE_QUANTUM_INV         0.0052083335f
#define AUDIO_SEMITONE_RATIO             1.0594631f
#define AUDIO_RAND_LCG_MULT              0xA8351D63U

/* Typed function pointer aliases for audio heap, driver callbacks, streaming, and binary search. */
typedef void (*AudioVoidFn)(void);
typedef void (*AudioThreadEntryFn)(void *arg);
typedef void *(*AudioHeapAllocFn)(s32 size, s32 align, s32 tag);
typedef void (*AudioHeapFreeFn)(void *ptr);
typedef void (*AudioFrameCbCtrlFn)(AudioVoidFn callback);
typedef s32 (*AudioAddrTranslateFn)(s32 phys_addr);
typedef u8 (*AudioStreamFillFn)(s32 buf_a, s32 len_a, s32 buf_b, s32 len_b, s32 user_data);
typedef s32 (*AudioBSearchCmpFn)(void *key, void *elem);

/* Named enums for all audio driver, bus fade, sequence cue, and MIDI controller switches. */
typedef enum AudioBusStateCode {
    AUDIO_BUS_STATE_PLAYING_A = 0,
    AUDIO_BUS_STATE_PLAYING_B = 1,
    AUDIO_BUS_STATE_PAUSED_A = 2,
    AUDIO_BUS_STATE_PAUSED_B = 3,
    AUDIO_BUS_STATE_INACTIVE = 4
} AudioBusStateCode;

typedef enum AudioBusFadeTarget {
    AUDIO_BUS_TARGET_STATE_2 = 0xFA,
    AUDIO_BUS_TARGET_STATE_3 = 0xFB,
    AUDIO_BUS_TARGET_STATES_2_3 = 0xFC,
    AUDIO_BUS_TARGET_STATE_0 = 0xFD,
    AUDIO_BUS_TARGET_STATE_1 = 0xFE,
    AUDIO_BUS_TARGET_STATES_0_1 = 0xFF
} AudioBusFadeTarget;

typedef enum AudioBusFadeAction {
    AUDIO_FADE_ACTION_NONE = 0,
    AUDIO_FADE_ACTION_RELEASE_STOP = 1,
    AUDIO_FADE_ACTION_STOP = 2,
    AUDIO_FADE_ACTION_ZERO_TEMPO = 3
} AudioBusFadeAction;

typedef enum AudioSeqPendingAction {
    AUDIO_SEQ_PENDING_SET_PARAM = 0,
    AUDIO_SEQ_PENDING_CLEAR_HANDLE = 1,
    AUDIO_SEQ_PENDING_STOP_AND_PARAM = 2,
    AUDIO_SEQ_PENDING_FLAG80_AND_PARAM = 3
} AudioSeqPendingAction;

typedef enum AudioModOp {
    AUDIO_MOD_OP_SET = 0,
    AUDIO_MOD_OP_ADD = 1,
    AUDIO_MOD_OP_MUL = 2
} AudioModOp;

typedef enum AudioMidiControllerId {
    AUDIO_MIDI_CC_MOD_WHEEL = 0x01,
    AUDIO_MIDI_CC_VOLUME = 0x07,
    AUDIO_MIDI_CC_PAN = 0x0A,
    AUDIO_MIDI_CC_MOD_WHEEL_FINE = 0x21,
    AUDIO_MIDI_CC_SUSTAIN = 0x40,
    AUDIO_MIDI_CC_PORTAMENTO = 0x41,
    AUDIO_MIDI_CC_REVERB = 0x5B,
    AUDIO_MIDI_CC_CHORUS = 0x5D,
    AUDIO_MIDI_CC_PITCH_BEND = 0x80,
    AUDIO_MIDI_CC_PITCH_BEND_FINE = 0x81,
    AUDIO_MIDI_CC_PITCH_BEND_SENS = 0x82,
    AUDIO_MIDI_CC_SURROUND_PAN = 0x83,
    AUDIO_MIDI_CC_PITCH_SCALE = 0x84,
    AUDIO_MIDI_CC_PITCH_SCALE_FINE = 0x85,
    AUDIO_MIDI_CC_LFO_0 = 0xA0,
    AUDIO_MIDI_CC_LFO_1 = 0xA1
} AudioMidiControllerId;

/* Low-level sample descriptor passed to AudioChannel_InitVoice. */
typedef struct AudioSampleDesc {
    u32 flags;
    s32 sample_addr;
    s32 base_rate_or_offset;
    s32 sample_len;
    s32 loop_start;
    s32 loop_len;
    u8 format;
    u8 pad_19[3];
} AudioSampleDesc;

/* Low-level ADSR loop/envelope descriptor passed to AudioChannel_SetLoopRange. */
typedef struct AudioEnvelopeDesc {
    u16 attack_time;
    u16 decay_time;
    u16 sustain_level;
    u16 release_time;
} AudioEnvelopeDesc;

/* Hardware/mixer channel state (0x68 bytes per channel, base gAudio_ChannelTable). */
typedef struct AudioChannelState {
    u8 active;
    u8 loop_enabled;
    u16 flags;
    s16 pitch_ratio;
    u16 pad_06;
    f64 sample_pos;
    s32 base_rate;
    s32 sample_offset;
    s16 env_cur_18;
    s16 env_cur_1A;
    s16 env_cur_1C;
    s16 env_cur_1E;
    u16 attack_time;
    u16 decay_time;
    f32 sustain_level;
    u16 release_time;
    u16 pad_2A;
    s32 sample_addr;
    s32 sample_len;
    s32 loop_start;
    s32 loop_len;
    u32 loop_tail;
    s16 gain_right;
    s16 gain_left;
    s16 aux_left;
    s16 aux_right;
    u16 env_timer;
    u16 pad_4A;
    f32 env_level;
    f32 env_rate;
    f32 env_target;
    f32 env_start;
    u8 env_stage;
    u8 sample_format;
    u8 pad_5E[3];
    u8 stopped_flag;
    u8 pad_62[6];
} AudioChannelState;

/* Modulation matrix entry (4 bytes). */
typedef struct AudioModEntry {
    u8 cc_id;
    u8 op;
    s16 scale;
} AudioModEntry;

/* Per-parameter modulation slot (0x12 bytes, 9 per voice). */
typedef struct AudioModSlot {
    AudioModEntry entries[4];
    u8 count;
    u8 pad_11;
} AudioModSlot;

/* Per-voice LFO state (0x0C bytes, 2 per voice). */
typedef struct AudioLfoState {
    u32 phase;
    u32 period;
    s16 value;
    u16 pad_0A;
} AudioLfoState;

/* High-level synthesizer voice state (0x1A0 bytes per voice, base gAudio_VoiceTable). */
typedef struct AudioVoiceState {
    s32 active_or_cmd;
    u8 pad_04[0xC];
    s32 next_voice;
    s32 prev_voice;
    u8 pad_18[0xC];
    u32 flags;
    s32 pan_ramp_timer;
    u16 pan_ramp_rate;
    u8 pan_ramp_mode;
    u8 track_vol_idx;
    s32 vol_cur;
    u8 pad_34[4];
    s32 pan_cur;
    s32 pan_step;
    s32 detune_slide[2];
    u8 slide_period[2];
    u8 midi_channel;
    u8 midi_group;
    u8 is_seq_voice;
    u8 pad_4D;
    s16 trigger_note;
    u16 base_note;
    u8 pad_52[3];
    u8 alias_group;
    u8 pad_56[6];
    u32 sample_rate_packed;
    s32 voice_index;
    u8 pad_64[4];
    s16 env_cur;
    u8 bend_range_down;
    u8 bend_range_up;
    u32 vib_lfo_phase;
    u32 vib_lfo_period;
    s32 vib_lfo_val;
    u8 vib_depth;
    u8 vib_cents;
    u8 pad_7A[2];
    s32 slide_step[2];
    s32 vol_target;
    s32 vol_step;
    s32 portamento_timer;
    s32 portamento_duration;
    u32 portamento_pitch;
    u8 portamento_mode;
    u8 reverb_mix;
    u8 reverb_base;
    u8 pad_9B[0xD];
    s32 pan_timer;
    s32 pan_target;
    u8 slide_counter[2];
    u8 pad_B2[2];
    s32 vol_ramp_timer;
    u16 pitch_bend_val;
    u8 pad_BA[2];
    u8 vol_ramp_mode;
    u8 paused;
    u8 bus_idx;
    u8 pad_BF;
    s8 transpose_cents;
    u8 current_note;
    u16 note_time_remaining;
    AudioModSlot mod_slots[9];
    u8 pad_166[2];
    AudioLfoState lfo[2];
    u8 pad_180[0x20];
} AudioVoiceState;

/* Mixing bus volume & pan ramp state (0x28 bytes per bus, base gAudio_BusTable). */
typedef struct AudioBusState {
    s32 cur_vol;
    s32 target_vol;
    s32 vol_step;
    s32 vol_timer;
    s32 stop_seq_id;
    s8 state;
    u8 vol_fade_action;
    u16 pad_16;
    s32 cur_pan;
    s32 target_pan;
    s32 pan_step;
    s32 pan_timer;
} AudioBusState;

/* Ring-buffered PCM stream channel (0x18 bytes per channel, base gAudio_StreamTable). */
typedef struct AudioStreamChannel {
    s32 active;
    AudioStreamFillFn fill_cb;
    u16 *buffer;
    s32 buffer_samples;
    u32 last_sample_offset;
    s32 user_data;
} AudioStreamChannel;

/* Active sequence note node (0x18 bytes, pool at gAudio_CuePoolBase). */
typedef struct AudioCueNode {
    struct AudioCueNode *next;
    struct AudioCueNode *prev;
    s32 voice_handle;
    u32 end_tick;
    s32 frac_ticks;
    s32 cur_tick;
} AudioCueNode;

/* Sequence tempo event (8 bytes). */
typedef struct AudioTempoEvent {
    u32 tick;
    s32 tempo_bpm;
} AudioTempoEvent;

/* Sequence cue timeline event (0x0C bytes). */
typedef struct AudioCueEvent {
    u32 tick;
    u8 program_idx;
    u8 volume;
    u8 pad_06[2];
    u16 layer_id;
    s8 transpose;
    s8 vel_offset;
} AudioCueEvent;

/* Sequence layer note/controller stream command (4 or 6 bytes). */
typedef struct AudioLayerNoteCmd {
    u16 delta_tick;
    u8 note_or_cmd;
    u8 vel_or_val;
    u16 duration;
} AudioLayerNoteCmd;

/* Sequence layer header (12 bytes followed by AudioLayerNoteCmd stream). */
typedef struct AudioLayerHeader {
    u32 pad_00;
    s32 pitch_bend_off;
    s32 mod_wheel_off;
} AudioLayerHeader;

/* Track cue cursor inside AudioSeqPlayer (0x10 bytes). */
typedef struct AudioSeqTrackCueState {
    u8 *cue_start;
    AudioCueEvent *cue_cur;
    u32 frac_ticks;
    s32 cur_tick;
} AudioSeqTrackCueState;

/* Layer playback state inside AudioSeqPlayer (0x28 bytes). */
typedef struct AudioSeqLayerState {
    s32 frac_ticks;
    s32 cur_tick;
    u32 last_note_tick;
    AudioLayerNoteCmd *note_ptr;
    u8 *pitch_bend_ptr;
    u8 *mod_wheel_ptr;
    u16 pitch_bend_val;
    u16 mod_wheel_val;
    u32 pitch_bend_tick;
    u32 mod_wheel_tick;
    u8 channel;
    s8 vel_offset;
    s8 transpose;
    u8 track_idx;
} AudioSeqLayerState;

/* Track-to-bus remapping pair (2 bytes). */
typedef struct AudioTrackBusRemap {
    u8 track_idx;
    u8 bus_idx;
} AudioTrackBusRemap;

/* Sequence player start/transition options (0x20 bytes). */
typedef struct AudioSeqStartConfig {
    u32 flags;
    s32 track_mask_lo;
    s32 track_mask_hi;
    u16 tempo_scale;
    u16 fade_duration_ms;
    u8 fade_target_vol;
    u8 pad_11;
    u16 bus_remap_count;
    AudioTrackBusRemap *bus_remaps;
    s32 extra_fade_bus_count;
    u8 *extra_fade_buses;
} AudioSeqStartConfig;

/* Deferred sequence transition request inside AudioSeqPlayer (0x28 bytes). */
typedef struct AudioPendingSeqRequest {
    s32 seq_id;
    u16 fade_out_ms;
    u16 pad_06;
    s32 next_seq_id;
    u16 fade_in_ms;
    u16 pad_0E;
    s32 next_flags;
    u16 next_bank_id;
    u16 next_song_id;
    u8 next_param;
    u8 pad_19[3];
    s32 next_tempo_scale;
    s32 next_tempo_ramp;
    u16 next_master_vol;
    u8 flags;
    u8 pad_27;
} AudioPendingSeqRequest;

/* Instrument / drum entry in sequence bank tables (8 bytes). */
typedef struct AudioInstrumentEntry {
    u16 sfx_or_sample_id;
    u8 default_vel;
    u8 note_flags;
    u8 program_slot;
    u8 bank_slot;
    u16 pad_06;
} AudioInstrumentEntry;

/* Sequence file header (passed as bank_ptr to AudioSeq_StartPlayer). */
typedef struct AudioSeqDataHeader {
    s32 track_offsets_off;
    s32 layer_table_off;
    s32 channel_map_off;
    s32 tempo_table_off;
    s32 initial_tempo;
    s32 loop_start_tick;
} AudioSeqDataHeader;

/* Sequence player instance (0xFF8 bytes, 8 entries at gAudio_SeqPlayers). */
typedef struct AudioSeqPlayer {
    s32 seq_id;
    AudioInstrumentEntry *instrument_bank;
    u8 instr_remap[128];
    AudioInstrumentEntry *drum_bank;
    u8 drum_remap[128];
    AudioSeqDataHeader *seq_data;
    s32 track_mask_lo;
    s32 track_mask_hi;
    s32 tick_frac;
    s32 tick_step;
    s32 half_tick_step;
    s32 tempo_bpm;
    AudioSeqTrackCueState tracks[64];
    u8 track_bus_map[64];
    AudioSeqLayerState layers[64];
    AudioTempoEvent *tempo_start;
    AudioTempoEvent *tempo_cur;
    s32 tempo_frac;
    s32 tempo_tick;
    AudioCueNode *active_notes_head;
    AudioCueNode *releasing_notes_head;
    s32 channel_program_packed[16];
    u8 playing;
    u8 free_flag;
    u16 tempo_scale;
    u8 bus_idx;
    u8 no_loop;
    u16 loop_count;
    AudioPendingSeqRequest pending_req;
    s32 *pending_handle_out;
    s32 pending_active;
} AudioSeqPlayer;

/* Track bank entry (0x0C bytes, returned by AudioBank_LookupTrackEntry). */
typedef struct AudioTrackEntry {
    u16 instr_id;
    u8 key_min;
    u8 key_max;
    s8 transpose;
    u8 vel_scale;
    s8 fine_tune;
    u8 pad_07;
    u8 pan;
    u8 pad_09[3];
} AudioTrackEntry;

/* SFX bank entry (8 bytes, returned by AudioBank_LookupSfxEntry). */
typedef struct AudioSfxEntry {
    u16 instr_id;
    s8 transpose;
    u8 pan;
    s16 fine_tune;
    u16 pad_06;
} AudioSfxEntry;

/* Mapped SFX entry (returned by AudioBank_LookupMapEntry). */
typedef struct AudioMapEntry {
    u16 pad_00;
    u16 sfx_id;
    u8 param_04;
    u8 param_05;
    u8 channel;
    u8 group_id;
    u8 note;
    u8 group_flag;
} AudioMapEntry;

/* Sound bank directory header (passed as bank_header / bank_info). */
typedef struct AudioBankHeader {
    s32 instr_offset;
    s32 patch_offset;
    s32 sfx_offset;
    s32 track_offset;
} AudioBankHeader;

/* Sound bank linked chunk node. */
typedef struct AudioBankChunk {
    s32 next_offset;
    u16 id;
    u16 pad_06;
    u16 header_pad_08;
    s16 sub_count;
    u8 payload[4];
} AudioBankChunk;

/* Mounted sound bank descriptor (stored in gAudio_LoadedBankStack stack). */
typedef struct AudioSoundBankListEntry {
    s32 next_offset;
    u16 bank_id;
    u16 bank_type;
    s32 instr_id_list_offset;
    s32 sample_id_list_offset;
    s32 patch_id_list_offset;
    s32 sfx_id_list_offset;
    s32 track_id_list_offset;
    s32 map_or_instr_bank_offset;
    s32 drum_bank_offset;
    s32 song_cue_table_offset;
} AudioSoundBankListEntry;

/* ID list section inside AudioSoundBankListEntry. */
typedef struct AudioBankIdList {
    u32 pad_00[2];
    u16 ids[2];
} AudioBankIdList;

/* Per-channel defaults in a song cue entry (8 bytes). */
typedef struct AudioSongCueChannel {
    u8 program_idx;
    u8 volume;
    u8 pan;
    u8 reverb;
    u8 chorus;
    u8 pad_05[3];
} AudioSongCueChannel;

/* Song entry in bank cue table (0x84 bytes). */
typedef struct AudioSongCueEntry {
    u16 song_id;
    u16 pad_02;
    AudioSongCueChannel channels[16];
} AudioSongCueEntry;

/* 3D audio emitter state (0x44 bytes). */
typedef struct Audio3DEmitter {
    struct Audio3DEmitter *next;
    struct Audio3DEmitter *prev;
    u32 flags;
    Vec3f pos;
    Vec3f vel;
    f32 max_dist;
    f32 max_vol;
    f32 min_vol;
    f32 rolloff;
    s32 voice_handle;
    s32 group_priority_id;
    u16 sfx_id;
    u16 wait_frames;
    f32 fade_in_gain;
} Audio3DEmitter;

/* 3x4 rigid transform matrix (3x3 rotation rows + translation vector, 0x30 bytes). */
typedef struct AudioMatrix3x4 {
    f32 rot[3][3];
    Vec3f trans;
} AudioMatrix3x4;

/* 3D audio listener state (0x88 bytes). */
typedef struct Audio3DListener {
    struct Audio3DListener *next;
    struct Audio3DListener *prev;
    u32 flags;
    Vec3f pos;
    Vec3f vel;
    Vec3f up;
    Vec3f right;
    Vec3f neg_forward;
    AudioMatrix3x4 inv_mtx;
    f32 front_scale;
    f32 back_scale;
    f32 doppler_speed;
    f32 master_gain;
} Audio3DListener;

/* 3D emitter priority group bucket (0x0C bytes). */
typedef struct Audio3DGroup {
    s32 group_id;
    struct Audio3DRankedEmitter *ranked_head;
    struct Audio3DPendingStop *pending_stop_head;
} Audio3DGroup;

/* 3D ranked pending emitter node (0x1C bytes). */
typedef struct Audio3DRankedEmitter {
    struct Audio3DRankedEmitter *next;
    f32 vol;
    f32 pan;
    f32 reverb;
    f32 doppler;
    f32 pitch;
    Audio3DEmitter *emitter;
} Audio3DRankedEmitter;

/* 3D pending voice stop node (0x0C bytes). */
typedef struct Audio3DPendingStop {
    struct Audio3DPendingStop *next;
    f32 attenuation;
    Audio3DEmitter *emitter;
} Audio3DPendingStop;

/* Per-MIDI channel controller bank (0x86 bytes). */
typedef struct AudioMidiChannelCC {
    u8 data[0x86];
} AudioMidiChannelCC;

/* Driver public info block at gAudio_DriverState. */
typedef struct AudioDriverState {
    s32 sample_rate;
    s8 driver_flag_04;
    s8 driver_flag_05;
    u8 pad_06[0x100];
    char version_str[32];
} AudioDriverState;

/* Cache quad of 4 halfwords used by AudioCache_WriteAndInvalidateQuad. */
typedef struct AudioCacheQuad {
    u16 words[4];
} AudioCacheQuad;

f32 sqrtf(f32 x);

/* Typed inline accessors for global arrays, callbacks, and pointer conversions. */
static inline u8 AudioDriver_IsInitializedFlag(void) {
    return gAudioDriver_IsInitializedFlag[0];
}

static inline void AudioDriver_SetInitializedFlag(u8 val) {
    gAudioDriver_IsInitializedFlag[0] = val;
}

static inline AudioChannelState *Audio_GetChannelTable(void) {
    return (AudioChannelState *)(uintptr_t)gAudio_ChannelTable;
}

static inline AudioVoiceState *Audio_GetVoiceTable(void) {
    return (AudioVoiceState *)(uintptr_t)&gAudio_VoiceTable;
}

static inline AudioBusState *Audio_GetBusTable(void) {
    return (AudioBusState *)(uintptr_t)&gAudio_BusTable;
}

static inline AudioStreamChannel *Audio_GetStreamTable(void) {
    return (AudioStreamChannel *)(uintptr_t)&gAudio_StreamTable;
}

static inline AudioSeqPlayer *Audio_GetSeqPlayers(void) {
    return (AudioSeqPlayer *)(uintptr_t)&gAudio_SeqPlayers;
}

static inline AudioSeqPlayer *Audio_GetActiveSeqPlayer(void) {
    return (AudioSeqPlayer *)(uintptr_t)gAudio_ActiveSeqPlayer;
}

static inline void Audio_SetActiveSeqPlayer(AudioSeqPlayer *player) {
    gAudio_ActiveSeqPlayer = (u32)(uintptr_t)player;
}

static inline AudioCueNode *Audio_GetCueFreeList(void) {
    return (AudioCueNode *)(uintptr_t)gAudio_CueFreeList;
}

static inline void Audio_SetCueFreeList(AudioCueNode *head) {
    gAudio_CueFreeList = (u32)(uintptr_t)head;
}

static inline AudioCueNode *Audio_GetCuePoolBase(void) {
    return (AudioCueNode *)(uintptr_t)&gAudio_CuePoolBase;
}

static inline s32 *Audio_GetGroupTempoTable(void) {
    return (s32 *)(uintptr_t)&gAudio_GroupTempoTable;
}

static inline u8 *Audio_GetTrackVolumeTable(void) {
    return (u8 *)(uintptr_t)&gAudio_TrackVolumeTable;
}

static inline AudioSoundBankListEntry **Audio_GetLoadedBankStack(void) {
    return (AudioSoundBankListEntry **)(uintptr_t)&gAudio_LoadedBankStack;
}

static inline Audio3DEmitter *Audio_Get3DEmitterHead(void) {
    return (Audio3DEmitter *)(uintptr_t)gAudio_3DEmitterHead;
}

static inline void Audio_Set3DEmitterHead(Audio3DEmitter *head) {
    gAudio_3DEmitterHead = (u32)(uintptr_t)head;
}

static inline Audio3DEmitter *Audio_Get3DScratchEmitter(void) {
    return (Audio3DEmitter *)(uintptr_t)&gAudio_3DScratchEmitter;
}

static inline Audio3DListener *Audio_Get3DListenerHead(void) {
    return (Audio3DListener *)(uintptr_t)gAudio_3DListenerHead;
}

static inline void Audio_Set3DListenerHead(Audio3DListener *head) {
    gAudio_3DListenerHead = (s32)(intptr_t)head;
}

static inline Audio3DGroup *Audio_Get3DGroupTable(void) {
    return (Audio3DGroup *)(uintptr_t)&gAudio_3DGroupTable;
}

static inline Audio3DRankedEmitter *Audio_Get3DRankedPool(void) {
    return (Audio3DRankedEmitter *)(uintptr_t)&gAudio_3DRankedPool;
}

static inline Audio3DPendingStop *Audio_Get3DPendingPool(void) {
    return (Audio3DPendingStop *)(uintptr_t)&gAudio_3DPendingPool;
}

static inline AudioMidiChannelCC *Audio_GetGroupMidiCC(u8 group_id) {
    AudioMidiChannelCC *base = (AudioMidiChannelCC *)(uintptr_t)&gAudio_GroupMidiCC;
    return base + ((u32)group_id * AUDIO_MAX_MIDI_CHANNELS);
}

static inline AudioMidiChannelCC *Audio_GetDefaultMidiCC(void) {
    return (AudioMidiChannelCC *)(uintptr_t)&gAudio_DefaultMidiCC;
}

static inline s8 *Audio_GetChannelProgramTable(u8 group_id) {
    if (group_id != AUDIO_GROUP_DEFAULT) {
        return ((s8 *)(uintptr_t)&gAudio_ChannelProgramTable) + ((u32)group_id * AUDIO_MAX_MIDI_CHANNELS);
    }
    return (s8 *)(uintptr_t)&gAudio_DataWordSlot_29;
}

static inline s8 *Audio_GetChannelBankTable(u8 group_id) {
    if (group_id != AUDIO_GROUP_DEFAULT) {
        return ((s8 *)(uintptr_t)&gAudio_ChannelBankTable) + ((u32)group_id * AUDIO_MAX_MIDI_CHANNELS);
    }
    return (s8 *)(uintptr_t)&gAudio_DataWordSlot_40;
}

static inline AudioDriverState *Audio_GetDriverState(void) {
    return (AudioDriverState *)(uintptr_t)&gAudio_DriverState;
}

static inline f32 *Audio_GetVolumeTable(void) {
    return (f32 *)(uintptr_t)&gAudio_VolumeTable;
}

static inline f32 *Audio_GetPanTable(void) {
    return (f32 *)(uintptr_t)&gAudio_PanTable;
}

static inline f32 *Audio_GetPitchUpTable(void) {
    return (f32 *)(uintptr_t)&gAudio_PitchUpTable;
}

static inline f32 *Audio_GetPitchDownTable(void) {
    return (f32 *)(uintptr_t)&gAudio_PitchDownTable;
}

static inline s16 *Audio_GetSin12BitTable(void) {
    return (s16 *)(uintptr_t)&gAudio_Sin12BitTable;
}

static inline void *Audio_HeapAlloc(s32 size, s32 align, s32 tag) {
    AudioHeapAllocFn fn = (AudioHeapAllocFn)(uintptr_t)gMath_AudioAllocFn;
    return fn(size, align, tag);
}

static inline void Audio_HeapFree(void *ptr) {
    AudioHeapFreeFn fn = (AudioHeapFreeFn)(uintptr_t)gMath_AudioFreeFn;
    fn(ptr);
}

static inline void Audio_RegisterFrameCallback(AudioVoidFn cb) {
    AudioFrameCbCtrlFn fn = (AudioFrameCbCtrlFn)(uintptr_t)gAudio_RegisterFrameCallback;
    fn(cb);
}

static inline void Audio_UnregisterFrameCallback(AudioVoidFn cb) {
    AudioFrameCbCtrlFn fn = (AudioFrameCbCtrlFn)(uintptr_t)gAudio_UnregisterFrameCallback;
    fn(cb);
}

static inline void Audio_StopMixerHardware(void) {
    AudioVoidFn fn = (AudioVoidFn)(uintptr_t)gMath_SpTaskWaitFn;
    fn();
}

static inline s32 Audio_TranslatePhysicalAddr(s32 phys_addr) {
    AudioAddrTranslateFn fn = (AudioAddrTranslateFn)(uintptr_t)gMath_AudioRomHandleFn;
    return fn(phys_addr);
}

static inline void Audio_StartMixerThread(void *stack_top) {
    osCreateThread(&gAudio_StartMixerThread, 0, (AudioThreadEntryFn)AudioMixer_Init, NULL, stack_top, 0x7A);
    osStartThread(&gAudio_StartMixerThread);
}

static inline u8 *Audio_ByteOffset(void *base, s32 offset) {
    return ((u8 *)base) + offset;
}

static inline u16 *Audio_U16Offset(void *base, s32 byte_offset) {
    return (u16 *)(((u8 *)base) + byte_offset);
}

static inline s32 *Audio_S32Offset(void *base, s32 byte_offset) {
    return (s32 *)(((u8 *)base) + byte_offset);
}

static inline AudioBankChunk *Audio_BankChunkAt(void *base, s32 byte_offset) {
    return (AudioBankChunk *)(((u8 *)base) + byte_offset);
}

static inline AudioBankChunk *Audio_BankChunkNext(AudioBankChunk *chunk) {
    return (AudioBankChunk *)(((u8 *)chunk) + chunk->next_offset);
}

static inline AudioBankIdList *Audio_BankIdListAt(AudioSoundBankListEntry *bank, s32 byte_offset) {
    return (AudioBankIdList *)(((u8 *)bank) + byte_offset);
}

static inline AudioSongCueEntry *Audio_SongCueNext(AudioSongCueEntry *entry) {
    return (AudioSongCueEntry *)(((u8 *)entry) + 0x84);
}

static inline s32 AudioBank_PurgeSampleTableById(u16 table_id) {
    return AudioBank_PurgeSampleTable((void *)(uintptr_t)table_id);
}

static inline s32 AudioBank_RegisterSampleTableAddr(void *table_ptr, s32 virt_addr) {
    return AudioBank_RegisterSampleTable((u16 *)table_ptr, virt_addr);
}

static inline s32 AudioBank_StartMusicWithConfig(u16 bank_id, u16 song_id, s32 flags, AudioSeqStartConfig *cfg, u8 unlocked) {
    return AudioBank_StartMusicWithCallback(bank_id, song_id, flags, (s32 *)(uintptr_t)cfg, unlocked);
}

static inline s32 AudioBank_StartMusicTrackWithConfig(u16 bank_id, u16 song_id, s32 flags, AudioSeqStartConfig *cfg) {
    return AudioBank_StartMusicTrack(bank_id, song_id, flags, (s32 *)(uintptr_t)cfg);
}

static inline AudioSfxEntry *AudioBank_GetSfxEntries(s16 sfx_id) {
    return (AudioSfxEntry *)(uintptr_t)AudioBank_LookupSfxEntry(sfx_id);
}

static inline AudioTrackEntry *AudioBank_GetTrackEntries(s16 track_id, u16 *out_count) {
    return (AudioTrackEntry *)(uintptr_t)AudioBank_LookupTrackEntry(track_id, out_count);
}

static inline s32 AudioUtil_CallComparator(void *cmp_fn, void *key, void *elem) {
    AudioBSearchCmpFn fn = (AudioBSearchCmpFn)cmp_fn;
    return fn(key, elem);
}

static inline AudioStreamFillFn Audio_ToStreamFillFn(s32 fn_addr) {
    return (AudioStreamFillFn)(uintptr_t)(u32)fn_addr;
}


/* Shared internal helpers/state across split subsystem modules. */
void AudioSeq_UnlinkCueNodeToFree(AudioCueNode **list_head, AudioCueNode *node);

#endif /* AUDIO_AUDIO_SEQUENCER_H */
