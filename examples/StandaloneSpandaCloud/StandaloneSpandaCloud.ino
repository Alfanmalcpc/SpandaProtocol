#include <Arduino.h>
#include <WiFi.h>
#include <SpandaProtocol.h>

// ============================================================================
//  Contoh Resmi SpandaProtocol v0.0.3 — Mode Mandiri (Tanpa Wajib Vega)
//  Salin Project ID (`sp-xxxxxxxx`) & Device Key (`spk_...`) dari sidebar
//  Spanda Studio (https://spanda.bajza.my.id) lalu unggah ke ESP32 Anda.
// ============================================================================

static const char* WIFI_SSID         = "NAMA_WIFI_ANDA";
static const char* WIFI_PASS         = "SANDI_WIFI_ANDA";
static const char* SPANDA_PROJECT_ID = "sp-xxxxxxxx";
static const char* SPANDA_DEVICE_KEY = "spk_xxxxxxxxxxxxxxxxxxxxxxxx";

SpandaProto::StandaloneClient spanda;
SpandaProto::SensorFeed       sensors;

void onSpandaCommand(SpandaProto::WidgetTarget target,
                     const String& targetName,
                     const String& payloadJson) {
  Serial.print("[SPANDA CMD] target=");
  Serial.print(targetName);
  Serial.print(" payload=");
  Serial.println(payloadJson);

  if (target == SpandaProto::TARGET_OLED) {
    String l0 = SpandaProto::extractJsonString(payloadJson, "l0", "");
    String l1 = SpandaProto::extractJsonString(payloadJson, "l1", "");
    Serial.println("[OLED] " + l0 + " | " + l1);
  } else if (target == SpandaProto::TARGET_LCD) {
    String l0 = SpandaProto::extractJsonString(payloadJson, "l0", "");
    String l1 = SpandaProto::extractJsonString(payloadJson, "l1", "");
    Serial.println("[LCD] " + l0 + " | " + l1);
  }
}

void setup() {
  Serial.begin(115200);
  delay(400);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Menghubungkan Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print('.');
  }
  Serial.println("\nWi-Fi terhubung!");

  // Mulai koneksi langsung ke Spanda Studio (tanpa Vega)
  spanda.begin(SPANDA_PROJECT_ID, SPANDA_DEVICE_KEY);
  spanda.setSyncIntervalMs(3000);
  spanda.enableAutoGpioControl(true); // Otomatis jalankan LED/GPIO/PWM/Relay aman
  spanda.onCommand(onSpandaCommand);
}

void loop() {
  // Contoh kirim pembacaan sensor nyata (hingga 64 sensor / kanal analog)
  // sensors.set("temp", 29.4f);
  // sensors.set("hum", 62.0f);
  // sensors.set("volt", 12.15f);
  // sensors.setChannel(0, (float)analogReadMilliVolts(4));

  if (spanda.loop(sensors)) {
    Serial.print("[SPANDA SYNC] HTTP ");
    Serial.print(spanda.lastHttpCode());
    Serial.print(" | Sensors=");
    Serial.println(sensors.count());
  }
  delay(20);
}
