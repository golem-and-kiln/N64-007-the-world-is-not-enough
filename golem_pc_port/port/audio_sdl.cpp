#include "port/settings.h"

#include <SDL.h>
#include <ultramodern/ultramodern.hpp>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <mutex>
#include <vector>

namespace twine_audio {

static SDL_AudioDeviceID g_audio_dev = 0;
static uint32_t g_sample_rate = 32000;
static std::mutex g_audio_mutex;
static std::vector<int16_t> g_scratch_samples;
static std::vector<int16_t> g_ring_pcm;
static size_t g_ring_frames = 0;
static size_t g_ring_write_frame = 0;
static size_t g_ring_filled_frames = 0;
static std::atomic<uint64_t> g_audio_calls{0};
static std::atomic<int> g_master_volume{100};
static std::atomic<bool> g_muted{false};
static std::atomic<bool> g_audio_paused{false};

uint32_t get_sample_rate() {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    return g_sample_rate;
}

bool snapshot_last_20s(std::vector<int16_t>& out_stereo_pcm, uint32_t* out_sample_rate) {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (out_sample_rate) *out_sample_rate = g_sample_rate;
    if (g_ring_frames == 0 || g_ring_filled_frames == 0 || g_ring_pcm.empty()) {
        out_stereo_pcm.clear();
        return false;
    }
    const size_t nframes = std::min(g_ring_filled_frames, g_ring_frames);
    out_stereo_pcm.resize(nframes * 2u);
    const size_t start_frame = (g_ring_write_frame + g_ring_frames - nframes) % g_ring_frames;
    const size_t first_chunk = std::min(nframes, g_ring_frames - start_frame);
    std::memcpy(out_stereo_pcm.data(), &g_ring_pcm[start_frame * 2u], first_chunk * 2u * sizeof(int16_t));
    if (first_chunk < nframes) {
        const size_t rem = nframes - first_chunk;
        std::memcpy(&out_stereo_pcm[first_chunk * 2u], g_ring_pcm.data(), rem * 2u * sizeof(int16_t));
    }
    return true;
}

void apply_settings(const TwineAudioSettings* audio_settings) {
    if (!audio_settings) return;
    int vol = audio_settings->master_volume;
    if (vol < 0) vol = 0;
    if (vol > 100) vol = 100;
    g_master_volume.store(vol, std::memory_order_relaxed);
    g_muted.store(audio_settings->mute, std::memory_order_relaxed);
}

void set_paused(bool paused) {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    g_audio_paused.store(paused, std::memory_order_release);
    if (g_audio_dev != 0) {
        SDL_PauseAudioDevice(g_audio_dev, paused ? 1 : 0);
    }
}

uint64_t get_callback_count() {
    return g_audio_calls.load(std::memory_order_relaxed);
}

void set_frequency(uint32_t freq) {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (freq == 0) freq = 32000;
    if (g_audio_dev != 0 && g_sample_rate == freq) return;

    if (g_audio_dev != 0) {
        SDL_ClearQueuedAudio(g_audio_dev);
        SDL_CloseAudioDevice(g_audio_dev);
        g_audio_dev = 0;
    }

    SDL_AudioSpec want{};
    SDL_AudioSpec have{};
    want.freq = static_cast<int>(freq);
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 256;
    want.callback = nullptr;

    g_audio_dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
    if (g_audio_dev != 0) {
        g_sample_rate = static_cast<uint32_t>(have.freq);
        g_ring_frames = static_cast<size_t>(g_sample_rate) * 20u;
        g_ring_pcm.assign(g_ring_frames * 2u, 0);
        g_ring_write_frame = 0;
        g_ring_filled_frames = 0;
        SDL_PauseAudioDevice(g_audio_dev, g_audio_paused.load(std::memory_order_acquire) ? 1 : 0);
    }
}

void queue_samples(int16_t* samples, size_t sample_count) {
    g_audio_calls.fetch_add(1, std::memory_order_relaxed);
    if (!samples || sample_count == 0) return;

    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (g_audio_dev == 0) return;

    const bool muted = g_muted.load(std::memory_order_relaxed);
    const int vol = g_master_volume.load(std::memory_order_relaxed);
    const size_t usable_count = sample_count & ~size_t(1);
    const size_t frame_count = usable_count / 2u;
    g_scratch_samples.resize(usable_count);

    for (size_t i = 0; i < usable_count; i++) {
        /* N64Recomp RDRAM stores 32-bit words host-little-endian: s16 lane index is i ^ 1 */
        int32_t s = muted ? 0 : static_cast<int32_t>(samples[i ^ 1]);
        if (!muted && vol < 100) {
            s = (s * vol) / 100;
        }
        g_scratch_samples[i] = static_cast<int16_t>(s);
    }

    size_t out_frames = frame_count;
    const uint32_t speed = std::max<uint32_t>(1u, ultramodern::get_speed_multiplier());
    if (speed > 1u && frame_count >= speed) {
        out_frames = frame_count / speed;
        for (size_t of = 0; of < out_frames; ++of) {
            int32_t sum_l = 0;
            int32_t sum_r = 0;
            const size_t base = of * speed;
            for (uint32_t k = 0; k < speed; ++k) {
                sum_l += g_scratch_samples[(base + k) * 2u + 0u];
                sum_r += g_scratch_samples[(base + k) * 2u + 1u];
            }
            g_scratch_samples[of * 2u + 0u] = static_cast<int16_t>(sum_l / static_cast<int32_t>(speed));
            g_scratch_samples[of * 2u + 1u] = static_cast<int16_t>(sum_r / static_cast<int32_t>(speed));
        }
    }

    if (g_ring_frames > 0 && !g_ring_pcm.empty() && out_frames > 0) {
        for (size_t f = 0; f < out_frames; f++) {
            g_ring_pcm[g_ring_write_frame * 2u + 0u] = g_scratch_samples[f * 2u + 0u];
            g_ring_pcm[g_ring_write_frame * 2u + 1u] = g_scratch_samples[f * 2u + 1u];
            g_ring_write_frame = (g_ring_write_frame + 1u) % g_ring_frames;
            if (g_ring_filled_frames < g_ring_frames) {
                g_ring_filled_frames++;
            }
        }
    }

    /* Skip excess bursts on stalls instead of clearing live queued audio (prevents pops/dropouts) */
    const uint32_t max_queued_bytes = g_sample_rate * 2u * sizeof(int16_t) / 4u;
    if (SDL_GetQueuedAudioSize(g_audio_dev) <= max_queued_bytes && out_frames > 0) {
        SDL_QueueAudio(g_audio_dev, g_scratch_samples.data(), static_cast<uint32_t>(out_frames * 2u * sizeof(int16_t)));
    }
}

void clear_queue() {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (g_audio_dev != 0) {
        SDL_ClearQueuedAudio(g_audio_dev);
    }
}

size_t get_frames_remaining() {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (g_audio_dev == 0) return 0;
    return static_cast<size_t>(SDL_GetQueuedAudioSize(g_audio_dev)) / (2u * sizeof(int16_t));
}

void shutdown() {
    std::lock_guard<std::mutex> lock(g_audio_mutex);
    if (g_audio_dev != 0) {
        SDL_ClearQueuedAudio(g_audio_dev);
        SDL_CloseAudioDevice(g_audio_dev);
        g_audio_dev = 0;
    }
}

ultramodern::audio_callbacks_t make_callbacks() {
    return ultramodern::audio_callbacks_t{
        .queue_samples = queue_samples,
        .get_frames_remaining = get_frames_remaining,
        .set_frequency = set_frequency,
    };
}

} // namespace twine_audio
