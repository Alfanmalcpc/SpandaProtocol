# SpandaProtocol

**SpandaProtocol** is a standalone, header-only Arduino C++ library for the **Spanda IoT Canvas & Hardware Control Ecosystem** (`https://spanda.bajza.my.id`).

It is designed to run completely independently for standalone ESP32 IoT projects (`sp-xxxxxxxx`), while supporting detachable linking with the companion **Vega Data Center** ecosystem (`VegaProtocol`).

## Features

- **Detachable Project ID Binding (`SpandaProto::ProjectBinding`):**
  - Bind unique Spanda project IDs (`sp-xxxxxxxx`) in standalone mode or optionally link/unlink to a Vega cluster without breaking your IoT canvas layout.
  - CSV helper utilities (`projectIdsCsvToJsonArray`, `hasProjectId`) for multi-project nodes.
- **Chip-Aware Strapping Pin Guard (`SpandaProto::isSafeIoPin` / `isSafeLocalPin`):**
  - Automatic protection against strapping, flash, PSRAM, and USB pins across **ESP32-S3**, **ESP32 Dual-Core**, and **ESP32-C3**.
- **Widget Target Mapping (`SpandaProto::WidgetTarget` & `parseTargetName`):**
  - Built-in enums and parsers for `oled`, `lcd`, `led`, `gpio`, `mcp` (`MCP23017`), `pwm`, `servo`, `pins`, `signal`, `sensor`, and `autoprobe`.
- **Real-Time Telemetry JSON Builder (`SpandaProto::Telemetry` & `buildTelemetryJson`):**
  - Compact JSON payload builder with safe string escaping for RSSI, free heap, CPU load, detected I/O module flags, and MCP23017 port states.

## Supported Architectures

- `esp32` (ESP32-S3, ESP32 Dual-Core, ESP32-C3)

## Installation

### Arduino Library Manager (once indexed)
1. Open Arduino IDE.
2. Go to **Tools -> Manage Libraries...** (or Library Manager sidebar).
3. Search for **SpandaProtocol** and click **Install**.

### Manual Installation (.ZIP)
1. Download the latest release ZIP from GitHub Releases.
2. In Arduino IDE, go to **Sketch -> Include Library -> Add .ZIP Library...** and select the downloaded archive.

## Quick Start

```cpp
#include <SpandaProtocol.h>

using namespace SpandaProto;

ProjectBinding proj;

void setup() {
  Serial.begin(115200);
  proj.set("sp-a1b2c3d4");

  if (isSafeLocalPin(4)) {
    pinMode(4, OUTPUT);
  }
}

void loop() {
  Telemetry t = { -60, ESP.getFreeHeap() / 1024, 10, IO_OLED_SSD1306, 0, 0, 280, 600 };
  Serial.println(buildTelemetryJson(String(proj.projectId), t));
  delay(2000);
}
```

## Ecosystem Links

- Spanda Web Platform: https://spanda.bajza.my.id
- Companion Data Center Library: https://github.com/Alfanmalcpc/VegaProtocol

## License

MIT License. See [LICENSE](LICENSE) for details.
