#include "port/controls.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int g_failures = 0;

#define EXPECT_EQ_U16(actual, expected, msg) \
    do { \
        uint16_t _a = (uint16_t)(actual); \
        uint16_t _e = (uint16_t)(expected); \
        if (_a != _e) { \
            fprintf(stderr, "FAIL [%s:%d] %s: got 0x%04X, expected 0x%04X\n", __FILE__, __LINE__, (msg), _a, _e); \
            g_failures++; \
        } \
    } while (0)

#define EXPECT_EQ_S8(actual, expected, msg) \
    do { \
        int _a = (int)(actual); \
        int _e = (int)(expected); \
        if (_a != _e) { \
            fprintf(stderr, "FAIL [%s:%d] %s: got %d, expected %d\n", __FILE__, __LINE__, (msg), _a, _e); \
            g_failures++; \
        } \
    } while (0)

#define EXPECT_TRUE(cond, msg) \
    do { \
        if (!(cond)) { \
            fprintf(stderr, "FAIL [%s:%d] %s\n", __FILE__, __LINE__, (msg)); \
            g_failures++; \
        } \
    } while (0)

static void test_default_profile_buttons(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    EXPECT_TRUE(strcmp(cfg.profile_name, "Auto") == 0, "default profile name must be 'Auto'");
    EXPECT_TRUE(!cfg.classic_controls, "classic_controls defaults false (Modern on controller)");
    EXPECT_TRUE(!cfg.custom_controls, "custom_controls defaults false");
    EXPECT_TRUE(TwineControls_ParseProfile("default") == TWINE_PROFILE_CLASSIC, "legacy 'default' maps to Classic");
    EXPECT_TRUE(TwineControls_ParseProfile("Retro N64") == TWINE_PROFILE_CLASSIC, "'Retro N64' maps to Classic");
    EXPECT_TRUE(TwineControls_ParseProfile("Classic") == TWINE_PROFILE_CLASSIC, "'Classic' parses cleanly");
    EXPECT_TRUE(TwineControls_ParseProfile("Modern Twin Stick") == TWINE_PROFILE_MODERN, "legacy 'Modern Twin Stick' maps to Modern");
    EXPECT_TRUE(TwineControls_ParseProfile("Modern") == TWINE_PROFILE_MODERN, "'Modern' parses cleanly");
    EXPECT_TRUE(TwineControls_ParseProfile("Mouse & Keyboard") == TWINE_PROFILE_MKB, "'Mouse & Keyboard' maps to MKB");
    EXPECT_TRUE(TwineControls_ParseProfile("MKB") == TWINE_PROFILE_MKB, "'MKB' parses cleanly");
    EXPECT_TRUE(TwineControls_ParseProfile("Custom") == TWINE_PROFILE_CUSTOM, "'Custom' parses cleanly");
    EXPECT_TRUE(!cfg.swap_z_and_l, "swap_z_and_l defaults false");
    EXPECT_TRUE(!cfg.swap_left_stick_and_dpad, "swap_left_stick_and_dpad defaults false");
    cfg.classic_controls = true;

    TwineXboxInput in;
    TwineN64Pad out;

    /* A -> A */
    memset(&in, 0, sizeof(in)); in.a = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_A, "Xbox A -> N64 A");

    /* X -> B */
    memset(&in, 0, sizeof(in)); in.x = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_B, "Xbox X -> N64 B");

    /* Start -> Start */
    memset(&in, 0, sizeof(in)); in.start = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_START, "Xbox Start -> N64 Start");

    /* Duplicate C-Buttons: B -> C-Right, Y -> C-Left, LB -> C-Up, RB -> C-Down */
    memset(&in, 0, sizeof(in)); in.b = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_RIGHT, "Xbox B -> N64 C-Right");

    memset(&in, 0, sizeof(in)); in.y = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_LEFT, "Xbox Y -> N64 C-Left");

    memset(&in, 0, sizeof(in)); in.lb = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_UP, "Xbox LB -> N64 C-Up");

    memset(&in, 0, sizeof(in)); in.rb = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_DOWN, "Xbox RB -> N64 C-Down");

    /* Right Stick -> C-Buttons */
    memset(&in, 0, sizeof(in)); in.rx = 0.8f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_RIGHT, "Xbox Right Stick +X -> N64 C-Right");

    memset(&in, 0, sizeof(in)); in.rx = -0.8f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_LEFT, "Xbox Right Stick -X -> N64 C-Left");

    memset(&in, 0, sizeof(in)); in.ry = 0.8f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_UP, "Xbox Right Stick +Y -> N64 C-Up");

    memset(&in, 0, sizeof(in)); in.ry = -0.8f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_DOWN, "Xbox Right Stick -Y -> N64 C-Down");

    /* Simultaneous Right Stick + Duplicate C-Buttons */
    memset(&in, 0, sizeof(in)); in.ry = 0.9f; in.b = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_C_UP | TWINE_N64_C_RIGHT, "Right Stick +Y combined with B -> C-Up | C-Right");

    /* LT -> Z, RT -> R, Select -> L */
    memset(&in, 0, sizeof(in)); in.lt = 0.9f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_Z, "Xbox LT -> N64 Z");

    memset(&in, 0, sizeof(in)); in.rt = 0.9f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_R, "Xbox RT -> N64 R");

    memset(&in, 0, sizeof(in)); in.back_select = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_L, "Xbox Select -> N64 L");

    /* D-Pad -> D-Pad & Left Stick -> Analog Stick */
    memset(&in, 0, sizeof(in));
    in.dpad_up = true; in.dpad_right = true;
    in.lx = 1.0f; in.ly = -1.0f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_DPAD_UP | TWINE_N64_DPAD_RIGHT, "Xbox D-Pad -> N64 D-Pad");
    EXPECT_EQ_S8(out.stick_x, 80, "Xbox Left Stick +1.0 -> N64 stick +80");
    EXPECT_EQ_S8(out.stick_y, -80, "Xbox Left Stick -1.0 -> N64 stick -80");

    /* Deadzone & clamp verification */
    memset(&in, 0, sizeof(in)); in.lx = 0.10f; in.ly = -0.10f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_S8(out.stick_x, 0, "Stick within deadzone -> 0");
    EXPECT_EQ_S8(out.stick_y, 0, "Stick within deadzone -> 0");

    memset(&in, 0, sizeof(in)); in.lx = 2.5f; in.ly = -2.5f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_S8(out.stick_x, 80, "Stick over-range clamped +80");
    EXPECT_EQ_S8(out.stick_y, -80, "Stick over-range clamped -80");
}

static void test_swap_z_and_l_toggle(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    cfg.classic_controls = true;
    cfg.swap_z_and_l = true;

    TwineXboxInput in;
    TwineN64Pad out;

    /* With Swap Z and L: Xbox LT now outputs N64 L; Xbox Select now outputs N64 Z; RT remains R */
    memset(&in, 0, sizeof(in)); in.lt = 1.0f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_L, "swap_z_and_l: Xbox LT -> N64 L");

    memset(&in, 0, sizeof(in)); in.back_select = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_Z, "swap_z_and_l: Xbox Select -> N64 Z");

    memset(&in, 0, sizeof(in)); in.rt = 1.0f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_R, "swap_z_and_l: Xbox RT stays N64 R");
}

static void test_swap_left_stick_and_dpad_toggle(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    cfg.classic_controls = true;
    cfg.swap_left_stick_and_dpad = true;

    TwineXboxInput in;
    TwineN64Pad out;

    /* Xbox D-Pad Left + Up -> N64 Analog Stick */
    memset(&in, 0, sizeof(in)); in.dpad_right = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_S8(out.stick_x, 80, "swap_left_stick_and_dpad: Xbox D-Pad Right -> N64 stick +80");
    EXPECT_EQ_S8(out.stick_y, 0, "swap_left_stick_and_dpad: Xbox D-Pad Right Y=0");
    EXPECT_EQ_U16(out.buttons, 0, "swap_left_stick_and_dpad: Xbox D-Pad must not trigger N64 D-Pad");

    memset(&in, 0, sizeof(in)); in.dpad_left = true; in.dpad_down = true;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_TRUE(out.stick_x <= -55 && out.stick_x >= -60, "swap_left_stick_and_dpad: diagonal X normalized");
    EXPECT_TRUE(out.stick_y <= -55 && out.stick_y >= -60, "swap_left_stick_and_dpad: diagonal Y normalized");

    /* Xbox Left Stick -> N64 D-Pad */
    memset(&in, 0, sizeof(in)); in.lx = -0.9f; in.ly = 0.9f;
    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_DPAD_LEFT | TWINE_N64_DPAD_UP, "swap_left_stick_and_dpad: Left Stick -> N64 D-Pad");
    EXPECT_EQ_S8(out.stick_x, 0, "swap_left_stick_and_dpad: Left Stick must not drive N64 stick X");
    EXPECT_EQ_S8(out.stick_y, 0, "swap_left_stick_and_dpad: Left Stick must not drive N64 stick Y");
}

static void test_both_toggles_combined(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    cfg.classic_controls = true;
    cfg.swap_z_and_l = true;
    cfg.swap_left_stick_and_dpad = true;

    TwineXboxInput in;
    TwineN64Pad out;
    memset(&in, 0, sizeof(in));
    in.a = true;
    in.x = true;
    in.b = true;        /* C-Right */
    in.lt = 0.8f;       /* -> N64 L */
    in.back_select = true; /* -> N64 Z */
    in.dpad_up = true;  /* -> N64 Stick +80 Y */
    in.lx = 0.9f;       /* -> N64 D-Pad Right */

    TwineControls_MapXboxToN64(&in, &cfg, &out);
    EXPECT_EQ_U16(out.buttons,
                  TWINE_N64_A | TWINE_N64_B | TWINE_N64_C_RIGHT | TWINE_N64_L | TWINE_N64_Z | TWINE_N64_DPAD_RIGHT,
                  "both toggles combined bitmask");
    EXPECT_EQ_S8(out.stick_x, 0, "both toggles: stick_x=0");
    EXPECT_EQ_S8(out.stick_y, 80, "both toggles: D-Pad Up -> stick_y=+80");
}

static void test_mkb_weapon_and_equipment_inputs(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Mouse & Keyboard");
    TwineControls_Init();

    TwineModernInputState mod;

    /* Scroll wheel always cycles weapons (even if Q is held); Q rising edge triggers swap_weapon_gadget_edge */
    TwineControls_SetKeyScancode(20, true); /* Q */
    TwineControls_Poll(&cfg);
    TwineControls_FeedMouseWheel(1);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.weapon_cycle_delta == 1 && mod.gadget_cycle_delta == 0,
                "Scroll Up sets weapon_cycle_delta=+1 even with Q held");
    EXPECT_TRUE(mod.swap_weapon_gadget_edge,
                "Q rising edge sets swap_weapon_gadget_edge");

    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.swap_weapon_gadget_edge,
                "ConsumeModernInput clears swap_weapon_gadget_edge");

    TwineControls_FeedMouseWheel(-1);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.weapon_cycle_delta == -1 && mod.gadget_cycle_delta == 0,
                "Scroll Down sets weapon_cycle_delta=-1");
    TwineControls_SetKeyScancode(20, false);
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);

    /* V triggers dedicated Punch / Quick Melee */
    TwineControls_SetKeyScancode(25, true); /* V */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.punch_edge && mod.punch_held,
                "V rising edge sets punch_edge and punch_held");
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.punch_edge && mod.punch_held,
                "ConsumeModernInput clears punch_edge while keeping punch_held");
    TwineControls_SetKeyScancode(25, false);
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.punch_held,
                "Releasing V clears punch_held");

    /* Z and X cycle Equipment (gadget_cycle_delta -1 / +1), never weapons */
    TwineControls_SetKeyScancode(29, true); /* Z */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.gadget_cycle_delta == -1 && mod.weapon_cycle_delta == 0,
                "Z rising edge sets gadget_cycle_delta=-1");
    TwineControls_SetKeyScancode(29, false);
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);

    TwineControls_SetKeyScancode(27, true); /* X */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.gadget_cycle_delta == 1 && mod.weapon_cycle_delta == 0,
                "X rising edge sets gadget_cycle_delta=+1");
    TwineControls_SetKeyScancode(27, false);
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);

    /* E has no weapon/gadget switching function anymore */
    TwineControls_SetKeyScancode(8, true); /* E */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.gadget_cycle_delta == 0 && mod.weapon_cycle_delta == 0,
                "E does not trigger weapon or equipment switching");
    TwineControls_SetKeyScancode(8, false);
    TwineControls_Poll(&cfg);
}

static void test_custom_controls_profile(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    snprintf(cfg.profile_name, sizeof(cfg.profile_name), "%s", "Custom");

    /* Map generic raw USB joystick button, axis, hat, and keyboard scancode cleanly */
    cfg.custom_bindings[TWINE_KB_C_UP]      = (TwineCustomBinding){ TWINE_BIND_NONE,       0, 0 };
    cfg.custom_bindings[TWINE_KB_A]          = (TwineCustomBinding){ TWINE_BIND_JOY_BUTTON, 4, 0 };
    cfg.custom_bindings[TWINE_KB_Z]          = (TwineCustomBinding){ TWINE_BIND_JOY_HAT,    0, 1 }; /* Hat Up */
    cfg.custom_bindings[TWINE_KB_START]      = (TwineCustomBinding){ TWINE_BIND_KEY,       40, 0 }; /* Enter */
    cfg.custom_bindings[TWINE_KB_STICK_RIGHT]= (TwineCustomBinding){ TWINE_BIND_JOY_AXIS,   2, +1 };
    cfg.custom_bindings[TWINE_KB_STICK_UP]   = (TwineCustomBinding){ TWINE_BIND_GC_AXIS,    3, -1 };

    TwineRawControllerSnapshot snap;
    TwineN64Pad out;
    memset(&snap, 0, sizeof(snap));
    snap.joy_buttons[4] = 1;
    snap.joy_hats[0] = 1;
    snap.key_down[40] = 1;
    snap.joy_axes[2] = 0.85f;
    snap.gc_axes[3] = -0.95f;

    TwineControls_MapCustomToN64(&snap, &cfg, &out);
    EXPECT_EQ_U16(out.buttons, TWINE_N64_A | TWINE_N64_Z | TWINE_N64_START,
                  "Custom profile remaps raw HID button, hat, and key to N64 A/Z/Start");
    EXPECT_TRUE(out.stick_x > 55, "Custom profile remaps raw HID axis -> Stick +X");
    EXPECT_TRUE(out.stick_y > 65, "Custom profile remaps GC axis -> Stick +Y");
}

static void test_mouse_ads_sensitivity_80pct(void) {
    float normal = TwineControls_ComputeEffectiveMouseSens(1.50f, false);
    float aiming = TwineControls_ComputeEffectiveMouseSens(1.50f, true);
    EXPECT_TRUE(normal > 1.499f && normal < 1.501f, "M&K base mouse sensitivity preserved when not aiming");
    EXPECT_TRUE(aiming > 1.199f && aiming < 1.201f, "M&K mouse sensitivity is 80% while aiming");
}

static void test_intro_skip_key_filter(void) {
    TwineControls_Init();
    TwineModernInputState mod;

    /* Modifier scancodes, F-keys, repeat presses, and non-positive scancodes must be ignored */
    TwineControls_FeedIntroKey(224, false);
    TwineControls_FeedIntroKey(231, false);
    TwineControls_FeedIntroKey(58, false);
    TwineControls_FeedIntroKey(69, false);
    TwineControls_FeedIntroKey(104, false);
    TwineControls_FeedIntroKey(115, false);
    TwineControls_FeedIntroKey(44, true);
    TwineControls_FeedIntroKey(0, false);
    TwineControls_FeedIntroKey(-1, false);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.intro_skip_edge, "Modifiers, F-keys, repeats, and invalid scancodes do not set intro_skip_edge");

    /* Normal non-repeat key presses set intro_skip_edge and ConsumeModernInput clears it */
    TwineControls_FeedIntroKey(44, false); /* Space */
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.intro_skip_edge, "Space key sets intro_skip_edge");

    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.intro_skip_edge, "ConsumeModernInput clears intro_skip_edge");

    TwineControls_FeedIntroKey(40, false); /* Enter */
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.intro_skip_edge, "Enter key sets intro_skip_edge");
}

static int near_f(float actual, float expected, float eps) {
    float diff = actual - expected;
    if (diff < 0.0f) diff = -diff;
    return diff <= eps;
}

static void test_window_to_virtual_ui_projection(void) {
    float vx = 0.0f, vy = 0.0f;

    /* 16:9 1920x1080 -> 4:3 box is 1440x1080 centered at x=[240..1680] */
    TwineControls_WindowToVirtualUI(960.0f, 540.0f, 1920, 1080, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 160.0f, 0.05f) && near_f(vy, 120.0f, 0.05f), "16:9 center maps to (160, 120)");

    TwineControls_WindowToVirtualUI(240.0f, 0.0f, 1920, 1080, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 0.0f, 0.05f) && near_f(vy, 0.0f, 0.05f), "16:9 left 4:3 edge maps to vx=0");

    TwineControls_WindowToVirtualUI(1680.0f, 1080.0f, 1920, 1080, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 320.0f, 0.05f) && near_f(vy, 240.0f, 0.05f), "16:9 right 4:3 edge maps to vx=320");

    TwineControls_WindowToVirtualUI(120.0f, 540.0f, 1920, 1080, &vx, &vy);
    EXPECT_TRUE(vx < 0.0f, "16:9 left pillarbox margin yields vx < 0");

    /* 21:9 ultrawide 2560x1080 -> 4:3 box centered at x=[560..2000] */
    TwineControls_WindowToVirtualUI(1280.0f, 540.0f, 2560, 1080, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 160.0f, 0.05f) && near_f(vy, 120.0f, 0.05f), "21:9 center maps to (160, 120)");
    TwineControls_WindowToVirtualUI(2100.0f, 540.0f, 2560, 1080, &vx, &vy);
    EXPECT_TRUE(vx > 320.0f, "21:9 right pillarbox margin yields vx > 320");

    /* Pure 4:3 1024x768 */
    TwineControls_WindowToVirtualUI(512.0f, 384.0f, 1024, 768, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 160.0f, 0.05f) && near_f(vy, 120.0f, 0.05f), "4:3 center maps to (160, 120)");

    /* Tall 800x1000 -> vertical letterbox 800x600 at y=[200..800] */
    TwineControls_WindowToVirtualUI(400.0f, 200.0f, 800, 1000, &vx, &vy);
    EXPECT_TRUE(near_f(vx, 160.0f, 0.05f) && near_f(vy, 0.0f, 0.05f), "Tall window top letterbox edge maps to vy=0");
}

static void test_relative_mouse_capture_predicate(void) {
    /* True ONLY when M&K + !overlay + focused + in_fps_gameplay + !in_any_menu */
    EXPECT_TRUE(
        TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_MOUSE_KEYBOARD, false, true, true, false),
        "Capture engaged only in active M&K gameplay with focused window");

    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_RETRO_N64, false, true, true, false),
        "Never capture mouse in Retro N64 profile");
    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_CUSTOM, false, true, true, false),
        "Never capture mouse in Custom profile");
    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_MOUSE_KEYBOARD, true, true, true, false),
        "Release capture whenever F1/F12 overlay is open");
    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_MOUSE_KEYBOARD, false, false, true, false),
        "Release capture whenever game window loses focus");
    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_MOUSE_KEYBOARD, false, true, false, false),
        "Release capture whenever not in active FPS gameplay (logos/cutscene/fade)");
    EXPECT_TRUE(
        !TwineControls_ShouldCaptureRelativeMouse(TWINE_PROFILE_MOUSE_KEYBOARD, false, true, true, true),
        "Release capture whenever any menu flag is active");
}

static void test_smart_control_filter(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    TwineControls_Init();

    /* Controller active -> Modern by default, Classic when toggled ON */
    TwineControls_SetOverlayOpen(false);
    TwineControls_SetActiveInputDevice(TWINE_INPUT_DEVICE_CONTROLLER);
    EXPECT_TRUE(TwineControls_GetEffectiveProfile(&cfg) == TWINE_PROFILE_MODERN,
                "Smart Filter: controller defaults to Modern");
    cfg.classic_controls = true;
    EXPECT_TRUE(TwineControls_GetEffectiveProfile(&cfg) == TWINE_PROFILE_CLASSIC,
                "Smart Filter: classic_controls=true selects Classic on controller");
    cfg.classic_controls = false;

    /* Hotkeys and overlay-open events must NOT switch controller to MKB */
    TwineControls_SetKeyScancode(58, true); /* F1 */
    TwineControls_SetKeyScancode(62, true); /* F5 */
    TwineControls_SetKeyScancode(65, true); /* F8 */
    TwineControls_SetKeyScancode(66, true); /* F9 */
    TwineControls_SetKeyScancode(68, true); /* F11 */
    TwineControls_SetKeyScancode(69, true); /* F12 */
    TwineControls_SetKeyScancode(226, true); /* LAlt */
    EXPECT_TRUE(TwineControls_GetActiveInputDevice() == TWINE_INPUT_DEVICE_CONTROLLER,
                "Smart Filter: F1..F12 and Alt hotkeys do not switch away from Controller");

    TwineControls_SetOverlayOpen(true);
    TwineControls_SetKeyScancode(26, true); /* W while overlay open */
    TwineControls_FeedMouseButton(1, true);
    TwineControls_FeedMouseMotion(25.0f, 0.0f, 0.5f, 0.5f);
    EXPECT_TRUE(TwineControls_GetActiveInputDevice() == TWINE_INPUT_DEVICE_CONTROLLER,
                "Smart Filter: MKB inputs while overlay is open do not switch active device");
    TwineControls_SetKeyScancode(26, false);
    TwineControls_FeedMouseButton(1, false);
    TwineControls_SetOverlayOpen(false);

    /* Sub-threshold mouse jitter does not switch; deliberate motion or gameplay key switches to MKB */
    TwineControls_FeedMouseMotion(1.0f, 0.0f, 0.5f, 0.5f);
    EXPECT_TRUE(TwineControls_GetActiveInputDevice() == TWINE_INPUT_DEVICE_CONTROLLER,
                "Smart Filter: 1px jitter does not switch away from Controller");
    TwineControls_SetKeyScancode(26, true); /* W */
    EXPECT_TRUE(TwineControls_GetEffectiveProfile(&cfg) == TWINE_PROFILE_MKB,
                "Smart Filter: gameplay key switches to MKB");
    TwineControls_SetKeyScancode(26, false);

    /* Switching back to controller returns to Modern (or Classic if toggled) */
    TwineControls_NoteControllerActivity();
    EXPECT_TRUE(TwineControls_GetEffectiveProfile(&cfg) == TWINE_PROFILE_MODERN,
                "Smart Filter: controller activity restores Modern");

    /* Custom override beats Smart Filter */
    cfg.custom_controls = true;
    EXPECT_TRUE(TwineControls_GetEffectiveProfile(&cfg) == TWINE_PROFILE_CUSTOM,
                "Smart Filter: custom_controls overrides to Custom");
}

static void test_modern_twin_stick_controller_mapping(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    TwineControls_Init();
    EXPECT_TRUE(!cfg.classic_controls, "Modern mode defaults classic_controls=false");
    EXPECT_TRUE(cfg.twin_stick_sensitivity > 0.99f && cfg.twin_stick_sensitivity < 1.01f,
                "twin_stick_sensitivity defaults to 1.0");
    EXPECT_TRUE(!cfg.invert_look_x && !cfg.invert_look_y, "invert_look_x/y default false");

    TwineXboxInput xb;
    TwineN64Pad pad;
    memset(&xb, 0, sizeof(xb));
    xb.rx = 0.95f;
    xb.ry = -0.95f;
    xb.a = true;
    xb.b = true;
    xb.start = true;
    xb.lb = true;
    xb.rb = true;
    xb.back_select = true;
    TwineControls_MapXboxToN64(&xb, &cfg, &pad);
    EXPECT_EQ_U16(pad.buttons,
                  TWINE_N64_A | TWINE_N64_B | TWINE_N64_START | TWINE_N64_C_UP | TWINE_N64_C_DOWN | TWINE_N64_L,
                  "Modern MapXboxToN64 outputs menu-friendly pad and never triggers C-Left/C-Right from Right Stick");

    memset(&xb, 0, sizeof(xb));
    xb.ry = 0.80f;
    TwineControls_MapXboxToN64(&xb, &cfg, &pad);
    EXPECT_EQ_U16(pad.buttons, TWINE_N64_C_UP,
                  "Modern Right Stick Up outputs C-Up for C-button scrollbars");

    memset(&xb, 0, sizeof(xb));
    xb.ry = -0.80f;
    TwineControls_MapXboxToN64(&xb, &cfg, &pad);
    EXPECT_EQ_U16(pad.buttons, TWINE_N64_C_DOWN,
                  "Modern Right Stick Down outputs C-Down for C-button scrollbars");

    memset(&xb, 0, sizeof(xb));
    xb.rx = 0.95f;
    xb.ry = 0.20f;
    TwineControls_MapXboxToN64(&xb, &cfg, &pad);
    EXPECT_EQ_U16(pad.buttons, 0,
                  "Modern Right Stick X and sub-threshold Y never trigger C-buttons");

    /* Full Modern Twin-Stick state mapping */
    TwineModernInputState mod;
    memset(&mod, 0, sizeof(mod));
    memset(&xb, 0, sizeof(xb));
    xb.lx = 0.08f; xb.ly = 0.08f; /* within radial deadzone */
    xb.rx = 0.0f; xb.ry = 0.0f;
    TwineControls_ApplyModernXboxToModernState(&xb, &cfg, &mod);
    EXPECT_TRUE(mod.move_x == 0.0f && mod.move_y == 0.0f, "Left Stick inside radial deadzone zeros cleanly");

    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_NEXT_WEAPON] == TWINE_PAD_DPAD_RIGHT,
                "default next_weapon is D-Pad Right");
    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_PREV_WEAPON] == TWINE_PAD_DPAD_LEFT,
                "default prev_weapon is D-Pad Left");
    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_NEXT_GADGET] == TWINE_PAD_DPAD_UP,
                "default next_gadget is D-Pad Up");
    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_PREV_GADGET] == TWINE_PAD_DPAD_DOWN,
                "default prev_gadget is D-Pad Down");
    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_SWAP_WEAPON_GADGET] == TWINE_PAD_Y,
                "default swap_weapon_gadget is Y");
    EXPECT_TRUE(cfg.ctrl_bindings[TWINE_CTRL_PUNCH] == TWINE_PAD_R3,
                "default punch is RS Click (R3)");

    memset(&xb, 0, sizeof(xb));
    xb.lx = 0.96f; xb.ly = 0.0f;
    xb.rx = -0.50f; xb.ry = 0.50f;
    xb.rt = 0.80f;
    xb.lt = 0.70f;
    xb.a = true;
    xb.b = true;
    xb.x = true;
    xb.rb = true;
    xb.y = true;
    xb.r3 = true;
    xb.dpad_right = true;
    xb.dpad_up = true;
    xb.back_select = true;
    xb.start = true;
    TwineControls_ApplyModernXboxToModernState(&xb, &cfg, &mod);
    EXPECT_TRUE(mod.move_x > 0.99f && mod.move_y == 0.0f, "Left Stick reaches full 1.0 strafe at outer saturation");
    EXPECT_TRUE(mod.right_stick_x < -0.3f && mod.right_stick_y > 0.3f, "Right Stick normalized symmetrically");
    EXPECT_TRUE(mod.fire_held && mod.aim_held && mod.jump_held && mod.crouch_held,
                "Modern RT/LT/A/B drive shoot/aim/jump/crouch");
    EXPECT_TRUE(mod.use_held && mod.reload_held && mod.pause_held,
                "Modern X/RB/Start drive use/reload/pause");
    EXPECT_TRUE(mod.objectives_edge && mod.weapon_cycle_delta == 1 && mod.gadget_cycle_delta == 1,
                "Modern Back/D-Pad Right/D-Pad Up rising edges trigger objectives/+1 weapon/+1 gadget");
    EXPECT_TRUE(mod.swap_weapon_gadget_edge && mod.punch_edge && mod.punch_held && !mod.weapon_cycle_on_dpad_ud && mod.gadget_cycle_on_dpad_ud,
                "Modern Y/RS Click trigger swap_weapon_gadget_edge/punch and mark gadget_cycle_on_dpad_ud");

    /* Check D-Pad Left and D-Pad Down rising edges */
    memset(&xb, 0, sizeof(xb));
    memset(&mod, 0, sizeof(mod));
    xb.dpad_left = true;
    xb.dpad_down = true;
    TwineControls_ApplyModernXboxToModernState(&xb, &cfg, &mod);
    EXPECT_TRUE(mod.weapon_cycle_delta == -1 && mod.gadget_cycle_delta == -1,
                "Modern D-Pad Left/Down rising edges trigger -1 weapon/-1 gadget");
    EXPECT_TRUE(!mod.swap_weapon_gadget_edge && !mod.punch_edge && !mod.punch_held,
                "Releasing Y/RS Click clears swap/punch edges and punch_held");

    /* Parse & rebind Modern controller action: move Jump to RB and Shoot to LB */
    uint8_t parsed = TWINE_PAD_NONE;
    EXPECT_TRUE(TwineControls_ParseCtrlInputString("RS Click", &parsed) && parsed == TWINE_PAD_R3,
                "ParseCtrlInputString parses 'RS Click' -> R3");
    EXPECT_TRUE(strcmp(TwineControls_FormatCtrlInput(parsed), "RS Click") == 0,
                "FormatCtrlInput formats R3 -> 'RS Click'");
    EXPECT_TRUE(TwineControls_ParseCtrlInputString("LB", &parsed) && parsed == TWINE_PAD_LB,
                "ParseCtrlInputString parses 'LB'");

    cfg.ctrl_bindings[TWINE_CTRL_SHOOT] = parsed;
    memset(&xb, 0, sizeof(xb));
    xb.lb = true;
    memset(&mod, 0, sizeof(mod));
    TwineControls_ApplyModernXboxToModernState(&xb, &cfg, &mod);
    EXPECT_TRUE(mod.fire_held, "Rebound Shoot action triggers on LB");
    TwineControls_Shutdown();
}

static void test_twin_stick_aim_curve_and_ads(void) {
    /* Circular radial deadzone */
    float ox = 0.0f, oy = 0.0f;
    TwineControls_ApplyRadialDeadzone(0.10f, 0.10f, 0.15f, &ox, &oy);
    EXPECT_TRUE(ox == 0.0f && oy == 0.0f, "Radial deadzone zeroes small diagonal drift");

    TwineControls_ApplyRadialDeadzone(0.68f, 0.68f, 0.15f, &ox, &oy);
    EXPECT_TRUE(near_f(ox, oy, 1e-4f) && near_f(ox * ox + oy * oy, 1.0f, 1e-3f),
                "Radial deadzone saturates circular diagonal cleanly");

    /* Progressive curve: light tilt is gentle; full tilt engages outer turn boost */
    TwineTwinStickLookState st_low = {}, st_full = {};
    float yaw_low = 0.0f, pitch_low = 0.0f;
    float yaw_full_1 = 0.0f, pitch_full_1 = 0.0f;
    for (int i = 0; i < 6; i++) {
        TwineControls_StepTwinStickLook(0.25f, 0.0f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                        &st_low, &yaw_low, &pitch_low);
    }
    TwineControls_StepTwinStickLook(1.0f, 0.0f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                    &st_full, &yaw_full_1, &pitch_full_1);
    float yaw_boosted = 0.0f, pitch_boosted = 0.0f;
    for (int i = 0; i < 20; i++) {
        TwineControls_StepTwinStickLook(1.0f, 0.0f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                        &st_full, &yaw_boosted, &pitch_boosted);
    }
    EXPECT_TRUE(yaw_low < 0.0f && -yaw_low < 15.0f, "Low stick deflection yields fine precision yaw");
    EXPECT_TRUE(-yaw_boosted > -yaw_full_1 * 1.45f && st_full.boost_ramp > 0.90f,
                "Outer-ring deflection ramps turn boost smoothly");

    /* Sharp horizontal reversal immediately clears turn boost ramp */
    float yaw_rev = 0.0f, pitch_rev = 0.0f;
    TwineControls_StepTwinStickLook(-1.0f, 0.0f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                    &st_full, &yaw_rev, &pitch_rev);
    EXPECT_TRUE(st_full.boost_ramp < 0.10f, "Sharp X reversal resets outer-ring boost_ramp");

    /* Releasing stick decays cleanly back to exact zero */
    for (int i = 0; i < 16; i++) {
        TwineControls_StepTwinStickLook(0.0f, 0.0f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                        &st_full, &yaw_rev, &pitch_rev);
    }
    EXPECT_TRUE(yaw_rev == 0.0f && pitch_rev == 0.0f && st_full.smooth_x == 0.0f,
                "Releasing stick decays smoothed velocity to exact 0");

    /* ADS 55% scaling + zoom division + invert_x/y polarity */
    TwineTwinStickLookState st_hip = {}, st_ads = {};
    float y_hip = 0.0f, p_hip = 0.0f, y_ads = 0.0f, p_ads = 0.0f;
    for (int i = 0; i < 12; i++) {
        TwineControls_StepTwinStickLook(0.6f, 0.6f, 1.0f / 60.0f, 1.0f, false, 1.0f, false, false,
                                        &st_hip, &y_hip, &p_hip);
        TwineControls_StepTwinStickLook(0.6f, 0.6f, 1.0f / 60.0f, 1.0f, true, 2.0f, true, true,
                                        &st_ads, &y_ads, &p_ads);
    }
    EXPECT_TRUE(y_ads > 0.0f && p_ads < 0.0f, "invert_x and invert_y flip look polarity");
    EXPECT_TRUE(near_f(y_ads / (-y_hip), 0.55f / 2.0f, 0.02f),
                "ADS applies 0.55x precision multiplier divided by scope zoom");
}

static void test_kbm_action_bindings_and_rebind(void) {
    TwineControlConfig cfg;
    TwineControls_InitDefaultConfig(&cfg);
    TwineControls_Init();

    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_MOVE_FORWARD].type == TWINE_KBM_KEY &&
                cfg.kbm_bindings[TWINE_KBM_MOVE_FORWARD].code == 26, "default move_forward is W");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_SHOOT].type == TWINE_KBM_MOUSE_BTN &&
                cfg.kbm_bindings[TWINE_KBM_SHOOT].code == 1, "default shoot is Mouse Left");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_AIM_ZOOM].type == TWINE_KBM_MOUSE_BTN &&
                cfg.kbm_bindings[TWINE_KBM_AIM_ZOOM].code == 3, "default aim_zoom is Mouse Right");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_NEXT_WEAPON].type == TWINE_KBM_WHEEL &&
                cfg.kbm_bindings[TWINE_KBM_NEXT_WEAPON].code == 1, "default next_weapon is Scroll Up");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_PREV_WEAPON].type == TWINE_KBM_WHEEL &&
                cfg.kbm_bindings[TWINE_KBM_PREV_WEAPON].code == -1, "default prev_weapon is Scroll Down");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_SWAP_WEAPON_GADGET].type == TWINE_KBM_KEY &&
                cfg.kbm_bindings[TWINE_KBM_SWAP_WEAPON_GADGET].code == 20, "default swap_weapon_gadget is Q");
    EXPECT_TRUE(cfg.kbm_bindings[TWINE_KBM_PUNCH].type == TWINE_KBM_KEY &&
                cfg.kbm_bindings[TWINE_KBM_PUNCH].code == 25, "default punch is V");

    /* Parse & format round-trip */
    const char *samples[] = { "Left Shift", "F5", "Space", "V", "Mouse Left", "Mouse Right", "Mouse Middle", "Mouse 4", "Mouse 5", "Scroll Up", "Scroll Down", "Unbound" };
    for (size_t i = 0; i < sizeof(samples) / sizeof(samples[0]); i++) {
        TwineKbmBinding b = { TWINE_KBM_NONE, 0 };
        char out_buf[64] = {0};
        EXPECT_TRUE(TwineControls_ParseKbmInputString(samples[i], &b), "ParseKbmInputString succeeds");
        TwineControls_FormatKbmInput(&b, out_buf, (int)sizeof(out_buf));
        EXPECT_TRUE(strcmp(out_buf, samples[i]) == 0, "FormatKbmInput round-trips canonically");
    }

    /* Rebind Punch -> Mouse 4, Swap -> E, and Scroll Up -> Next Gadget */
    TwineControls_SetActiveInputDevice(TWINE_INPUT_DEVICE_MKB);
    TwineControls_ParseKbmInputString("Mouse 4", &cfg.kbm_bindings[TWINE_KBM_PUNCH]);
    TwineControls_ParseKbmInputString("E", &cfg.kbm_bindings[TWINE_KBM_SWAP_WEAPON_GADGET]);
    TwineControls_ParseKbmInputString("Unbound", &cfg.kbm_bindings[TWINE_KBM_NEXT_WEAPON]);
    TwineControls_ParseKbmInputString("Scroll Up", &cfg.kbm_bindings[TWINE_KBM_NEXT_GADGET]);

    TwineModernInputState mod;
    /* Old V/Q no longer trigger Punch/Swap */
    TwineControls_SetKeyScancode(25, true); /* V */
    TwineControls_SetKeyScancode(20, true); /* Q */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(!mod.punch_edge && !mod.punch_held && !mod.swap_weapon_gadget_edge,
                "Old V/Q do not trigger rebound Punch/Swap");
    TwineControls_SetKeyScancode(25, false);
    TwineControls_SetKeyScancode(20, false);

    /* New Mouse 4 / E trigger Punch / Swap */
    TwineControls_FeedMouseButton(4, true);
    TwineControls_SetKeyScancode(8, true); /* E */
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.punch_edge && mod.punch_held && mod.swap_weapon_gadget_edge,
                "Rebound Mouse 4 triggers Punch and E triggers Swap");
    TwineControls_FeedMouseButton(4, false);
    TwineControls_SetKeyScancode(8, false);
    TwineControls_Poll(&cfg);
    TwineControls_ConsumeModernInput(&mod);

    /* Rebound Scroll Up routes to Next Gadget instead of Next Weapon */
    TwineControls_FeedMouseWheel(1);
    TwineControls_ConsumeModernInput(&mod);
    EXPECT_TRUE(mod.gadget_cycle_delta == 1 && mod.weapon_cycle_delta == 0,
                "Rebound Scroll Up drives gadget_cycle_delta=+1 instead of weapon_cycle_delta");

    /* External capture flag reports active through TwineControls_IsCapturing */
    EXPECT_TRUE(!TwineControls_IsCapturing(NULL), "No capture active initially");
    TwineControls_SetExternalCaptureActive(true);
    EXPECT_TRUE(TwineControls_IsCapturing(NULL), "External KBM capture sets IsCapturing true");
    TwineControls_SetExternalCaptureActive(false);
    EXPECT_TRUE(!TwineControls_IsCapturing(NULL), "Clearing external KBM capture resets IsCapturing");
    TwineControls_Shutdown();
}

int main(void) {
    test_default_profile_buttons();
    test_swap_z_and_l_toggle();
    test_swap_left_stick_and_dpad_toggle();
    test_both_toggles_combined();
    test_mkb_weapon_and_equipment_inputs();
    test_custom_controls_profile();
    test_mouse_ads_sensitivity_80pct();
    test_intro_skip_key_filter();
    test_window_to_virtual_ui_projection();
    test_relative_mouse_capture_predicate();
    test_smart_control_filter();
    test_modern_twin_stick_controller_mapping();
    test_twin_stick_aim_curve_and_ads();
    test_kbm_action_bindings_and_rebind();

    if (g_failures == 0) {
        printf("PASS: all 007 TWINE controller profile & toggle tests passed (0 failures).\n");
        return 0;
    }
    fprintf(stderr, "FAIL: %d test assertion(s) failed.\n", g_failures);
    return 1;
}
