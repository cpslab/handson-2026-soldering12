#pragma once

#include <Arduino.h>

// ============================================================
// ターゲットB: Seeed Studio XIAO ESP32S3 + Grove - スピーカー（107020001）
// ------------------------------------------------------------
// XIAO ESP32S3 シルク名と実 GPIO 番号の対応:
//   D0  = GPIO1  (音声出力 PDM + RCローパスフィルタ使用中 / ADC対応)
//   D1  = GPIO2  (空き / ADC対応)
//   D2  = GPIO3  (空き / ADC対応・JTAGストラッピング兼用)
//   D3  = GPIO4  (空き / ADC対応)
//   D4  = GPIO5  (Grove 1 白線 / I2C SDA / ADC対応)
//   D5  = GPIO6  (Grove 1 黄線 / I2C SCL / ADC対応)
//   D6  = GPIO43 (空き / UART0 TX)
//   D7  = GPIO44 (空き / UART0 RX)
//   D8  = GPIO7  (Grove 2 黄線 / SPI SCK / ADC対応)
//   D9  = GPIO8  (Grove 2 白線 / SPI MISO / ADC対応)
//   D10 = GPIO9  (空き / SPI MOSI / ADC対応)
// ============================================================

constexpr const char* BOARD_NAME = "Target B: XIAO ESP32S3 + Grove Speaker";

// --- オーディオ出力設定（I2S 1-line PDM DAC -> 1kΩ + 0.1μF RCフィルタ -> SIG） ---
constexpr int PIN_AUDIO_OUT = 1; // D0 (GPIO1)
constexpr uint32_t AUDIO_SAMPLE_RATE = 16000;
// Grove - スピーカー基板上の物理ポテンショメータで音量を調整するため初期値は 1.0
constexpr float AUDIO_DEFAULT_VOLUME = 1.0f;

// --- Grove 1 コネクタ（I2C & デジタル/ADC兼用: D5 / D4） ---
// Grove I2C 標準配列: 1番(黄)=SCL, 2番(白)=SDA
constexpr int GROVE1_PIN_YELLOW = 6; // D5 (GPIO6 / I2C SCL)
constexpr int GROVE1_PIN_WHITE  = 5; // D4 (GPIO5 / I2C SDA)
constexpr int GROVE1_PIN        = GROVE1_PIN_YELLOW;

// --- Grove 2 コネクタ（デジタル/ADC汎用: D8 / D9） ---
constexpr int GROVE2_PIN_YELLOW = 7; // D8 (GPIO7)
constexpr int GROVE2_PIN_WHITE  = 8; // D9 (GPIO8)
constexpr int GROVE2_PIN        = GROVE2_PIN_YELLOW;

// XIAO ESP32S3 では特別なボード固有初期化は不要（共通呼び出し用の空関数）
inline void boardInitHardware() {}
