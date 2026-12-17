#include "port/savestate.h"
#include "cJSON.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

typedef struct ZipEntry {
    char name[128];
    uint32_t crc;
    uint32_t size;
    uint32_t local_offset;
    uint16_t dos_time;
    uint16_t dos_date;
} ZipEntry;

static struct {
    bool active;
    char report_dir[640];
    char settings_path[640];
    char staging_dir[768];
    char stem[128];
    char shot_path[896];
    char audio_path[896];
    char state_path[896];
    char system_path[896];
    uint64_t frame_count;
    uint64_t dl_count;
    uint64_t audio_calls;
    time_t timestamp;
} g_bug_staging;

#ifdef _WIN32
static int utf8_to_wide(const char *s, wchar_t *out, int cap) {
    if (!s || cap <= 0) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, out, cap);
    if (n == 0) n = MultiByteToWideChar(CP_ACP, 0, s, -1, out, cap);
    return n > 0;
}

static FILE *fopen_utf8(const char *path, const char *mode) {
    wchar_t wp[1024], wm[16];
    if (!utf8_to_wide(path, wp, 1024) || !utf8_to_wide(mode, wm, 16)) {
        return fopen(path, mode);
    }
    return _wfopen(wp, wm);
}

static void make_dir_one(const char *path) {
    wchar_t wp[1024];
    if (utf8_to_wide(path, wp, 1024)) {
        CreateDirectoryW(wp, NULL);
    }
}

static uint64_t file_size_utf8(const char *path) {
    wchar_t wp[1024];
    WIN32_FILE_ATTRIBUTE_DATA fad;
    if (!path || !path[0] || !utf8_to_wide(path, wp, 1024)) return 0;
    if (!GetFileAttributesExW(wp, GetFileExInfoStandard, &fad)) return 0;
    if (fad.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return 0;
    return ((uint64_t)fad.nFileSizeHigh << 32) | (uint64_t)fad.nFileSizeLow;
}

static void remove_dir_recursive(const char *dir) {
    wchar_t wpat[1024], wdir[1024], wchild[1024];
    WIN32_FIND_DATAW fd;
    HANDLE h;
    char pat[1024];
    if (!dir || !dir[0]) return;
    snprintf(pat, sizeof(pat), "%s\\*", dir);
    if (!utf8_to_wide(pat, wpat, 1024) || !utf8_to_wide(dir, wdir, 1024)) return;
    h = FindFirstFileW(wpat, &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            _snwprintf(wchild, 1024, L"%ls\\%ls", wdir, fd.cFileName);
            wchild[1023] = L'\0';
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                DeleteFileW(wchild);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    RemoveDirectoryW(wdir);
}
#else
static FILE *fopen_utf8(const char *path, const char *mode) { return fopen(path, mode); }
static void make_dir_one(const char *path) { (void)path; }
static uint64_t file_size_utf8(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fclose(f);
    return sz > 0 ? (uint64_t)sz : 0;
}
static void remove_dir_recursive(const char *dir) { (void)dir; }
#endif

static uint32_t crc32_ieee(const uint8_t *data, size_t len) {
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = (uint32_t)(-(int32_t)(crc & 1u));
            crc = (crc >> 1) ^ (0xEDB88320u & mask);
        }
    }
    return ~crc;
}

static void put_le16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
}

static void put_le32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static void dos_datetime(time_t t, uint16_t *out_time, uint16_t *out_date) {
    struct tm *lt = localtime(&t);
    int yr;
    if (!lt) {
        *out_time = 0;
        *out_date = (uint16_t)((46 << 9) | (1 << 5) | 1);
        return;
    }
    yr = lt->tm_year + 1900;
    if (yr < 1980) yr = 1980;
    *out_time = (uint16_t)(((lt->tm_hour & 0x1F) << 11) | ((lt->tm_min & 0x3F) << 5) | ((lt->tm_sec / 2) & 0x1F));
    *out_date = (uint16_t)((((yr - 1980) & 0x7F) << 9) | (((lt->tm_mon + 1) & 0x0F) << 5) | (lt->tm_mday & 0x1F));
}

static bool zip_add_mem(FILE *zf, ZipEntry *entries, int *count, int max_entries,
                        const char *name, const void *data, size_t size,
                        uint16_t dos_t, uint16_t dos_d) {
    if (*count >= max_entries || size > 0xFFFFFFFFu) return false;
    long offset = ftell(zf);
    if (offset < 0) return false;
    uint16_t nlen = (uint16_t)strlen(name);
    uint32_t crc = crc32_ieee((const uint8_t *)data, size);

    uint8_t hdr[30];
    memset(hdr, 0, sizeof(hdr));
    put_le32(hdr + 0, 0x04034B50u);
    put_le16(hdr + 4, 20);
    put_le16(hdr + 6, 0x0800u);
    put_le16(hdr + 8, 0);
    put_le16(hdr + 10, dos_t);
    put_le16(hdr + 12, dos_d);
    put_le32(hdr + 14, crc);
    put_le32(hdr + 18, (uint32_t)size);
    put_le32(hdr + 22, (uint32_t)size);
    put_le16(hdr + 26, nlen);
    put_le16(hdr + 28, 0);

    if (fwrite(hdr, sizeof(hdr), 1, zf) != 1 || fwrite(name, nlen, 1, zf) != 1) return false;
    if (size > 0 && fwrite(data, size, 1, zf) != 1) return false;

    ZipEntry *e = &entries[*count];
    snprintf(e->name, sizeof(e->name), "%s", name);
    e->crc = crc;
    e->size = (uint32_t)size;
    e->local_offset = (uint32_t)offset;
    e->dos_time = dos_t;
    e->dos_date = dos_d;
    (*count)++;
    return true;
}

static bool zip_add_file_entry(FILE *zf, ZipEntry *entries, int *count, int max_entries,
                               const char *arc_name, const char *src_path,
                               uint16_t dos_t, uint16_t dos_d) {
    FILE *sf = fopen_utf8(src_path, "rb");
    if (!sf) return false;
    fseek(sf, 0, SEEK_END);
    long sz = ftell(sf);
    fseek(sf, 0, SEEK_SET);
    if (sz <= 0 || sz > 32 * 1024 * 1024) {
        fclose(sf);
        return false;
    }
    uint8_t *buf = (uint8_t *)malloc((size_t)sz);
    if (!buf) {
        fclose(sf);
        return false;
    }
    size_t got = fread(buf, 1, (size_t)sz, sf);
    fclose(sf);
    bool ok = (got > 0) && zip_add_mem(zf, entries, count, max_entries, arc_name, buf, got, dos_t, dos_d);
    free(buf);
    return ok;
}

static bool zip_finish(FILE *zf, const ZipEntry *entries, int count) {
    long cd_off = ftell(zf);
    if (cd_off < 0) return false;
    for (int i = 0; i < count; i++) {
        const ZipEntry *e = &entries[i];
        uint16_t nlen = (uint16_t)strlen(e->name);
        uint8_t cd[46];
        memset(cd, 0, sizeof(cd));
        put_le32(cd + 0, 0x02014B50u);
        put_le16(cd + 4, 20);
        put_le16(cd + 6, 20);
        put_le16(cd + 8, 0x0800u);
        put_le16(cd + 10, 0);
        put_le16(cd + 12, e->dos_time);
        put_le16(cd + 14, e->dos_date);
        put_le32(cd + 16, e->crc);
        put_le32(cd + 20, e->size);
        put_le32(cd + 24, e->size);
        put_le16(cd + 28, nlen);
        put_le32(cd + 42, e->local_offset);
        if (fwrite(cd, sizeof(cd), 1, zf) != 1 || fwrite(e->name, nlen, 1, zf) != 1) return false;
    }
    long cd_end = ftell(zf);
    if (cd_end < cd_off) return false;
    uint8_t eocd[22];
    memset(eocd, 0, sizeof(eocd));
    put_le32(eocd + 0, 0x06054B50u);
    put_le16(eocd + 8, (uint16_t)count);
    put_le16(eocd + 10, (uint16_t)count);
    put_le32(eocd + 12, (uint32_t)(cd_end - cd_off));
    put_le32(eocd + 16, (uint32_t)cd_off);
    return fwrite(eocd, sizeof(eocd), 1, zf) == 1;
}

static void make_5digit_code(char out[6], uint64_t seed) {
    uint64_t x = seed ? seed : 0x9E3779B97F4A7C15ULL;
    x += 0x9E3779B97F4A7C15ULL;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ULL;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBULL;
    x ^= x >> 31;
    snprintf(out, 6, "%05u", (unsigned)(x % 100000u));
}

static bool write_text_file(const char *path, const char *text) {
    FILE *fp = fopen_utf8(path, "wb");
    if (!fp) return false;
    size_t len = strlen(text);
    bool ok = (len == 0) || (fwrite(text, 1, len, fp) == len);
    if (fclose(fp) != 0) ok = false;
    return ok;
}

bool TwineBugReport_Begin(const char *report_dir,
                          const char *settings_path,
                          const TwinePortSettings *settings,
                          const TwineOverlayStats *stats,
                          char *out_shot_path,
                          size_t shot_cap,
                          char *out_audio_path,
                          size_t audio_cap) {
    if (!report_dir || !report_dir[0] || !settings) return false;
    if (g_bug_staging.active) {
        TwineBugReport_Cancel();
    }

    memset(&g_bug_staging, 0, sizeof(g_bug_staging));
    make_dir_one(report_dir);

    time_t now = time(NULL);
    uint64_t frames = stats ? stats->frame_count : 0;
    uint64_t seed = ((uint64_t)now * 0x9E3779B97F4A7C15ULL) ^ (frames * 0xBF58476D1CE4E5B9ULL) ^
                    ((uint64_t)clock() << 32) ^ (uint64_t)(uintptr_t)&g_bug_staging;
    char code[6] = {0};
    char probe[1024];
    for (int attempt = 0; attempt < 32; attempt++) {
        make_5digit_code(code, seed + (uint64_t)attempt * 0x517CC1B727220A95ULL);
        snprintf(probe, sizeof(probe), "%s\\golem_br-007-the-world-is-not-enough-%s.zip", report_dir, code);
        if (file_size_utf8(probe) == 0) break;
    }

    g_bug_staging.active = true;
    g_bug_staging.timestamp = now;
    g_bug_staging.frame_count = stats ? stats->frame_count : 0;
    g_bug_staging.dl_count = stats ? stats->dl_count : 0;
    g_bug_staging.audio_calls = stats ? stats->audio_calls : 0;
    snprintf(g_bug_staging.report_dir, sizeof(g_bug_staging.report_dir), "%s", report_dir);
    if (settings_path && settings_path[0]) {
        snprintf(g_bug_staging.settings_path, sizeof(g_bug_staging.settings_path), "%s", settings_path);
    }
    snprintf(g_bug_staging.stem, sizeof(g_bug_staging.stem), "golem_br-007-the-world-is-not-enough-%s", code);
    snprintf(g_bug_staging.staging_dir, sizeof(g_bug_staging.staging_dir), "%s\\.staging_%s", report_dir, code);
    make_dir_one(g_bug_staging.staging_dir);

    snprintf(g_bug_staging.shot_path, sizeof(g_bug_staging.shot_path), "%s\\screenshot.jpg", g_bug_staging.staging_dir);
    snprintf(g_bug_staging.audio_path, sizeof(g_bug_staging.audio_path), "%s\\audio_last20s.wav", g_bug_staging.staging_dir);
    snprintf(g_bug_staging.state_path, sizeof(g_bug_staging.state_path), "%s\\state.json", g_bug_staging.staging_dir);
    snprintf(g_bug_staging.system_path, sizeof(g_bug_staging.system_path), "%s\\system.txt", g_bug_staging.staging_dir);

    /* Write state.json */
    cJSON *st = cJSON_CreateObject();
    cJSON_AddStringToObject(st, "report_id", g_bug_staging.stem);
    cJSON_AddStringToObject(st, "game", "007 - The World Is Not Enough (N64)");
    cJSON_AddStringToObject(st, "cart_id", (stats && stats->rom_id) ? stats->rom_id : "NO7E");
    cJSON_AddNumberToObject(st, "frame_count", (double)g_bug_staging.frame_count);
    cJSON_AddNumberToObject(st, "dl_count", (double)g_bug_staging.dl_count);
    cJSON_AddNumberToObject(st, "audio_calls", (double)g_bug_staging.audio_calls);
    cJSON_AddNumberToObject(st, "sample_rate", stats ? (double)stats->sample_rate : 0.0);
    cJSON_AddBoolToObject(st, "fast_forward", stats ? stats->fast_forward : false);
    cJSON_AddNumberToObject(st, "pad0_buttons", stats ? stats->pad0.buttons : 0);
    cJSON_AddNumberToObject(st, "pad0_stick_x", stats ? stats->pad0.stick_x : 0);
    cJSON_AddNumberToObject(st, "pad0_stick_y", stats ? stats->pad0.stick_y : 0);
    char *st_str = cJSON_Print(st);
    cJSON_Delete(st);
    if (st_str) {
        write_text_file(g_bug_staging.state_path, st_str);
        cJSON_free(st_str);
    }

    /* Write system.txt */
    const char *mode_name = (settings->video.display_mode == TWINE_DISPLAY_FULLSCREEN)
                                ? "fullscreen"
                                : (settings->video.display_mode == TWINE_DISPLAY_BORDERLESS ? "borderless" : "windowed");
    char sys_buf[1024];
    snprintf(sys_buf, sizeof(sys_buf),
             "Game: 007: The World Is Not Enough (NO7E)\n"
             "Backend: N64Recomp + RT64 (Vulkan) + MusyX HLE\n"
             "Display Mode: %s\n"
             "Desktop: %dx%d\n"
             "Render Resolution: %s (%dx%d, scale=%dx, widescreen=%s)\n"
             "VSync: %s | FPS Cap: %d | MSAA: %dx\n"
             "Audio Sample Rate: %u Hz | Volume: %d%% | Mute: %s\n"
             "Controller Profile: %s (swap_z_l=%s, swap_stick_dpad=%s)\n"
             "Frames: %llu | Display Lists: %llu | Audio Buffers: %llu\n",
             mode_name,
             stats ? stats->desktop_w : 0, stats ? stats->desktop_h : 0,
             settings->video.native_res ? "Desktop Native" : "Preset/Custom",
             settings->video.width, settings->video.height,
             settings->video.internal_scale,
             settings->video.widescreen ? "true" : "false",
             settings->video.vsync ? "on" : "off",
             settings->video.fps_cap,
             settings->video.msaa,
             stats ? stats->sample_rate : 0u,
             settings->audio.master_volume,
             settings->audio.mute ? "true" : "false",
             settings->controls.profile_name,
             settings->controls.swap_z_and_l ? "true" : "false",
             settings->controls.swap_left_stick_and_dpad ? "true" : "false",
             (unsigned long long)g_bug_staging.frame_count,
             (unsigned long long)g_bug_staging.dl_count,
             (unsigned long long)g_bug_staging.audio_calls);
    write_text_file(g_bug_staging.system_path, sys_buf);

    if (out_shot_path && shot_cap > 0) snprintf(out_shot_path, shot_cap, "%s", g_bug_staging.shot_path);
    if (out_audio_path && audio_cap > 0) snprintf(out_audio_path, audio_cap, "%s", g_bug_staging.audio_path);
    return true;
}

bool TwineBugReport_Save(const char *user_note,
                         bool inc_shot,
                         bool inc_audio,
                         char *out_zip_path,
                         size_t out_cap) {
    if (!g_bug_staging.active) return false;

    char when_iso[64] = "unknown";
    struct tm *lt = localtime(&g_bug_staging.timestamp);
    if (lt) strftime(when_iso, sizeof(when_iso), "%Y-%m-%d %H:%M:%S", lt);

    uint16_t dos_t = 0, dos_d = 0;
    dos_datetime(g_bug_staging.timestamp, &dos_t, &dos_d);

    char zip_path[1024];
    snprintf(zip_path, sizeof(zip_path), "%s\\%s.zip", g_bug_staging.report_dir, g_bug_staging.stem);
    FILE *zf = fopen_utf8(zip_path, "wb");
    if (!zf) return false;

    const char *note_body = (user_note && user_note[0]) ? user_note : "(no note entered)";
    size_t note_alloc = strlen(note_body) + 512u;
    char *note_txt = (char *)malloc(note_alloc);
    if (!note_txt) {
        fclose(zf);
        return false;
    }
    int nlen = snprintf(note_txt, note_alloc,
                        "Report ID: %s\nTimestamp: %s\nVBlank: %llu\nDisplay Lists: %llu\nAudio Calls: %llu\n\n--- Player Note ---\n%s\n",
                        g_bug_staging.stem, when_iso,
                        (unsigned long long)g_bug_staging.frame_count,
                        (unsigned long long)g_bug_staging.dl_count,
                        (unsigned long long)g_bug_staging.audio_calls,
                        note_body);

    ZipEntry entries[8];
    int count = 0;
    bool ok = true;
    ok &= zip_add_mem(zf, entries, &count, 8, "note.txt", note_txt, (nlen > 0) ? (size_t)nlen : 0u, dos_t, dos_d);
    free(note_txt);

    if (ok && file_size_utf8(g_bug_staging.system_path) > 0) {
        ok &= zip_add_file_entry(zf, entries, &count, 8, "system.txt", g_bug_staging.system_path, dos_t, dos_d);
    }
    if (ok && g_bug_staging.settings_path[0] && file_size_utf8(g_bug_staging.settings_path) > 0) {
        ok &= zip_add_file_entry(zf, entries, &count, 8, "settings.json", g_bug_staging.settings_path, dos_t, dos_d);
    }
    if (ok && file_size_utf8(g_bug_staging.state_path) > 0) {
        ok &= zip_add_file_entry(zf, entries, &count, 8, "state.json", g_bug_staging.state_path, dos_t, dos_d);
    }
    if (ok && inc_shot && file_size_utf8(g_bug_staging.shot_path) > 0) {
        ok &= zip_add_file_entry(zf, entries, &count, 8, "screenshot.jpg", g_bug_staging.shot_path, dos_t, dos_d);
    }
    if (ok && inc_audio && file_size_utf8(g_bug_staging.audio_path) > 0) {
        ok &= zip_add_file_entry(zf, entries, &count, 8, "audio_last20s.wav", g_bug_staging.audio_path, dos_t, dos_d);
    }

    if (ok) ok &= zip_finish(zf, entries, count);
    if (fclose(zf) != 0) ok = false;

    if (!ok) {
        remove_dir_recursive(g_bug_staging.staging_dir);
        memset(&g_bug_staging, 0, sizeof(g_bug_staging));
        return false;
    }

    if (out_zip_path && out_cap > 0) {
        snprintf(out_zip_path, out_cap, "%s", zip_path);
    }
    remove_dir_recursive(g_bug_staging.staging_dir);
    memset(&g_bug_staging, 0, sizeof(g_bug_staging));
    return true;
}

void TwineBugReport_Cancel(void) {
    if (!g_bug_staging.active) return;
    remove_dir_recursive(g_bug_staging.staging_dir);
    memset(&g_bug_staging, 0, sizeof(g_bug_staging));
}

bool TwineBugReport_IsActive(void) { return g_bug_staging.active; }
bool TwineBugReport_HasShot(void) { return g_bug_staging.active && file_size_utf8(g_bug_staging.shot_path) > 0; }
bool TwineBugReport_HasAudio(void) { return g_bug_staging.active && file_size_utf8(g_bug_staging.audio_path) > 0; }
uint64_t TwineBugReport_ShotBytes(void) { return g_bug_staging.active ? file_size_utf8(g_bug_staging.shot_path) : 0; }
uint64_t TwineBugReport_AudioBytes(void) { return g_bug_staging.active ? file_size_utf8(g_bug_staging.audio_path) : 0; }
uint64_t TwineBugReport_BaseBytes(void) {
    if (!g_bug_staging.active) return 0;
    return file_size_utf8(g_bug_staging.settings_path) +
           file_size_utf8(g_bug_staging.state_path) +
           file_size_utf8(g_bug_staging.system_path) + 1024ULL;
}
const char *TwineBugReport_ActiveId(void) { return g_bug_staging.active ? g_bug_staging.stem : ""; }

bool TwineBugReport_CreateZip(const char *report_dir,
                              const char *settings_path,
                              const TwinePortSettings *settings,
                              const TwineOverlayStats *stats,
                              const char *user_note,
                              char *out_zip_path,
                              size_t out_cap) {
    if (!TwineBugReport_Begin(report_dir, settings_path, settings, stats, NULL, 0, NULL, 0)) {
        return false;
    }
    return TwineBugReport_Save(user_note, false, false, out_zip_path, out_cap);
}
