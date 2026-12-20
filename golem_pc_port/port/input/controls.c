#include "port/controls.h"

#include <ctype.h>
#include <math.h>
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#ifndef TWINE_CONTROLS_NO_SDL
#include <SDL.h>
#endif

static atomic_flag g_modern_lock = ATOMIC_FLAG_INIT;

static inline void lock_modern(void) {
    while (atomic_flag_test_and_set_explicit(&g_modern_lock, memory_order_acquire)) {
    }
}

static inline void unlock_modern(void) {
    atomic_flag_clear_explicit(&g_modern_lock, memory_order_release);
}

static float clampf_unit(float v) {
    if (v < -1.0f) return -1.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static float apply_radial_or_axis_deadzone(float v, float deadzone) {
    float abs_v = fabsf(v);
    if (abs_v <= deadzone) {
        return 0.0f;
    }
    float span = 1.0f - deadzone;
    float norm = (span > 1e-5f) ? ((abs_v - deadzone) / span) : 1.0f;
    if (norm > 1.0f) norm = 1.0f;
    return (v < 0.0f) ? (-norm) : norm;
}

static int8_t scale_stick_component(float axis, float deadzone) {
    float norm = apply_radial_or_axis_deadzone(axis, deadzone);
    if (norm == 0.0f) {
        return 0;
    }
    int scaled = (int)lroundf(norm * (float)TWINE_N64_STICK_MAX);
    if (scaled > TWINE_N64_STICK_MAX) scaled = TWINE_N64_STICK_MAX;
    if (scaled < -TWINE_N64_STICK_MAX) scaled = -TWINE_N64_STICK_MAX;
    return (int8_t)scaled;
}

static int stricmp_ascii(const char *a, const char *b) {
    if (!a || !b) return (a == b) ? 0 : (a ? 1 : -1);
    while (*a && *b) {
        int ca = tolower((unsigned char)*a);
        int cb = tolower((unsigned char)*b);
        if (ca != cb) return ca - cb;
        a++;
        b++;
    }
    return tolower((unsigned char)*a) - tolower((unsigned char)*b);
}

TwineControlProfile TwineControls_ParseProfile(const char *profile_name) {
    if (!profile_name || !profile_name[0]) {
        return TWINE_PROFILE_MODERN;
    }
    if (stricmp_ascii(profile_name, "Classic") == 0 ||
        stricmp_ascii(profile_name, "classic") == 0 ||
        stricmp_ascii(profile_name, "Retro N64") == 0 ||
        stricmp_ascii(profile_name, "retro_n64") == 0 ||
        stricmp_ascii(profile_name, "default") == 0) {
        return TWINE_PROFILE_CLASSIC;
    }
    if (stricmp_ascii(profile_name, "MKB") == 0 ||
        stricmp_ascii(profile_name, "mkb") == 0 ||
        stricmp_ascii(profile_name, "Mouse & Keyboard") == 0 ||
        stricmp_ascii(profile_name, "mouse_keyboard") == 0) {
        return TWINE_PROFILE_MKB;
    }
    if (stricmp_ascii(profile_name, "Custom") == 0 ||
        stricmp_ascii(profile_name, "custom") == 0) {
        return TWINE_PROFILE_CUSTOM;
    }
    if (stricmp_ascii(profile_name, "Modern") == 0 ||
        stricmp_ascii(profile_name, "modern") == 0 ||
        stricmp_ascii(profile_name, "Modern Twin Stick") == 0 ||
        stricmp_ascii(profile_name, "modern_twin_stick") == 0 ||
        stricmp_ascii(profile_name, "twinstick") == 0 ||
        stricmp_ascii(profile_name, "Auto") == 0 ||
        stricmp_ascii(profile_name, "auto") == 0) {
        return TWINE_PROFILE_MODERN;
    }
    return TWINE_PROFILE_MODERN;
}

const char *TwineControls_ProfileDisplayName(TwineControlProfile profile) {
    switch (profile) {
    case TWINE_PROFILE_CLASSIC: return "Classic";
    case TWINE_PROFILE_MKB:     return "MKB";
    case TWINE_PROFILE_CUSTOM:  return "Custom";
    case TWINE_PROFILE_MODERN:
    default:                    return "Modern";
    }
}

const char *TwineControls_GetN64ActionName(int kb_action) {
    switch (kb_action) {
    case TWINE_KB_STICK_UP:    return "Analog Stick Up";
    case TWINE_KB_STICK_DOWN:  return "Analog Stick Down";
    case TWINE_KB_STICK_LEFT:  return "Analog Stick Left";
    case TWINE_KB_STICK_RIGHT: return "Analog Stick Right";
    case TWINE_KB_A:           return "A Button";
    case TWINE_KB_B:           return "B Button";
    case TWINE_KB_C_UP:        return "C-Up";
    case TWINE_KB_C_DOWN:      return "C-Down";
    case TWINE_KB_C_LEFT:      return "C-Left";
    case TWINE_KB_C_RIGHT:     return "C-Right";
    case TWINE_KB_Z:           return "Z Trigger";
    case TWINE_KB_R:           return "R Shoulder";
    case TWINE_KB_L:           return "L Shoulder";
    case TWINE_KB_START:       return "Start";
    case TWINE_KB_DPAD_UP:     return "D-Pad Up";
    case TWINE_KB_DPAD_DOWN:   return "D-Pad Down";
    case TWINE_KB_DPAD_LEFT:   return "D-Pad Left";
    case TWINE_KB_DPAD_RIGHT:  return "D-Pad Right";
    default:                   return "Unknown";
    }
}

typedef struct {
    const char *id;
    uint8_t default_input;
} TwineCtrlActionMeta;

static const TwineCtrlActionMeta kCtrlActionMeta[TWINE_CTRL_ACTION_COUNT] = {
    { "shoot",              TWINE_PAD_RT },
    { "aim_zoom",           TWINE_PAD_LT },
    { "jump",               TWINE_PAD_A },
    { "crouch",             TWINE_PAD_B },
    { "use",                TWINE_PAD_X },
    { "reload",             TWINE_PAD_RB },
    { "next_weapon",        TWINE_PAD_DPAD_RIGHT },
    { "prev_weapon",        TWINE_PAD_DPAD_LEFT },
    { "next_gadget",        TWINE_PAD_DPAD_UP },
    { "prev_gadget",        TWINE_PAD_DPAD_DOWN },
    { "objectives",         TWINE_PAD_BACK },
    { "pause",              TWINE_PAD_START },
    { "swap_weapon_gadget", TWINE_PAD_Y },
    { "punch",              TWINE_PAD_R3 }
};

void TwineControls_InitDefaultCtrlBindings(uint8_t bindings[TWINE_CTRL_ACTION_COUNT]) {
    if (!bindings) return;
    for (int i = 0; i < TWINE_CTRL_ACTION_COUNT; i++) {
        bindings[i] = kCtrlActionMeta[i].default_input;
    }
}

const char *TwineControls_GetCtrlActionId(int action) {
    if (action < 0 || action >= TWINE_CTRL_ACTION_COUNT) return "";
    return kCtrlActionMeta[action].id;
}

bool TwineControls_ParseCtrlInputString(const char *str, uint8_t *out_input) {
    if (!out_input || !str) return false;
    while (*str == ' ' || *str == '\t') str++;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t')) len--;
    if (len == 0 || len >= 48) return false;

    char buf[48];
    memcpy(buf, str, len);
    buf[len] = '\0';

    if (stricmp_ascii(buf, "None") == 0 || stricmp_ascii(buf, "Unbound") == 0) {
        *out_input = TWINE_PAD_NONE;
        return true;
    }
    if (stricmp_ascii(buf, "A") == 0 || stricmp_ascii(buf, "Pad A") == 0) { *out_input = TWINE_PAD_A; return true; }
    if (stricmp_ascii(buf, "B") == 0 || stricmp_ascii(buf, "Pad B") == 0) { *out_input = TWINE_PAD_B; return true; }
    if (stricmp_ascii(buf, "X") == 0 || stricmp_ascii(buf, "Pad X") == 0) { *out_input = TWINE_PAD_X; return true; }
    if (stricmp_ascii(buf, "Y") == 0 || stricmp_ascii(buf, "Pad Y") == 0) { *out_input = TWINE_PAD_Y; return true; }
    if (stricmp_ascii(buf, "LB") == 0 || stricmp_ascii(buf, "Pad LB") == 0 ||
        stricmp_ascii(buf, "Left Bumper") == 0) { *out_input = TWINE_PAD_LB; return true; }
    if (stricmp_ascii(buf, "RB") == 0 || stricmp_ascii(buf, "Pad RB") == 0 ||
        stricmp_ascii(buf, "Right Bumper") == 0) { *out_input = TWINE_PAD_RB; return true; }
    if (stricmp_ascii(buf, "LT") == 0 || stricmp_ascii(buf, "Left Trigger") == 0) { *out_input = TWINE_PAD_LT; return true; }
    if (stricmp_ascii(buf, "RT") == 0 || stricmp_ascii(buf, "Right Trigger") == 0) { *out_input = TWINE_PAD_RT; return true; }
    if (stricmp_ascii(buf, "LS Click") == 0 || stricmp_ascii(buf, "L3") == 0 ||
        stricmp_ascii(buf, "Pad L3") == 0 || stricmp_ascii(buf, "Left Stick Click") == 0) {
        *out_input = TWINE_PAD_L3;
        return true;
    }
    if (stricmp_ascii(buf, "RS Click") == 0 || stricmp_ascii(buf, "R3") == 0 ||
        stricmp_ascii(buf, "Pad R3") == 0 || stricmp_ascii(buf, "Right Stick Click") == 0) {
        *out_input = TWINE_PAD_R3;
        return true;
    }
    if (stricmp_ascii(buf, "Back / View") == 0 || stricmp_ascii(buf, "Back") == 0 ||
        stricmp_ascii(buf, "Select") == 0 || stricmp_ascii(buf, "View") == 0 ||
        stricmp_ascii(buf, "Pad Back") == 0) {
        *out_input = TWINE_PAD_BACK;
        return true;
    }
    if (stricmp_ascii(buf, "Start") == 0 || stricmp_ascii(buf, "Menu") == 0 ||
        stricmp_ascii(buf, "Pad Start") == 0) {
        *out_input = TWINE_PAD_START;
        return true;
    }
    if (stricmp_ascii(buf, "D-Pad Up") == 0 || stricmp_ascii(buf, "DPad Up") == 0 ||
        stricmp_ascii(buf, "Pad D-Up") == 0) { *out_input = TWINE_PAD_DPAD_UP; return true; }
    if (stricmp_ascii(buf, "D-Pad Down") == 0 || stricmp_ascii(buf, "DPad Down") == 0 ||
        stricmp_ascii(buf, "Pad D-Down") == 0) { *out_input = TWINE_PAD_DPAD_DOWN; return true; }
    if (stricmp_ascii(buf, "D-Pad Left") == 0 || stricmp_ascii(buf, "DPad Left") == 0 ||
        stricmp_ascii(buf, "Pad D-Left") == 0) { *out_input = TWINE_PAD_DPAD_LEFT; return true; }
    if (stricmp_ascii(buf, "D-Pad Right") == 0 || stricmp_ascii(buf, "DPad Right") == 0 ||
        stricmp_ascii(buf, "Pad D-Right") == 0) { *out_input = TWINE_PAD_DPAD_RIGHT; return true; }
    return false;
}

const char *TwineControls_FormatCtrlInput(uint8_t input) {
    switch (input) {
    case TWINE_PAD_A:          return "A";
    case TWINE_PAD_B:          return "B";
    case TWINE_PAD_X:          return "X";
    case TWINE_PAD_Y:          return "Y";
    case TWINE_PAD_LB:         return "LB";
    case TWINE_PAD_RB:         return "RB";
    case TWINE_PAD_LT:         return "LT";
    case TWINE_PAD_RT:         return "RT";
    case TWINE_PAD_L3:         return "LS Click";
    case TWINE_PAD_R3:         return "RS Click";
    case TWINE_PAD_BACK:       return "Back / View";
    case TWINE_PAD_START:      return "Start";
    case TWINE_PAD_DPAD_UP:    return "D-Pad Up";
    case TWINE_PAD_DPAD_DOWN:  return "D-Pad Down";
    case TWINE_PAD_DPAD_LEFT:  return "D-Pad Left";
    case TWINE_PAD_DPAD_RIGHT: return "D-Pad Right";
    case TWINE_PAD_NONE:
    default:                   return "Unbound";
    }
}

typedef struct {
    const char *id;
    TwineKbmBinding default_bind;
} TwineKbmActionMeta;

static const TwineKbmActionMeta kKbmActionMeta[TWINE_KBM_ACTION_COUNT] = {
    { "move_forward",       { TWINE_KBM_KEY,       26 } }, /* W */
    { "move_backward",      { TWINE_KBM_KEY,       22 } }, /* S */
    { "strafe_left",        { TWINE_KBM_KEY,        4 } }, /* A */
    { "strafe_right",       { TWINE_KBM_KEY,        7 } }, /* D */
    { "shoot",              { TWINE_KBM_MOUSE_BTN,  1 } }, /* Mouse Left */
    { "aim_zoom",           { TWINE_KBM_MOUSE_BTN,  3 } }, /* Mouse Right */
    { "jump",               { TWINE_KBM_KEY,       44 } }, /* Space */
    { "crouch",             { TWINE_KBM_KEY,        6 } }, /* C */
    { "use",                { TWINE_KBM_KEY,        9 } }, /* F */
    { "reload",             { TWINE_KBM_KEY,       21 } }, /* R */
    { "next_weapon",        { TWINE_KBM_WHEEL,      1 } }, /* Scroll Up */
    { "prev_weapon",        { TWINE_KBM_WHEEL,     -1 } }, /* Scroll Down */
    { "next_gadget",        { TWINE_KBM_KEY,       27 } }, /* X */
    { "prev_gadget",        { TWINE_KBM_KEY,       29 } }, /* Z */
    { "swap_weapon_gadget", { TWINE_KBM_KEY,       20 } }, /* Q */
    { "punch",              { TWINE_KBM_KEY,       25 } }, /* V */
    { "objectives",         { TWINE_KBM_KEY,       43 } }, /* Tab */
    { "pause",              { TWINE_KBM_KEY,       41 } }  /* Escape */
};

typedef struct {
    int16_t scancode;
    const char *name;
} TwineScancodeName;

static const TwineScancodeName kScancodeNames[] = {
    { 4, "A" }, { 5, "B" }, { 6, "C" }, { 7, "D" }, { 8, "E" }, { 9, "F" },
    { 10, "G" }, { 11, "H" }, { 12, "I" }, { 13, "J" }, { 14, "K" }, { 15, "L" },
    { 16, "M" }, { 17, "N" }, { 18, "O" }, { 19, "P" }, { 20, "Q" }, { 21, "R" },
    { 22, "S" }, { 23, "T" }, { 24, "U" }, { 25, "V" }, { 26, "W" }, { 27, "X" },
    { 28, "Y" }, { 29, "Z" },
    { 30, "1" }, { 31, "2" }, { 32, "3" }, { 33, "4" }, { 34, "5" },
    { 35, "6" }, { 36, "7" }, { 37, "8" }, { 38, "9" }, { 39, "0" },
    { 40, "Enter" }, { 41, "Escape" }, { 42, "Backspace" }, { 43, "Tab" },
    { 44, "Space" }, { 45, "-" }, { 46, "=" }, { 47, "[" }, { 48, "]" },
    { 49, "\\" }, { 51, ";" }, { 52, "'" }, { 53, "`" }, { 54, "," },
    { 55, "." }, { 56, "/" },
    { 58, "F1" }, { 59, "F2" }, { 60, "F3" }, { 61, "F4" }, { 62, "F5" }, { 63, "F6" },
    { 64, "F7" }, { 65, "F8" }, { 66, "F9" }, { 67, "F10" }, { 68, "F11" }, { 69, "F12" },
    { 79, "Right" }, { 80, "Left" }, { 81, "Down" }, { 82, "Up" },
    { 224, "Left Ctrl" }, { 225, "Left Shift" }, { 226, "Left Alt" },
    { 228, "Right Ctrl" }, { 229, "Right Shift" }, { 230, "Right Alt" }
};

void TwineControls_InitDefaultKbmBindings(TwineKbmBinding bindings[TWINE_KBM_ACTION_COUNT]) {
    if (!bindings) return;
    for (int i = 0; i < TWINE_KBM_ACTION_COUNT; i++) {
        bindings[i] = kKbmActionMeta[i].default_bind;
    }
}

const char *TwineControls_GetKbmActionId(int action) {
    if (action < 0 || action >= TWINE_KBM_ACTION_COUNT) return "";
    return kKbmActionMeta[action].id;
}

bool TwineControls_ParseKbmInputString(const char *str, TwineKbmBinding *out_bind) {
    if (!out_bind || !str) return false;
    while (*str == ' ' || *str == '\t') str++;
    size_t len = strlen(str);
    while (len > 0 && (str[len - 1] == ' ' || str[len - 1] == '\t')) len--;
    if (len == 0 || len >= 48) return false;

    char buf[48];
    memcpy(buf, str, len);
    buf[len] = '\0';

    if (stricmp_ascii(buf, "None") == 0 || stricmp_ascii(buf, "Unbound") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_NONE, 0 };
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Left") == 0 || stricmp_ascii(buf, "LMB") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_MOUSE_BTN, 1 };
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Middle") == 0 || stricmp_ascii(buf, "MMB") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_MOUSE_BTN, 2 };
        return true;
    }
    if (stricmp_ascii(buf, "Mouse Right") == 0 || stricmp_ascii(buf, "RMB") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_MOUSE_BTN, 3 };
        return true;
    }
    if (stricmp_ascii(buf, "Mouse 4") == 0 || stricmp_ascii(buf, "Mouse X1") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_MOUSE_BTN, 4 };
        return true;
    }
    if (stricmp_ascii(buf, "Mouse 5") == 0 || stricmp_ascii(buf, "Mouse X2") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_MOUSE_BTN, 5 };
        return true;
    }
    if (stricmp_ascii(buf, "Scroll Up") == 0 || stricmp_ascii(buf, "Wheel Up") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_WHEEL, 1 };
        return true;
    }
    if (stricmp_ascii(buf, "Scroll Down") == 0 || stricmp_ascii(buf, "Wheel Down") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_WHEEL, -1 };
        return true;
    }
    if (stricmp_ascii(buf, "Return") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_KEY, 40 };
        return true;
    }
    if (stricmp_ascii(buf, "Esc") == 0) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_KEY, 41 };
        return true;
    }

    for (size_t i = 0; i < sizeof(kScancodeNames) / sizeof(kScancodeNames[0]); i++) {
        if (stricmp_ascii(buf, kScancodeNames[i].name) == 0) {
            *out_bind = (TwineKbmBinding){ TWINE_KBM_KEY, kScancodeNames[i].scancode };
            return true;
        }
    }

#ifndef TWINE_CONTROLS_NO_SDL
    SDL_Scancode sc = SDL_GetScancodeFromName(buf);
    if (sc != SDL_SCANCODE_UNKNOWN) {
        *out_bind = (TwineKbmBinding){ TWINE_KBM_KEY, (int16_t)sc };
        return true;
    }
#endif
    return false;
}

void TwineControls_FormatKbmInput(const TwineKbmBinding *bind, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    if (!bind || bind->type == TWINE_KBM_NONE) {
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        return;
    }
    if (bind->type == TWINE_KBM_MOUSE_BTN) {
        switch (bind->code) {
        case 1: snprintf(buf, (size_t)buf_size, "%s", "Mouse Left"); return;
        case 2: snprintf(buf, (size_t)buf_size, "%s", "Mouse Middle"); return;
        case 3: snprintf(buf, (size_t)buf_size, "%s", "Mouse Right"); return;
        case 4: snprintf(buf, (size_t)buf_size, "%s", "Mouse 4"); return;
        case 5: snprintf(buf, (size_t)buf_size, "%s", "Mouse 5"); return;
        default: snprintf(buf, (size_t)buf_size, "Mouse %d", (int)bind->code); return;
        }
    }
    if (bind->type == TWINE_KBM_WHEEL) {
        snprintf(buf, (size_t)buf_size, "%s", (bind->code >= 0) ? "Scroll Up" : "Scroll Down");
        return;
    }
    if (bind->type == TWINE_KBM_KEY) {
        for (size_t i = 0; i < sizeof(kScancodeNames) / sizeof(kScancodeNames[0]); i++) {
            if (kScancodeNames[i].scancode == bind->code) {
                snprintf(buf, (size_t)buf_size, "%s", kScancodeNames[i].name);
                return;
            }
        }
#ifndef TWINE_CONTROLS_NO_SDL
        const char *kname = SDL_GetScancodeName((SDL_Scancode)bind->code);
        if (kname && kname[0]) {
            snprintf(buf, (size_t)buf_size, "%s", kname);
            return;
        }
#endif
        snprintf(buf, (size_t)buf_size, "Key #%d", (int)bind->code);
        return;
    }
    snprintf(buf, (size_t)buf_size, "%s", "Unbound");
}

const char *TwineControls_BindSourceTypeToStr(uint8_t source_type) {
    switch (source_type) {
    case TWINE_BIND_GC_BUTTON:  return "gc_button";
    case TWINE_BIND_GC_AXIS:    return "gc_axis";
    case TWINE_BIND_JOY_BUTTON: return "joy_button";
    case TWINE_BIND_JOY_AXIS:   return "joy_axis";
    case TWINE_BIND_JOY_HAT:    return "joy_hat";
    case TWINE_BIND_KEY:        return "key";
    case TWINE_BIND_NONE:
    default:                    return "none";
    }
}

uint8_t TwineControls_ParseBindSourceType(const char *str) {
    if (!str) return TWINE_BIND_NONE;
    if (strcmp(str, "gc_button") == 0)  return TWINE_BIND_GC_BUTTON;
    if (strcmp(str, "gc_axis") == 0)    return TWINE_BIND_GC_AXIS;
    if (strcmp(str, "joy_button") == 0) return TWINE_BIND_JOY_BUTTON;
    if (strcmp(str, "joy_axis") == 0)   return TWINE_BIND_JOY_AXIS;
    if (strcmp(str, "joy_hat") == 0)    return TWINE_BIND_JOY_HAT;
    if (strcmp(str, "key") == 0)        return TWINE_BIND_KEY;
    return TWINE_BIND_NONE;
}

static const char *gc_button_name(int btn) {
    switch (btn) {
    case 0:  return "Pad A";
    case 1:  return "Pad B";
    case 2:  return "Pad X";
    case 3:  return "Pad Y";
    case 4:  return "Pad Back";
    case 5:  return "Pad Guide";
    case 6:  return "Pad Start";
    case 7:  return "Pad L3";
    case 8:  return "Pad R3";
    case 9:  return "Pad LB";
    case 10: return "Pad RB";
    case 11: return "Pad D-Up";
    case 12: return "Pad D-Down";
    case 13: return "Pad D-Left";
    case 14: return "Pad D-Right";
    default: return "Pad Btn";
    }
}

static const char *gc_axis_name(int axis, int dir) {
    switch (axis) {
    case 0: return (dir < 0) ? "Left Stick Left"  : "Left Stick Right";
    case 1: return (dir < 0) ? "Left Stick Up"    : "Left Stick Down";
    case 2: return (dir < 0) ? "Right Stick Left" : "Right Stick Right";
    case 3: return (dir < 0) ? "Right Stick Up"   : "Right Stick Down";
    case 4: return "Left Trigger";
    case 5: return "Right Trigger";
    default: return (dir < 0) ? "Axis -" : "Axis +";
    }
}

void TwineControls_FormatBinding(const TwineCustomBinding *b, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    if (!b || b->source_type == TWINE_BIND_NONE) {
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        return;
    }
    switch (b->source_type) {
    case TWINE_BIND_GC_BUTTON:
        snprintf(buf, (size_t)buf_size, "%s", gc_button_name(b->index));
        break;
    case TWINE_BIND_GC_AXIS:
        snprintf(buf, (size_t)buf_size, "%s", gc_axis_name(b->index, b->direction));
        break;
    case TWINE_BIND_JOY_BUTTON:
        snprintf(buf, (size_t)buf_size, "Joy Btn %d", b->index + 1);
        break;
    case TWINE_BIND_JOY_AXIS:
        snprintf(buf, (size_t)buf_size, "Joy Axis %d %c", b->index, (b->direction < 0) ? '-' : '+');
        break;
    case TWINE_BIND_JOY_HAT: {
        const char *h = (b->direction == 1) ? "Up" :
                        (b->direction == 2) ? "Right" :
                        (b->direction == 4) ? "Down" :
                        (b->direction == 8) ? "Left" : "?";
        snprintf(buf, (size_t)buf_size, "Joy Hat %d %s", b->index, h);
        break;
    }
    case TWINE_BIND_KEY:
#ifndef TWINE_CONTROLS_NO_SDL
    {
        const char *kname = SDL_GetScancodeName((SDL_Scancode)b->index);
        if (kname && kname[0]) {
            snprintf(buf, (size_t)buf_size, "Key %s", kname);
            break;
        }
    }
#endif
        snprintf(buf, (size_t)buf_size, "Key #%d", b->index);
        break;
    default:
        snprintf(buf, (size_t)buf_size, "%s", "Unbound");
        break;
    }
}

void TwineControls_InitDefaultCustomBindings(TwineCustomBinding bindings[TWINE_KB_COUNT]) {
    if (!bindings) return;
    memset(bindings, 0, sizeof(TwineCustomBinding) * TWINE_KB_COUNT);

    bindings[TWINE_KB_STICK_UP]    = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   1, -1 };
    bindings[TWINE_KB_STICK_DOWN]  = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   1, +1 };
    bindings[TWINE_KB_STICK_LEFT]  = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   0, -1 };
    bindings[TWINE_KB_STICK_RIGHT] = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   0, +1 };
    bindings[TWINE_KB_A]           = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 0,  0 };
    bindings[TWINE_KB_B]           = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 2,  0 };
    bindings[TWINE_KB_C_UP]        = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   3, -1 };
    bindings[TWINE_KB_C_DOWN]      = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   3, +1 };
    bindings[TWINE_KB_C_LEFT]      = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   2, -1 };
    bindings[TWINE_KB_C_RIGHT]     = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   2, +1 };
    bindings[TWINE_KB_Z]           = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   4, +1 };
    bindings[TWINE_KB_R]           = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,   5, +1 };
    bindings[TWINE_KB_L]           = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 9,  0 };
    bindings[TWINE_KB_START]       = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 6,  0 };
    bindings[TWINE_KB_DPAD_UP]     = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 11, 0 };
    bindings[TWINE_KB_DPAD_DOWN]   = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 12, 0 };
    bindings[TWINE_KB_DPAD_LEFT]   = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 13, 0 };
    bindings[TWINE_KB_DPAD_RIGHT]  = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, 14, 0 };
}

void TwineControls_InitDefaultConfig(TwineControlConfig *cfg) {
    if (!cfg) return;
    memset(cfg, 0, sizeof(*cfg));
    snprintf(cfg->profile_name, sizeof(cfg->profile_name), "%s", "Auto");
    cfg->classic_controls = false;
    cfg->custom_controls = false;
    snprintf(cfg->input_api, sizeof(cfg->input_api), "%s", "auto");
    cfg->swap_z_and_l = false;
    cfg->swap_left_stick_and_dpad = false;
    cfg->stick_deadzone = 0.15f;
    cfg->c_stick_threshold = 0.45f;
    cfg->trigger_threshold = 0.25f;
    cfg->dpad_axis_threshold = 0.45f;
    cfg->twin_stick_sensitivity = 1.0f;
    cfg->mouse_sensitivity = 1.0f;
    cfg->invert_look_x = false;
    cfg->invert_look_y = false;
    cfg->rumble_enabled = true;
    TwineControls_InitDefaultCustomBindings(cfg->custom_bindings);
    TwineControls_InitDefaultCtrlBindings(cfg->ctrl_bindings);
    TwineControls_InitDefaultKbmBindings(cfg->kbm_bindings);
}

float TwineControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming) {
    float s = base_sensitivity;
    if (s < 0.05f) s = 0.05f;
    if (s > 5.0f) s = 5.0f;
    return aiming ? (s * 0.80f) : s;
}

void TwineControls_ApplyRadialDeadzone(float x, float y, float deadzone, float *out_x, float *out_y) {
    float cx = clampf_unit(x);
    float cy = clampf_unit(y);
    float dz = (deadzone >= 0.0f && deadzone < 0.90f) ? deadzone : 0.15f;
    float mag = hypotf(cx, cy);
    if (mag <= dz || mag <= 1e-6f) {
        if (out_x) *out_x = 0.0f;
        if (out_y) *out_y = 0.0f;
        return;
    }
    const float kOuterCap = 0.96f;
    float span = kOuterCap - dz;
    float norm = (span > 1e-5f) ? ((mag - dz) / span) : 1.0f;
    if (norm > 1.0f) norm = 1.0f;
    float scale = norm / mag;
    if (out_x) *out_x = cx * scale;
    if (out_y) *out_y = cy * scale;
}

static float smooth_axis_exp(float cur, float target, float dt) {
    float tau = (fabsf(target) >= fabsf(cur)) ? 0.025f : 0.020f;
    float alpha = 1.0f - expf(-dt / tau);
    float next = cur + (target - cur) * alpha;
    if (target == 0.0f && fabsf(next) < 0.002f) {
        next = 0.0f;
    }
    return next;
}

void TwineControls_StepTwinStickLook(float rx,
                                     float ry,
                                     float dt_sec,
                                     float sensitivity,
                                     bool aiming,
                                     float zoom,
                                     bool invert_x,
                                     bool invert_y,
                                     TwineTwinStickLookState *state,
                                     float *out_yaw_delta,
                                     float *out_pitch_delta) {
    if (!state) {
        if (out_yaw_delta) *out_yaw_delta = 0.0f;
        if (out_pitch_delta) *out_pitch_delta = 0.0f;
        return;
    }
    float dt = dt_sec;
    if (dt < 0.001f) dt = 0.001f;
    if (dt > 0.050f) dt = 0.050f;

    float sens = sensitivity;
    if (sens < 0.20f) sens = 0.20f;
    if (sens > 3.00f) sens = 3.00f;

    float z = (zoom >= 1.0f) ? zoom : 1.0f;

    float mag = hypotf(rx, ry);
    if (mag > 1.0f) mag = 1.0f;

    float tx = 0.0f;
    float ty = 0.0f;
    if (mag > 1e-5f) {
        float curve = 0.25f * mag + 0.75f * mag * mag * mag;
        if (curve > 1.0f) curve = 1.0f;
        float scale = curve / mag;
        tx = clampf_unit(rx * scale);
        ty = clampf_unit(ry * scale);
    }

    if ((rx * state->smooth_x) < -0.05f) {
        state->boost_ramp = 0.0f;
    }
    if (!aiming && mag >= 0.90f) {
        state->boost_ramp += dt / 0.24f;
        if (state->boost_ramp > 1.0f) state->boost_ramp = 1.0f;
    } else {
        state->boost_ramp -= dt / 0.08f;
        if (state->boost_ramp < 0.0f) state->boost_ramp = 0.0f;
    }

    state->smooth_x = smooth_axis_exp(state->smooth_x, tx, dt);
    state->smooth_y = smooth_axis_exp(state->smooth_y, ty, dt);

    const float kBaseYawRate = 2150.0f;
    const float kBasePitchRate = 1.50f;
    const float yaw_boost = 1.0f + 0.55f * state->boost_ramp;
    const float ads_scale = aiming ? 0.55f : 1.0f;
    const float x_sign = invert_x ? -1.0f : 1.0f;
    const float y_sign = invert_y ? -1.0f : 1.0f;

    if (out_yaw_delta) {
        *out_yaw_delta = -state->smooth_x * x_sign * kBaseYawRate * yaw_boost * ads_scale * sens * dt / z;
    }
    if (out_pitch_delta) {
        *out_pitch_delta = state->smooth_y * y_sign * kBasePitchRate * ads_scale * sens * dt / z;
    }
}

void TwineControls_MapXboxToN64(const TwineXboxInput *in,
                                const TwineControlConfig *cfg,
                                TwineN64Pad *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!in) return;

    TwineControlConfig local_cfg;
    if (!cfg) {
        TwineControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.90f) ? cfg->stick_deadzone : 0.15f;

    if (!cfg->classic_controls && TwineControls_ParseProfile(cfg->profile_name) == TWINE_PROFILE_MODERN) {
        float lx = 0.0f, ly = 0.0f;
        TwineControls_ApplyRadialDeadzone(in->lx, in->ly, dz, &lx, &ly);
        int isx = (int)lroundf(lx * (float)TWINE_N64_STICK_MAX);
        int isy = (int)lroundf(ly * (float)TWINE_N64_STICK_MAX);
        if (isx > TWINE_N64_STICK_MAX) isx = TWINE_N64_STICK_MAX;
        if (isx < -TWINE_N64_STICK_MAX) isx = -TWINE_N64_STICK_MAX;
        if (isy > TWINE_N64_STICK_MAX) isy = TWINE_N64_STICK_MAX;
        if (isy < -TWINE_N64_STICK_MAX) isy = -TWINE_N64_STICK_MAX;
        out->stick_x = (int8_t)isx;
        out->stick_y = (int8_t)isy;

        float c_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
        uint16_t btns = 0;
        if (in->a)                         btns |= TWINE_N64_A;      /* Jump / Menu Confirm */
        if (in->b)                         btns |= TWINE_N64_B;      /* Crouch / Menu Cancel */
        if (in->start)                     btns |= TWINE_N64_START;  /* Pause */
        if (in->lb || in->ry >= c_thresh)  btns |= TWINE_N64_C_UP;   /* Menu Scroll Up (LB / Right Stick Up) */
        if (in->rb || in->ry <= -c_thresh) btns |= TWINE_N64_C_DOWN; /* Menu Scroll Down (RB / Right Stick Down) */
        if (in->back_select)               btns |= TWINE_N64_L;      /* Objectives */
        if (in->dpad_up)                   btns |= TWINE_N64_DPAD_UP;
        if (in->dpad_down)                 btns |= TWINE_N64_DPAD_DOWN;
        if (in->dpad_left)                 btns |= TWINE_N64_DPAD_LEFT;
        if (in->dpad_right)                btns |= TWINE_N64_DPAD_RIGHT;
        out->buttons = btns;
        out->errnum = 0;
        return;
    }

    uint16_t btns = 0;

    /* 1. Classic 1:1 N64 face / shoulder / Start buttons */
    if (in->a)     btns |= TWINE_N64_A;
    if (in->x)     btns |= TWINE_N64_B;
    if (in->start) btns |= TWINE_N64_START;
    if (in->rt >= cfg->trigger_threshold) btns |= TWINE_N64_R;

    /* 2. C-Buttons on Right Stick + Duplicate Digital C-Buttons (B/Y/LB/RB) */
    float c_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    if (in->rx >= c_thresh || in->b)   btns |= TWINE_N64_C_RIGHT;
    if (in->rx <= -c_thresh || in->y)  btns |= TWINE_N64_C_LEFT;
    if (in->ry >= c_thresh || in->lb)  btns |= TWINE_N64_C_UP;
    if (in->ry <= -c_thresh || in->rb) btns |= TWINE_N64_C_DOWN;

    /* 3. Z and L triggers + optional N64 "Swap Z and L" toggle */
    bool z_src = (in->lt >= cfg->trigger_threshold);
    bool l_src = in->back_select;
    if (cfg->swap_z_and_l) {
        if (z_src) btns |= TWINE_N64_L;
        if (l_src) btns |= TWINE_N64_Z;
    } else {
        if (z_src) btns |= TWINE_N64_Z;
        if (l_src) btns |= TWINE_N64_L;
    }

    /* 4. Left Stick and D-Pad + optional Xbox "Swap Left Stick and D-Pad" toggle */
    float d_thresh = (cfg->dpad_axis_threshold > 0.0f) ? cfg->dpad_axis_threshold : 0.45f;

    if (!cfg->swap_left_stick_and_dpad) {
        out->stick_x = scale_stick_component(clampf_unit(in->lx), dz);
        out->stick_y = scale_stick_component(clampf_unit(in->ly), dz);
        if (in->dpad_up)    btns |= TWINE_N64_DPAD_UP;
        if (in->dpad_down)  btns |= TWINE_N64_DPAD_DOWN;
        if (in->dpad_left)  btns |= TWINE_N64_DPAD_LEFT;
        if (in->dpad_right) btns |= TWINE_N64_DPAD_RIGHT;
    } else {
        int dx = (in->dpad_right ? 1 : 0) - (in->dpad_left ? 1 : 0);
        int dy = (in->dpad_up ? 1 : 0) - (in->dpad_down ? 1 : 0);
        if (dx != 0 && dy != 0) {
            const int8_t diag = (int8_t)lroundf((float)TWINE_N64_STICK_MAX * 0.70710678f);
            out->stick_x = (dx > 0) ? diag : (int8_t)(-diag);
            out->stick_y = (dy > 0) ? diag : (int8_t)(-diag);
        } else {
            out->stick_x = (int8_t)(dx * TWINE_N64_STICK_MAX);
            out->stick_y = (int8_t)(dy * TWINE_N64_STICK_MAX);
        }

        if (in->ly >= d_thresh)  btns |= TWINE_N64_DPAD_UP;
        if (in->ly <= -d_thresh) btns |= TWINE_N64_DPAD_DOWN;
        if (in->lx <= -d_thresh) btns |= TWINE_N64_DPAD_LEFT;
        if (in->lx >= d_thresh)  btns |= TWINE_N64_DPAD_RIGHT;
    }

    out->buttons = btns;
    out->errnum = 0;
}

static float eval_binding_analog(const TwineRawControllerSnapshot *raw,
                                 const TwineCustomBinding *b,
                                 float deadzone,
                                 float trigger_thresh) {
    if (!raw || !b || b->source_type == TWINE_BIND_NONE) return 0.0f;
    switch (b->source_type) {
    case TWINE_BIND_GC_BUTTON:
        if (b->index >= 0 && b->index < 24) {
            return raw->gc_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case TWINE_BIND_GC_AXIS:
        if (b->index >= 0 && b->index < 8) {
            float v = raw->gc_axes[b->index];
            bool is_trig = (b->index == 4 || b->index == 5);
            float th = is_trig ? trigger_thresh : deadzone;
            if (b->direction < 0) {
                return (v < -th) ? clampf_unit(-apply_radial_or_axis_deadzone(v, th)) : 0.0f;
            }
            return (v > th) ? clampf_unit(apply_radial_or_axis_deadzone(v, th)) : 0.0f;
        }
        return 0.0f;
    case TWINE_BIND_JOY_BUTTON:
        if (b->index >= 0 && b->index < 32) {
            return raw->joy_buttons[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    case TWINE_BIND_JOY_AXIS:
        if (b->index >= 0 && b->index < 16) {
            float v = raw->joy_axes[b->index];
            if (b->direction < 0) {
                return (v < -deadzone) ? clampf_unit(-apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
            }
            return (v > deadzone) ? clampf_unit(apply_radial_or_axis_deadzone(v, deadzone)) : 0.0f;
        }
        return 0.0f;
    case TWINE_BIND_JOY_HAT:
        if (b->index >= 0 && b->index < 4) {
            return (raw->joy_hats[b->index] & (uint8_t)b->direction) ? 1.0f : 0.0f;
        }
        return 0.0f;
    case TWINE_BIND_KEY:
        if (b->index >= 0 && b->index < 512) {
            return raw->key_down[b->index] ? 1.0f : 0.0f;
        }
        return 0.0f;
    default:
        return 0.0f;
    }
}

void TwineControls_MapCustomToN64(const TwineRawControllerSnapshot *raw,
                                  const TwineControlConfig *cfg,
                                  TwineN64Pad *out) {
    if (!out) return;
    memset(out, 0, sizeof(*out));
    if (!raw) return;

    TwineControlConfig local_cfg;
    if (!cfg) {
        TwineControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.95f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    float up    = eval_binding_analog(raw, &cfg->custom_bindings[TWINE_KB_STICK_UP], dz, tt);
    float down  = eval_binding_analog(raw, &cfg->custom_bindings[TWINE_KB_STICK_DOWN], dz, tt);
    float left  = eval_binding_analog(raw, &cfg->custom_bindings[TWINE_KB_STICK_LEFT], dz, tt);
    float right = eval_binding_analog(raw, &cfg->custom_bindings[TWINE_KB_STICK_RIGHT], dz, tt);

    float sx = clampf_unit(right - left);
    float sy = clampf_unit(up - down);
    int isx = (int)lroundf(sx * (float)TWINE_N64_STICK_MAX);
    int isy = (int)lroundf(sy * (float)TWINE_N64_STICK_MAX);
    if (isx > TWINE_N64_STICK_MAX) isx = TWINE_N64_STICK_MAX;
    if (isx < -TWINE_N64_STICK_MAX) isx = -TWINE_N64_STICK_MAX;
    if (isy > TWINE_N64_STICK_MAX) isy = TWINE_N64_STICK_MAX;
    if (isy < -TWINE_N64_STICK_MAX) isy = -TWINE_N64_STICK_MAX;
    out->stick_x = (int8_t)isx;
    out->stick_y = (int8_t)isy;

    float btn_thresh = (cfg->c_stick_threshold > 0.0f) ? cfg->c_stick_threshold : 0.45f;
    uint16_t btns = 0;
    static const uint16_t bit_map[TWINE_KB_COUNT] = {
        0, 0, 0, 0,
        TWINE_N64_A, TWINE_N64_B,
        TWINE_N64_C_UP, TWINE_N64_C_DOWN, TWINE_N64_C_LEFT, TWINE_N64_C_RIGHT,
        TWINE_N64_Z, TWINE_N64_R, TWINE_N64_L, TWINE_N64_START,
        TWINE_N64_DPAD_UP, TWINE_N64_DPAD_DOWN, TWINE_N64_DPAD_LEFT, TWINE_N64_DPAD_RIGHT
    };

    for (int i = TWINE_KB_A; i < TWINE_KB_COUNT; i++) {
        const TwineCustomBinding *b = &cfg->custom_bindings[i];
        float th = btn_thresh;
        if (b->source_type == TWINE_BIND_GC_AXIS && (b->index == 4 || b->index == 5)) {
            th = 0.05f; /* already thresholded against trigger_threshold */
        } else if (b->source_type == TWINE_BIND_GC_AXIS || b->source_type == TWINE_BIND_JOY_AXIS) {
            th = btn_thresh;
        } else {
            th = 0.5f;
        }
        if (eval_binding_analog(raw, b, dz, tt) >= th) {
            btns |= bit_map[i];
        }
    }

    out->buttons = btns;
    out->errnum = 0;
}

#ifndef TWINE_CONTROLS_NO_SDL
static SDL_GameController *g_controllers[TWINE_MAX_PADS] = {0};
static SDL_Joystick *g_raw_joysticks[TWINE_MAX_PADS] = {0};
#endif

static TwineN64Pad g_pad_state[TWINE_MAX_PADS];
static TwineXboxInput g_last_xbox[TWINE_MAX_PADS];
static TwineModernInputState g_modern_state;
static bool g_kb_state[TWINE_KB_COUNT];
static uint8_t g_raw_key_down[512];
static bool g_raw_mouse_btn_down[8];
static TwineKbmBinding g_active_kbm_bindings[TWINE_KBM_ACTION_COUNT];

/* Previous frame states for edge detection on Player 1 */
static bool g_prev_lmb = false;
static bool g_prev_rmb = false;
static bool g_prev_kbm_actions[TWINE_KBM_ACTION_COUNT] = {0};
static bool g_prev_ctrl_actions[TWINE_CTRL_ACTION_COUNT] = {0};

/* Interactive Custom Control capture state */
static int g_capture_action = -1;
static float g_capture_gc_baseline[8] = {0};
static float g_capture_joy_baseline[16] = {0};

/* Interactive Modern Controller action capture & external KBM capture flag */
static int g_ctrl_capture_action = -1;
static bool g_ctrl_capture_baseline[TWINE_PAD_DPAD_RIGHT + 1] = {0};
static bool g_external_capture_active = false;

/* Smart Control Filter state */
static atomic_int g_active_device = TWINE_INPUT_DEVICE_CONTROLLER;
static atomic_bool g_overlay_open = false;
static float g_mouse_move_accum = 0.0f;
static uint32_t g_mouse_accum_start_ms = 0;
enum {
    TWINE_QM_CHORD_IDLE = 0,
    TWINE_QM_CHORD_PENDING_BACK = 1,
    TWINE_QM_CHORD_PENDING_START = 2,
    TWINE_QM_CHORD_LATCHED = 3,
    TWINE_QM_CHORD_PASSTHROUGH = 4
};
#ifndef TWINE_CONTROLS_NO_SDL
static atomic_flag g_chord_lock = ATOMIC_FLAG_INIT;
static inline void lock_chord(void) {
    while (atomic_flag_test_and_set_explicit(&g_chord_lock, memory_order_acquire)) {
    }
}
static inline void unlock_chord(void) {
    atomic_flag_clear_explicit(&g_chord_lock, memory_order_release);
}
static int g_chord_state = TWINE_QM_CHORD_IDLE;
static uint32_t g_chord_since_ms = 0u;
static int g_chord_tap_btn = 0;
static uint32_t g_chord_tap_until_ms = 0u;
static uint32_t g_quick_menu_last_trigger_ms = 0u;
static atomic_uint g_last_poll_ms = 0u;
#endif
static atomic_bool g_quick_menu_chord_pending = false;
static atomic_bool g_ff_chord_pending = false;
static atomic_bool g_save_chord_pending = false;
static atomic_bool g_load_chord_pending = false;
#ifndef TWINE_CONTROLS_NO_SDL
static bool g_chord_prev_r3 = false;
static bool g_chord_prev_rb = false;
static bool g_chord_prev_lb = false;
static bool g_chord_suppress_r3 = false;
static bool g_chord_suppress_rb = false;
static bool g_chord_suppress_lb = false;
static uint32_t g_ff_chord_last_ms = 0u;
static uint32_t g_save_chord_last_ms = 0u;
static uint32_t g_load_chord_last_ms = 0u;
#endif

static uint32_t controls_ticks_ms(void) {
#ifndef TWINE_CONTROLS_NO_SDL
    return SDL_GetTicks();
#else
    return 0u;
#endif
}

static bool is_hotkey_scancode(int scancode) {
    if (scancode >= 58 && scancode <= 72) return true;   /* F1..F12, PrintScreen, ScrollLock, Pause */
    if (scancode >= 104 && scancode <= 115) return true; /* F13..F24 */
    if (scancode == 226 || scancode == 227 || scancode == 230 || scancode == 231) return true; /* LAlt/LGUI/RAlt/RGUI */
    return false;
}

#ifdef TWINE_CONTROLS_NO_SDL
enum {
    TWINE_SC_A = 4, TWINE_SC_C = 6, TWINE_SC_D = 7,
    TWINE_SC_F = 9, TWINE_SC_Q = 20, TWINE_SC_R = 21, TWINE_SC_S = 22,
    TWINE_SC_V = 25, TWINE_SC_W = 26, TWINE_SC_X = 27, TWINE_SC_Z = 29,
    TWINE_SC_RETURN = 40, TWINE_SC_ESCAPE = 41, TWINE_SC_TAB = 43, TWINE_SC_SPACE = 44,
    TWINE_SC_RIGHT = 79, TWINE_SC_LEFT = 80, TWINE_SC_DOWN = 81, TWINE_SC_UP = 82
};
#else
#define TWINE_SC_A SDL_SCANCODE_A
#define TWINE_SC_C SDL_SCANCODE_C
#define TWINE_SC_D SDL_SCANCODE_D
#define TWINE_SC_F SDL_SCANCODE_F
#define TWINE_SC_Q SDL_SCANCODE_Q
#define TWINE_SC_R SDL_SCANCODE_R
#define TWINE_SC_S SDL_SCANCODE_S
#define TWINE_SC_V SDL_SCANCODE_V
#define TWINE_SC_W SDL_SCANCODE_W
#define TWINE_SC_X SDL_SCANCODE_X
#define TWINE_SC_Z SDL_SCANCODE_Z
#define TWINE_SC_RETURN SDL_SCANCODE_RETURN
#define TWINE_SC_ESCAPE SDL_SCANCODE_ESCAPE
#define TWINE_SC_TAB SDL_SCANCODE_TAB
#define TWINE_SC_SPACE SDL_SCANCODE_SPACE
#define TWINE_SC_RIGHT SDL_SCANCODE_RIGHT
#define TWINE_SC_LEFT SDL_SCANCODE_LEFT
#define TWINE_SC_DOWN SDL_SCANCODE_DOWN
#define TWINE_SC_UP SDL_SCANCODE_UP
#endif

static void sample_raw_controller(int port, TwineRawControllerSnapshot *snap) {
    memset(snap, 0, sizeof(*snap));
    if (port == 0) {
        memcpy(snap->key_down, g_raw_key_down, sizeof(snap->key_down));
    }
#ifndef TWINE_CONTROLS_NO_SDL
    SDL_Joystick *joy = NULL;
    SDL_GameController *gc = (port >= 0 && port < TWINE_MAX_PADS) ? g_controllers[port] : NULL;
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX && b < 24; b++) {
            snap->gc_buttons[b] = SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) ? 1 : 0;
        }
        for (int a = 0; a < SDL_CONTROLLER_AXIS_MAX && a < 8; a++) {
            float val = (float)SDL_GameControllerGetAxis(gc, (SDL_GameControllerAxis)a) / 32767.0f;
            snap->gc_axes[a] = clampf_unit(val);
        }
        joy = SDL_GameControllerGetJoystick(gc);
    } else if (port >= 0 && port < TWINE_MAX_PADS && g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
        joy = g_raw_joysticks[port];
    }

    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            snap->joy_buttons[b] = SDL_JoystickGetButton(joy, b) ? 1 : 0;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a < na && a < 16; a++) {
            float val = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            snap->joy_axes[a] = clampf_unit(val);
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            snap->joy_hats[h] = SDL_JoystickGetHat(joy, h);
        }
    }
    if (port == 0 && (g_chord_state == TWINE_QM_CHORD_PENDING_BACK ||
                      g_chord_state == TWINE_QM_CHORD_PENDING_START ||
                      g_chord_state == TWINE_QM_CHORD_LATCHED)) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_BACK] = 0;
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_START] = 0;
        snap->joy_buttons[6] = 0;
        snap->joy_buttons[7] = 0;
    }
    if (port == 0 && g_chord_suppress_r3) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_RIGHTSTICK] = 0;
        snap->joy_buttons[9] = 0;
    }
    if (port == 0 && g_chord_suppress_rb) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_RIGHTSHOULDER] = 0;
        snap->joy_buttons[5] = 0;
    }
    if (port == 0 && g_chord_suppress_lb) {
        snap->gc_buttons[SDL_CONTROLLER_BUTTON_LEFTSHOULDER] = 0;
        snap->joy_buttons[4] = 0;
    }
#else
    (void)port;
#endif
}

#ifndef TWINE_CONTROLS_NO_SDL
static void twine_swap_pad_slots(int a, int b) {
    if (a == b || a < 0 || b < 0 || a >= TWINE_MAX_PADS || b >= TWINE_MAX_PADS) return;
    SDL_GameController *tmp_gc = g_controllers[a];
    g_controllers[a] = g_controllers[b];
    g_controllers[b] = tmp_gc;
    SDL_Joystick *tmp_joy = g_raw_joysticks[a];
    g_raw_joysticks[a] = g_raw_joysticks[b];
    g_raw_joysticks[b] = tmp_joy;
}

static bool twine_joystick_looks_like_gamepad_open(int device_index, SDL_Joystick **out_joy) {
    if (out_joy) *out_joy = NULL;
    SDL_Joystick *joy = SDL_JoystickOpen(device_index);
    if (!joy) return false;
    if (SDL_JoystickNumButtons(joy) < 6) {
        SDL_JoystickClose(joy);
        return false;
    }
    if (out_joy) *out_joy = joy;
    return true;
}

static bool twine_slot_has_activity(int slot, float trig_act, float stick_act) {
    if (slot < 0 || slot >= TWINE_MAX_PADS) return false;
    SDL_GameController *gc = g_controllers[slot];
    if (gc && SDL_GameControllerGetAttached(gc)) {
        for (int b = 0; b < SDL_CONTROLLER_BUTTON_MAX; b++) {
            if (SDL_GameControllerGetButton(gc, (SDL_GameControllerButton)b) != 0) return true;
        }
        float lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        float rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        float lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float ly = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        float rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
        float ry = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        if (lt >= trig_act || rt >= trig_act ||
            hypotf(lx, ly) >= stick_act || hypotf(rx, ry) >= stick_act) {
            return true;
        }
        return false;
    }
    SDL_Joystick *joy = g_raw_joysticks[slot];
    if (joy && SDL_JoystickGetAttached(joy)) {
        int nb = SDL_JoystickNumButtons(joy);
        for (int b = 0; b < nb && b < 32; b++) {
            if (SDL_JoystickGetButton(joy, b) != 0) return true;
        }
        int nh = SDL_JoystickNumHats(joy);
        for (int h = 0; h < nh && h < 4; h++) {
            if (SDL_JoystickGetHat(joy, h) != SDL_HAT_CENTERED) return true;
        }
        int na = SDL_JoystickNumAxes(joy);
        for (int a = 0; a + 1 < na && a < 4; a += 2) {
            float ax = (float)SDL_JoystickGetAxis(joy, a) / 32767.0f;
            float ay = (float)SDL_JoystickGetAxis(joy, a + 1) / 32767.0f;
            if (hypotf(ax, ay) >= stick_act) return true;
        }
    }
    return false;
}

static void twine_read_raw_joystick_to_xbox(SDL_Joystick *joy, TwineXboxInput *out) {
    if (!joy || !SDL_JoystickGetAttached(joy) || !out) return;
    int nb = SDL_JoystickNumButtons(joy);
    out->a           = (nb > 0) && SDL_JoystickGetButton(joy, 0) != 0;
    out->b           = (nb > 1) && SDL_JoystickGetButton(joy, 1) != 0;
    out->x           = (nb > 2) && SDL_JoystickGetButton(joy, 2) != 0;
    out->y           = (nb > 3) && SDL_JoystickGetButton(joy, 3) != 0;
    out->lb          = (nb > 4) && SDL_JoystickGetButton(joy, 4) != 0;
    out->rb          = (nb > 5) && SDL_JoystickGetButton(joy, 5) != 0;
    out->back_select = (nb > 6) && SDL_JoystickGetButton(joy, 6) != 0;
    out->start       = (nb > 7) && SDL_JoystickGetButton(joy, 7) != 0;
    out->l3          = (nb > 8) && SDL_JoystickGetButton(joy, 8) != 0;
    out->r3          = (nb > 9) && SDL_JoystickGetButton(joy, 9) != 0;

    if (SDL_JoystickNumHats(joy) > 0) {
        Uint8 hat = SDL_JoystickGetHat(joy, 0);
        out->dpad_up    = (hat & SDL_HAT_UP) != 0;
        out->dpad_down  = (hat & SDL_HAT_DOWN) != 0;
        out->dpad_left  = (hat & SDL_HAT_LEFT) != 0;
        out->dpad_right = (hat & SDL_HAT_RIGHT) != 0;
    }

    int na = SDL_JoystickNumAxes(joy);
    if (na > 0) out->lx = clampf_unit((float)SDL_JoystickGetAxis(joy, 0) / 32767.0f);
    if (na > 1) out->ly = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 1) / 32767.0f);
    if (na >= 6) {
        out->lt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f + 1.0f) * 0.5f);
        out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
        out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 4) / 32767.0f);
        out->rt = clampf_unit(((float)SDL_JoystickGetAxis(joy, 5) / 32767.0f + 1.0f) * 0.5f);
    } else {
        if (na > 2) out->rx = clampf_unit((float)SDL_JoystickGetAxis(joy, 2) / 32767.0f);
        if (na > 3) out->ry = clampf_unit(-(float)SDL_JoystickGetAxis(joy, 3) / 32767.0f);
    }
}
#endif

void TwineControls_PromoteControllerByInstanceId(int instance_id) {
#ifndef TWINE_CONTROLS_NO_SDL
    int found = -1;
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        SDL_Joystick *joy = NULL;
        if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
            joy = SDL_GameControllerGetJoystick(g_controllers[i]);
        } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            joy = g_raw_joysticks[i];
        }
        if (joy && SDL_JoystickInstanceID(joy) == (SDL_JoystickID)instance_id) {
            found = i;
            break;
        }
    }
    if (found > 0 && (!g_controllers[0] || !twine_slot_has_activity(0, 0.30f, 0.30f))) {
        twine_swap_pad_slots(0, found);
    }
#else
    (void)instance_id;
#endif
}

#ifndef TWINE_CONTROLS_NO_SDL
static void twine_step_quick_menu_chord(bool raw_back, bool raw_start, uint32_t now_ms, bool *out_back, bool *out_start) {
    const bool any_down = raw_back || raw_start;
    const bool both_down = raw_back && raw_start;
    bool eff_back = false;
    bool eff_start = false;

    if (g_chord_state == TWINE_QM_CHORD_LATCHED) {
        if (!any_down) {
            g_chord_state = TWINE_QM_CHORD_IDLE;
        }
    } else if (both_down) {
        g_chord_state = TWINE_QM_CHORD_LATCHED;
        g_chord_tap_btn = 0;
        g_chord_tap_until_ms = 0u;
        if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
            g_quick_menu_last_trigger_ms = now_ms;
            atomic_store(&g_quick_menu_chord_pending, true);
            fprintf(stderr, "[QuickMenu] Select+Start chord triggered\n");
        }
    } else if (g_chord_state == TWINE_QM_CHORD_IDLE) {
        if (raw_back) {
            g_chord_state = TWINE_QM_CHORD_PENDING_BACK;
            g_chord_since_ms = now_ms;
        } else if (raw_start) {
            g_chord_state = TWINE_QM_CHORD_PENDING_START;
            g_chord_since_ms = now_ms;
        }
    } else if (g_chord_state == TWINE_QM_CHORD_PENDING_BACK) {
        if (!raw_back) {
            g_chord_state = TWINE_QM_CHORD_IDLE;
            g_chord_tap_btn = 1;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = TWINE_QM_CHORD_PASSTHROUGH;
            eff_back = true;
        }
    } else if (g_chord_state == TWINE_QM_CHORD_PENDING_START) {
        if (!raw_start) {
            g_chord_state = TWINE_QM_CHORD_IDLE;
            g_chord_tap_btn = 2;
            g_chord_tap_until_ms = now_ms + 75u;
        } else if ((now_ms - g_chord_since_ms) >= 110u) {
            g_chord_state = TWINE_QM_CHORD_PASSTHROUGH;
            eff_start = true;
        }
    } else if (g_chord_state == TWINE_QM_CHORD_PASSTHROUGH) {
        if (!any_down) {
            g_chord_state = TWINE_QM_CHORD_IDLE;
        } else {
            eff_back = raw_back;
            eff_start = raw_start;
        }
    }

    if (g_chord_tap_btn != 0) {
        if ((int32_t)(g_chord_tap_until_ms - now_ms) > 0 && g_chord_state != TWINE_QM_CHORD_LATCHED) {
            if (g_chord_tap_btn == 1) eff_back = true;
            if (g_chord_tap_btn == 2) eff_start = true;
        } else {
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
        }
    }

    if (out_back) *out_back = eff_back;
    if (out_start) *out_start = eff_start;
}
#endif

#ifndef TWINE_CONTROLS_NO_SDL
static void twine_step_emu_chords(bool raw_back, bool raw_r3, bool raw_rb, bool raw_lb,
                                    uint32_t now_ms,
                                    bool *io_back, bool *io_r3, bool *io_rb, bool *io_lb) {
    if (!raw_r3) g_chord_suppress_r3 = false;
    if (!raw_rb) g_chord_suppress_rb = false;
    if (!raw_lb) g_chord_suppress_lb = false;

    const bool allow_chords = !atomic_load(&g_overlay_open) && (g_capture_action < 0 && g_ctrl_capture_action < 0 && !g_external_capture_active);
    if (allow_chords && raw_back) {
        if (raw_r3 && !g_chord_prev_r3) {
            g_chord_state = TWINE_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_r3 = true;
            if ((now_ms - g_ff_chord_last_ms) >= 250u) {
                g_ff_chord_last_ms = now_ms;
                atomic_store(&g_ff_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+R3 chord triggered (Fast Forward)\n");
            }
        }
        if (raw_rb && !g_chord_prev_rb) {
            g_chord_state = TWINE_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_rb = true;
            if ((now_ms - g_save_chord_last_ms) >= 350u) {
                g_save_chord_last_ms = now_ms;
                atomic_store(&g_save_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+R1 chord triggered (Save State)\n");
            }
        }
        if (raw_lb && !g_chord_prev_lb) {
            g_chord_state = TWINE_QM_CHORD_LATCHED;
            g_chord_tap_btn = 0;
            g_chord_tap_until_ms = 0u;
            g_chord_suppress_lb = true;
            if ((now_ms - g_load_chord_last_ms) >= 350u) {
                g_load_chord_last_ms = now_ms;
                atomic_store(&g_load_chord_pending, true);
                fprintf(stderr, "[Hotkeys] Select+L1 chord triggered (Load State)\n");
            }
        }
    }
    g_chord_prev_r3 = raw_r3;
    g_chord_prev_rb = raw_rb;
    g_chord_prev_lb = raw_lb;

    if (g_chord_state == TWINE_QM_CHORD_LATCHED && io_back) *io_back = false;
    if (g_chord_suppress_r3 && io_r3) *io_r3 = false;
    if (g_chord_suppress_rb && io_rb) *io_rb = false;
    if (g_chord_suppress_lb && io_lb) *io_lb = false;
}

static void twine_fallback_poll_emu_chords(void) {
    const uint32_t now_ms = controls_ticks_ms();
    const uint32_t last_poll = (uint32_t)atomic_load_explicit(&g_last_poll_ms, memory_order_acquire);
    if ((now_ms - last_poll) <= 100u) return;
    bool any_back = false, any_r3 = false, any_rb = false, any_lb = false;
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_BACK)) any_back = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_RIGHTSTICK)) any_r3 = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) any_rb = true;
            if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_LEFTSHOULDER)) any_lb = true;
        } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            int nb = SDL_JoystickNumButtons(g_raw_joysticks[i]);
            if (nb > 4 && SDL_JoystickGetButton(g_raw_joysticks[i], 4)) any_lb = true;
            if (nb > 5 && SDL_JoystickGetButton(g_raw_joysticks[i], 5)) any_rb = true;
            if (nb > 6 && SDL_JoystickGetButton(g_raw_joysticks[i], 6)) any_back = true;
            if (nb > 9 && SDL_JoystickGetButton(g_raw_joysticks[i], 9)) any_r3 = true;
        }
    }
    bool eb = false, er3 = false, erb = false, elb = false;
    lock_chord();
    twine_step_emu_chords(any_back, any_r3, any_rb, any_lb, now_ms, &eb, &er3, &erb, &elb);
    unlock_chord();
}
#endif

bool TwineControls_CheckFastForwardChord(void) {
    if (atomic_exchange(&g_ff_chord_pending, false)) return true;
#ifndef TWINE_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        twine_fallback_poll_emu_chords();
        return atomic_exchange(&g_ff_chord_pending, false);
    }
#endif
    return false;
}

bool TwineControls_CheckSaveStateChord(void) {
    if (atomic_exchange(&g_save_chord_pending, false)) return true;
#ifndef TWINE_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        twine_fallback_poll_emu_chords();
        return atomic_exchange(&g_save_chord_pending, false);
    }
#endif
    return false;
}

bool TwineControls_CheckLoadStateChord(void) {
    if (atomic_exchange(&g_load_chord_pending, false)) return true;
#ifndef TWINE_CONTROLS_NO_SDL
    if (!atomic_load(&g_overlay_open)) {
        twine_fallback_poll_emu_chords();
        return atomic_exchange(&g_load_chord_pending, false);
    }
#endif
    return false;
}

bool TwineControls_CheckQuickMenuChord(void) {
    if (atomic_exchange(&g_quick_menu_chord_pending, false)) {
        return true;
    }
#ifndef TWINE_CONTROLS_NO_SDL
    const uint32_t now_ms = controls_ticks_ms();
    const uint32_t last_poll = (uint32_t)atomic_load_explicit(&g_last_poll_ms, memory_order_acquire);
    if (atomic_load(&g_overlay_open) || (now_ms - last_poll) > 100u) {
        bool any_back = false;
        bool any_start = false;
        for (int i = 0; i < TWINE_MAX_PADS; i++) {
            if (g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) {
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_BACK)) any_back = true;
                if (SDL_GameControllerGetButton(g_controllers[i], SDL_CONTROLLER_BUTTON_START)) any_start = true;
            } else if (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i])) {
                int nb = SDL_JoystickNumButtons(g_raw_joysticks[i]);
                if (nb >= 8) {
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 6)) any_back = true;
                    if (SDL_JoystickGetButton(g_raw_joysticks[i], 7)) any_start = true;
                }
            }
        }
        bool eb = false, es = false;
        lock_chord();
        twine_step_quick_menu_chord(any_back, any_start, now_ms, &eb, &es);
        unlock_chord();
        return atomic_exchange(&g_quick_menu_chord_pending, false);
    }
#endif
    return false;
}

void TwineControls_Init(void) {
    memset(g_pad_state, 0, sizeof(g_pad_state));
    memset(g_last_xbox, 0, sizeof(g_last_xbox));
    memset(g_kb_state, 0, sizeof(g_kb_state));
    memset(g_raw_key_down, 0, sizeof(g_raw_key_down));
    memset(g_raw_mouse_btn_down, 0, sizeof(g_raw_mouse_btn_down));
    TwineControls_InitDefaultKbmBindings(g_active_kbm_bindings);
    lock_modern();
    memset(&g_modern_state, 0, sizeof(g_modern_state));
    g_modern_state.mouse_norm_x = 0.5f;
    g_modern_state.mouse_norm_y = 0.5f;
    unlock_modern();
    memset(g_prev_kbm_actions, 0, sizeof(g_prev_kbm_actions));
    memset(g_prev_ctrl_actions, 0, sizeof(g_prev_ctrl_actions));
    g_capture_action = -1;
    g_ctrl_capture_action = -1;
    memset(g_ctrl_capture_baseline, 0, sizeof(g_ctrl_capture_baseline));
    g_external_capture_active = false;
#ifndef TWINE_CONTROLS_NO_SDL
    g_chord_state = TWINE_QM_CHORD_IDLE;
    g_chord_tap_btn = 0;
    g_chord_tap_until_ms = 0u;
#endif
    atomic_store(&g_quick_menu_chord_pending, false);
    atomic_store(&g_ff_chord_pending, false);
    atomic_store(&g_save_chord_pending, false);
    atomic_store(&g_load_chord_pending, false);
#ifndef TWINE_CONTROLS_NO_SDL
    g_chord_prev_r3 = false;
    g_chord_prev_rb = false;
    g_chord_prev_lb = false;
    g_chord_suppress_r3 = false;
    g_chord_suppress_rb = false;
    g_chord_suppress_lb = false;
    g_ff_chord_last_ms = 0u;
    g_save_chord_last_ms = 0u;
    g_load_chord_last_ms = 0u;
#endif

#ifndef TWINE_CONTROLS_NO_SDL
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        g_controllers[i] = NULL;
        g_raw_joysticks[i] = NULL;
        g_pad_state[i].errnum = (i == 0) ? 0 : 1;
    }
    int n = SDL_NumJoysticks();
    int slot = 0;
    for (int i = 0; i < n && slot < TWINE_MAX_PADS; i++) {
        if (SDL_IsGameController(i)) {
            g_controllers[slot] = SDL_GameControllerOpen(i);
            if (g_controllers[slot]) {
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
    for (int i = 0; i < n && slot < TWINE_MAX_PADS; i++) {
        if (!SDL_IsGameController(i)) {
            SDL_Joystick *raw = NULL;
            if (twine_joystick_looks_like_gamepad_open(i, &raw) && raw) {
                g_raw_joysticks[slot] = raw;
                g_pad_state[slot].errnum = 0;
                slot++;
            }
        }
    }
#endif
    atomic_store(&g_overlay_open, false);
    g_mouse_move_accum = 0.0f;
    g_mouse_accum_start_ms = 0u;
    atomic_store(&g_active_device,
                 TwineControls_HasAnyConnectedController() ? TWINE_INPUT_DEVICE_CONTROLLER : TWINE_INPUT_DEVICE_MKB);
}

void TwineControls_SetOverlayOpen(bool open) {
    atomic_store(&g_overlay_open, open);
    if (open) {
        g_mouse_move_accum = 0.0f;
    }
}

void TwineControls_SetActiveInputDevice(TwineInputDevice device) {
    int prev = atomic_exchange(&g_active_device, (int)device);
    if (prev != (int)device) {
        g_mouse_move_accum = 0.0f;
        TwineControls_FlushMouseDelta();
    }
}

TwineInputDevice TwineControls_GetActiveInputDevice(void) {
    return (TwineInputDevice)atomic_load(&g_active_device);
}

void TwineControls_NoteControllerActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    TwineControls_SetActiveInputDevice(TWINE_INPUT_DEVICE_CONTROLLER);
}

void TwineControls_NoteMkbActivity(void) {
    if (atomic_load(&g_overlay_open)) return;
    TwineControls_SetActiveInputDevice(TWINE_INPUT_DEVICE_MKB);
}

TwineControlProfile TwineControls_GetEffectiveProfile(const TwineControlConfig *cfg) {
    if (!cfg) {
        return (TwineControls_GetActiveInputDevice() == TWINE_INPUT_DEVICE_MKB)
            ? TWINE_PROFILE_MKB
            : TWINE_PROFILE_MODERN;
    }
    if (cfg->custom_controls || stricmp_ascii(cfg->profile_name, "Custom") == 0) {
        return TWINE_PROFILE_CUSTOM;
    }
    if (TwineControls_GetActiveInputDevice() == TWINE_INPUT_DEVICE_MKB) {
        return TWINE_PROFILE_MKB;
    }
    return cfg->classic_controls ? TWINE_PROFILE_CLASSIC : TWINE_PROFILE_MODERN;
}

const char *TwineControls_ActiveModeDisplayName(const TwineControlConfig *cfg) {
    TwineControlProfile eff = TwineControls_GetEffectiveProfile(cfg);
    switch (eff) {
    case TWINE_PROFILE_CUSTOM:  return "Custom";
    case TWINE_PROFILE_MKB:     return "MKB (Mouse & Keyboard)";
    case TWINE_PROFILE_CLASSIC: return "Classic (Controller)";
    case TWINE_PROFILE_MODERN:
    default:                    return "Modern (Controller)";
    }
}

void TwineControls_Shutdown(void) {
#ifndef TWINE_CONTROLS_NO_SDL
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        if (g_controllers[i]) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i]) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
#endif
}

void TwineControls_SetKeyboardBit(int key_action, bool pressed) {
    if (key_action >= 0 && key_action < TWINE_KB_COUNT) {
        g_kb_state[key_action] = pressed;
    }
}

void TwineControls_SetKeyScancode(int scancode, bool pressed) {
    if (scancode >= 0 && scancode < 512) {
        g_raw_key_down[scancode] = pressed ? 1 : 0;
        if (pressed && scancode > 0 && !is_hotkey_scancode(scancode)) {
            TwineControls_NoteMkbActivity();
        }
    }
}

void TwineControls_WindowToVirtualUI(float mx, float my, int win_w, int win_h, float *out_vx, float *out_vy) {
    float vx = 160.0f;
    float vy = 120.0f;
    if (win_w > 0 && win_h > 0) {
        const float fw = (float)win_w;
        const float fh = (float)win_h;
        const float aspect = fw / fh;
        const float base_aspect = 4.0f / 3.0f;
        if (aspect > (base_aspect + 0.001f)) {
            const float box_w = fh * base_aspect;
            const float box_x = (fw - box_w) * 0.5f;
            vx = ((mx - box_x) / box_w) * 320.0f;
            vy = (my / fh) * 240.0f;
        } else if (aspect < (base_aspect - 0.001f)) {
            const float box_h = fw / base_aspect;
            const float box_y = (fh - box_h) * 0.5f;
            vx = (mx / fw) * 320.0f;
            vy = ((my - box_y) / box_h) * 240.0f;
        } else {
            vx = (mx / fw) * 320.0f;
            vy = (my / fh) * 240.0f;
        }
    }
    if (out_vx) *out_vx = vx;
    if (out_vy) *out_vy = vy;
}

bool TwineControls_ShouldCaptureRelativeMouse(TwineControlProfile profile,
                                              bool overlay_open,
                                              bool window_focused,
                                              bool in_fps_gameplay,
                                              bool in_any_menu) {
    return (profile == TWINE_PROFILE_MKB) &&
           !overlay_open &&
           window_focused &&
           in_fps_gameplay &&
           !in_any_menu;
}

void TwineControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y) {
    float abs_delta = fabsf(dx) + fabsf(dy);
    if (!atomic_load(&g_overlay_open) && abs_delta > 0.0f) {
        if (abs_delta >= 3.0f) {
            g_mouse_move_accum = 0.0f;
            TwineControls_NoteMkbActivity();
        } else {
            uint32_t now = controls_ticks_ms();
            if (g_mouse_move_accum <= 0.0f || (now - g_mouse_accum_start_ms) > 250u) {
                g_mouse_move_accum = 0.0f;
                g_mouse_accum_start_ms = now;
            }
            g_mouse_move_accum += abs_delta;
            if (g_mouse_move_accum >= 6.0f) {
                g_mouse_move_accum = 0.0f;
                TwineControls_NoteMkbActivity();
            }
        }
    }
    lock_modern();
    g_modern_state.mouse_dx += dx;
    g_modern_state.mouse_dy += dy;
    if (norm_x >= 0.0f && norm_x <= 1.0f) g_modern_state.mouse_norm_x = norm_x;
    if (norm_y >= 0.0f && norm_y <= 1.0f) g_modern_state.mouse_norm_y = norm_y;
    unlock_modern();
}

void TwineControls_FeedMousePosition(float mx, float my, int win_w, int win_h) {
    float vx = 160.0f;
    float vy = 120.0f;
    TwineControls_WindowToVirtualUI(mx, my, win_w, win_h, &vx, &vy);
    float nx = (win_w > 0) ? (mx / (float)win_w) : 0.5f;
    float ny = (win_h > 0) ? (my / (float)win_h) : 0.5f;
    if (nx < 0.0f) nx = 0.0f;
    if (nx > 1.0f) nx = 1.0f;
    if (ny < 0.0f) ny = 0.0f;
    if (ny > 1.0f) ny = 1.0f;
    lock_modern();
    g_modern_state.mouse_norm_x = nx;
    g_modern_state.mouse_norm_y = ny;
    g_modern_state.mouse_ui_x = vx;
    g_modern_state.mouse_ui_y = vy;
    g_modern_state.mouse_ui_valid = true;
    unlock_modern();
}

void TwineControls_FlushMouseDelta(void) {
    lock_modern();
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    unlock_modern();
}

void TwineControls_FeedMouseButton(int button, bool pressed) {
    if (pressed) {
        TwineControls_NoteMkbActivity();
    }
    lock_modern();
    if (button >= 1 && button < 8) {
        g_raw_mouse_btn_down[button] = pressed;
    }
    if (button == 1) {
        g_modern_state.mouse_lmb_held = pressed;
        if (pressed && !g_prev_lmb) {
            g_modern_state.menu_accept_edge = true;
        }
        g_prev_lmb = pressed;
    } else if (button == 3) {
        g_modern_state.mouse_rmb_held = pressed;
        if (pressed && !g_prev_rmb) {
            g_modern_state.menu_back_edge = true;
        }
        g_prev_rmb = pressed;
    }
    unlock_modern();
}

void TwineControls_FeedMouseWheel(int wheel_y) {
    if (wheel_y == 0) return;
    TwineControls_NoteMkbActivity();
    int dir = (wheel_y > 0) ? 1 : -1;
    lock_modern();
    g_modern_state.menu_wheel_delta += dir;
    if (g_active_kbm_bindings[TWINE_KBM_NEXT_WEAPON].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_NEXT_WEAPON].code == dir) {
        g_modern_state.weapon_cycle_delta += 1;
    }
    if (g_active_kbm_bindings[TWINE_KBM_PREV_WEAPON].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_PREV_WEAPON].code == dir) {
        g_modern_state.weapon_cycle_delta -= 1;
    }
    if (g_active_kbm_bindings[TWINE_KBM_NEXT_GADGET].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_NEXT_GADGET].code == dir) {
        g_modern_state.gadget_cycle_delta += 1;
    }
    if (g_active_kbm_bindings[TWINE_KBM_PREV_GADGET].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_PREV_GADGET].code == dir) {
        g_modern_state.gadget_cycle_delta -= 1;
    }
    if (g_active_kbm_bindings[TWINE_KBM_SWAP_WEAPON_GADGET].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_SWAP_WEAPON_GADGET].code == dir) {
        g_modern_state.swap_weapon_gadget_edge = true;
    }
    if (g_active_kbm_bindings[TWINE_KBM_PUNCH].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_PUNCH].code == dir) {
        g_modern_state.punch_edge = true;
    }
    if (g_active_kbm_bindings[TWINE_KBM_OBJECTIVES].type == TWINE_KBM_WHEEL &&
        g_active_kbm_bindings[TWINE_KBM_OBJECTIVES].code == dir) {
        g_modern_state.objectives_edge = true;
    }
    unlock_modern();
}

void TwineControls_FeedIntroKey(int scancode, bool is_repeat) {
    bool is_mod_or_fn =
        (scancode >= 224 && scancode <= 231) ||
        (scancode >= 58 && scancode <= 69) ||
        (scancode >= 104 && scancode <= 115);
    if (!is_repeat && !is_mod_or_fn && scancode > 0) {
        lock_modern();
        g_modern_state.intro_skip_edge = true;
        unlock_modern();
    }
}

void TwineControls_BeginCapture(int kb_action) {
    if (kb_action < 0 || kb_action >= TWINE_KB_COUNT) return;
    g_capture_action = kb_action;
    TwineRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);
    memcpy(g_capture_gc_baseline, snap.gc_axes, sizeof(g_capture_gc_baseline));
    memcpy(g_capture_joy_baseline, snap.joy_axes, sizeof(g_capture_joy_baseline));
}

void TwineControls_CancelCapture(void) {
    g_capture_action = -1;
}

bool TwineControls_IsCapturing(int *out_kb_action) {
    if (out_kb_action) *out_kb_action = g_capture_action;
    return g_capture_action >= 0 || g_ctrl_capture_action >= 0 || g_external_capture_active;
}

void TwineControls_SetExternalCaptureActive(bool active) {
    g_external_capture_active = active;
}

bool TwineControls_PollCapture(TwineControlConfig *cfg) {
    if (!cfg || g_capture_action < 0 || g_capture_action >= TWINE_KB_COUNT) {
        return false;
    }

    TwineRawControllerSnapshot snap;
    sample_raw_controller(0, &snap);

    /* Escape cancels capture cleanly */
    if (snap.key_down[TWINE_SC_ESCAPE]) {
        g_capture_action = -1;
        return false;
    }

    TwineCustomBinding found = { TWINE_BIND_NONE, 0, 0 };
    bool matched = false;

    for (int b = 0; b < 24 && !matched; b++) {
        if (snap.gc_buttons[b]) {
            found = (TwineCustomBinding){ TWINE_BIND_GC_BUTTON, b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 8 && !matched; a++) {
        float v = snap.gc_axes[a];
        float base = g_capture_gc_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (TwineCustomBinding){ TWINE_BIND_GC_AXIS, a, (v < 0.0f) ? -1 : +1 };
            matched = true;
        }
    }
    for (int h = 0; h < 4 && !matched; h++) {
        if (snap.joy_hats[h] != 0) {
            int8_t dir = (int8_t)(snap.joy_hats[h] & 0x0Fu);
            if (dir & 1) dir = 1;
            else if (dir & 2) dir = 2;
            else if (dir & 4) dir = 4;
            else if (dir & 8) dir = 8;
            if (dir != 0) {
                found = (TwineCustomBinding){ TWINE_BIND_JOY_HAT, h, dir };
                matched = true;
            }
        }
    }
    for (int b = 0; b < 32 && !matched; b++) {
        if (snap.joy_buttons[b]) {
            found = (TwineCustomBinding){ TWINE_BIND_JOY_BUTTON, b, 0 };
            matched = true;
        }
    }
    for (int a = 0; a < 16 && !matched; a++) {
        float v = snap.joy_axes[a];
        float base = g_capture_joy_baseline[a];
        if (fabsf(v) >= 0.65f && fabsf(v - base) >= 0.40f) {
            found = (TwineCustomBinding){ TWINE_BIND_JOY_AXIS, a, (v < 0.0f) ? -1 : +1 };
            matched = true;
        }
    }
    for (int k = 4; k < 512 && !matched; k++) {
        if (k == TWINE_SC_ESCAPE) continue;
        if (snap.key_down[k]) {
            found = (TwineCustomBinding){ TWINE_BIND_KEY, k, 0 };
            matched = true;
        }
    }

    if (matched) {
        cfg->custom_bindings[g_capture_action] = found;
        g_capture_action = -1;
        return true;
    }
    return false;
}

static bool is_pad_input_down(const TwineXboxInput *xb, uint8_t input_id, float trig_thresh) {
    if (!xb) return false;
    switch (input_id) {
    case TWINE_PAD_A:          return xb->a;
    case TWINE_PAD_B:          return xb->b;
    case TWINE_PAD_X:          return xb->x;
    case TWINE_PAD_Y:          return xb->y;
    case TWINE_PAD_LB:         return xb->lb;
    case TWINE_PAD_RB:         return xb->rb;
    case TWINE_PAD_LT:         return xb->lt >= trig_thresh;
    case TWINE_PAD_RT:         return xb->rt >= trig_thresh;
    case TWINE_PAD_L3:         return xb->l3;
    case TWINE_PAD_R3:         return xb->r3;
    case TWINE_PAD_BACK:       return xb->back_select;
    case TWINE_PAD_START:      return xb->start;
    case TWINE_PAD_DPAD_UP:    return xb->dpad_up;
    case TWINE_PAD_DPAD_DOWN:  return xb->dpad_down;
    case TWINE_PAD_DPAD_LEFT:  return xb->dpad_left;
    case TWINE_PAD_DPAD_RIGHT: return xb->dpad_right;
    case TWINE_PAD_NONE:
    default:                   return false;
    }
}

static bool sample_port0_xbox_for_capture(TwineXboxInput *out) {
    memset(out, 0, sizeof(*out));
#ifndef TWINE_CONTROLS_NO_SDL
    if (g_controllers[0] && SDL_GameControllerGetAttached(g_controllers[0])) {
        SDL_GameController *gc = g_controllers[0];
        out->a = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A) != 0;
        out->b = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B) != 0;
        out->x = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) != 0;
        out->y = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_Y) != 0;
        out->lb = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
        out->rb = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
        out->back_select = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK) != 0;
        out->start = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START) != 0;
        out->l3 = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSTICK) != 0;
        out->r3 = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSTICK) != 0;
        out->dpad_up = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
        out->dpad_down = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
        out->dpad_left = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
        out->dpad_right = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;
        out->lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
        out->rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
        return true;
    }
    if (g_raw_joysticks[0] && SDL_JoystickGetAttached(g_raw_joysticks[0])) {
        twine_read_raw_joystick_to_xbox(g_raw_joysticks[0], out);
        return true;
    }
#endif
    *out = g_last_xbox[0];
    return false;
}

void TwineControls_BeginCtrlActionCapture(int ctrl_action) {
    if (ctrl_action < 0 || ctrl_action >= TWINE_CTRL_ACTION_COUNT) return;
    g_ctrl_capture_action = ctrl_action;
    TwineXboxInput xb;
    sample_port0_xbox_for_capture(&xb);
    for (int id = TWINE_PAD_A; id <= TWINE_PAD_DPAD_RIGHT; id++) {
        g_ctrl_capture_baseline[id] = is_pad_input_down(&xb, (uint8_t)id, 0.45f);
    }
}

void TwineControls_CancelCtrlActionCapture(void) {
    g_ctrl_capture_action = -1;
}

bool TwineControls_IsCapturingCtrlAction(int *out_ctrl_action) {
    if (out_ctrl_action) *out_ctrl_action = g_ctrl_capture_action;
    return g_ctrl_capture_action >= 0;
}

bool TwineControls_PollCtrlActionCapture(TwineControlConfig *cfg) {
    if (!cfg || g_ctrl_capture_action < 0 || g_ctrl_capture_action >= TWINE_CTRL_ACTION_COUNT) {
        return false;
    }
    if (g_raw_key_down[TWINE_SC_ESCAPE]) {
        g_ctrl_capture_action = -1;
        return false;
    }
    TwineXboxInput xb;
    sample_port0_xbox_for_capture(&xb);
    for (int id = TWINE_PAD_A; id <= TWINE_PAD_DPAD_RIGHT; id++) {
        bool down = is_pad_input_down(&xb, (uint8_t)id, 0.45f);
        if (!down) {
            g_ctrl_capture_baseline[id] = false;
        } else if (!g_ctrl_capture_baseline[id]) {
            cfg->ctrl_bindings[g_ctrl_capture_action] = (uint8_t)id;
            g_ctrl_capture_action = -1;
            return true;
        }
    }
    return false;
}

void TwineControls_ApplyModernXboxToModernState(const TwineXboxInput *xb,
                                                const TwineControlConfig *cfg,
                                                TwineModernInputState *inout_state) {
    if (!xb || !inout_state) return;
    TwineControlConfig local_cfg;
    if (!cfg) {
        TwineControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }
    uint8_t default_binds[TWINE_CTRL_ACTION_COUNT];
    const uint8_t *binds = cfg->ctrl_bindings;
    bool any_bound = false;
    for (int i = 0; i < TWINE_CTRL_ACTION_COUNT; i++) {
        if (binds[i] != TWINE_PAD_NONE) {
            any_bound = true;
            break;
        }
    }
    if (!any_bound) {
        TwineControls_InitDefaultCtrlBindings(default_binds);
        binds = default_binds;
    }

    float dz = (cfg->stick_deadzone >= 0.0f && cfg->stick_deadzone < 0.90f) ? cfg->stick_deadzone : 0.15f;
    float tt = (cfg->trigger_threshold >= 0.0f && cfg->trigger_threshold < 0.95f) ? cfg->trigger_threshold : 0.25f;

    TwineControls_ApplyRadialDeadzone(xb->lx, xb->ly, dz, &inout_state->move_x, &inout_state->move_y);
    TwineControls_ApplyRadialDeadzone(xb->rx, xb->ry, dz, &inout_state->right_stick_x, &inout_state->right_stick_y);

    bool act_down[TWINE_CTRL_ACTION_COUNT];
    for (int i = 0; i < TWINE_CTRL_ACTION_COUNT; i++) {
        act_down[i] = is_pad_input_down(xb, binds[i], tt);
    }

    inout_state->fire_held = act_down[TWINE_CTRL_SHOOT];
    inout_state->aim_held = act_down[TWINE_CTRL_AIM_ZOOM];
    inout_state->jump_held = act_down[TWINE_CTRL_JUMP];
    inout_state->crouch_held = act_down[TWINE_CTRL_CROUCH];
    inout_state->use_held = act_down[TWINE_CTRL_USE];
    inout_state->reload_held = act_down[TWINE_CTRL_RELOAD];
    inout_state->pause_held = act_down[TWINE_CTRL_PAUSE];
    inout_state->punch_held = act_down[TWINE_CTRL_PUNCH];
    inout_state->zoom_in_held = xb->dpad_up;
    inout_state->zoom_out_held = xb->dpad_down;
    inout_state->weapon_cycle_on_dpad_ud =
        (binds[TWINE_CTRL_NEXT_WEAPON] == TWINE_PAD_DPAD_UP ||
         binds[TWINE_CTRL_NEXT_WEAPON] == TWINE_PAD_DPAD_DOWN ||
         binds[TWINE_CTRL_PREV_WEAPON] == TWINE_PAD_DPAD_UP ||
         binds[TWINE_CTRL_PREV_WEAPON] == TWINE_PAD_DPAD_DOWN);
    inout_state->gadget_cycle_on_dpad_ud =
        (binds[TWINE_CTRL_NEXT_GADGET] == TWINE_PAD_DPAD_UP ||
         binds[TWINE_CTRL_NEXT_GADGET] == TWINE_PAD_DPAD_DOWN ||
         binds[TWINE_CTRL_PREV_GADGET] == TWINE_PAD_DPAD_UP ||
         binds[TWINE_CTRL_PREV_GADGET] == TWINE_PAD_DPAD_DOWN);

    if (act_down[TWINE_CTRL_OBJECTIVES] && !g_prev_ctrl_actions[TWINE_CTRL_OBJECTIVES]) {
        inout_state->objectives_edge = true;
    }
    if (act_down[TWINE_CTRL_NEXT_WEAPON] && !g_prev_ctrl_actions[TWINE_CTRL_NEXT_WEAPON]) {
        inout_state->weapon_cycle_delta += 1;
    }
    if (act_down[TWINE_CTRL_PREV_WEAPON] && !g_prev_ctrl_actions[TWINE_CTRL_PREV_WEAPON]) {
        inout_state->weapon_cycle_delta -= 1;
    }
    if (act_down[TWINE_CTRL_NEXT_GADGET] && !g_prev_ctrl_actions[TWINE_CTRL_NEXT_GADGET]) {
        inout_state->gadget_cycle_delta += 1;
    }
    if (act_down[TWINE_CTRL_PREV_GADGET] && !g_prev_ctrl_actions[TWINE_CTRL_PREV_GADGET]) {
        inout_state->gadget_cycle_delta -= 1;
    }
    if (act_down[TWINE_CTRL_SWAP_WEAPON_GADGET] && !g_prev_ctrl_actions[TWINE_CTRL_SWAP_WEAPON_GADGET]) {
        inout_state->swap_weapon_gadget_edge = true;
    }
    if (act_down[TWINE_CTRL_PUNCH] && !g_prev_ctrl_actions[TWINE_CTRL_PUNCH]) {
        inout_state->punch_edge = true;
    }

    for (int i = 0; i < TWINE_CTRL_ACTION_COUNT; i++) {
        g_prev_ctrl_actions[i] = act_down[i];
    }
}

void TwineControls_Poll(const TwineControlConfig *cfg) {
#ifndef TWINE_CONTROLS_NO_SDL
    atomic_store_explicit(&g_last_poll_ms, (unsigned int)controls_ticks_ms(), memory_order_release);
    int n = SDL_NumJoysticks();
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        if (g_controllers[i] && !SDL_GameControllerGetAttached(g_controllers[i])) {
            SDL_GameControllerClose(g_controllers[i]);
            g_controllers[i] = NULL;
        }
        if (g_raw_joysticks[i] && !SDL_JoystickGetAttached(g_raw_joysticks[i])) {
            SDL_JoystickClose(g_raw_joysticks[i]);
            g_raw_joysticks[i] = NULL;
        }
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int j = 0; j < n; j++) {
            const bool is_gc = (SDL_IsGameController(j) == SDL_TRUE);
            if ((pass == 0 && !is_gc) || (pass == 1 && is_gc)) {
                continue;
            }
            bool already = false;
            SDL_JoystickID jid = SDL_JoystickGetDeviceInstanceID(j);
            for (int i = 0; i < TWINE_MAX_PADS; i++) {
                SDL_Joystick *joy = NULL;
                if (g_controllers[i]) joy = SDL_GameControllerGetJoystick(g_controllers[i]);
                else if (g_raw_joysticks[i]) joy = g_raw_joysticks[i];
                if (joy && SDL_JoystickInstanceID(joy) == jid) {
                    already = true;
                    break;
                }
            }
            if (!already) {
                if (is_gc && !g_controllers[0] && g_raw_joysticks[0]) {
                    for (int k = 1; k < TWINE_MAX_PADS; k++) {
                        if (!g_controllers[k] && !g_raw_joysticks[k]) {
                            twine_swap_pad_slots(0, k);
                            break;
                        }
                    }
                }
                for (int i = 0; i < TWINE_MAX_PADS; i++) {
                    if (!g_controllers[i] && !g_raw_joysticks[i]) {
                        if (is_gc) {
                            g_controllers[i] = SDL_GameControllerOpen(j);
                        } else {
                            SDL_Joystick *raw = NULL;
                            if (twine_joystick_looks_like_gamepad_open(j, &raw) && raw) {
                                g_raw_joysticks[i] = raw;
                            }
                        }
                        break;
                    }
                }
            }
        }
    }
#endif

    TwineControlConfig local_cfg;
    if (!cfg) {
        TwineControls_InitDefaultConfig(&local_cfg);
        cfg = &local_cfg;
    }

#ifndef TWINE_CONTROLS_NO_SDL
    {
        const float trig_act = fmaxf(cfg->trigger_threshold, 0.30f);
        const float stick_act = fmaxf(cfg->stick_deadzone + 0.12f, 0.30f);
        const bool slot0_active = twine_slot_has_activity(0, trig_act, stick_act);
        bool any_pad_active = slot0_active;
        for (int i = 1; i < TWINE_MAX_PADS; i++) {
            if (twine_slot_has_activity(i, trig_act, stick_act)) {
                any_pad_active = true;
                if (!slot0_active) {
                    twine_swap_pad_slots(0, i);
                }
                break;
            }
        }
        if (!atomic_load(&g_overlay_open) && any_pad_active) {
            TwineControls_NoteControllerActivity();
        }
    }
#endif

    TwineControlProfile prof = TwineControls_GetEffectiveProfile(cfg);

    for (int p = 0; p < TWINE_MAX_PADS; p++) {
        TwineXboxInput xb;
        memset(&xb, 0, sizeof(xb));

#ifndef TWINE_CONTROLS_NO_SDL
        SDL_GameController *gc = g_controllers[p];
        if (gc && SDL_GameControllerGetAttached(gc)) {
            xb.a           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_A) != 0;
            xb.b           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_B) != 0;
            xb.x           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_X) != 0;
            xb.y           = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_Y) != 0;
            xb.lb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSHOULDER) != 0;
            xb.rb          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) != 0;
            xb.back_select = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_BACK) != 0;
            xb.start       = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_START) != 0;
            xb.l3          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_LEFTSTICK) != 0;
            xb.r3          = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_RIGHTSTICK) != 0;
            xb.dpad_up     = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_UP) != 0;
            xb.dpad_down   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_DOWN) != 0;
            xb.dpad_left   = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_LEFT) != 0;
            xb.dpad_right  = SDL_GameControllerGetButton(gc, SDL_CONTROLLER_BUTTON_DPAD_RIGHT) != 0;

            xb.lt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERLEFT) / 32767.0f;
            xb.rt = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_TRIGGERRIGHT) / 32767.0f;
            xb.lx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            xb.ly = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            xb.rx = (float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTX) / 32767.0f;
            xb.ry = -(float)SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_RIGHTY) / 32767.0f;
        } else if (g_raw_joysticks[p] && SDL_JoystickGetAttached(g_raw_joysticks[p])) {
            twine_read_raw_joystick_to_xbox(g_raw_joysticks[p], &xb);
        }
        if (p == 0) {
            bool eb = false, es = false;
            bool er3 = xb.r3, erb = xb.rb, elb = xb.lb;
            const uint32_t now_ms = controls_ticks_ms();
            lock_chord();
            twine_step_quick_menu_chord(xb.back_select, xb.start, now_ms, &eb, &es);
            twine_step_emu_chords(xb.back_select, xb.r3, xb.rb, xb.lb, now_ms, &eb, &er3, &erb, &elb);
            unlock_chord();
            xb.back_select = eb;
            xb.start = es;
            xb.r3 = er3;
            xb.rb = erb;
            xb.lb = elb;
        } else if (xb.back_select && (xb.start || xb.r3 || xb.rb || xb.lb)) {
            const uint32_t now_ms = controls_ticks_ms();
            const bool trig_start = xb.start;
            const bool trig_r3 = xb.r3;
            const bool trig_rb = xb.rb;
            const bool trig_lb = xb.lb;
            xb.back_select = false;
            lock_chord();
            g_chord_state = TWINE_QM_CHORD_LATCHED;
            if (trig_start) {
                xb.start = false;
                if ((now_ms - g_quick_menu_last_trigger_ms) >= 400u) {
                    g_quick_menu_last_trigger_ms = now_ms;
                    atomic_store(&g_quick_menu_chord_pending, true);
                    fprintf(stderr, "[QuickMenu] Select+Start chord triggered (pad %d)\n", p);
                }
            } else if (!atomic_load(&g_overlay_open) && (g_capture_action < 0 && g_ctrl_capture_action < 0 && !g_external_capture_active)) {
                if (trig_r3) {
                    xb.r3 = false;
                    if ((now_ms - g_ff_chord_last_ms) >= 250u) {
                        g_ff_chord_last_ms = now_ms;
                        atomic_store(&g_ff_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+R3 chord triggered (pad %d)\n", p);
                    }
                }
                if (trig_rb) {
                    xb.rb = false;
                    if ((now_ms - g_save_chord_last_ms) >= 350u) {
                        g_save_chord_last_ms = now_ms;
                        atomic_store(&g_save_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+R1 chord triggered (pad %d)\n", p);
                    }
                }
                if (trig_lb) {
                    xb.lb = false;
                    if ((now_ms - g_load_chord_last_ms) >= 350u) {
                        g_load_chord_last_ms = now_ms;
                        atomic_store(&g_load_chord_pending, true);
                        fprintf(stderr, "[Hotkeys] Select+L1 chord triggered (pad %d)\n", p);
                    }
                }
            }
            unlock_chord();
        }
#endif

        /* Merge keyboard fallback on Port 0 only for Custom mode */
        if (p == 0 && prof == TWINE_PROFILE_CUSTOM) {
            if (g_kb_state[TWINE_KB_A])       xb.a = true;
            if (g_kb_state[TWINE_KB_B])       xb.x = true;
            if (g_kb_state[TWINE_KB_C_RIGHT]) xb.b = true;
            if (g_kb_state[TWINE_KB_C_LEFT])  xb.y = true;
            if (g_kb_state[TWINE_KB_C_UP])    xb.lb = true;
            if (g_kb_state[TWINE_KB_C_DOWN])  xb.rb = true;
            if (g_kb_state[TWINE_KB_Z])       xb.lt = 1.0f;
            if (g_kb_state[TWINE_KB_R])       xb.rt = 1.0f;
            if (g_kb_state[TWINE_KB_L])       xb.back_select = true;
            if (g_kb_state[TWINE_KB_START])   xb.start = true;
            if (g_kb_state[TWINE_KB_DPAD_UP])    xb.dpad_up = true;
            if (g_kb_state[TWINE_KB_DPAD_DOWN])  xb.dpad_down = true;
            if (g_kb_state[TWINE_KB_DPAD_LEFT])  xb.dpad_left = true;
            if (g_kb_state[TWINE_KB_DPAD_RIGHT]) xb.dpad_right = true;
            if (g_kb_state[TWINE_KB_STICK_LEFT])  xb.lx -= 1.0f;
            if (g_kb_state[TWINE_KB_STICK_RIGHT]) xb.lx += 1.0f;
            if (g_kb_state[TWINE_KB_STICK_UP])    xb.ly += 1.0f;
            if (g_kb_state[TWINE_KB_STICK_DOWN])  xb.ly -= 1.0f;
        }

        g_last_xbox[p] = xb;

        if (prof == TWINE_PROFILE_CUSTOM) {
            TwineRawControllerSnapshot snap;
            sample_raw_controller(p, &snap);
            TwineControls_MapCustomToN64(&snap, cfg, &g_pad_state[p]);
            if (p == 0) {
                /* Also allow legacy keyboard fallback bits without pulling Retro controller state */
                TwineXboxInput kb_only;
                memset(&kb_only, 0, sizeof(kb_only));
                kb_only.a = g_kb_state[TWINE_KB_A];
                kb_only.x = g_kb_state[TWINE_KB_B];
                kb_only.b = g_kb_state[TWINE_KB_C_RIGHT];
                kb_only.y = g_kb_state[TWINE_KB_C_LEFT];
                kb_only.lb = g_kb_state[TWINE_KB_C_UP];
                kb_only.rb = g_kb_state[TWINE_KB_C_DOWN];
                kb_only.lt = g_kb_state[TWINE_KB_Z] ? 1.0f : 0.0f;
                kb_only.rt = g_kb_state[TWINE_KB_R] ? 1.0f : 0.0f;
                kb_only.back_select = g_kb_state[TWINE_KB_L];
                kb_only.start = g_kb_state[TWINE_KB_START];
                kb_only.dpad_up = g_kb_state[TWINE_KB_DPAD_UP];
                kb_only.dpad_down = g_kb_state[TWINE_KB_DPAD_DOWN];
                kb_only.dpad_left = g_kb_state[TWINE_KB_DPAD_LEFT];
                kb_only.dpad_right = g_kb_state[TWINE_KB_DPAD_RIGHT];
                if (g_kb_state[TWINE_KB_STICK_LEFT])  kb_only.lx -= 1.0f;
                if (g_kb_state[TWINE_KB_STICK_RIGHT]) kb_only.lx += 1.0f;
                if (g_kb_state[TWINE_KB_STICK_UP])    kb_only.ly += 1.0f;
                if (g_kb_state[TWINE_KB_STICK_DOWN])  kb_only.ly -= 1.0f;
                TwineN64Pad kb_pad;
                TwineControls_MapXboxToN64(&kb_only, cfg, &kb_pad);
                g_pad_state[0].buttons |= kb_pad.buttons;
                if (g_pad_state[0].stick_x == 0) g_pad_state[0].stick_x = kb_pad.stick_x;
                if (g_pad_state[0].stick_y == 0) g_pad_state[0].stick_y = kb_pad.stick_y;
            }
        } else if (prof == TWINE_PROFILE_MKB && p == 0) {
            TwineKbmBinding default_kbm[TWINE_KBM_ACTION_COUNT];
            const TwineKbmBinding *kb = cfg->kbm_bindings;
            bool any_kbm_bound = false;
            for (int i = 0; i < TWINE_KBM_ACTION_COUNT; i++) {
                if (kb[i].type != TWINE_KBM_NONE) {
                    any_kbm_bound = true;
                    break;
                }
            }
            if (!any_kbm_bound) {
                TwineControls_InitDefaultKbmBindings(default_kbm);
                kb = default_kbm;
            }
            memcpy(g_active_kbm_bindings, kb, sizeof(g_active_kbm_bindings));

            bool kbm_down[TWINE_KBM_ACTION_COUNT];
            for (int i = 0; i < TWINE_KBM_ACTION_COUNT; i++) {
                if (kb[i].type == TWINE_KBM_KEY && kb[i].code >= 0 && kb[i].code < 512) {
                    kbm_down[i] = (g_raw_key_down[kb[i].code] != 0);
                } else if (kb[i].type == TWINE_KBM_MOUSE_BTN && kb[i].code >= 1 && kb[i].code < 8) {
                    kbm_down[i] = g_raw_mouse_btn_down[kb[i].code];
                } else {
                    kbm_down[i] = false;
                }
            }

            float mx = (kbm_down[TWINE_KBM_STRAFE_RIGHT] ? 1.0f : 0.0f) - (kbm_down[TWINE_KBM_STRAFE_LEFT] ? 1.0f : 0.0f);
            float my = (kbm_down[TWINE_KBM_MOVE_FORWARD] ? 1.0f : 0.0f) - (kbm_down[TWINE_KBM_MOVE_BACKWARD] ? 1.0f : 0.0f);
            float len = sqrtf(mx * mx + my * my);
            if (len > 1.0f) {
                mx /= len;
                my /= len;
            }
            TwineN64Pad mkb_pad;
            memset(&mkb_pad, 0, sizeof(mkb_pad));
            mkb_pad.stick_x = (int8_t)lroundf(mx * (float)TWINE_N64_STICK_MAX);
            mkb_pad.stick_y = (int8_t)lroundf(my * (float)TWINE_N64_STICK_MAX);
            if (g_raw_key_down[TWINE_SC_UP])     mkb_pad.buttons |= TWINE_N64_DPAD_UP;
            if (g_raw_key_down[TWINE_SC_DOWN])   mkb_pad.buttons |= TWINE_N64_DPAD_DOWN;
            if (g_raw_key_down[TWINE_SC_LEFT])   mkb_pad.buttons |= TWINE_N64_DPAD_LEFT;
            if (g_raw_key_down[TWINE_SC_RIGHT])  mkb_pad.buttons |= TWINE_N64_DPAD_RIGHT;
            if (g_raw_key_down[TWINE_SC_RETURN]) mkb_pad.buttons |= TWINE_N64_A | TWINE_N64_START;
            if (kbm_down[TWINE_KBM_PAUSE] || g_raw_key_down[TWINE_SC_ESCAPE]) mkb_pad.buttons |= TWINE_N64_START;
            g_pad_state[0] = mkb_pad;

            lock_modern();
            g_modern_state.move_x = mx;
            g_modern_state.move_y = my;
            g_modern_state.right_stick_x = 0.0f;
            g_modern_state.right_stick_y = 0.0f;
            g_modern_state.fire_held = kbm_down[TWINE_KBM_SHOOT];
            g_modern_state.aim_held = kbm_down[TWINE_KBM_AIM_ZOOM];
            g_modern_state.jump_held = kbm_down[TWINE_KBM_JUMP];
            g_modern_state.crouch_held = kbm_down[TWINE_KBM_CROUCH];
            g_modern_state.use_held = kbm_down[TWINE_KBM_USE];
            g_modern_state.reload_held = kbm_down[TWINE_KBM_RELOAD];
            g_modern_state.pause_held = kbm_down[TWINE_KBM_PAUSE];
            g_modern_state.punch_held = kbm_down[TWINE_KBM_PUNCH];
            g_modern_state.zoom_in_held = (g_raw_key_down[TWINE_SC_UP] != 0);
            g_modern_state.zoom_out_held = (g_raw_key_down[TWINE_SC_DOWN] != 0);
            g_modern_state.weapon_cycle_on_dpad_ud = false;

            if (kbm_down[TWINE_KBM_OBJECTIVES] && !g_prev_kbm_actions[TWINE_KBM_OBJECTIVES]) {
                g_modern_state.objectives_edge = true;
            }
            if (kbm_down[TWINE_KBM_NEXT_WEAPON] && !g_prev_kbm_actions[TWINE_KBM_NEXT_WEAPON]) {
                g_modern_state.weapon_cycle_delta += 1;
            }
            if (kbm_down[TWINE_KBM_PREV_WEAPON] && !g_prev_kbm_actions[TWINE_KBM_PREV_WEAPON]) {
                g_modern_state.weapon_cycle_delta -= 1;
            }
            if (kbm_down[TWINE_KBM_NEXT_GADGET] && !g_prev_kbm_actions[TWINE_KBM_NEXT_GADGET]) {
                g_modern_state.gadget_cycle_delta += 1;
            }
            if (kbm_down[TWINE_KBM_PREV_GADGET] && !g_prev_kbm_actions[TWINE_KBM_PREV_GADGET]) {
                g_modern_state.gadget_cycle_delta -= 1;
            }
            if (kbm_down[TWINE_KBM_SWAP_WEAPON_GADGET] && !g_prev_kbm_actions[TWINE_KBM_SWAP_WEAPON_GADGET]) {
                g_modern_state.swap_weapon_gadget_edge = true;
            }
            if (kbm_down[TWINE_KBM_PUNCH] && !g_prev_kbm_actions[TWINE_KBM_PUNCH]) {
                g_modern_state.punch_edge = true;
            }
            unlock_modern();
            memcpy(g_prev_kbm_actions, kbm_down, sizeof(g_prev_kbm_actions));
            memset(g_prev_ctrl_actions, 0, sizeof(g_prev_ctrl_actions));
        } else if (prof == TWINE_PROFILE_MODERN && p == 0) {
            TwineControlConfig modern_cfg = *cfg;
            modern_cfg.classic_controls = false;
            snprintf(modern_cfg.profile_name, sizeof(modern_cfg.profile_name), "%s", "Modern");
            TwineControls_MapXboxToN64(&xb, &modern_cfg, &g_pad_state[0]);

            lock_modern();
            TwineControls_ApplyModernXboxToModernState(&xb, &modern_cfg, &g_modern_state);
            unlock_modern();
            memset(g_prev_kbm_actions, 0, sizeof(g_prev_kbm_actions));
        } else {
            TwineControlConfig map_cfg = *cfg;
            if (prof == TWINE_PROFILE_CLASSIC) {
                map_cfg.classic_controls = true;
                snprintf(map_cfg.profile_name, sizeof(map_cfg.profile_name), "%s", "Classic");
            }
            TwineControls_MapXboxToN64(&xb, &map_cfg, &g_pad_state[p]);
            if (p == 0) {
                lock_modern();
                g_modern_state.right_stick_x = 0.0f;
                g_modern_state.right_stick_y = 0.0f;
                unlock_modern();
                memset(g_prev_kbm_actions, 0, sizeof(g_prev_kbm_actions));
                memset(g_prev_ctrl_actions, 0, sizeof(g_prev_ctrl_actions));
            }
        }
    }
}

void TwineControls_GetN64Pad(int port, TwineN64Pad *out) {
    if (!out) return;
    if (port < 0 || port >= TWINE_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        out->errnum = 1;
        return;
    }
    *out = g_pad_state[port];
}

void TwineControls_GetLastXboxInput(int port, TwineXboxInput *out) {
    if (!out) return;
    if (port < 0 || port >= TWINE_MAX_PADS) {
        memset(out, 0, sizeof(*out));
        return;
    }
    *out = g_last_xbox[port];
}

void TwineControls_PeekModernInput(TwineModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    unlock_modern();
}

void TwineControls_ConsumeModernInput(TwineModernInputState *out) {
    if (!out) return;
    lock_modern();
    *out = g_modern_state;
    g_modern_state.mouse_dx = 0.0f;
    g_modern_state.mouse_dy = 0.0f;
    g_modern_state.objectives_edge = false;
    g_modern_state.menu_accept_edge = false;
    g_modern_state.menu_back_edge = false;
    g_modern_state.intro_skip_edge = false;
    g_modern_state.swap_weapon_gadget_edge = false;
    g_modern_state.punch_edge = false;
    g_modern_state.weapon_cycle_delta = 0;
    g_modern_state.gadget_cycle_delta = 0;
    g_modern_state.menu_wheel_delta = 0;
    unlock_modern();
}

bool TwineControls_HasAnyConnectedController(void) {
#ifndef TWINE_CONTROLS_NO_SDL
    for (int i = 0; i < TWINE_MAX_PADS; i++) {
        if ((g_controllers[i] && SDL_GameControllerGetAttached(g_controllers[i])) ||
            (g_raw_joysticks[i] && SDL_JoystickGetAttached(g_raw_joysticks[i]))) {
            return true;
        }
    }
#endif
    return false;
}

void TwineControls_GetControllerName(int port, char *buf, int buf_size) {
    if (!buf || buf_size <= 0) return;
    buf[0] = '\0';
#ifndef TWINE_CONTROLS_NO_SDL
    if (port >= 0 && port < TWINE_MAX_PADS) {
        if (g_controllers[port] && SDL_GameControllerGetAttached(g_controllers[port])) {
            const char *name = SDL_GameControllerName(g_controllers[port]);
            snprintf(buf, (size_t)buf_size, "%s", (name && name[0]) ? name : "Gamepad");
            return;
        }
        if (g_raw_joysticks[port] && SDL_JoystickGetAttached(g_raw_joysticks[port])) {
            const char *name = SDL_JoystickName(g_raw_joysticks[port]);
            snprintf(buf, (size_t)buf_size, "%s (Generic HID/USB)", (name && name[0]) ? name : "Joystick");
            return;
        }
    }
#else
    (void)port;
#endif
    snprintf(buf, (size_t)buf_size, "%s", "None");
}

void TwineControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms) {
#ifndef TWINE_CONTROLS_NO_SDL
    if (port < 0 || port >= TWINE_MAX_PADS || !g_controllers[port]) return;
    uint16_t lo = (uint16_t)(clampf_unit(low_freq < 0.0f ? 0.0f : low_freq) * 65535.0f);
    uint16_t hi = (uint16_t)(clampf_unit(high_freq < 0.0f ? 0.0f : high_freq) * 65535.0f);
    SDL_GameControllerRumble(g_controllers[port], lo, hi, duration_ms);
#else
    (void)port; (void)low_freq; (void)high_freq; (void)duration_ms;
#endif
}
