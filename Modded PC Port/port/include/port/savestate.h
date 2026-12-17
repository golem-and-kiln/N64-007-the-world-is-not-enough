#ifndef TWINE_PORT_SAVESTATE_AND_REPORT_H
#define TWINE_PORT_SAVESTATE_AND_REPORT_H

#include "port/settings.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TwineOverlayStats {
    uint64_t dl_count;
    uint64_t frame_count;
    uint64_t audio_calls;
    uint32_t sample_rate;
    int desktop_w;
    int desktop_h;
    const char *rom_title;
    const char *rom_id;
    const char *graphics_api;
    bool fast_forward;
    bool rom_loaded;
    TwineN64Pad pad0;
} TwineOverlayStats;

void TwineSaveState_Configure(const char *quicksaves_dir, const char *rom_id);
bool TwineSaveState_RequestSave(int slot);
bool TwineSaveState_RequestLoad(int slot);
bool TwineSaveState_HasSlot(int slot);
bool TwineSaveState_ConsumeStatus(char *out_msg, size_t cap);

bool TwineSaveState_SaveSlot(const char *savestate_dir, int slot, const TwinePortSettings *settings, const TwineOverlayStats *stats);
bool TwineSaveState_LoadSlot(const char *savestate_dir, int slot, TwinePortSettings *settings);

bool TwineBugReport_Begin(const char *report_dir,
                          const char *settings_path,
                          const TwinePortSettings *settings,
                          const TwineOverlayStats *stats,
                          char *out_shot_path,
                          size_t shot_cap,
                          char *out_audio_path,
                          size_t audio_cap);
bool TwineBugReport_Save(const char *user_note,
                         bool inc_shot,
                         bool inc_audio,
                         char *out_zip_path,
                         size_t out_cap);
void TwineBugReport_Cancel(void);
bool TwineBugReport_IsActive(void);
bool TwineBugReport_HasShot(void);
bool TwineBugReport_HasAudio(void);
uint64_t TwineBugReport_ShotBytes(void);
uint64_t TwineBugReport_AudioBytes(void);
uint64_t TwineBugReport_BaseBytes(void);
const char *TwineBugReport_ActiveId(void);

bool TwineBugReport_CreateZip(const char *report_dir,
                              const char *settings_path,
                              const TwinePortSettings *settings,
                              const TwineOverlayStats *stats,
                              const char *user_note,
                              char *out_zip_path,
                              size_t out_cap);

#ifdef __cplusplus
}
#endif

#endif /* TWINE_PORT_SAVESTATE_AND_REPORT_H */
