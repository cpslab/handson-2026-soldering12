#include "audio_output.h"
#include "board_pins.h"

#include <Arduino.h>
#include <driver/i2s_std.h>

namespace {

class Max98357aAudioOutput final : public AudioOutput {
public:
    bool begin(uint32_t sample_rate) override {
        if (tx_chan_ != nullptr) {
            return true;
        }

        i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
        // 再生終了やアンダーフロー時に無音を自動出力して異音を防ぐ
        chan_cfg.auto_clear = true;

        if (i2s_new_channel(&chan_cfg, &tx_chan_, nullptr) != ESP_OK) {
            Serial.println("[Audio] I2S チャネル作成に失敗しました");
            tx_chan_ = nullptr;
            return false;
        }

        i2s_std_config_t std_cfg = {
            .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(sample_rate),
            .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
                I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
            .gpio_cfg = {
                .mclk = I2S_GPIO_UNUSED,
                .bclk = static_cast<gpio_num_t>(PIN_I2S_BCLK),
                .ws = static_cast<gpio_num_t>(PIN_I2S_WS),
                .dout = static_cast<gpio_num_t>(PIN_I2S_DOUT),
                .din = I2S_GPIO_UNUSED,
                .invert_flags = {
                    .mclk_inv = false,
                    .bclk_inv = false,
                    .ws_inv = false,
                },
            },
        };

        if (i2s_channel_init_std_mode(tx_chan_, &std_cfg) != ESP_OK) {
            Serial.println("[Audio] 標準 I2S モードの初期化に失敗しました");
            i2s_del_channel(tx_chan_);
            tx_chan_ = nullptr;
            return false;
        }

        if (i2s_channel_enable(tx_chan_) != ESP_OK) {
            Serial.println("[Audio] I2S チャネルの有効化に失敗しました");
            i2s_del_channel(tx_chan_);
            tx_chan_ = nullptr;
            return false;
        }

        return true;
    }

    size_t writeSamples(const int16_t* samples, size_t sample_count) override {
        if (tx_chan_ == nullptr || samples == nullptr || sample_count == 0) {
            return 0;
        }

        // MAX98357A の SD ピンは 3V3 接続（> 1.4V: Left チャネル出力モード）。
        // L / R 両スロットに同じサンプル値を書き込むことで確実に同振幅で出力する
        constexpr size_t kChunkFrames = 64;
        int16_t stereo_buf[kChunkFrames * 2];
        size_t total_written = 0;

        while (total_written < sample_count) {
            size_t frames = sample_count - total_written;
            if (frames > kChunkFrames) {
                frames = kChunkFrames;
            }

            for (size_t i = 0; i < frames; ++i) {
                const int16_t scaled = applyVolume(samples[total_written + i]);
                stereo_buf[i * 2]     = scaled;
                stereo_buf[i * 2 + 1] = scaled;
            }

            size_t bytes_written = 0;
            const esp_err_t err = i2s_channel_write(
                tx_chan_, stereo_buf, frames * 2 * sizeof(int16_t), &bytes_written, portMAX_DELAY);
            if (err != ESP_OK) {
                break;
            }
            total_written += bytes_written / (2 * sizeof(int16_t));
        }

        return total_written;
    }

private:
    i2s_chan_handle_t tx_chan_ = nullptr;
};

} // namespace

AudioOutput& getAudioOutput() {
    static Max98357aAudioOutput instance;
    return instance;
}
