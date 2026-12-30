# SpandaProtocol

**SpandaProtocol** (`v0.0.3`) is a standalone, header-only Arduino C++ library for the **Spanda Studio IoT Canvas & Hardware Control Ecosystem** (`https://spanda.bajza.my.id`).

It connects ESP32 boards **directly to Spanda Studio without requiring Vega**, while remaining 100% compatible with optional detachable Vega Data Center linking (`VegaProtocol`).

## What's New in v0.0.3

- **Built-in Standalone Cloud Client (`SpandaProto::StandaloneClient`):**
  - Connect directly to `POST /api/spanda/node/sync` using only your Spanda Project ID (`sp-xxxxxxxx`) and Device Key (`spk_...`) — zero Vega dependency.
  - Non-blocking `spanda.loop(sensors)` automatically streams system metrics (`chipTemp`, `rssi`, `heap`, `uptime`, `cpu`) plus all your custom sensors, and receives live widget commands from the canvas.
- **64-Sensor Real-Time Feed (`SpandaProto::SensorFeed`):**
  - Supports all 58+ built-in Spanda Studio sensors, 16-channel analog CD74HC4067/ADC helpers (`sensors.setChannel(0, mV)` -> `ch0..ch15`), and unlimited custom keys.
- **Zero-Dependency JSON Helpers & Safe Auto-GPIO Executor:**
  - `extractJsonString`, `extractJsonInt`, `extractJsonFloat`, `extractJsonBool`, and `applySafeGpioCommand` with automatic chip-aware **Strapping Pin Guard** across ESP32-S3, ESP32 Dual-Core, and ESP32-C3.

## Supported Architectures

- `esp32` (ESP32-S3, ESP32 Dual-Core, ESP32-C3)

## Installation

### Arduino Library Manager (once indexed)
1. Open Arduino IDE.
2. Go to **Tools -> Manage Libraries...**.
3. Search for **SpandaProtocol** and click **Install**.

### Manual Installation (.ZIP)
1. Download the latest release ZIP from GitHub Releases.
2. In Arduino IDE, go to **Sketch -> Include Library -> Add .ZIP Library...** and select the downloaded archive.

## Quick Start (Standalone Mode — No Vega Needed)

```cpp
#include <WiFi.h>
#include <SpandaProtocol.h>

SpandaProto::StandaloneClient spanda;
SpandaProto::SensorFeed       sensors;

void setup() {
  Serial.begin(115200);
  WiFi.begin("YOUR_WIFI", "YOUR_PASS");
  while (WiFi.status() != WL_CONNECTED) delay(300);

  // Copy Project ID & Device Key from Spanda Studio sidebar
  spanda.begin("sp-xxxxxxxx", "spk_xxxxxxxxxxxxxxxxxxxxxxxx");
}

void loop() {
  sensors.set("temp", 29.5f);
  sensors.set("hum", 60.0f);
  spanda.loop(sensors);
  delay(20);
}
```

## Ecosystem Links

- Spanda Studio Web Platform: https://spanda.bajza.my.id
- Companion Data Center Library: https://github.com/Alfanmalcpc/VegaProtocol

## License

MIT License. See [LICENSE](LICENSE) for details.
