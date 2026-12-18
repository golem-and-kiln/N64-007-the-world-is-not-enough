/* Modular unit input/audio_music_fx: Audio_SetMusicVolume, Audio_SetMasterAudioVolume, Audio_SetSfxVolume and helpers. */

#include "game_api.h"
#include "input/controller_and_save.h"

void Audio_SetMusicVolume(s32 volume) {
    s32 scaled_vol = ((volume * 0x7F) / 10) & 0xFF;
    AudioApi_StartBusVolumeFade(scaled_vol, 0, 1);
}

void Audio_SetMasterAudioVolume(s32 volume) {
    s32 scaled_vol = ((volume * 0x7F) / 10) & 0xFF;
    AudioApi_StartBusVolumeFade(scaled_vol, 0, 0xFD);
    AudioApi_StartBusVolumeFade(scaled_vol, 0, 1);
}

void Audio_SetSfxVolume(s32 volume) {
    s32 scaled_vol = ((volume * 0x7F) / 10) & 0xFF;
    AudioApi_StartBusVolumeFade(scaled_vol, 0, 0);
}

void Audio_StopAll(void) {
    Music_StopCurrentTrack();
    Music_StopAmbientStream();
    Sfx_StopAllActiveVoices();
    AudioApi_StopAllAudio();
}

void Audio_DuckMenuVolume(void) {
    AudioApi_StartBusVolumeFade(8, 0x3E8, 0xFD);
}

void Audio_StartMenuAlertLoop(void) {
    Audio_DuckMenuVolume();
    AudioApi_StartBusVolumeFade(8, 0x3E8, 0xFE);
    gAudio_StartMenuAlertLoop_State = Sfx_Play2D(0x1B8, 0x64, 0xFF);
}

void Audio_RestoreVolumesAndStopAlert(void) {
    s32 sfx_vol = (((s32)gSaveData_BackupConfigBlock_Buffer_2[0] * 0x7F) / 10) & 0xFF;
    s32 music_vol = (((s32)gSaveData_BackupConfigBlock_Buffer_1[0] * 0x7F) / 10) & 0xFF;

    AudioApi_StartBusVolumeFade(sfx_vol, 0x3E8, 0xFD);
    AudioApi_StartBusVolumeFade(music_vol, 0x3E8, 0xFE);
    if (gAudio_StartMenuAlertLoop_State != -1) {
        AudioApi_StopVoice(gAudio_StartMenuAlertLoop_State);
        gAudio_StartMenuAlertLoop_State = -1;
    }
}

f32 Audio_GetTrackDurationSec(s32 track_id) {
    u32 rom_entry = 0;
    s32 rom_base = (s32)(uintptr_t)(Input_GetRomAudioTableBase());
    u16 tick_count = 0;

    Dma_RomReadSync((OpaquePtr)(&rom_entry), rom_base + (track_id * 4), 4);
    Dma_RomReadSync((OpaquePtr)(&tick_count), (s32)(rom_entry & 0xFFFFFFU) + rom_base, 2);
    return (f32)(f64)tick_count * 0.013333334f;
}
