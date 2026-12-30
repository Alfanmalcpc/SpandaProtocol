#pragma once

// ============================================================================
//  SPANDA STANDALONE CLOUD CLIENT (ESP32 -> Spanda Studio Tanpa Wajib Vega)
//  Otomatis dimuat oleh #include <SpandaProtocol.h> pada target ESP32.
//
//  Endpoint Resmi: POST /api/spanda/node/sync
//  Header        : X-Spanda-Project-Id, X-Spanda-Key
//  Fitur         :
//    - Kirim hingga 64 sensor real-time (SpandaProto::SensorFeed)
//    - Terima & jalankan perintah widget dari kanvas Spanda secara otomatis
//    - Dilengkapi Strapping Pin Guard bawaan (S3 / C3 / ESP32)
// ============================================================================

#if defined(ARDUINO) && defined(ESP32)
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

namespace SpandaProto {

class StandaloneClient {
public:
  typedef void (*CommandCallback)(WidgetTarget target, const String& targetName, const String& payloadJson);

  void begin(const String& projectId,
             const String& deviceKey,
             const String& customNodeId = "",
             const String& apiBase = "https://bajza.vercel.app") {
    _projectId = projectId;
    _projectId.trim();
    _deviceKey = deviceKey;
    _deviceKey.trim();
    _apiBase = apiBase;
    _apiBase.trim();
    while (_apiBase.endsWith("/")) _apiBase.remove(_apiBase.length() - 1);

    if (customNodeId.length() > 0) {
      _nodeId = customNodeId;
    } else {
      uint64_t mac = ESP.getEfuseMac();
      char buf[24];
      snprintf(buf, sizeof(buf), "spnode_%06lx", (unsigned long)(mac & 0xFFFFFFULL));
      _nodeId = String(buf);
    }
    _lastSyncMs = 0;
    _lastHttpCode = 0;
    _online = false;
  }

  void setSyncIntervalMs(uint32_t ms) {
    _syncIntervalMs = (ms < 1000UL) ? 1000UL : ms;
  }

  void onCommand(CommandCallback cb) {
    _cmdCb = cb;
  }

  void enableAutoGpioControl(bool enable) {
    _autoGpio = enable;
  }

  bool isOnline() const { return _online; }
  int lastHttpCode() const { return _lastHttpCode; }
  const String& nodeId() const { return _nodeId; }

  // Panggil di dalam loop() — non-blocking, otomatis sinkron setiap interval
  bool loop(SensorFeed& feed, uint8_t cpuLoadPct = 0, uint16_t moduleFlags = 0) {
    if (_projectId.isEmpty() || _deviceKey.isEmpty()) return false;
    if (WiFi.status() != WL_CONNECTED) {
      _online = false;
      return false;
    }
    uint32_t now = millis();
    if (_lastSyncMs != 0 && (now - _lastSyncMs) < _syncIntervalMs) {
      return false;
    }
    return syncNow(feed, cpuLoadPct, moduleFlags);
  }

  // Kirim payload sensor + terima perintah widget secara langsung
  bool syncNow(SensorFeed& feed, uint8_t cpuLoadPct = 0, uint16_t moduleFlags = 0) {
    if (_projectId.isEmpty() || _deviceKey.isEmpty() || WiFi.status() != WL_CONNECTED) {
      _online = false;
      return false;
    }
    _lastSyncMs = millis();

    // Lengkapi sensor sistem bawaan secara otomatis bila belum diisi pengguna
    feed.set("rssi", (float)WiFi.RSSI());
    feed.set("heap", (float)(ESP.getFreeHeap() / 1024UL));
    feed.set("uptime", (float)(millis() / 1000UL));
    feed.set("cpu", (float)cpuLoadPct);
#if defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3)
    feed.set("chipTemp", temperatureRead());
#endif

    String body = "{";
    body += "\"nodeId\":\"" + escapeJson(_nodeId) + "\",";
    body += "\"arch\":\"" + String(detectLocalChipName()) + "\",";
    body += "\"cpuLoadPct\":" + String(cpuLoadPct) + ",";
    body += "\"rssi\":" + String(WiFi.RSSI()) + ",";
    body += "\"freeHeapKB\":" + String(ESP.getFreeHeap() / 1024UL) + ",";
    body += "\"moduleFlags\":" + String(moduleFlags) + ",";
    body += "\"sensors\":" + feed.toJsonObject();
    body += "}";

    WiFiClientSecure client;
    client.setInsecure();
    client.setTimeout(8);

    HTTPClient http;
    http.setReuse(false);
    http.setTimeout(8000);

    String url = _apiBase + "/api/spanda/node/sync";
    if (!http.begin(client, url)) {
      _lastHttpCode = -1;
      _online = false;
      return false;
    }

    http.addHeader("Content-Type", "application/json");
    http.addHeader("X-Spanda-Project-Id", _projectId);
    http.addHeader("X-Spanda-Key", _deviceKey);

    int code = http.POST(body);
    _lastHttpCode = code;
    String resp = (code > 0) ? http.getString() : "";
    http.end();

    _online = (code >= 200 && code < 300);
    if (!_online) return false;

    String cmdObj = extractJsonObject(resp, "command");
    if (cmdObj.length() > 2) {
      String targetName = extractJsonString(cmdObj, "target", "");
      String payloadObj = extractJsonObject(cmdObj, "payload");
      if (payloadObj.isEmpty()) payloadObj = cmdObj;
      WidgetTarget target = parseTargetName(targetName);
      if (_autoGpio) {
        applySafeGpioCommand(target, payloadObj);
      }
      if (_cmdCb) {
        _cmdCb(target, targetName, payloadObj);
      }
    }
    return true;
  }

private:
  String          _projectId;
  String          _deviceKey;
  String          _nodeId;
  String          _apiBase = "https://bajza.vercel.app";
  uint32_t        _syncIntervalMs = 3000UL;
  uint32_t        _lastSyncMs = 0;
  int             _lastHttpCode = 0;
  bool            _online = false;
  bool            _autoGpio = true;
  CommandCallback _cmdCb = nullptr;
};

} // namespace SpandaProto
#endif
