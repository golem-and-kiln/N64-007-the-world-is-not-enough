/* Compact bug-report media writers (port/overlay/bug_media.c).
   Self-contained pure C11 encoders with zero third-party dependencies:
   - Baseline JPEG screenshot writer with aspect-preserving downscale and size budget
   - Stereo Microsoft IMA ADPCM WAV (0x0011) writer with leading-silence trimming */
#ifndef PORT_BUG_MEDIA_H
#define PORT_BUG_MEDIA_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Write an RGBA8888 (R=byte0, G=byte1, B=byte2) frame as a baseline JPEG to `path`.
   Downscales preserving aspect ratio if larger than max_w x max_h (0 = no cap).
   If max_bytes > 0 and output exceeds max_bytes, retries at lower quality / half size. */
int port_bug_write_jpeg(const char *path, const uint32_t *rgba, uint32_t width, uint32_t height,
                        uint32_t max_w, uint32_t max_h, int quality, size_t max_bytes);

/* Write a compact stereo IMA ADPCM WAV (format 0x0011) from interleaved stereo int16 PCM
   at `src_rate` Hz (decimates 2:1 when src_rate >= 44000, otherwise preserves src_rate),
   keeping at most `max_seconds` from the tail and trimming excess leading silence (> 0.5 s). */
int port_bug_write_ima_adpcm_wav_rate(const char *path, const int16_t *stereo_pcm, uint32_t frames,
                                      uint32_t src_rate, uint32_t max_seconds);

#ifdef __cplusplus
}
#endif

#endif
