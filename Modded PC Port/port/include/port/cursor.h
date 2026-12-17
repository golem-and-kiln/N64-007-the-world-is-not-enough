#ifndef TWINE_PORT_CURSOR_H
#define TWINE_PORT_CURSOR_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Initializes the retro N64 pixelated arrow cursor and arms 1-second idle auto-hide.
 * The cursor starts hidden until the first mouse motion or button/wheel event.
 */
bool TwineCursor_Init(int desktop_h);

/**
 * Restores the default SDL cursor, unhides it, and frees allocated cursor resources.
 */
void TwineCursor_Shutdown(void);

/**
 * Records mouse activity so the custom cursor becomes/stays visible for the idle window.
 */
void TwineCursor_NoteActivity(void);

/**
 * Immediately hides the mouse cursor (for example on gamepad activity).
 */
void TwineCursor_HideImmediate(void);

/**
 * Re-applies the custom SDL cursor if it is currently visible (e.g. on focus/enter).
 */
void TwineCursor_Reapply(void);

/**
 * Polls mouse state and enforces the 1-second idle cursor auto-hide policy.
 */
void TwineCursor_Update(void);

#ifdef __cplusplus
}
#endif

#endif /* TWINE_PORT_CURSOR_H */
