#pragma once

#include <cstddef>
#include <cstdint>

// ============================================================
// システム初期化・更新 API（main.cpp から使用）
// ============================================================
bool audio_init();
bool wireless_init();
void wireless_update();

// ============================================================
// オーナメント共通 API（user_grove.cpp から呼び出して使える関数）
// ============================================================

/**
 * @brief 内蔵チャイム音を非同期で再生する（delay() の影響を受けにくい）。
 * @param pattern 0: 起動曲（We Wish You a Merry Christmas）, 1: ジングルベル風, 2: きらきらベル
 */
void play_chime(uint8_t pattern = 0);

/**
 * @brief 指定した周波数・長さのサイン波を非同期で再生する。
 * @param freq_hz     周波数 [Hz]（0 を指定すると無音ポーズ）
 * @param duration_ms 再生時間 [ms]
 */
void play_tone(uint16_t freq_hz, uint16_t duration_ms);

/**
 * @brief 16bit モノラル PCM 配列を非同期で再生する。
 *        配列データは再生完了まで有効な静的配列（const 等）を渡すこと。
 */
void play_pcm(const int16_t* samples, size_t sample_count);

/**
 * @brief ソフトウェア音量（0.0〜1.0）を設定する。
 */
void set_volume(float volume);

/**
 * @brief 現在のソフトウェア音量（0.0〜1.0）を取得する。
 */
float get_volume();

/**
 * @brief 同じチャンネルの他のオーナメントへイベント番号（0〜255）を無線送信する。
 */
bool send_wireless_event(uint8_t event_id);

/**
 * @brief 標準 I2C (Wire) のピンを Grove 1 (白=SDA, 黄=SCL) に設定する。
 *        Wire.begin() やセンサの begin() の前に呼ぶ（起動時のデフォルトは Grove 1）。
 */
void grove1_use_i2c();

/**
 * @brief 標準 I2C (Wire) のピンを Grove 2 (白=SDA, 黄=SCL) に設定する。
 *        Grove 2 に I2C モジュールをつないだときは setup の先頭でこれを呼ぶ。
 */
void grove2_use_i2c();

// ============================================================
// B3生が編集する Grove ポート別スロット関数（src/user_grove.cpp で実装）
// ============================================================
void grove1_setup();
void grove1_loop();
void grove2_setup();
void grove2_loop();
void on_wireless_event(uint8_t event_id);
