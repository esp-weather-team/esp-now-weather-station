// ============================================================
//  ESP #2 — RECEIVER (ESP32 + I2C LCD 16x2)
//  Libraries: LiquidCrystal_I2C
//  Works on ESP32 Arduino core 2.x and 3.x
// ============================================================
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- SETTINGS ----------------
#define I2C_SDA            16
#define I2C_SCL            17
#define LCD_ADDR           0x27   // or 0x3F
#define ESPNOW_CHANNEL     1      // MUST match the sender
#define SIGNAL_TIMEOUT_MS  15000
// ------------------------------------------

// Data packet — MUST be identical to the sender
typedef struct __attribute__((packed)) {
  uint8_t  sensorId;
  uint8_t  status;       // 0 = OK, 1 = DHT22 read error
  uint32_t counter;
  float    temperature;
  float    humidity;
} SensorData;

LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

SensorData rxBuf;
volatile bool newData   = false;
volatile bool badPacket = false;   // packet with wrong size arrived
volatile int  badLen    = 0;
portMUX_TYPE  rxMux     = portMUX_INITIALIZER_UNLOCKED;

uint32_t lastRxMs   = 0;
bool     hasData    = false;
bool     signalLost = false;

void lcdLine(uint8_t row, const char *text) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%-16s", text);
  lcd.setCursor(0, row);
  lcd.print(buf);
}

#if ESP_IDF_VERSION_MAJOR >= 5
void onDataRecv(const esp_now_recv_info_t *info, const uint8_t *data, int len) {
#else
void onDataRecv(const uint8_t *mac, const uint8_t *data, int len) {
#endif
  if (len != sizeof(SensorData)) {   // struct mismatch / foreign device
    badLen    = len;
    badPacket = true;
    return;
  }
  portENTER_CRITICAL(&rxMux);
  memcpy(&rxBuf, data, sizeof(SensorData));
  newData = true;
  portEXIT_CRITICAL(&rxMux);
}

void setup() {
  Serial.begin(115200);
  delay(500);
  Serial.println("\n=== ESP #2: RECEIVER (LCD) ===");

  Wire.begin(I2C_SDA, I2C_SCL);
  lcd.init();
  lcd.backlight();
  lcdLine(0, "ESP-NOW receiver");
  lcdLine(1, "Waiting data...");

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();
  esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);

  uint8_t mac[6];
  esp_wifi_get_mac(WIFI_IF_STA, mac);
  uint8_t ch; wifi_second_chan_t sc;
  esp_wifi_get_channel(&ch, &sc);
  Serial.printf("Receiver MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
                mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.printf("Wi-Fi channel: %u\n", ch);

  if (esp_now_init() != ESP_OK) {
    Serial.println("ERROR: ESP-NOW init failed");
    lcdLine(1, "ESP-NOW ERROR!");
    while (true) delay(1000);
  }
  esp_now_register_recv_cb(onDataRecv);
  Serial.println("ESP-NOW OK, waiting for data...");
}

void loop() {
  if (badPacket) {
    badPacket = false;
    Serial.printf("WARNING: packet with wrong size %d (expected %u) - struct mismatch?\n",
                  badLen, (unsigned)sizeof(SensorData));
  }

  if (newData) {
    SensorData d;
    portENTER_CRITICAL(&rxMux);
    d = rxBuf;
    newData = false;
    portEXIT_CRITICAL(&rxMux);

    lastRxMs   = millis();
    hasData    = true;
    signalLost = false;

    if (d.status != 0) {
      lcdLine(0, "DHT22 error!");
      lcdLine(1, "Check sensor");
      Serial.printf("Sensor %u #%lu DHT22 READ ERROR\n",
                    d.sensorId, (unsigned long)d.counter);
    } else {
      char line[24];
      snprintf(line, sizeof(line), "Temp: %.1f\xDF" "C", d.temperature);
      lcdLine(0, line);
      snprintf(line, sizeof(line), "Hum:  %.1f %%", d.humidity);
      lcdLine(1, line);
      Serial.printf("Sensor %u #%lu T=%.1f C H=%.1f %%\n",
                    d.sensorId, (unsigned long)d.counter, d.temperature, d.humidity);
    }
  }

  if (hasData && !signalLost && millis() - lastRxMs > SIGNAL_TIMEOUT_MS) {
    signalLost = true;
    lcdLine(1, "!! No signal !!");
    Serial.println("WARNING: no data from sender");
  }

  delay(10);
}
