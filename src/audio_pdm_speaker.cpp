#include "audio_output.h"
#include "board_pins.h"

#include <Arduino.h>
#include <driver/i2s_pdm.h>
#include <soc/soc_caps.h>

namespace {

class PdmSpeakerAudioOutput final : public AudioOutput {
public:
    bool begin(uint32_t sample_rate) override {
        if (tx_chan_ != nullptr) {
            return true;
        }

        // PDM 送信は I2S_NUM_0 のみ対応
        i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_0, I2S_ROLE_MASTER);
        // 再生終了やアンダーフロー時に無音を自動出力して異音を防ぐ
        chan_cfg.auto_clear = true;

        if (i2s_new_channel(&chan_cfg, &tx_chan_, nullptr) != ESP_OK) {
            Serial.println("[Audio] PDM チャネル作成に失敗しました");
            tx_chan_ = nullptr;
            return false;
        }

        // 1-line DAC モードにより、CLK 配線なしの単線 (DOUT) + RC ローパスフィルタで
        // 疑似アナログ音声波形を Grove スピーカーへ出力する
        i2s_pdm_tx_config_t pdm_cfg = {
            .clk_cfg = I2S_PDM_TX_CLK_DAC_DEFAULT_CONFIG(sample_rate),
            .slot_cfg = I2S_PDM_TX_SLOT_DAC_DEFAULT_CONFIG(
                I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_MONO),
            .gpio_cfg = {
                .clk = I2S_GPIO_UNUSED,
                .dout = static_cast<gpio_num_t>(PIN_AUDIO_OUT),
#if SOC_I2S_PDM_MAX_TX_LINES > 1
                .dout2 = I2S_GPIO_UNUSED,
#endif
                .invert_flags = {
                    .clk_inv = false,
                },
            },
        };

        if (i2s_channel_init_pdm_tx_mode(tx_chan_, &pdm_cfg) != ESP_OK) {
            Serial.println("[Audio] PDM TX DAC モードの初期化に失敗しました");
            i2s_del_channel(tx_chan_);
            tx_chan_ = nullptr;
            return false;
        }

        if (i2s_channel_enable(tx_chan_) != ESP_OK) {
            Serial.println("[Audio] PDM チャネルの有効化に失敗しました");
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

        constexpr size_t kChunkSamples = 128;
        int16_t mono_buf[kChunkSamples];
        size_t total_written = 0;

        while (total_written < sample_count) {
            size_t count = sample_count - total_written;
            if (count > kChunkSamples) {
                count = kChunkSamples;
            }

            for (size_t i = 0; i < count; ++i) {
                mono_buf[i] = applyVolume(samples[total_written + i]);
            }

            size_t bytes_written = 0;
            const esp_err_t err = i2s_channel_write(
                tx_chan_, mono_buf, count * sizeof(int16_t), &bytes_written, portMAX_DELAY);
            if (err != ESP_OK) {
                break;
            }
            total_written += bytes_written / sizeof(int16_t);
        }

        return total_written;
    }

private:
    i2s_chan_handle_t tx_chan_ = nullptr;
};

} // namespace

AudioOutput& getAudioOutput() {
    static PdmSpeakerAudioOutput instance;
    return instance;
}
