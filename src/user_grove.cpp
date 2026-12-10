#include <Arduino.h>
#include "board_pins.h"
#include "ornament_api.h"

// ============================================================================
// B3生が改造するファイル（原則このファイルだけを編集すれば OK！）
// ----------------------------------------------------------------------------
// 【使える Grove ピン定数】（ESP32C6 / ESP32S3 の違いは自動で切り替わります）
//   Grove 1（デジタル & I2C 兼用）:
//     - GROVE1_PIN       : 1番ピン（黄線 / SCL 兼用）
//     - GROVE1_PIN_WHITE : 2番ピン（白線 / SDA 兼用）
//   Grove 2（デジタル & アナログ analogRead & I2C 兼用）:
//     - GROVE2_PIN       : 1番ピン（黄線 / アナログ入力・SCL 兼用）
//     - GROVE2_PIN_WHITE : 2番ピン（白線 / アナログ入力・SDA 兼用）
//
// 【使える便利関数】
//   - play_chime(0);         // チャイム音を鳴らす（0, 1, 2 の3種類）
//   - play_tone(440, 200);   // 指定した周波数[Hz]・時間[ms]の音を鳴らす
//   - set_volume(0.3f);      // 音量を変える（0.0〜1.0）
//   - send_wireless_event(1);// 他のオーナメントへ無線の合図（0〜255）を送る
//   - grove2_use_i2c();      // Grove 2 で I2C を使うとき、Wire.begin() の前に呼ぶ
//
// ※ 注意:
//   1. delay() を使っても音と無線の受信は止まりませんが、grove1_loop() と
//      grove2_loop() は順番に呼ばれるため、長い delay() を入れると
//      もう片方のセンサの反応も待ちます。
//   2. アナログセンサ（analogRead()）を使う場合は Grove 2（GROVE2_PIN）に
//      つないでください（Grove 1 の D4/D5 は ESP32C6 で ADC 非対応です）。
//   3. I2C モジュールは Grove 1（そのまま Wire.begin()）でも
//      Grove 2（grove2_use_i2c() を呼んでから Wire.begin()）でも使えます。
//      ※ ESP32C6 は汎用 I2C が1系統のため、I2C モジュールを2個同時に使う場合は
//        Grove I2C ハブを使って1つのポートから分岐してください。
// ============================================================================

// ==========================================================
// Grove 1 コネクタ（例：ボタン・タッチセンサ・人感・I2C センサなど）
// Seeed Wiki のサンプルコードの setup() / loop() をここに貼り付けよう！
// ==========================================================
void grove1_setup() {
    // --- 例: Grove ボタン / タッチセンサを Grove 1 につなぐ場合 ---
    // pinMode(GROVE1_PIN, INPUT);
}

void grove1_loop() {
    // --- 例: 押されたら音を鳴らして、他のオーナメントに合図を送る ---
    // if (digitalRead(GROVE1_PIN) == HIGH) {
    //     play_chime(1);
    //     send_wireless_event(1);
    //     delay(300);
    // }
}

// ==========================================================
// Grove 2 コネクタ（例：LED モジュール・フルカラー LED など）
// ==========================================================
void grove2_setup() {
    // 未接続のままでも安全なよう、初期状態では出力 LOW にしています
    pinMode(GROVE2_PIN, OUTPUT);
    digitalWrite(GROVE2_PIN, LOW);
}

void grove2_loop() {
    // 常時光らせたいパターンがあればここに書く
}

// ==========================================================
// 他のオーナメントから無線の合図（send_wireless_event）が届いたときの動作
// ==========================================================
void on_wireless_event(uint8_t event_id) {
    Serial.printf("[Grove] 無線イベント受信: id=%u\n", event_id);

    // 合図を受け取ったらチャイムを鳴らし、Grove 2 の LED を少し点滅させる
    play_chime(1);
    digitalWrite(GROVE2_PIN, HIGH);
    delay(200);
    digitalWrite(GROVE2_PIN, LOW);
}
