#include "audio_output.h"
#include "board_pins.h"
#include "ornament_api.h"

#include <Arduino.h>
#include <cmath>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

void AudioOutput::setVolume(float volume) {
    if (std::isnan(volume) || volume < 0.0f) {
        volume_ = 0.0f;
    } else if (volume > 1.0f) {
        volume_ = 1.0f;
    } else {
        volume_ = volume;
    }
}

int16_t AudioOutput::applyVolume(int16_t sample) const {
    const float v = volume_;
    int32_t scaled = static_cast<int32_t>(static_cast<float>(sample) * v);
    if (scaled > 32767) {
        scaled = 32767;
    } else if (scaled < -32768) {
        scaled = -32768;
    }
    return static_cast<int16_t>(scaled);
}

namespace {

enum class AudioCmdType : uint8_t {
    Chime = 0,
    Tone,
    Pcm,
};

struct AudioCmd {
    AudioCmdType type;
    uint8_t chime_pattern;
    uint16_t freq_hz;
    uint16_t duration_ms;
    const int16_t* pcm_samples;
    size_t pcm_count;
};

struct Note {
    uint16_t freq_hz;
    uint16_t duration_ms;
};

constexpr size_t kAudioQueueDepth = 8;
constexpr size_t kChunkSamples = 128;
constexpr float kBaseAmplitude = 24000.0f;

QueueHandle_t g_audio_queue = nullptr;

// 再生終了時にゼロ区間を流して DMA バッファの残留ノイズを防ぐ
void writeSilenceMs(uint16_t duration_ms) {
    int16_t zeros[kChunkSamples] = {};
    size_t remaining = (static_cast<size_t>(AUDIO_SAMPLE_RATE) * duration_ms) / 1000;
    while (remaining > 0) {
        const size_t chunk = (remaining > kChunkSamples) ? kChunkSamples : remaining;
        getAudioOutput().writeSamples(zeros, chunk);
        remaining -= chunk;
    }
}

void renderSineNote(uint16_t freq_hz, uint16_t duration_ms, bool bell_decay) {
    if (duration_ms == 0) {
        return;
    }
    if (freq_hz == 0) {
        writeSilenceMs(duration_ms);
        return;
    }

    const size_t total_samples = (static_cast<size_t>(AUDIO_SAMPLE_RATE) * duration_ms) / 1000;
    if (total_samples == 0) {
        return;
    }

    // クリックノイズを防ぐため先頭 5ms をフェードイン、末尾 5ms をフェードアウトする
    const size_t fade_samples = (AUDIO_SAMPLE_RATE * 5U) / 1000U;
    const float phase_step = (2.0f * static_cast<float>(M_PI) * static_cast<float>(freq_hz))
                           / static_cast<float>(AUDIO_SAMPLE_RATE);

    int16_t buf[kChunkSamples];
    float phase = 0.0f;
    size_t idx = 0;

    while (idx < total_samples) {
        size_t chunk = total_samples - idx;
        if (chunk > kChunkSamples) {
            chunk = kChunkSamples;
        }

        for (size_t i = 0; i < chunk; ++i) {
            const size_t pos = idx + i;
            float env = 1.0f;
            if (fade_samples > 0 && pos < fade_samples) {
                env = static_cast<float>(pos) / static_cast<float>(fade_samples);
            } else if (fade_samples > 0 && (total_samples - pos) <= fade_samples) {
                env = static_cast<float>(total_samples - pos) / static_cast<float>(fade_samples);
            }

            if (bell_decay) {
                const float progress = static_cast<float>(pos) / static_cast<float>(total_samples);
                env *= std::exp(-2.8f * progress);
            }

            const float val = std::sin(phase) * kBaseAmplitude * env;
            buf[i] = static_cast<int16_t>(val);
            phase += phase_step;
            if (phase >= 2.0f * static_cast<float>(M_PI)) {
                phase -= 2.0f * static_cast<float>(M_PI);
            }
        }

        getAudioOutput().writeSamples(buf, chunk);
        idx += chunk;
    }
}

void playChimePattern(uint8_t pattern) {
    constexpr uint16_t f4 = 349;
    constexpr uint16_t g4 = 392;
    constexpr uint16_t a4 = 440;
    constexpr uint16_t b4 = 494;
    constexpr uint16_t c5 = 523;
    constexpr uint16_t d5 = 587;
    constexpr uint16_t e5 = 659;
    constexpr uint16_t f5 = 698;
    constexpr uint16_t eighthMs = 140;
    constexpr uint16_t quarterMs = 2 * eighthMs;
    constexpr uint16_t halfMs = 2 * quarterMs;

    // We Wish You a Merry Christmas の冒頭。最初の1音を除き、1行が1小節。
    static constexpr Note kChristmasMelody[] = {
        {g4, quarterMs},
        {c5, quarterMs}, {c5, eighthMs}, {d5, eighthMs}, {c5, eighthMs}, {b4, eighthMs},
        {a4, quarterMs}, {f4, quarterMs}, {a4, quarterMs},
        {d5, quarterMs}, {d5, eighthMs}, {e5, eighthMs}, {d5, eighthMs}, {c5, eighthMs},
        {b4, quarterMs}, {g4, quarterMs}, {g4, quarterMs},
        {e5, quarterMs}, {e5, eighthMs}, {f5, eighthMs}, {e5, eighthMs}, {d5, eighthMs},
        {c5, quarterMs}, {a4, quarterMs}, {g4, eighthMs}, {g4, eighthMs},
        {a4, quarterMs}, {d5, quarterMs}, {b4, quarterMs},
        {c5, halfMs},
    };
    static constexpr Note kJingleBell[] = {
        {659, 150}, // E5
        {659, 150}, // E5
        {659, 300}, // E5
        {784, 150}, // G5
        {523, 150}, // C5
        {587, 150}, // D5
        {659, 350}, // E5
    };
    static constexpr Note kTwinkleBell[] = {
        {784, 120},  // G5
        {1047, 120}, // C6
        {1319, 280}, // E6
    };

    const Note* notes = kChristmasMelody;
    size_t count = sizeof(kChristmasMelody) / sizeof(kChristmasMelody[0]);

    if (pattern == 1) {
        notes = kJingleBell;
        count = sizeof(kJingleBell) / sizeof(kJingleBell[0]);
    } else if (pattern >= 2) {
        notes = kTwinkleBell;
        count = sizeof(kTwinkleBell) / sizeof(kTwinkleBell[0]);
    }

    for (size_t i = 0; i < count; ++i) {
        renderSineNote(notes[i].freq_hz, notes[i].duration_ms, true);
    }
    writeSilenceMs(16);
}

void audioTask(void* /*arg*/) {
    AudioCmd cmd{};
    for (;;) {
        if (xQueueReceive(g_audio_queue, &cmd, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        switch (cmd.type) {
            case AudioCmdType::Chime:
                playChimePattern(cmd.chime_pattern);
                break;
            case AudioCmdType::Tone:
                renderSineNote(cmd.freq_hz, cmd.duration_ms, false);
                writeSilenceMs(16);
                break;
            case AudioCmdType::Pcm:
                if (cmd.pcm_samples != nullptr && cmd.pcm_count > 0) {
                    getAudioOutput().writeSamples(cmd.pcm_samples, cmd.pcm_count);
                    writeSilenceMs(16);
                }
                break;
        }
    }
}

void enqueueAudio(const AudioCmd& cmd) {
    if (g_audio_queue == nullptr) {
        return;
    }
    // キューが満杯でもブロックせず、最新の操作感を優先してスキップする
    xQueueSend(g_audio_queue, &cmd, 0);
}

} // namespace

bool audio_init() {
    AudioOutput& out = getAudioOutput();
    out.setVolume(AUDIO_DEFAULT_VOLUME);
    if (!out.begin(AUDIO_SAMPLE_RATE)) {
        return false;
    }

    if (g_audio_queue == nullptr) {
        g_audio_queue = xQueueCreate(kAudioQueueDepth, sizeof(AudioCmd));
        if (g_audio_queue == nullptr) {
            Serial.println("[Audio] 再生キューの作成に失敗しました");
            return false;
        }
        if (xTaskCreate(audioTask, "audio_task", 4096, nullptr, 2, nullptr) != pdPASS) {
            Serial.println("[Audio] 再生タスクの作成に失敗しました");
            return false;
        }
    }
    return true;
}

void play_chime(uint8_t pattern) {
    AudioCmd cmd{};
    cmd.type = AudioCmdType::Chime;
    cmd.chime_pattern = pattern;
    enqueueAudio(cmd);
}

void play_tone(uint16_t freq_hz, uint16_t duration_ms) {
    AudioCmd cmd{};
    cmd.type = AudioCmdType::Tone;
    cmd.freq_hz = freq_hz;
    cmd.duration_ms = duration_ms;
    enqueueAudio(cmd);
}

void play_pcm(const int16_t* samples, size_t sample_count) {
    if (samples == nullptr || sample_count == 0) {
        return;
    }
    AudioCmd cmd{};
    cmd.type = AudioCmdType::Pcm;
    cmd.pcm_samples = samples;
    cmd.pcm_count = sample_count;
    enqueueAudio(cmd);
}

void set_volume(float volume) {
    getAudioOutput().setVolume(volume);
}

float get_volume() {
    return getAudioOutput().volume();
}
