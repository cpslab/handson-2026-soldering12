#pragma once

#include <Arduino.h>

// ============================================================
// ターゲットA: Seeed Studio XIAO ESP32C6 + MAX98357A（I2S D級アンプ）
// ------------------------------------------------------------
// XIAO ESP32C6 シルク名と実 GPIO 番号の対応:
//   D0  = GPIO0  (I2S BCLK 使用中 / ADC対応)
//   D1  = GPIO1  (I2S LRC/WS 使用中 / ADC対応)
//   D2  = GPIO2  (I2S DIN 使用中 / ADC対応)
//   D3  = GPIO21 (空き / デジタル)
//   D4  = GPIO22 (Grove 1 白線 / I2C SDA)
//   D5  = GPIO23 (Grove 1 黄線 / I2C SCL)
//   D6  = GPIO16 (空き / UART0 TX)
//   D7  = GPIO17 (空き / UART0 RX)
//   D8  = GPIO19 (Grove 2 黄線 / SPI SCK)
//   D9  = GPIO20 (Grove 2 白線 / SPI MISO)
//   D10 = GPIO18 (空き / SPI MOSI)
//
// ※注意: XIAO ESP32C6 では ADC 対応ピンが D0〜D2 のみ（I2S で使用中）のため、
//   Grove 1 / Grove 2 はデジタル入出力・I2C・UART・SPI として利用してください。
//   （analogRead() を伴うアナログセンサは接続できません）
// ============================================================

constexpr const char* BOARD_NAME = "Target A: XIAO ESP32C6 + MAX98357A";

// --- オーディオ出力設定（標準 I2S 出力 -> MAX98357A） ---
constexpr int PIN_I2S_BCLK = 0; // D0 (GPIO0) -> アンプ BCLK
constexpr int PIN_I2S_WS   = 1; // D1 (GPIO1) -> アンプ LRC (WS)
constexpr int PIN_I2S_DOUT = 2; // D2 (GPIO2) -> アンプ DIN
// ※ アンプの VIN は 5V、SD は 3V3（常時有効・Left チャネル出力）、GAIN は未接続（9dB）
constexpr uint32_t AUDIO_SAMPLE_RATE = 16000;
// USB 給電 + 4Ω 3W スピーカー保護のため、初期音量は控えめに設定（0.0〜1.0）
constexpr float AUDIO_DEFAULT_VOLUME = 0.25f;

// --- Grove 1 コネクタ（I2C & デジタル兼用: D5 / D4） ---
// Grove I2C 標準配列: 1番(黄)=SCL, 2番(白)=SDA
constexpr int GROVE1_PIN_YELLOW = 23; // D5 (GPIO23 / I2C SCL)
constexpr int GROVE1_PIN_WHITE  = 22; // D4 (GPIO22 / I2C SDA)
constexpr int GROVE1_PIN        = GROVE1_PIN_YELLOW;

// --- Grove 2 コネクタ（デジタル汎用: D8 / D9） ---
constexpr int GROVE2_PIN_YELLOW = 19; // D8 (GPIO19)
constexpr int GROVE2_PIN_WHITE  = 20; // D9 (GPIO20)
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
