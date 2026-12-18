// ============================================================
//  ESP #1 — TEMPERATURE SENDER (ESP32 + DHT22)
//  Libraries: "DHT sensor library" by Adafruit (+ Adafruit Unified Sensor)
//  Works on ESP32 Arduino core 2.x and 3.x
// ============================================================
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <DHT.h>

// ---------------- SETTINGS ----------------
#define DHT_PIN           16
#define DHT_TYPE          DHT22
#define SENSOR_ID         1
#define SEND_INTERVAL_MS  5000   // DHT22 needs >= 2 s
#define ESPNOW_CHANNEL    1      // MUST match the receiver

// MAC of ESP #2 (receiver)
uint8_t receiverMac[] = {0x20, 0x50, 0x0D, 0x8B, 0x9C, 0x98};
// ------------------------------------------

// Data packet — MUST be identical in the receiver
typedef struct __attribute__((packed)) {
  uint8_t  sensorId;
  uint8_t  status;       // 0 = OK, 1 = DHT22 read error
  uint32_t counter;
  float    temperature;  // °C
  float    humidity;     // %RH
} SensorData;

SensorData packet = {};
DHT dht(DHT_PIN, DHT_TYPE);

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 5, 0)
void onDataSent(const wifi_tx_info_t *info, esp_now_send_status_t status) {
#else
void onDataSent(const uint8_t *mac, esp_now_send_status_t status) {
#endif
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "  -> received by ESP #2"
                                                : "  -> NOT received (check MAC / channel / distance)");
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== ESP #1: Temperature SENDER (DHT22) ===");

  dht.begin();

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
  // WiFi.setTxPower(WIFI_POWER_8_5dBm);  // uncomment for cheap ESP32-C3 boards

  // Diagnostics: own MAC, target MAC, real channel
  uint8_t mac[6];
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  uint8_t ch; wifi_second_chan_t sc;
  esp_wifi_get_channel(&ch, &sc);
  Serial.printf("Sender MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.printf("Target MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                receiverMac[0], receiverMac[1], receiverMac[2],
                receiverMac[3], receiverMac[4], receiverMac[5]);
  Serial.printf("Wi-Fi channel: %u\n", ch);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ERROR: ESP-NOW init failed");
    while (true) delay(1000);
  }
  esp_now_register_send_cb(onDataSent);

  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, receiverMac, 6);
  peer.channel = ESPNOW_CHANNEL;
  peer.ifidx   = WIFI_IF_STA;
  peer.encrypt = false;
  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("ERROR: could not add receiver as peer");
    while (true) delay(1000);
  }
  Serial.println("ESP-NOW OK, sending...");
}

void loop() {
  delay(SEND_INTERVAL_MS);

  float t = dht.readTemperature();
  float h = dht.readHumidity();

  packet.sensorId = SENSOR_ID;
  packet.counter++;

  if (isnan(t) || isnan(h)) {
    Serial.println("WARNING: DHT22 read failed (wiring / pull-up) - sending error packet");
    packet.status      = 1;
    packet.temperature = 0;
    packet.humidity    = 0;
  } else {
    packet.status      = 0;
    packet.temperature = t;
    packet.humidity    = h;
  }

  esp_err_t r = esp_now_send(receiverMac, (uint8_t *)&packet, sizeof(packet));
  Serial.printf("#%lu status=%u T=%.1f C H=%.1f %% [%s]\n",
                (unsigned long)packet.counter, packet.status,
                packet.temperature, packet.humidity,
                r == ESP_OK ? "sent" : esp_err_to_name(r));
}
