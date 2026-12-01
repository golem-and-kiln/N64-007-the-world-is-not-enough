/* Modular unit boot/audio: Audio_GetStageMusicTrack, Audio_InitDriverAndBanks. */

#include "game_api.h"
#include "boot/entry_and_scheduler.h"

u32 Audio_GetStageMusicTrack(void) {
    void *raw_entries = &gInput_MusicTrackTable;
    AudioBankTableEntry *entries = raw_entries;

    return (u32)entries[TwineRandom_Range(0xDU)].track_id;
}

s32 Audio_InitDriverAndBanks(void) {
    s32 ctl_size;
    s32 tbl_size;
    s32 sfx_size;
    void *ctl_buf;
    void *tbl_buf;
    void *sfx_buf;
    void *raw_entries = &gInput_MusicTrackTable;
    AudioBankTableEntry *entries = raw_entries;
    s32 idx;
    s32 free_bytes;

    if (AudioEngine_Init(0x5622, 0x14, 0xA, 0xA, 0xFA,
                         (gVideo_ClearFramebuffers_Flag != 0) ? 0x140000 : 0) != 0) {
        return 0;
    }

    ctl_size = (s32)(ROM_AUDIO_CTL_END - ROM_AUDIO_CTL_START);
    ctl_buf = Heap_Alloc(ctl_size, 0);
    gAudio_InitDriverAndBanks_State_1 = (s32)(uintptr_t)(ctl_buf);
    Boot_DmaReadSync(ctl_buf, (s32)ROM_AUDIO_CTL_START, (u32)ctl_size);

    tbl_size = (s32)(ROM_AUDIO_TBL_END - ROM_AUDIO_TBL_START);
    tbl_buf = Heap_Alloc(tbl_size, 0);
    gAudio_InitDriverAndBanks_State_2 = (s32)(uintptr_t)(tbl_buf);
    Boot_DmaReadSync(tbl_buf, (s32)ROM_AUDIO_TBL_START, (u32)tbl_size);

    sfx_size = (s32)(ROM_AUDIO_SFX_END - ROM_AUDIO_SFX_START);
    sfx_buf = Heap_Alloc(sfx_size, 0);
    gAudio_InitDriverAndBanks_State_3 = (s32)(uintptr_t)(sfx_buf);
    Boot_DmaReadSync(sfx_buf, (s32)ROM_AUDIO_SFX_START, (u32)sfx_size);

    AudioBank_MountSoundBank(ctl_buf, 0, (s32)ROM_AUDIO_WAVE_BASE, sfx_buf, tbl_buf);

    idx = 0;
    while (entries[idx].sentinel != 0U) {
        AudioBank_MountSoundBank(ctl_buf, (s32)entries[idx].bank_id, (s32)ROM_AUDIO_WAVE_BASE,
                                 sfx_buf, tbl_buf);
        idx++;
    }

    AudioApi_SetSfxBusState(0xE7, 0);
    AudioApi_SetSfxBusState(0xE8, 0);
    AudioApi_SetSfxBusState(0xE9, 0);
    AudioApi_SetSfxBusState(0xEA, 0);
    AudioApi_SetSfxBusState(0xEB, 0);
    AudioApi_SetSfxBusState(0xEC, 0);
    AudioApi_SetSfxBusState(0xED, 0);
    AudioApi_SetSfxBusState(0xEE, 0);
    AudioApi_StartBusVolumeFade(0x7F, 0, 0);
    AudioApi_SetSfxBusState(0x1B8, 1);

    SeqPlayer_InitDriver(1);
    SeqPlayer_LoadBank((s32)ROM_AUDIO_SEQ_BANK, 0);
    AudioApi_TickMixerFrame();

    gMusic_ReleaseSequence_State_2 = -1;
    gMusic_PlaySequence_State = (s32)(uintptr_t)(&gAudio_InitDriverAndBanks_Block);
    Sfx_ResetActiveVoiceTable();
    gMusic_ReleaseSequence_State_1 = -1;

    free_bytes = Heap_GetLargestFreeBlock();
    Audio_SetMusicVolume(0xA);
    Audio_SetSfxVolume(0xA);
    return free_bytes;
}
