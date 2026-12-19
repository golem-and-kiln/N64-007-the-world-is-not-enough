#ifndef TWINE_PORT_OVERLAY_H
#define TWINE_PORT_OVERLAY_H

#include "port/savestate.h"
#include "port/settings.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

union SDL_Event;

bool TwineOverlay_Init(void);
void TwineOverlay_Shutdown(void);
void TwineOverlay_SetMainWindow(void *sdl_window);
void TwineOverlay_SetOpen(bool open);
bool TwineOverlay_IsOpen(void);
void TwineOverlay_OpenBugReportModal(void);
void TwineOverlay_SetBugReportThumbRgba(const uint8_t *rgba, int w, int h, int pitch);
bool TwineOverlay_IsBugReportOpen(void);
bool TwineOverlay_IsOverlayWindowId(unsigned window_id);
bool TwineOverlay_ProcessSdlEvent(const union SDL_Event *ev);
void TwineOverlay_NoteActivity(void);

/* Returns bitflags:
   bit 0  = settings changed
   bit 1  = video changed
   bit 2  = reload rom requested
   bit 3  = save state
   bit 4  = load state
   bit 5  = bug report saved or F12 modal requested from F1 button
   bit 6 (64) = save settings and relaunch port cleanly to apply Vanilla/Modded change */
unsigned TwineOverlay_Render(TwinePortSettings *settings,
                             const TwineOverlayStats *stats,
                             const char *settings_path,
                             const char *reports_dir,
                             char *status_msg,
                             size_t status_cap);

#ifdef __cplusplus
}
#endif

#endif /* TWINE_PORT_OVERLAY_H */
