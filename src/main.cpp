#include <Arduino.h>
#include <Wire.h>
#include <freertos/FreeRTOS.h>
#include <freertos/timers.h>
#include "board_pins.h"
#include "ornament_api.h"

namespace {

constexpr uint32_t kChristmasSongIntervalMs = 10'000;

void printTestHelp() {
    Serial.println("--- 動作確認コマンド（シリアルモニタから送信）---");
    Serial.println("  c : クリスマス曲（We Wish You a Merry Christmas）を鳴らす");
    Serial.println("  1 : チャイム1（ジングルベル風）を鳴らす");
    Serial.println("  2 : チャイム2（きらきらベル）を鳴らす");
    Serial.println("  s : 無線テストイベント (id=1) をブロードキャスト送信");
    Serial.println("  + : ソフトウェア音量を +0.1 上げる");
    Serial.println("  - : ソフトウェア音量を -0.1 下げる");
}

void handleSerialTestCommands() {
    while (Serial.available() > 0) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == 'c' || ch == 'C') {
            Serial.println("[Test] チャイム 0 再生");
            play_chime(0);
        } else if (ch == '1') {
            Serial.println("[Test] チャイム 1 再生");
            play_chime(1);
        } else if (ch == '2') {
            Serial.println("[Test] チャイム 2 再生");
            play_chime(2);
        } else if (ch == 's' || ch == 'S') {
            const bool ok = send_wireless_event(1);
            Serial.printf("[Test] 無線イベント送信 (id=1): %s\n", ok ? "OK" : "NG");
        } else if (ch == '+') {
            set_volume(get_volume() + 0.1f);
            Serial.printf("[Test] 音量: %.2f\n", get_volume());
        } else if (ch == '-') {
            set_volume(get_volume() - 0.1f);
            Serial.printf("[Test] 音量: %.2f\n", get_volume());
        }
    }
}

} // namespace

void grove1_use_i2c() {
    Wire.setPins(GROVE1_PIN_WHITE, GROVE1_PIN_YELLOW);
}

void grove2_use_i2c() {
    Wire.setPins(GROVE2_PIN_WHITE, GROVE2_PIN_YELLOW);
}

void setup() {
    // モバイルバッテリー等での単独起動時に停止しないよう while (!Serial) は書かない
    Serial.begin(115200);
    delay(300);

    boardInitHardware();

    Serial.println();
    Serial.println("==========================================");
    Serial.printf("  %s\n", BOARD_NAME);
    Serial.printf("  Grove 1: Yellow=GPIO%d, White=GPIO%d\n",
                  GROVE1_PIN_YELLOW, GROVE1_PIN_WHITE);
    Serial.printf("  Grove 2: Yellow=GPIO%d, White=GPIO%d\n",
                  GROVE2_PIN_YELLOW, GROVE2_PIN_WHITE);
    Serial.println("==========================================");

    if (!audio_init()) {
        Serial.println("[System] オーディオ初期化に失敗しました");
    } else {
        Serial.printf("[Audio] 初期化完了 (初期音量: %.2f)\n", get_volume());
    }

    wireless_init();

    // B3生が実装する Grove 1 / Grove 2 の初期化
    grove1_setup();
    grove2_setup();

    // 起動時に鳴らし、以後は Grove の delay() に影響されないタイマーで再生を予約する。
    play_chime(0);
    const TimerHandle_t christmasSongTimer = xTimerCreate(
        "christmas_song", pdMS_TO_TICKS(kChristmasSongIntervalMs), pdTRUE, nullptr,
        [](TimerHandle_t) { play_chime(0); });
    if (christmasSongTimer == nullptr || xTimerStart(christmasSongTimer, 0) != pdPASS) {
        Serial.println("[System] クリスマス曲の繰り返しタイマーを開始できませんでした");
    }
    printTestHelp();
}

void loop() {
    wireless_update();
    handleSerialTestCommands();

    // B3生が実装する Grove 1 / Grove 2 のループ処理
    grove1_loop();
    grove2_loop();

    delay(1);
}
