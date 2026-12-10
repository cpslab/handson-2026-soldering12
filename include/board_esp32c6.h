#pragma once

#include <Arduino.h>

// ============================================================
// ターゲットA: Seeed Studio XIAO ESP32C6 + MAX98357A（I2S D級アンプ）
// ------------------------------------------------------------
// XIAO ESP32C6 シルク名と実 GPIO 番号の対応:
//   D0  = GPIO0  (Grove 2 黄線 / ADC1_CH0・デジタル・I2C SCL可)
//   D1  = GPIO1  (Grove 2 白線 / ADC1_CH1・デジタル・I2C SDA可)
//   D2  = GPIO2  (空き / ADC1_CH2・デジタル)
//   D3  = GPIO21 (空き / デジタル)
//   D4  = GPIO22 (Grove 1 白線 / 標準 I2C SDA・デジタル)
//   D5  = GPIO23 (Grove 1 黄線 / 標準 I2C SCL・デジタル)
//   D6  = GPIO16 (空き / UART0 TX)
//   D7  = GPIO17 (空き / UART0 RX)
//   D8  = GPIO19 (I2S LRC/WS 使用中)
//   D9  = GPIO20 (I2S BCLK 使用中)
//   D10 = GPIO18 (I2S DIN 使用中)
//
// ※ Grove 1 はデジタル入出力・I2C に、Grove 2 はデジタル入出力・アナログ(analogRead)・
//   I2C (grove2_use_i2c() 併用) に対応しています。
//   ESP32-C6 の汎用ハードウェア I2C (Wire) は 1 系統のみのため、
//   I2C モジュールを 2 個同時に使う場合は Grove I2C ハブで 1 ポートから分岐してください。
// ============================================================

constexpr const char* BOARD_NAME = "Target A: XIAO ESP32C6 + MAX98357A";

// --- オーディオ出力設定（標準 I2S 出力 -> MAX98357A） ---
// XIAO 右側ヘッダ（5V, GND, 3V3, D10, D9, D8）と MAX98357A の並び順を揃えた配置
constexpr int PIN_I2S_DOUT = 18; // D10 (GPIO18) -> アンプ DIN
constexpr int PIN_I2S_BCLK = 20; // D9  (GPIO20) -> アンプ BCLK
constexpr int PIN_I2S_WS   = 19; // D8  (GPIO19) -> アンプ LRC (WS)
// ※ アンプの VIN は 5V、SD は 3V3（常時有効・Left チャネル出力）、GAIN は未接続（9dB）
constexpr uint32_t AUDIO_SAMPLE_RATE = 16000;
// USB 給電 + 4Ω 3W スピーカー保護のため、初期音量は控えめに設定（0.0〜1.0）
constexpr float AUDIO_DEFAULT_VOLUME = 0.25f;

// --- Grove 1 コネクタ（I2C & デジタル兼用: D5 / D4） ---
// Grove I2C 標準配列: 1番(黄)=SCL, 2番(白)=SDA
constexpr int GROVE1_PIN_YELLOW = 23; // D5 (GPIO23 / I2C SCL)
constexpr int GROVE1_PIN_WHITE  = 22; // D4 (GPIO22 / I2C SDA)
constexpr int GROVE1_PIN        = GROVE1_PIN_YELLOW;

// --- Grove 2 コネクタ（デジタル & アナログ ADC & I2C 兼用: D0 / D1） ---
constexpr int GROVE2_PIN_YELLOW = 0; // D0 (GPIO0 / ADC1_CH0)
constexpr int GROVE2_PIN_WHITE  = 1; // D1 (GPIO1 / ADC1_CH1)
constexpr int GROVE2_PIN        = GROVE2_PIN_YELLOW;

// --- XIAO ESP32C6 内蔵 RF アンテナスイッチ設定 ---
// GPIO3 (Active LOW) でスイッチ電源を有効化し、GPIO14 で内蔵/外部アンテナを切り替える
constexpr int PIN_RF_SWITCH_EN  = 3;
constexpr int PIN_RF_ANT_SELECT = 14;
constexpr bool USE_EXTERNAL_ANTENNA = false; // 内蔵セラミックアンテナを使用

inline void boardInitHardware() {
    pinMode(PIN_RF_SWITCH_EN, OUTPUT);
    digitalWrite(PIN_RF_SWITCH_EN, LOW); // RFスイッチを有効化
    pinMode(PIN_RF_ANT_SELECT, OUTPUT);
    digitalWrite(PIN_RF_ANT_SELECT, USE_EXTERNAL_ANTENNA ? HIGH : LOW);
}
