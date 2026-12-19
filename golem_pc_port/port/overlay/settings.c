#include "port/settings.h"
#include "cJSON.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *DEFAULT_TWINE_ROM_PATH = "R:\\Golem\\roms\\n64\\007 The World Is Not Enough.v64";

const char *port_default_rom_path(void) {
    return DEFAULT_TWINE_ROM_PATH;
}

const char *port_default_disc_path(void) {
    return DEFAULT_TWINE_ROM_PATH;
}

void TwineSettings_InitDefaults(TwinePortSettings *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    snprintf(s->rom_path, sizeof(s->rom_path), "%s", port_default_rom_path());
    TwineControls_InitDefaultConfig(&s->controls);

    snprintf(s->video.graphics_api, sizeof(s->video.graphics_api), "%s", "vulkan");
    s->video.display_mode = TWINE_DISPLAY_BORDERLESS;
    s->video.native_res = true;
    s->video.width = 0;
    s->video.height = 0;
    s->video.internal_scale = 4;
    s->video.widescreen = true;
    s->video.enhanced_visuals = true;
    s->video.vsync = true;
    s->video.fps_cap = 0; /* Native */
    s->video.msaa = 1;
    s->video.texture_filter = 0; /* Smooth / Bilinear */
    s->video.sharpen = 0.0f;
    s->video.fov = 60.0f;

    s->audio.master_volume = 100;
    s->audio.mute = false;

    s->gameplay_mods.enabled = true;
    s->gameplay_mods.disable_auto_aim = true;
    s->gameplay_mods.scoped_weapon_default_zoom = true;
    s->gameplay_mods.move_while_aiming = true;
    s->gameplay_mods.disable_default_auto_level = true;
    s->gameplay_mods.split_use_and_reload = true;
    s->gameplay_mods.dedicated_equipment_cycling = true;
    s->gameplay_mods.pause_objectives_hotkey = true;

    s->fast_forward_speed = 3.0f;
    s->pause_while_open = true;
}

static void parse_display_obj(const cJSON *jdisp, TwinePortSettings *s) {
    if (!cJSON_IsObject(jdisp)) return;
    const cJSON *v;

    v = cJSON_GetObjectItemCaseSensitive(jdisp, "api");
    if (cJSON_IsString(v) && v->valuestring && v->valuestring[0]) {
        snprintf(s->video.graphics_api, sizeof(s->video.graphics_api), "%s", v->valuestring);
    }

    v = cJSON_GetObjectItemCaseSensitive(jdisp, "display_mode");
    if (cJSON_IsString(v) && v->valuestring) {
        if (strcmp(v->valuestring, "borderless") == 0) s->video.display_mode = TWINE_DISPLAY_BORDERLESS;
        else if (strcmp(v->valuestring, "fullscreen") == 0) s->video.display_mode = TWINE_DISPLAY_FULLSCREEN;
        else s->video.display_mode = TWINE_DISPLAY_WINDOWED;
    } else if (cJSON_IsNumber(v)) {
        s->video.display_mode = v->valueint;
    }

    if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jdisp, "widescreen"))) s->video.widescreen = cJSON_IsTrue(v);
    if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jdisp, "enhanced_visuals"))) s->video.enhanced_visuals = cJSON_IsTrue(v);
    if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jdisp, "vsync"))) s->video.vsync = cJSON_IsTrue(v);

    const cJSON *j_scale = cJSON_GetObjectItemCaseSensitive(jdisp, "internal_scale");
    bool has_scale = cJSON_IsNumber(j_scale) && j_scale->valueint >= 1 && j_scale->valueint <= 4;
    if (has_scale) {
        s->video.internal_scale = j_scale->valueint;
    }

    const cJSON *j_rw = cJSON_GetObjectItemCaseSensitive(jdisp, "render_width");
    const cJSON *j_rh = cJSON_GetObjectItemCaseSensitive(jdisp, "render_height");
    if (cJSON_IsNumber(j_rw) || cJSON_IsNumber(j_rh)) {
        int rw = cJSON_IsNumber(j_rw) ? j_rw->valueint : 0;
        int rh = cJSON_IsNumber(j_rh) ? j_rh->valueint : 0;
        if (rw <= 0 && rh <= 0) {
            s->video.native_res = true;
            s->video.width = 0;
            s->video.height = 0;
            if (!has_scale) s->video.internal_scale = 4;
        } else {
            s->video.native_res = false;
            if (rw > 0) s->video.width = rw;
            if (rh > 0) s->video.height = rh;
            if (!has_scale && rh > 0) {
                int sc = (rh + 120) / 240;
                if (sc < 1) sc = 1;
                if (sc > 4) sc = 4;
                s->video.internal_scale = sc;
            }
        }
    } else {
        s->video.native_res = false;
        if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "width")) && v->valueint > 0) s->video.width = v->valueint;
        if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "height")) && v->valueint > 0) s->video.height = v->valueint;
    }

    v = cJSON_GetObjectItemCaseSensitive(jdisp, "frame_rate");
    if (cJSON_IsNumber(v)) s->video.fps_cap = v->valueint;
    else if (cJSON_IsString(v) && v->valuestring && strcmp(v->valuestring, "native") == 0) s->video.fps_cap = 0;
    else if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "fps_cap"))) s->video.fps_cap = v->valueint;

    if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "native_msaa"))) s->video.msaa = v->valueint;
    else if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "msaa"))) s->video.msaa = v->valueint;

    v = cJSON_GetObjectItemCaseSensitive(jdisp, "scaling");
    if (cJSON_IsString(v) && v->valuestring) {
        s->video.texture_filter = (strcmp(v->valuestring, "sharp") == 0) ? 1 : 0;
    } else if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "texture_filter"))) {
        s->video.texture_filter = v->valueint;
    }

    if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "sharpen"))) s->video.sharpen = (float)v->valuedouble;
    if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jdisp, "fov"))) {
        float fov = (float)v->valuedouble;
        if (fov < 45.0f) fov = 45.0f;
        if (fov > 90.0f) fov = 90.0f;
        s->video.fov = fov;
    }
}

bool TwineSettings_Load(const char *json_path, TwinePortSettings *s) {
    if (!json_path || !s) return false;
    FILE *fp = fopen(json_path, "rb");
    if (!fp) return false;
    fseek(fp, 0, SEEK_END);
    long sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
    if (sz <= 0 || sz > 1024 * 1024) {
        fclose(fp);
        return false;
    }
    char *buf = (char *)malloc((size_t)sz + 1u);
    if (!buf) {
        fclose(fp);
        return false;
    }
    size_t got = fread(buf, 1, (size_t)sz, fp);
    fclose(fp);
    buf[got] = '\0';

    cJSON *root = cJSON_Parse(buf);
    free(buf);
    if (!root) return false;

    const cJSON *jver = cJSON_GetObjectItemCaseSensitive(root, "version");
    int loaded_version = cJSON_IsNumber(jver) ? jver->valueint : 0;

    const cJSON *jrom = cJSON_GetObjectItemCaseSensitive(root, "rom_path");
    if (cJSON_IsString(jrom) && jrom->valuestring && jrom->valuestring[0]) {
        snprintf(s->rom_path, sizeof(s->rom_path), "%s", jrom->valuestring);
    }

    const cJSON *jff = cJSON_GetObjectItemCaseSensitive(root, "fast_forward_speed");
    if (cJSON_IsNumber(jff) && jff->valuedouble >= 1.5 && jff->valuedouble <= 8.0) {
        s->fast_forward_speed = (float)jff->valuedouble;
    }
    const cJSON *jpwo = cJSON_GetObjectItemCaseSensitive(root, "pause_while_open");
    if (cJSON_IsBool(jpwo)) {
        s->pause_while_open = cJSON_IsTrue(jpwo);
    }
    const cJSON *jff_obj = cJSON_GetObjectItemCaseSensitive(root, "fast_forward");
    if (cJSON_IsObject(jff_obj)) {
        const cJSON *jspd = cJSON_GetObjectItemCaseSensitive(jff_obj, "speed");
        if (cJSON_IsNumber(jspd) && jspd->valuedouble >= 1.5 && jspd->valuedouble <= 8.0) {
            s->fast_forward_speed = (float)jspd->valuedouble;
        }
    }

    const cJSON *jctrl = cJSON_GetObjectItemCaseSensitive(root, "controls");
    if (cJSON_IsObject(jctrl)) {
        const cJSON *jprof = cJSON_GetObjectItemCaseSensitive(jctrl, "profile");
        const cJSON *jclassic = cJSON_GetObjectItemCaseSensitive(jctrl, "classic_controls");
        const cJSON *jcustom = cJSON_GetObjectItemCaseSensitive(jctrl, "custom_controls");
        if (cJSON_IsBool(jclassic)) {
            s->controls.classic_controls = cJSON_IsTrue(jclassic);
        } else {
            s->controls.classic_controls = false;
        }
        if (cJSON_IsBool(jcustom)) {
            s->controls.custom_controls = cJSON_IsTrue(jcustom);
        } else if (cJSON_IsString(jprof) && jprof->valuestring &&
                   TwineControls_ParseProfile(jprof->valuestring) == TWINE_PROFILE_CUSTOM) {
            s->controls.custom_controls = true;
        } else {
            s->controls.custom_controls = false;
        }
        snprintf(s->controls.profile_name, sizeof(s->controls.profile_name), "%s",
                 s->controls.custom_controls ? "Custom" : "Auto");
        const cJSON *japi = cJSON_GetObjectItemCaseSensitive(jctrl, "input_api");
        if (cJSON_IsString(japi) && japi->valuestring && japi->valuestring[0]) {
            snprintf(s->controls.input_api, sizeof(s->controls.input_api), "%s", japi->valuestring);
        }
        const cJSON *jzl = cJSON_GetObjectItemCaseSensitive(jctrl, "swap_z_and_l");
        if (cJSON_IsBool(jzl)) s->controls.swap_z_and_l = cJSON_IsTrue(jzl);
        const cJSON *jsd = cJSON_GetObjectItemCaseSensitive(jctrl, "swap_left_stick_and_dpad");
        if (cJSON_IsBool(jsd)) s->controls.swap_left_stick_and_dpad = cJSON_IsTrue(jsd);
        const cJSON *jdz = cJSON_GetObjectItemCaseSensitive(jctrl, "deadzone");
        if (cJSON_IsNumber(jdz)) s->controls.stick_deadzone = (float)jdz->valuedouble;
        else if (cJSON_IsNumber(jdz = cJSON_GetObjectItemCaseSensitive(jctrl, "stick_deadzone"))) {
            s->controls.stick_deadzone = (float)jdz->valuedouble;
        }
        const cJSON *jct = cJSON_GetObjectItemCaseSensitive(jctrl, "c_stick_threshold");
        if (cJSON_IsNumber(jct)) s->controls.c_stick_threshold = (float)jct->valuedouble;
        const cJSON *jtt = cJSON_GetObjectItemCaseSensitive(jctrl, "trigger_threshold");
        if (cJSON_IsNumber(jtt)) s->controls.trigger_threshold = (float)jtt->valuedouble;
        const cJSON *jtss = cJSON_GetObjectItemCaseSensitive(jctrl, "twin_stick_sensitivity");
        if (cJSON_IsNumber(jtss) && jtss->valuedouble >= 0.1 && jtss->valuedouble <= 5.0) {
            s->controls.twin_stick_sensitivity = (float)jtss->valuedouble;
        }
        const cJSON *jms = cJSON_GetObjectItemCaseSensitive(jctrl, "mouse_sensitivity");
        if (cJSON_IsNumber(jms) && jms->valuedouble >= 0.1 && jms->valuedouble <= 5.0) {
            s->controls.mouse_sensitivity = (float)jms->valuedouble;
        }
        const cJSON *jinvx = cJSON_GetObjectItemCaseSensitive(jctrl, "invert_look_x");
        if (cJSON_IsBool(jinvx)) s->controls.invert_look_x = cJSON_IsTrue(jinvx);
        const cJSON *jinv = cJSON_GetObjectItemCaseSensitive(jctrl, "invert_look_y");
        if (cJSON_IsBool(jinv)) s->controls.invert_look_y = cJSON_IsTrue(jinv);
        const cJSON *jrm = cJSON_GetObjectItemCaseSensitive(jctrl, "rumble");
        if (cJSON_IsBool(jrm)) s->controls.rumble_enabled = cJSON_IsTrue(jrm);

        const cJSON *jcarr = cJSON_GetObjectItemCaseSensitive(jctrl, "custom_bindings");
        if (cJSON_IsArray(jcarr)) {
            int n = cJSON_GetArraySize(jcarr);
            for (int i = 0; i < n && i < TWINE_KB_COUNT; i++) {
                const cJSON *jb = cJSON_GetArrayItem(jcarr, i);
                if (!cJSON_IsObject(jb)) continue;
                const cJSON *jtype = cJSON_GetObjectItemCaseSensitive(jb, "type");
                const cJSON *jidx = cJSON_GetObjectItemCaseSensitive(jb, "index");
                const cJSON *jdir = cJSON_GetObjectItemCaseSensitive(jb, "dir");
                if (cJSON_IsString(jtype) && jtype->valuestring) {
                    s->controls.custom_bindings[i].source_type = TwineControls_ParseBindSourceType(jtype->valuestring);
                }
                if (cJSON_IsNumber(jidx)) s->controls.custom_bindings[i].index = jidx->valueint;
                if (cJSON_IsNumber(jdir)) s->controls.custom_bindings[i].direction = (int8_t)jdir->valueint;
            }
        }

        const cJSON *jab = cJSON_GetObjectItemCaseSensitive(jctrl, "action_bindings");
        if (cJSON_IsArray(jab)) {
            int n = cJSON_GetArraySize(jab);
            for (int i = 0; i < n; i++) {
                const cJSON *jb = cJSON_GetArrayItem(jab, i);
                if (!cJSON_IsObject(jb)) continue;
                const cJSON *jid = cJSON_GetObjectItemCaseSensitive(jb, "id");
                const cJSON *jctl = cJSON_GetObjectItemCaseSensitive(jb, "controller");
                const cJSON *jkbm = cJSON_GetObjectItemCaseSensitive(jb, "kbm");
                if (!cJSON_IsString(jid) || !jid->valuestring) continue;
                if (cJSON_IsString(jctl) && jctl->valuestring) {
                    for (int k = 0; k < TWINE_CTRL_ACTION_COUNT; k++) {
                        if (strcmp(jid->valuestring, TwineControls_GetCtrlActionId(k)) == 0) {
                            uint8_t parsed = TWINE_PAD_NONE;
                            if (TwineControls_ParseCtrlInputString(jctl->valuestring, &parsed)) {
                                s->controls.ctrl_bindings[k] = parsed;
                            }
                            break;
                        }
                    }
                }
                if (cJSON_IsString(jkbm) && jkbm->valuestring &&
                    strcmp(jid->valuestring, "aim_look") != 0) {
                    for (int m = 0; m < TWINE_KBM_ACTION_COUNT; m++) {
                        if (strcmp(jid->valuestring, TwineControls_GetKbmActionId(m)) == 0) {
                            TwineKbmBinding parsed_kbm = { TWINE_KBM_NONE, 0 };
                            if (TwineControls_ParseKbmInputString(jkbm->valuestring, &parsed_kbm)) {
                                s->controls.kbm_bindings[m] = parsed_kbm;
                            }
                            break;
                        }
                    }
                }
            }
        }
        if (loaded_version < 9 &&
            s->controls.ctrl_bindings[TWINE_CTRL_NEXT_WEAPON] == TWINE_PAD_Y &&
            s->controls.ctrl_bindings[TWINE_CTRL_PREV_WEAPON] == TWINE_PAD_LB) {
            s->controls.ctrl_bindings[TWINE_CTRL_NEXT_WEAPON] = TWINE_PAD_DPAD_UP;
            s->controls.ctrl_bindings[TWINE_CTRL_PREV_WEAPON] = TWINE_PAD_DPAD_DOWN;
        }
    }

    /* Support both Golem standard "display" object and fallback "video" object */
    parse_display_obj(cJSON_GetObjectItemCaseSensitive(root, "video"), s);
    parse_display_obj(cJSON_GetObjectItemCaseSensitive(root, "display"), s);

    const cJSON *jaud = cJSON_GetObjectItemCaseSensitive(root, "audio");
    if (cJSON_IsObject(jaud)) {
        const cJSON *v;
        if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jaud, "volume"))) s->audio.master_volume = v->valueint;
        else if (cJSON_IsNumber(v = cJSON_GetObjectItemCaseSensitive(jaud, "master_volume"))) s->audio.master_volume = v->valueint;
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jaud, "mute"))) s->audio.mute = cJSON_IsTrue(v);
    }

    const cJSON *jsilo = cJSON_GetObjectItemCaseSensitive(root, "mods");
    if (cJSON_IsObject(jsilo)) {
        const cJSON *v;
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jsilo, "enabled"))) s->gameplay_mods.enabled = cJSON_IsTrue(v);
        const cJSON *jdis = cJSON_GetObjectItemCaseSensitive(jsilo, "disabled_folders");
        if (cJSON_IsArray(jdis)) {
            s->gameplay_mods.disabled_mod_folder_count = 0;
            const cJSON *item = NULL;
            cJSON_ArrayForEach(item, jdis) {
                if (cJSON_IsString(item) && item->valuestring && item->valuestring[0]) {
                    if (s->gameplay_mods.disabled_mod_folder_count < TWINE_MAX_DISABLED_MOD_FOLDERS) {
                        int idx = s->gameplay_mods.disabled_mod_folder_count++;
                        snprintf(s->gameplay_mods.disabled_mod_folders[idx],
                                 sizeof(s->gameplay_mods.disabled_mod_folders[idx]),
                                 "%s", item->valuestring);
                    }
                }
            }
        }
    }

    const cJSON *jmods = cJSON_GetObjectItemCaseSensitive(root, "gameplay_mods");
    if (cJSON_IsObject(jmods)) {
        const cJSON *v;
        if (!cJSON_IsObject(jsilo) && cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "enabled"))) s->gameplay_mods.enabled = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "disable_auto_aim"))) s->gameplay_mods.disable_auto_aim = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "scoped_weapon_default_zoom"))) s->gameplay_mods.scoped_weapon_default_zoom = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "move_while_aiming"))) s->gameplay_mods.move_while_aiming = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "disable_default_auto_level"))) s->gameplay_mods.disable_default_auto_level = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "split_use_and_reload"))) s->gameplay_mods.split_use_and_reload = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "dedicated_equipment_cycling"))) s->gameplay_mods.dedicated_equipment_cycling = cJSON_IsTrue(v);
        if (cJSON_IsBool(v = cJSON_GetObjectItemCaseSensitive(jmods, "pause_objectives_hotkey"))) s->gameplay_mods.pause_objectives_hotkey = cJSON_IsTrue(v);
    }

    cJSON_Delete(root);
    return true;
}

bool TwineSettings_Save(const char *json_path, const TwinePortSettings *s) {
    if (!json_path || !s) return false;
    cJSON *root = cJSON_CreateObject();
    if (!root) return false;

    cJSON_AddNumberToObject(root, "version", 9);
    cJSON_AddStringToObject(root, "rom_path", s->rom_path);
    cJSON_AddNumberToObject(root, "fast_forward_speed", s->fast_forward_speed);
    cJSON_AddBoolToObject(root, "pause_while_open", s->pause_while_open);

    cJSON *jdisp = cJSON_CreateObject();
    cJSON_AddStringToObject(jdisp, "api", s->video.graphics_api[0] ? s->video.graphics_api : "vulkan");
    const char *mode_str = (s->video.display_mode == TWINE_DISPLAY_FULLSCREEN)
                               ? "fullscreen"
                               : (s->video.display_mode == TWINE_DISPLAY_BORDERLESS ? "borderless" : "windowed");
    cJSON_AddStringToObject(jdisp, "display_mode", mode_str);
    cJSON_AddBoolToObject(jdisp, "fullscreen", s->video.display_mode != TWINE_DISPLAY_WINDOWED);
    cJSON_AddBoolToObject(jdisp, "widescreen", s->video.widescreen);
    cJSON_AddBoolToObject(jdisp, "enhanced_visuals", s->video.enhanced_visuals);
    int save_rw = s->video.native_res ? 0 : s->video.width;
    int save_rh = s->video.native_res ? 0 : s->video.height;
    int save_ww = (s->video.display_mode == TWINE_DISPLAY_BORDERLESS || s->video.native_res) ? 0 : s->video.width;
    int save_wh = (s->video.display_mode == TWINE_DISPLAY_BORDERLESS || s->video.native_res) ? 0 : s->video.height;
    cJSON_AddNumberToObject(jdisp, "render_width", save_rw);
    cJSON_AddNumberToObject(jdisp, "render_height", save_rh);
    cJSON_AddNumberToObject(jdisp, "window_width", save_ww);
    cJSON_AddNumberToObject(jdisp, "window_height", save_wh);
    cJSON_AddNumberToObject(jdisp, "internal_scale", s->video.internal_scale);
    cJSON_AddBoolToObject(jdisp, "vsync", s->video.vsync);
    if (s->video.fps_cap <= 0) {
        cJSON_AddStringToObject(jdisp, "frame_rate", "native");
    } else {
        cJSON_AddNumberToObject(jdisp, "frame_rate", s->video.fps_cap);
    }
    cJSON_AddNumberToObject(jdisp, "native_msaa", s->video.msaa > 0 ? s->video.msaa : 1);
    cJSON_AddStringToObject(jdisp, "scaling", (s->video.texture_filter == 1) ? "sharp" : "smooth");
    cJSON_AddNumberToObject(jdisp, "sharpen", round((double)s->video.sharpen * 100.0) / 100.0);
    cJSON_AddNumberToObject(jdisp, "fov", round((double)s->video.fov * 10.0) / 10.0);
    cJSON_AddItemToObject(root, "display", jdisp);

    cJSON *jaud = cJSON_CreateObject();
    cJSON_AddNumberToObject(jaud, "volume", s->audio.master_volume);
    cJSON_AddBoolToObject(jaud, "mute", s->audio.mute);
    cJSON_AddItemToObject(root, "audio", jaud);

    cJSON *jctrl = cJSON_CreateObject();
    cJSON_AddStringToObject(jctrl, "profile", s->controls.custom_controls ? "Custom" : "Auto");
    cJSON_AddBoolToObject(jctrl, "classic_controls", s->controls.classic_controls);
    cJSON_AddBoolToObject(jctrl, "custom_controls", s->controls.custom_controls);
    cJSON_AddStringToObject(jctrl, "input_api", s->controls.input_api[0] ? s->controls.input_api : "auto");
    cJSON_AddBoolToObject(jctrl, "rumble", s->controls.rumble_enabled);
    cJSON_AddNumberToObject(jctrl, "deadzone", round((double)s->controls.stick_deadzone * 100.0) / 100.0);
    cJSON_AddBoolToObject(jctrl, "swap_z_and_l", s->controls.swap_z_and_l);
    cJSON_AddBoolToObject(jctrl, "swap_left_stick_and_dpad", s->controls.swap_left_stick_and_dpad);
    cJSON_AddNumberToObject(jctrl, "c_stick_threshold", s->controls.c_stick_threshold);
    cJSON_AddNumberToObject(jctrl, "trigger_threshold", s->controls.trigger_threshold);
    cJSON_AddNumberToObject(jctrl, "twin_stick_sensitivity", round((double)s->controls.twin_stick_sensitivity * 100.0) / 100.0);
    cJSON_AddNumberToObject(jctrl, "mouse_sensitivity", round((double)s->controls.mouse_sensitivity * 100.0) / 100.0);
    cJSON_AddBoolToObject(jctrl, "invert_look_x", s->controls.invert_look_x);
    cJSON_AddBoolToObject(jctrl, "invert_look_y", s->controls.invert_look_y);

    cJSON *jcarr = cJSON_CreateArray();
    for (int i = 0; i < TWINE_KB_COUNT; i++) {
        cJSON *jb = cJSON_CreateObject();
        cJSON_AddStringToObject(jb, "action", TwineControls_GetN64ActionName(i));
        cJSON_AddStringToObject(jb, "type", TwineControls_BindSourceTypeToStr(s->controls.custom_bindings[i].source_type));
        cJSON_AddNumberToObject(jb, "index", s->controls.custom_bindings[i].index);
        cJSON_AddNumberToObject(jb, "dir", s->controls.custom_bindings[i].direction);
        cJSON_AddItemToArray(jcarr, jb);
    }
    cJSON_AddItemToObject(jctrl, "custom_bindings", jcarr);

    /* Preserve KBM/notes in controls.action_bindings[] while keeping controller binds synced. */
    cJSON *existing_abs = NULL;
    {
        FILE *ef = fopen(json_path, "rb");
        if (ef) {
            fseek(ef, 0, SEEK_END);
            long elen = ftell(ef);
            fseek(ef, 0, SEEK_SET);
            if (elen > 0 && elen < (4 * 1024 * 1024)) {
                char *ebuf = (char *)malloc((size_t)elen + 1u);
                if (ebuf) {
                    size_t nread = fread(ebuf, 1, (size_t)elen, ef);
                    ebuf[nread] = '\0';
                    cJSON *eroot = cJSON_Parse(ebuf);
                    free(ebuf);
                    if (eroot) {
                        cJSON *ectl = cJSON_GetObjectItemCaseSensitive(eroot, "controls");
                        cJSON *eabs = ectl ? cJSON_GetObjectItemCaseSensitive(ectl, "action_bindings") : NULL;
                        if (cJSON_IsArray(eabs) && cJSON_GetArraySize(eabs) > 0) {
                            existing_abs = cJSON_Duplicate(eabs, 1);
                        }
                        cJSON_Delete(eroot);
                    }
                }
            }
            fclose(ef);
        }
    }
    typedef struct {
        const char *id;
        const char *name;
        const char *note;
        const char *kbm;
        const char *controller;
    } TwineCanonicalActionDefault;
    static const TwineCanonicalActionDefault kDefaults[] = {
        { "move_forward",       "Move Forward",                NULL,       "W",           "Left Stick Up" },
        { "move_backward",      "Move Backward",               NULL,       "S",           "Left Stick Down" },
        { "strafe_left",        "Strafe Left",                 NULL,       "A",           "Left Stick Left" },
        { "strafe_right",       "Strafe Right",                NULL,       "D",           "Left Stick Right" },
        { "aim_look",           "Aim / Camera Look",           "FPS look", "Mouse Move",  "Right Stick" },
        { "shoot",              "Shoot / Fire",                NULL,       "Mouse Left",  "RT" },
        { "aim_zoom",           "Aim / Zoom (ADS)",            NULL,       "Mouse Right", "LT" },
        { "jump",               "Jump",                        NULL,       "Space",       "A" },
        { "crouch",             "Crouch",                      NULL,       "C",           "B" },
        { "use",                "Use / Interact",              NULL,       "F",           "X" },
        { "reload",             "Reload",                      NULL,       "R",           "RB" },
        { "next_weapon",        "Next Weapon",                 NULL,       "Scroll Up",   "D-Pad Up" },
        { "prev_weapon",        "Previous Weapon",             NULL,       "Scroll Down", "D-Pad Down" },
        { "next_gadget",        "Next Equipment / Gadget",     NULL,       "X",           "D-Pad Right" },
        { "prev_gadget",        "Previous Equipment / Gadget", NULL,       "Z",           "D-Pad Left" },
        { "swap_weapon_gadget", "Swap Weapon / Equipment",     NULL,       "Q",           "Y" },
        { "punch",              "Punch / Quick Melee",         NULL,       "V",           "RS Click" },
        { "objectives",         "Objectives",                  NULL,       "Tab",         "Back / View" },
        { "pause",              "Pause / Menu",                NULL,       "Escape",      "Start" }
    };
    if (existing_abs) {
        int n = cJSON_GetArraySize(existing_abs);
        for (int i = 0; i < n; i++) {
            cJSON *item = cJSON_GetArrayItem(existing_abs, i);
            cJSON *jid = cJSON_IsObject(item) ? cJSON_GetObjectItemCaseSensitive(item, "id") : NULL;
            if (!cJSON_IsString(jid) || !jid->valuestring) continue;
            for (int k = 0; k < TWINE_CTRL_ACTION_COUNT; k++) {
                if (strcmp(jid->valuestring, TwineControls_GetCtrlActionId(k)) == 0) {
                    cJSON_DeleteItemFromObjectCaseSensitive(item, "controller");
                    cJSON_AddStringToObject(item, "controller", TwineControls_FormatCtrlInput(s->controls.ctrl_bindings[k]));
                    break;
                }
            }
            for (int m = 0; m < TWINE_KBM_ACTION_COUNT; m++) {
                if (strcmp(jid->valuestring, TwineControls_GetKbmActionId(m)) == 0) {
                    char kbuf[64];
                    TwineControls_FormatKbmInput(&s->controls.kbm_bindings[m], kbuf, (int)sizeof(kbuf));
                    cJSON_DeleteItemFromObjectCaseSensitive(item, "kbm");
                    cJSON_AddStringToObject(item, "kbm", kbuf);
                    break;
                }
            }
        }
        for (size_t i = 0; i < sizeof(kDefaults) / sizeof(kDefaults[0]); i++) {
            bool present = false;
            for (int j = 0; j < n; j++) {
                cJSON *item = cJSON_GetArrayItem(existing_abs, j);
                cJSON *jid = cJSON_IsObject(item) ? cJSON_GetObjectItemCaseSensitive(item, "id") : NULL;
                if (cJSON_IsString(jid) && jid->valuestring && strcmp(jid->valuestring, kDefaults[i].id) == 0) {
                    present = true;
                    break;
                }
            }
            if (!present) {
                cJSON *item = cJSON_CreateObject();
                cJSON_AddStringToObject(item, "id", kDefaults[i].id);
                cJSON_AddStringToObject(item, "name", kDefaults[i].name);
                if (kDefaults[i].note) cJSON_AddStringToObject(item, "note", kDefaults[i].note);
                else cJSON_AddNullToObject(item, "note");
                char kbuf[64];
                const char *kbm_str = kDefaults[i].kbm;
                for (int m = 0; m < TWINE_KBM_ACTION_COUNT; m++) {
                    if (strcmp(kDefaults[i].id, TwineControls_GetKbmActionId(m)) == 0) {
                        TwineControls_FormatKbmInput(&s->controls.kbm_bindings[m], kbuf, (int)sizeof(kbuf));
                        kbm_str = kbuf;
                        break;
                    }
                }
                cJSON_AddStringToObject(item, "kbm", kbm_str);
                const char *ctl_str = kDefaults[i].controller;
                for (int k = 0; k < TWINE_CTRL_ACTION_COUNT; k++) {
                    if (strcmp(kDefaults[i].id, TwineControls_GetCtrlActionId(k)) == 0) {
                        ctl_str = TwineControls_FormatCtrlInput(s->controls.ctrl_bindings[k]);
                        break;
                    }
                }
                cJSON_AddStringToObject(item, "controller", ctl_str);
                cJSON_AddItemToArray(existing_abs, item);
            }
        }
        cJSON_AddItemToObject(jctrl, "action_bindings", existing_abs);
    } else {
        cJSON *jabs = cJSON_CreateArray();
        for (size_t i = 0; i < sizeof(kDefaults) / sizeof(kDefaults[0]); i++) {
            cJSON *item = cJSON_CreateObject();
            cJSON_AddStringToObject(item, "id", kDefaults[i].id);
            cJSON_AddStringToObject(item, "name", kDefaults[i].name);
            if (kDefaults[i].note) cJSON_AddStringToObject(item, "note", kDefaults[i].note);
            else cJSON_AddNullToObject(item, "note");
            char kbuf[64];
            const char *kbm_str = kDefaults[i].kbm;
            for (int m = 0; m < TWINE_KBM_ACTION_COUNT; m++) {
                if (strcmp(kDefaults[i].id, TwineControls_GetKbmActionId(m)) == 0) {
                    TwineControls_FormatKbmInput(&s->controls.kbm_bindings[m], kbuf, (int)sizeof(kbuf));
                    kbm_str = kbuf;
                    break;
                }
            }
            cJSON_AddStringToObject(item, "kbm", kbm_str);
            const char *ctl_str = kDefaults[i].controller;
            for (int k = 0; k < TWINE_CTRL_ACTION_COUNT; k++) {
                if (strcmp(kDefaults[i].id, TwineControls_GetCtrlActionId(k)) == 0) {
                    ctl_str = TwineControls_FormatCtrlInput(s->controls.ctrl_bindings[k]);
                    break;
                }
            }
            cJSON_AddStringToObject(item, "controller", ctl_str);
            cJSON_AddItemToArray(jabs, item);
        }
        cJSON_AddItemToObject(jctrl, "action_bindings", jabs);
    }
    cJSON_AddItemToObject(root, "controls", jctrl);

    cJSON *jqs = cJSON_CreateObject();
    cJSON_AddStringToObject(jqs, "save_key", "F5");
    cJSON_AddStringToObject(jqs, "load_key", "F9");
    cJSON_AddNumberToObject(jqs, "slots", 1);
    cJSON_AddItemToObject(root, "quicksave", jqs);

    cJSON *jsilo = cJSON_CreateObject();
    cJSON_AddBoolToObject(jsilo, "enabled", s->gameplay_mods.enabled);
    cJSON *jdis_arr = cJSON_CreateArray();
    int dis_n = s->gameplay_mods.disabled_mod_folder_count;
    if (dis_n > TWINE_MAX_DISABLED_MOD_FOLDERS) dis_n = TWINE_MAX_DISABLED_MOD_FOLDERS;
    for (int i = 0; i < dis_n; i++) {
        if (s->gameplay_mods.disabled_mod_folders[i][0]) {
            cJSON_AddItemToArray(jdis_arr, cJSON_CreateString(s->gameplay_mods.disabled_mod_folders[i]));
        }
    }
    cJSON_AddItemToObject(jsilo, "disabled_folders", jdis_arr);
    cJSON_AddItemToObject(root, "mods", jsilo);

    cJSON *jmods = cJSON_CreateObject();
    cJSON_AddBoolToObject(jmods, "enabled", s->gameplay_mods.enabled);
    cJSON_AddBoolToObject(jmods, "disable_auto_aim", s->gameplay_mods.disable_auto_aim);
    cJSON_AddBoolToObject(jmods, "scoped_weapon_default_zoom", s->gameplay_mods.scoped_weapon_default_zoom);
    cJSON_AddBoolToObject(jmods, "move_while_aiming", s->gameplay_mods.move_while_aiming);
    cJSON_AddBoolToObject(jmods, "disable_default_auto_level", s->gameplay_mods.disable_default_auto_level);
    cJSON_AddBoolToObject(jmods, "split_use_and_reload", s->gameplay_mods.split_use_and_reload);
    cJSON_AddBoolToObject(jmods, "dedicated_equipment_cycling", s->gameplay_mods.dedicated_equipment_cycling);
    cJSON_AddBoolToObject(jmods, "pause_objectives_hotkey", s->gameplay_mods.pause_objectives_hotkey);
    cJSON_AddItemToObject(root, "gameplay_mods", jmods);

    char *printed = cJSON_Print(root);
    cJSON_Delete(root);
    if (!printed) return false;

    FILE *fp = fopen(json_path, "wb");
    if (!fp) {
        cJSON_free(printed);
        return false;
    }
    fwrite(printed, 1, strlen(printed), fp);
    fputc('\n', fp);
    fclose(fp);
    cJSON_free(printed);
    return true;
}
