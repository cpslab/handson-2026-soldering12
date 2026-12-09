#include "board_pins.h"
#include "ornament_api.h"

#include <Arduino.h>
#include <WiFi.h>
#include <cstring>
#include <esp_now.h>
#include <esp_wifi.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

namespace {

constexpr uint32_t kPacketMagic = 0x43505331UL; // "CPS1"
constexpr uint8_t kBroadcastMac[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
constexpr size_t kRecvQueueDepth = 8;

struct OrnamentPacket {
    uint32_t magic;
    uint8_t event_id;
    uint8_t reserved[3];
};

QueueHandle_t g_recv_queue = nullptr;
bool g_wireless_ready = false;

// Arduino-ESP32 v3.x (ESP-IDF v5) の ESP-NOW 受信コールバック
void onEspNowRecv(const esp_now_recv_info_t* /*info*/, const uint8_t* data, int len) {
    if (g_recv_queue == nullptr || data == nullptr || len != sizeof(OrnamentPacket)) {
        return;
    }

    OrnamentPacket pkt{};
    std::memcpy(&pkt, data, sizeof(pkt));
    if (pkt.magic != kPacketMagic) {
        return;
    }

    // 受信コールバックは Wi-Fi タスク上で動くため、キュー経由で main loop へ渡す
    xQueueSend(g_recv_queue, &pkt.event_id, 0);
}

} // namespace

bool wireless_init() {
    if (g_recv_queue == nullptr) {
        g_recv_queue = xQueueCreate(kRecvQueueDepth, sizeof(uint8_t));
        if (g_recv_queue == nullptr) {
            Serial.println("[Wireless] 受信キューの作成に失敗しました");
            return false;
        }
    }

    WiFi.mode(WIFI_STA);
    WiFi.setSleep(false);
    WiFi.disconnect();

    // 全5台で同じ Wi-Fi チャンネルに固定する
    esp_wifi_set_promiscuous(true);
    esp_wifi_set_channel(WIRELESS_WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
    esp_wifi_set_promiscuous(false);

    if (esp_now_init() != ESP_OK) {
        Serial.println("[Wireless] ESP-NOW の初期化に失敗しました");
        return false;
    }

    esp_now_register_recv_cb(onEspNowRecv);

    esp_now_peer_info_t peer{};
    std::memcpy(peer.peer_addr, kBroadcastMac, sizeof(kBroadcastMac));
    peer.channel = 0; // 現在のチャンネルを使用
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = false;

    if (esp_now_add_peer(&peer) != ESP_OK) {
        Serial.println("[Wireless] ブロードキャスト宛先の登録に失敗しました");
        return false;
    }

    g_wireless_ready = true;
    Serial.printf("[Wireless] ESP-NOW 準備完了 (CH=%u, MAC=%s)\n",
                  WIRELESS_WIFI_CHANNEL, WiFi.macAddress().c_str());
    return true;
}

bool send_wireless_event(uint8_t event_id) {
    if (!g_wireless_ready) {
        return false;
    }

    OrnamentPacket pkt{};
    pkt.magic = kPacketMagic;
    pkt.event_id = event_id;

    const esp_err_t err = esp_now_send(
        kBroadcastMac, reinterpret_cast<const uint8_t*>(&pkt), sizeof(pkt));
    return err == ESP_OK;
}

void wireless_update() {
    if (g_recv_queue == nullptr) {
        return;
    }

    uint8_t event_id = 0;
    while (xQueueReceive(g_recv_queue, &event_id, 0) == pdTRUE) {
        on_wireless_event(event_id);
    }
}
