#include <Arduino.h>
#include <SpandaProtocol.h>

using namespace SpandaProto;

static ProjectBinding myProject;

void setup() {
  Serial.begin(115200);
  delay(500);

  // Bind a standalone Spanda IoT project ID (optionally pass a Vega cluster ID as 2nd arg)
  myProject.set("sp-demo0001");

  Serial.println("SpandaProtocol StandaloneIoTNode Example");
  Serial.print("Project ID: ");
  Serial.println(myProject.projectId);

  // Verify safe GPIO pins with chip-aware Strapping Pin Guard
  const int8_t testPin = 4;
  if (isSafeLocalPin(testPin)) {
    pinMode(testPin, OUTPUT);
    Serial.print("GPIO ");
    Serial.print(testPin);
    Serial.println(" is safe and configured as OUTPUT.");
  }

  // Parse widget target names sent from Spanda IoT canvas
  WidgetTarget target = parseTargetName("oled");
  Serial.print("Parsed widget target code: ");
  Serial.println(static_cast<int>(target));
}

void loop() {
  Telemetry telem{};
  telem.rssiDbm = -58;
  telem.freeHeapKB = ESP.getFreeHeap() / 1024;
  telem.cpuLoadPct = 12;
  telem.ioFlags = IO_OLED_SSD1306;
  telem.mcpPortA = 0x00;
  telem.mcpPortB = 0x00;
  telem.tempC_x10 = 285;
  telem.humPct_x10 = 610;

  String json = buildTelemetryJson(String(myProject.projectId), telem);
  Serial.println(json);

  delay(3000);
}
