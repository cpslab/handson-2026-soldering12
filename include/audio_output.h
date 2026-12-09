#pragma once

#include <cstddef>
#include <cstdint>

/**
 * @brief オーディオ出力を抽象化する共通インターフェース。
 *
 * ターゲット別のハードウェア差分（MAX98357A の標準 I2S と
 * Grove スピーカーの PDM DAC）をこのインターフェースの背後に隠蔽する。
 */
class AudioOutput {
public:
    virtual ~AudioOutput() = default;

    /**
     * @brief オーディオ出力ペリフェラルを指定サンプルレートで初期化する。
     */
    virtual bool begin(uint32_t sample_rate) = 0;

    /**
     * @brief 16bit モノラル PCM サンプル列を出力する（内部でソフト音量を適用）。
     * @return 実際に出力できたサンプル数
     */
    virtual size_t writeSamples(const int16_t* samples, size_t sample_count) = 0;

    /**
     * @brief ソフトウェア音量（0.0〜1.0）を設定する（範囲外は自動クランプ）。
     */
    void setVolume(float volume);

    /**
     * @brief 現在のソフトウェア音量（0.0〜1.0）を返す。
     */
    float volume() const { return volume_; }

protected:
    /**
     * @brief 1サンプルにソフト音量を乗算し、int16_t 範囲にクリップする。
     */
    int16_t applyVolume(int16_t sample) const;

private:
    volatile float volume_ = 1.0f;
};

/**
 * @brief ビルドターゲットに応じた AudioOutput 実装インスタンスを返す。
 */
AudioOutput& getAudioOutput();
