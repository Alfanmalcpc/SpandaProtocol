#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#ifdef ARDUINO
  #include <Arduino.h>
#endif

// ============================================================================
//  SPANDA — Library Protokol IoT, Kanvas Widget & Kendali Hardware v0.0.2
//  Fokus     : Web/APK IoT Kanvas Bebas (OLED, LCD, LED, GPIO, MCP23017,
//              PWM/Servo, Multi-Sensor Feed, Sinyal RF/Wi-Fi) + ID Proyek Lepas-Pasang
//  Arsitektur: ESP32-S3 | ESP32 Dual-Core | ESP32-C3
//
//  Catatan Arsitektur:
//    Library ini BERDIRI SENDIRI (tidak wajib menyertakan VegaProtocol.h).
//    - Mode Mandiri (Standalone IoT): gunakan SpandaProtocol.h saja dengan
//      Project ID unik (`sp-xxxxxxxx`).
//    - Mode Tertaut Vega (Detachable): ID proyek Spanda otomatis masuk ke
//      tiket Wi-Fi Provisioning Vega dan tetap bisa dilepas-pasang kapan saja.
// ============================================================================

namespace SpandaProto {

static constexpr uint8_t  SPANDA_VER         = 0x01;
static constexpr uint8_t  MAX_LINKED_PROJ    = 8;
static constexpr size_t   MAX_PROJECT_ID_LEN = 24;

// Jenis Chip untuk Strapping Pin Guard IoT
enum ChipType : uint8_t {
  CHIP_UNKNOWN  = 0,
  CHIP_ESP32_C3 = 1,
  CHIP_ESP32    = 2,
  CHIP_ESP32_S3 = 3
};

// Target Kendali Widget dari Kanvas Spanda
enum WidgetTarget : uint8_t {
  TARGET_NONE      = 0x00,
  TARGET_OLED      = 0x01, // Layar OLED SSD1306 I2C (4 baris)
  TARGET_LCD       = 0x02, // Layar LCD 16x2 I2C (2 baris)
  TARGET_LED       = 0x03, // Kontrol LED / Output Digital (GPIO atau MCP23017)
  TARGET_GPIO      = 0x04, // Output/Input GPIO langsung
  TARGET_MCP23017  = 0x05, // Ekspander I2C 16-kanal (Port A 0..7, Port B 8..15)
  TARGET_PWM       = 0x06, // Kontrol kecerahan / kecepatan motor PWM
  TARGET_SERVO     = 0x07, // Sudut Servo 0..180 derajat
  TARGET_PINS      = 0x08, // Pemetaan ulang pin GPIO Matrix
  TARGET_SIGNAL    = 0x09, // Pemindaian sinyal Wi-Fi / RF & telemetri
  TARGET_SENSOR    = 0x0A, // Permintaan baca sensor I2C/analog
  TARGET_AUTOPROBE = 0x0B  // Pindai otomatis modul I2C/UART
};

// Bitmask Modul Hardware IoT Terdeteksi (selaras dengan Spanda & Vega)
enum IoModuleFlags : uint16_t {
  IO_NONE         = 0x0000,
  IO_OLED_SSD1306 = 0x0001,
  IO_LCD_I2C      = 0x0002,
  IO_MCP23017     = 0x0004,
  IO_PCF8574      = 0x0008,
  IO_SENSOR_ENV   = 0x0040,
  IO_RELAY        = 0x0800,
  IO_SERVO        = 0x1000,
  IO_BUZZER       = 0x2000
};

// Kode Perintah Biner Opsional (untuk mode transport lokal / ESP-NOW)
enum IoCmd : uint8_t {
  CMD_SPANDA_CTRL  = 0x40, // Kirim kendali widget ke node IoT
  CMD_SPANDA_TELEM = 0xC0, // Balasan telemetri sensor & sinyal real-time
  CMD_SPANDA_PING  = 0x41  // Cek koneksi proyek Spanda
};

// Identitas Proyek Spanda Lepas-Pasang (dapat terhubung ke Vega atau mandiri)
struct ProjectBinding {
  char projectId[MAX_PROJECT_ID_LEN];
  char linkedVegaId[MAX_PROJECT_ID_LEN];
  bool linkedToVega;

  void clear() {
    memset(projectId, 0, sizeof(projectId));
    memset(linkedVegaId, 0, sizeof(linkedVegaId));
    linkedToVega = false;
  }

  void set(const char* projId, const char* vegaId = nullptr) {
    clear();
    if (projId) strncpy(projectId, projId, sizeof(projectId) - 1);
    if (vegaId && vegaId[0] != '\0') {
      strncpy(linkedVegaId, vegaId, sizeof(linkedVegaId) - 1);
      linkedToVega = true;
    }
  }
};

// Paket Telemetri IoT Real-Time
struct Telemetry {
  int32_t  rssiDbm;
  uint32_t freeHeapKB;
  uint8_t  cpuLoadPct;
  uint16_t ioFlags;
  uint8_t  mcpPortA;
  uint8_t  mcpPortB;
  int16_t  tempC_x10;   // Suhu x10 (mis. 285 = 28.5 C), INT16_MIN jika belum ada sensor
  int16_t  humPct_x10;  // Kelembaban x10, INT16_MIN jika belum ada sensor
};

// Guard Strapping Pins & Pin Sistem per Arsitektur Chip (Hard Constraint Spanda)
static inline bool isSafeIoPin(ChipType chip, int8_t pin) {
  if (pin < 0) return false;
  if (chip == CHIP_ESP32_S3) {
    // Hindari Strapping (0,3,45,46), USB D-/D+ (19,20), Flash/PSRAM (26..37)
    static const int8_t SAFE_S3[] = { 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 38, 39, 40, 41, 42 };
    for (size_t i = 0; i < sizeof(SAFE_S3); i++) {
      if (SAFE_S3[i] == pin) return true;
    }
    return false;
  }
  if (chip == CHIP_ESP32_C3) {
    // Hindari Strapping (2,8,9) dan USB (18,19)
    static const int8_t SAFE_C3[] = { 0, 1, 3, 4, 5, 6, 7, 10, 20, 21 };
    for (size_t i = 0; i < sizeof(SAFE_C3); i++) {
      if (SAFE_C3[i] == pin) return true;
    }
    return false;
  }
  if (chip == CHIP_ESP32) {
    // Hindari Strapping (0,2,5,12,15) dan Flash SPI (6..11)
    static const int8_t SAFE_ESP32[] = { 4, 13, 14, 16, 17, 18, 19, 21, 22, 23, 25, 26, 27, 32, 33 };
    for (size_t i = 0; i < sizeof(SAFE_ESP32); i++) {
      if (SAFE_ESP32[i] == pin) return true;
    }
    return false;
  }
  return false;
}

static inline ChipType detectLocalChip() {
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  return CHIP_ESP32_S3;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
  return CHIP_ESP32_C3;
#else
  return CHIP_ESP32;
#endif
}

static inline bool isSafeLocalPin(int8_t pin) {
  return isSafeIoPin(detectLocalChip(), pin);
}

#ifdef ARDUINO
static inline WidgetTarget parseTargetName(const String& raw) {
  String t = raw;
  t.trim();
  t.toLowerCase();
  if (t == "oled")      return TARGET_OLED;
  if (t == "lcd")       return TARGET_LCD;
  if (t == "led")       return TARGET_LED;
  if (t == "gpio")      return TARGET_GPIO;
  if (t == "mcp")       return TARGET_MCP23017;
  if (t == "pwm")       return TARGET_PWM;
  if (t == "servo")     return TARGET_SERVO;
  if (t == "pins")      return TARGET_PINS;
  if (t == "signal")    return TARGET_SIGNAL;
  if (t == "sensor")    return TARGET_SENSOR;
  if (t == "autoprobe") return TARGET_AUTOPROBE;
  return TARGET_NONE;
}

static inline String escapeJson(const String& in) {
  String out;
  out.reserve(in.length() + 4);
  for (size_t i = 0; i < in.length(); i++) {
    char c = in[i];
    if (c == '\\') out += "\\\\";
    else if (c == '\"') out += "\\\"";
    else if (c >= 0x20) out += c;
  }
  return out;
}

// Konversi daftar CSV ID Proyek Spanda ("sp-a1b2c3d4,sp-99887766") menjadi array JSON valid
static inline String projectIdsCsvToJsonArray(const String& csv) {
  String out = "[";
  int pos = 0;
  bool first = true;
  while (pos < (int)csv.length()) {
    int comma = csv.indexOf(',', pos);
    String tok = (comma < 0) ? csv.substring(pos) : csv.substring(pos, comma);
    tok.trim();
    if (!tok.isEmpty()) {
      if (!first) out += ",";
      out += "\"" + escapeJson(tok) + "\"";
      first = false;
    }
    if (comma < 0) break;
    pos = comma + 1;
  }
  out += "]";
  return out;
}

// Cek apakah suatu Project ID tertentu terdaftar pada perangkat ESP ini
static inline bool hasProjectId(const String& csv, const String& targetProjId) {
  if (csv.isEmpty() || targetProjId.isEmpty()) return false;
  int pos = 0;
  while (pos < (int)csv.length()) {
    int comma = csv.indexOf(',', pos);
    String tok = (comma < 0) ? csv.substring(pos) : csv.substring(pos, comma);
    tok.trim();
    if (tok == targetProjId) return true;
    if (comma < 0) break;
    pos = comma + 1;
  }
  return false;
}

static inline String buildTelemetryJson(const String& projectId, const Telemetry& t) {
  String j = "{\"projectId\":\"";
  j += escapeJson(projectId);
  j += "\",\"rssi\":"; j += String(t.rssiDbm);
  j += ",\"freeHeapKB\":"; j += String(t.freeHeapKB);
  j += ",\"cpuLoadPct\":"; j += String(t.cpuLoadPct);
  j += ",\"ioFlags\":"; j += String(t.ioFlags);
  j += ",\"mcpPortA\":"; j += String(t.mcpPortA);
  j += ",\"mcpPortB\":"; j += String(t.mcpPortB);
  j += "}";
  return j;
}

// Kontainer Multi-Sensor Bawaan (hingga 64 sensor / kanal analog CD74HC4067 / I2C sekaligus)
class SensorFeed {
public:
  static constexpr uint8_t MAX_SENSORS = 64;

  struct Entry {
    char  key[24];
    float value;
    bool  used;
  };

  void clear() {
    for (uint8_t i = 0; i < MAX_SENSORS; i++) _items[i].used = false;
  }

  // Simpan / perbarui nilai sensor (contoh: feed.set("temp", 31.4f), feed.set("ch0", 1250.0f))
  bool set(const char* key, float value) {
    if (!key || key[0] == '\0' || isnan(value) || isinf(value)) return false;
    int freeIdx = -1;
    for (uint8_t i = 0; i < MAX_SENSORS; i++) {
      if (_items[i].used && strncmp(_items[i].key, key, sizeof(_items[i].key)) == 0) {
        _items[i].value = value;
        return true;
      }
      if (!_items[i].used && freeIdx < 0) freeIdx = (int)i;
    }
    if (freeIdx < 0) return false;
    strncpy(_items[freeIdx].key, key, sizeof(_items[freeIdx].key) - 1);
    _items[freeIdx].key[sizeof(_items[freeIdx].key) - 1] = '\0';
    _items[freeIdx].value = value;
    _items[freeIdx].used  = true;
    return true;
  }

  String toJsonObject() const {
    String j = "{";
    bool first = true;
    for (uint8_t i = 0; i < MAX_SENSORS; i++) {
      if (!_items[i].used) continue;
      if (!first) j += ",";
      j += "\"";
      j += escapeJson(String(_items[i].key));
      j += "\":";
      j += String(_items[i].value, 2);
      first = false;
    }
    j += "}";
    return j;
  }

private:
  Entry _items[MAX_SENSORS] = {};
};
#endif

} // namespace SpandaProto
