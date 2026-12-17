#ifndef TWINE_PORT_SETTINGS_H
#define TWINE_PORT_SETTINGS_H

#include "port/controls.h"
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TwineDisplayMode {
    TWINE_DISPLAY_WINDOWED = 0,
    TWINE_DISPLAY_BORDERLESS = 1,
    TWINE_DISPLAY_FULLSCREEN = 2
} TwineDisplayMode;

typedef struct TwineVideoSettings {
    char graphics_api[32]; /* "auto", "vulkan", "d3d12" */
    int display_mode;      /* TwineDisplayMode */
    bool native_res;       /* true when Golem Render Resolution is Native (0x0) */
    int width;             /* Default 1280 */
    int height;            /* Default 720 */
    int internal_scale;    /* 1..4 */
    bool widescreen;       /* 16:9 default true */
    bool enhanced_visuals; /* 32-bit Expansion Pak visuals default true */
    bool vsync;            /* default true */
    int fps_cap;           /* 0 = uncapped, default 60 */
    int msaa;              /* 1, 2, 4, 8 */
    int texture_filter;    /* 0 = linear, 1 = nearest */
    float sharpen;         /* 0.0..1.0 */
    float fov;             /* Vertical FOV in degrees (45..90, default 60.0f) */
} TwineVideoSettings;

typedef struct TwineAudioSettings {
    int master_volume;    /* 0..100 */
    bool mute;
} TwineAudioSettings;

#define TWINE_MAX_DISABLED_MOD_FOLDERS 64

typedef struct TwineGameplayModSettings {
    bool enabled;                    /* Master switch (false = Pure Vanilla Mode) */
    bool disable_auto_aim;           /* Force Auto Aim off for manual mouse/pad aiming */
    bool scoped_weapon_default_zoom; /* Seed scoped weapons to midpoint ADS zoom */
    bool move_while_aiming;          /* Allow full WASD walk/strafe while holding Aim */
    bool disable_default_auto_level; /* Default Look Ahead & Auto Level off on new profile */
    bool split_use_and_reload;       /* Separate F (Interact) and R (Reload) in M&K */
    bool dedicated_equipment_cycling;/* Z/X equipment restore & cycling in M&K */
    bool pause_objectives_hotkey;    /* Tab opens directly to Objectives pause page */
    char disabled_mod_folders[TWINE_MAX_DISABLED_MOD_FOLDERS][128];
    int disabled_mod_folder_count;
} TwineGameplayModSettings;

typedef struct TwinePortSettings {
    char rom_path[512];
    TwineControlConfig controls;
    TwineVideoSettings video;
    TwineAudioSettings audio;
    TwineGameplayModSettings gameplay_mods;
    float fast_forward_speed; /* Default 3.0f for F8 */
    bool pause_while_open;
} TwinePortSettings;

/* Port media path defaults required by Golem Port Auditor */
const char *port_default_rom_path(void);
const char *port_default_disc_path(void);

void TwineSettings_InitDefaults(TwinePortSettings *s);
bool TwineSettings_Load(const char *json_path, TwinePortSettings *s);
bool TwineSettings_Save(const char *json_path, const TwinePortSettings *s);

#ifdef __cplusplus
}
#endif

#endif /* TWINE_PORT_SETTINGS_H */
