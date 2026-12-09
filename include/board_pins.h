#pragma once

// platformio.ini の build_flags で指定されたターゲットに応じてピン定義を読み込む
#if defined(TARGET_ESP32C6)
    #include "board_esp32c6.h"
#elif defined(TARGET_ESP32S3)
    #include "board_esp32s3.h"
#else
    #error "TARGET_ESP32C6 or TARGET_ESP32S3 must be defined"
#endif

// 全5台共通の無線通信（ESP-NOW）チャンネル
constexpr uint8_t WIRELESS_WIFI_CHANNEL = 1;
