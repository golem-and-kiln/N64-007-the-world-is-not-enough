#ifndef TWINE_PORT_CONTROLS_H
#define TWINE_PORT_CONTROLS_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Standard N64 Controller (OSContPad) button bitmasks */
#define TWINE_N64_A          0x8000u
#define TWINE_N64_B          0x4000u
#define TWINE_N64_Z          0x2000u
#define TWINE_N64_START      0x1000u
#define TWINE_N64_DPAD_UP    0x0800u
#define TWINE_N64_DPAD_DOWN  0x0400u
#define TWINE_N64_DPAD_LEFT  0x0200u
#define TWINE_N64_DPAD_RIGHT 0x0100u
#define TWINE_N64_L          0x0020u
#define TWINE_N64_R          0x0010u
#define TWINE_N64_C_UP       0x0008u
#define TWINE_N64_C_DOWN     0x0004u
#define TWINE_N64_C_LEFT     0x0002u
#define TWINE_N64_C_RIGHT    0x0001u

#define TWINE_N64_STICK_MAX  80
#define TWINE_MAX_PADS       4

/* Normalized Xbox / XInput / SDL GameController snapshot (+Y = Up, +X = Right) */
typedef struct TwineXboxInput {
    bool a;
    bool b;
    bool x;
    bool y;
    bool lb;
    bool rb;
    bool back_select;
    bool start;
    bool l3;
    bool r3;
    bool dpad_up;
    bool dpad_down;
    bool dpad_left;
    bool dpad_right;
    float lt; /* [0.0, 1.0] */
    float rt; /* [0.0, 1.0] */
    float lx; /* [-1.0, +1.0], + = Right */
    float ly; /* [-1.0, +1.0], + = Up */
    float rx; /* [-1.0, +1.0], + = Right */
    float ry; /* [-1.0, +1.0], + = Up */
} TwineXboxInput;

typedef struct TwineN64Pad {
    uint16_t buttons;
    int8_t stick_x; /* [-80, +80], + = Right */
    int8_t stick_y; /* [-80, +80], + = Up */
    uint8_t errnum;
} TwineN64Pad;

typedef enum TwineControlProfile {
    TWINE_PROFILE_CLASSIC = 0,
    TWINE_PROFILE_RETRO_N64 = 0,
    TWINE_PROFILE_MODERN = 1,
    TWINE_PROFILE_MKB = 2,
    TWINE_PROFILE_MOUSE_KEYBOARD = 2,
    TWINE_PROFILE_CUSTOM = 3,
    TWINE_PROFILE_COUNT = 4
} TwineControlProfile;

typedef enum TwineInputDevice {
    TWINE_INPUT_DEVICE_CONTROLLER = 0,
    TWINE_INPUT_DEVICE_MKB = 1
} TwineInputDevice;

/* Keyboard / Custom N64 action indices (18 core N64 controller inputs) */
enum {
    TWINE_KB_STICK_UP = 0,
    TWINE_KB_STICK_DOWN,
    TWINE_KB_STICK_LEFT,
    TWINE_KB_STICK_RIGHT,
    TWINE_KB_A,
    TWINE_KB_B,
    TWINE_KB_C_UP,
    TWINE_KB_C_DOWN,
    TWINE_KB_C_LEFT,
    TWINE_KB_C_RIGHT,
    TWINE_KB_Z,
    TWINE_KB_R,
    TWINE_KB_L,
    TWINE_KB_START,
    TWINE_KB_DPAD_UP,
    TWINE_KB_DPAD_DOWN,
    TWINE_KB_DPAD_LEFT,
    TWINE_KB_DPAD_RIGHT,
    TWINE_KB_COUNT
};

typedef enum TwineBindSourceType {
    TWINE_BIND_NONE = 0,
    TWINE_BIND_GC_BUTTON = 1,
    TWINE_BIND_GC_AXIS = 2,
    TWINE_BIND_JOY_BUTTON = 3,
    TWINE_BIND_JOY_AXIS = 4,
    TWINE_BIND_JOY_HAT = 5,
    TWINE_BIND_KEY = 6
} TwineBindSourceType;

/* Rebindable Modern Controller actions matching controls.action_bindings[] */
typedef enum TwineCtrlAction {
    TWINE_CTRL_SHOOT = 0,
    TWINE_CTRL_AIM_ZOOM = 1,
    TWINE_CTRL_JUMP = 2,
    TWINE_CTRL_CROUCH = 3,
    TWINE_CTRL_USE = 4,
    TWINE_CTRL_RELOAD = 5,
    TWINE_CTRL_NEXT_WEAPON = 6,
    TWINE_CTRL_PREV_WEAPON = 7,
    TWINE_CTRL_NEXT_GADGET = 8,
    TWINE_CTRL_PREV_GADGET = 9,
    TWINE_CTRL_OBJECTIVES = 10,
    TWINE_CTRL_PAUSE = 11,
    TWINE_CTRL_SWAP_WEAPON_GADGET = 12,
    TWINE_CTRL_PUNCH = 13,
    TWINE_CTRL_ACTION_COUNT = 14
} TwineCtrlAction;

typedef enum TwineCtrlInputId {
    TWINE_PAD_NONE = 0,
    TWINE_PAD_A = 1,
    TWINE_PAD_B = 2,
    TWINE_PAD_X = 3,
    TWINE_PAD_Y = 4,
    TWINE_PAD_LB = 5,
    TWINE_PAD_RB = 6,
    TWINE_PAD_LT = 7,
    TWINE_PAD_RT = 8,
    TWINE_PAD_L3 = 9,
    TWINE_PAD_R3 = 10,
    TWINE_PAD_BACK = 11,
    TWINE_PAD_START = 12,
    TWINE_PAD_DPAD_UP = 13,
    TWINE_PAD_DPAD_DOWN = 14,
    TWINE_PAD_DPAD_LEFT = 15,
    TWINE_PAD_DPAD_RIGHT = 16
} TwineCtrlInputId;

/* Rebindable Keyboard & Mouse actions matching controls.action_bindings[] */
typedef enum TwineKbmAction {
    TWINE_KBM_MOVE_FORWARD = 0,
    TWINE_KBM_MOVE_BACKWARD = 1,
    TWINE_KBM_STRAFE_LEFT = 2,
    TWINE_KBM_STRAFE_RIGHT = 3,
    TWINE_KBM_SHOOT = 4,
    TWINE_KBM_AIM_ZOOM = 5,
    TWINE_KBM_JUMP = 6,
    TWINE_KBM_CROUCH = 7,
    TWINE_KBM_USE = 8,
    TWINE_KBM_RELOAD = 9,
    TWINE_KBM_NEXT_WEAPON = 10,
    TWINE_KBM_PREV_WEAPON = 11,
    TWINE_KBM_NEXT_GADGET = 12,
    TWINE_KBM_PREV_GADGET = 13,
    TWINE_KBM_SWAP_WEAPON_GADGET = 14,
    TWINE_KBM_PUNCH = 15,
    TWINE_KBM_OBJECTIVES = 16,
    TWINE_KBM_PAUSE = 17,
    TWINE_KBM_ACTION_COUNT = 18
} TwineKbmAction;

typedef enum TwineKbmBindType {
    TWINE_KBM_NONE = 0,
    TWINE_KBM_KEY = 1,
    TWINE_KBM_MOUSE_BTN = 2,
    TWINE_KBM_WHEEL = 3
} TwineKbmBindType;

typedef struct TwineKbmBinding {
    uint8_t type;  /* TwineKbmBindType */
    int16_t code;  /* SDL_Scancode, mouse button 1..5, or wheel dir (+1/-1) */
} TwineKbmBinding;

typedef struct TwineTwinStickLookState {
    float smooth_x;
    float smooth_y;
    float boost_ramp;
} TwineTwinStickLookState;

typedef struct TwineCustomBinding {
    uint8_t source_type; /* TwineBindSourceType */
    int32_t index;       /* button/axis/hat/scancode */
    int8_t direction;    /* +1 / -1 for axes, hat bitmask for hats */
} TwineCustomBinding;

/* Normalized raw input snapshot for deterministic unit tests and Custom/Modern runtime polling */
typedef struct TwineRawControllerSnapshot {
    uint8_t gc_buttons[24];
    float gc_axes[8];
    uint8_t joy_buttons[32];
    float joy_axes[16];
    uint8_t joy_hats[4];
    uint8_t key_down[512]; /* Indexed by SDL_Scancode */
} TwineRawControllerSnapshot;

/* Layered Mouse/Keyboard input state consumed by recomp gameplay/menu hooks */
typedef struct TwineModernInputState {
    float move_x;            /* [-1, +1] Strafe: + Right, - Left */
    float move_y;            /* [-1, +1] Move:   + Fwd,   - Back */
    float right_stick_x;     /* [-1, +1] Radially deadzoned right stick X (+ Right) */
    float right_stick_y;     /* [-1, +1] Radially deadzoned right stick Y (+ Up) */
    float mouse_dx;          /* Accumulated relative pixels (+ Right) */
    float mouse_dy;          /* Accumulated relative pixels (+ Down) */
    float mouse_norm_x;      /* Normalized [0, 1] cursor X in window */
    float mouse_norm_y;      /* Normalized [0, 1] cursor Y in window */
    float mouse_ui_x;        /* Virtual 320x240 UI X projected inside centered 4:3 box */
    float mouse_ui_y;        /* Virtual 320x240 UI Y projected inside centered 4:3 box */
    bool mouse_ui_valid;
    bool fire_held;
    bool aim_held;
    bool jump_held;
    bool crouch_held;
    bool use_held;
    bool reload_held;
    bool pause_held;
    bool zoom_in_held;
    bool zoom_out_held;
    bool mouse_lmb_held;
    bool mouse_rmb_held;
    bool objectives_edge;
    bool menu_accept_edge;
    bool menu_back_edge;
    bool intro_skip_edge;
    bool swap_weapon_gadget_edge;
    bool punch_edge;
    bool punch_held;
    bool weapon_cycle_on_dpad_ud;
    bool gadget_cycle_on_dpad_ud;
    int weapon_cycle_delta;  /* +1 next weapon, -1 previous weapon */
    int gadget_cycle_delta;  /* +1 next gadget, -1 previous gadget */
    int menu_wheel_delta;    /* +1 scroll up, -1 scroll down in menus */
} TwineModernInputState;

typedef struct TwineControlConfig {
    char profile_name[32];         /* "Auto", "Custom" (legacy names parsed for compatibility) */
    bool classic_controls;         /* false = Modern (default on controller); true = Classic (1:1 N64, no tweaks) */
    bool custom_controls;          /* false = Smart Control Filter active; true = Custom bindings override */
    char input_api[16];            /* "auto", "xinput", or "dinput" */
    bool swap_z_and_l;             /* Swap N64 Z and L output buttons (Retro N64) */
    bool swap_left_stick_and_dpad; /* Swap Xbox Left Stick and D-Pad inputs (Retro N64) */
    float stick_deadzone;          /* Default 0.15f */
    float c_stick_threshold;       /* Default 0.45f */
    float trigger_threshold;       /* Default 0.25f */
    float dpad_axis_threshold;     /* Default 0.45f (used when Left Stick drives D-Pad) */
    float twin_stick_sensitivity;  /* Right Stick look sensitivity [0.20, 3.00], default 1.0f */
    float mouse_sensitivity;       /* Mouse camera sensitivity [0.20, 3.00], default 1.0f */
    bool invert_look_x;            /* Invert X look axis for Modern Controller / MKB */
    bool invert_look_y;            /* Invert Y axis for Modern Controller / MKB */
    bool rumble_enabled;
    TwineCustomBinding custom_bindings[TWINE_KB_COUNT];
    uint8_t ctrl_bindings[TWINE_CTRL_ACTION_COUNT];
    TwineKbmBinding kbm_bindings[TWINE_KBM_ACTION_COUNT];
} TwineControlConfig;

void TwineControls_InitDefaultConfig(TwineControlConfig *cfg);
void TwineControls_InitDefaultCustomBindings(TwineCustomBinding bindings[TWINE_KB_COUNT]);
void TwineControls_InitDefaultCtrlBindings(uint8_t bindings[TWINE_CTRL_ACTION_COUNT]);
void TwineControls_InitDefaultKbmBindings(TwineKbmBinding bindings[TWINE_KBM_ACTION_COUNT]);
const char *TwineControls_GetCtrlActionId(int action);
const char *TwineControls_GetKbmActionId(int action);
bool TwineControls_ParseCtrlInputString(const char *str, uint8_t *out_input);
const char *TwineControls_FormatCtrlInput(uint8_t input);
bool TwineControls_ParseKbmInputString(const char *str, TwineKbmBinding *out_bind);
void TwineControls_FormatKbmInput(const TwineKbmBinding *bind, char *buf, int buf_size);

/* Profile & Smart Control Filter helpers */
TwineControlProfile TwineControls_ParseProfile(const char *profile_name);
const char *TwineControls_ProfileDisplayName(TwineControlProfile profile);
void TwineControls_SetOverlayOpen(bool open);
void TwineControls_SetActiveInputDevice(TwineInputDevice device);
TwineInputDevice TwineControls_GetActiveInputDevice(void);
void TwineControls_NoteControllerActivity(void);
void TwineControls_NoteMkbActivity(void);
TwineControlProfile TwineControls_GetEffectiveProfile(const TwineControlConfig *cfg);
const char *TwineControls_ActiveModeDisplayName(const TwineControlConfig *cfg);
const char *TwineControls_GetN64ActionName(int kb_action);
const char *TwineControls_BindSourceTypeToStr(uint8_t source_type);
uint8_t TwineControls_ParseBindSourceType(const char *str);
void TwineControls_FormatBinding(const TwineCustomBinding *binding, char *buf, int buf_size);

/* Pure deterministic mappers tested by unit tests and used at runtime */
void TwineControls_MapXboxToN64(const TwineXboxInput *in,
                                const TwineControlConfig *cfg,
                                TwineN64Pad *out);
void TwineControls_MapCustomToN64(const TwineRawControllerSnapshot *raw,
                                  const TwineControlConfig *cfg,
                                  TwineN64Pad *out);
float TwineControls_ComputeEffectiveMouseSens(float base_sensitivity, bool aiming);
void TwineControls_ApplyRadialDeadzone(float x, float y, float deadzone, float *out_x, float *out_y);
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
                                     float *out_pitch_delta);
void TwineControls_ApplyModernXboxToModernState(const TwineXboxInput *xb,
                                                const TwineControlConfig *cfg,
                                                TwineModernInputState *inout_state);
void TwineControls_WindowToVirtualUI(float mx, float my, int win_w, int win_h, float *out_vx, float *out_vy);
bool TwineControls_ShouldCaptureRelativeMouse(TwineControlProfile profile,
                                              bool overlay_open,
                                              bool window_focused,
                                              bool in_fps_gameplay,
                                              bool in_any_menu);

/* Runtime SDL2 GameController + raw Joystick + M&K state (multi-port 0..3) */
void TwineControls_Init(void);
void TwineControls_Shutdown(void);
void TwineControls_SetKeyboardBit(int key_action, bool pressed);
void TwineControls_SetKeyScancode(int scancode, bool pressed);
void TwineControls_FeedMouseMotion(float dx, float dy, float norm_x, float norm_y);
void TwineControls_FeedMousePosition(float mx, float my, int win_w, int win_h);
void TwineControls_FlushMouseDelta(void);
void TwineControls_FeedMouseButton(int button, bool pressed);
void TwineControls_FeedMouseWheel(int wheel_y);
void TwineControls_FeedIntroKey(int scancode, bool is_repeat);
void TwineControls_Poll(const TwineControlConfig *cfg);
void TwineControls_GetN64Pad(int port, TwineN64Pad *out);
void TwineControls_GetLastXboxInput(int port, TwineXboxInput *out);
void TwineControls_ConsumeModernInput(TwineModernInputState *out);
void TwineControls_PeekModernInput(TwineModernInputState *out);
bool TwineControls_HasAnyConnectedController(void);
bool TwineControls_CheckQuickMenuChord(void);
bool TwineControls_CheckFastForwardChord(void);
bool TwineControls_CheckSaveStateChord(void);
bool TwineControls_CheckLoadStateChord(void);
void TwineControls_PromoteControllerByInstanceId(int instance_id);
void TwineControls_GetControllerName(int port, char *buf, int buf_size);

/* Interactive Custom Control capture (detects first controller button/axis/hat or key press) */
void TwineControls_BeginCapture(int kb_action);
void TwineControls_CancelCapture(void);
bool TwineControls_IsCapturing(int *out_kb_action);
bool TwineControls_PollCapture(TwineControlConfig *cfg);

/* Interactive Modern Controller action capture & external KBM capture flag */
void TwineControls_BeginCtrlActionCapture(int ctrl_action);
void TwineControls_CancelCtrlActionCapture(void);
bool TwineControls_IsCapturingCtrlAction(int *out_ctrl_action);
bool TwineControls_PollCtrlActionCapture(TwineControlConfig *cfg);
void TwineControls_SetExternalCaptureActive(bool active);

void TwineControls_SetRumble(int port, float low_freq, float high_freq, uint32_t duration_ms);

#ifdef __cplusplus
}
#endif

#endif /* TWINE_PORT_CONTROLS_H */
