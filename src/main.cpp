#include <Arduino.h>

#include "sensor_module.h"
#include "web_server_module.h"
#include "oled_module.h"
#include "fs_module.h"
#include "config_module.h"

void setup() {
  Serial.begin(9600);
  fsSetup();
  UserConfig cfg = configDefault();
  configLoad(cfg);
  sensorSetup();
  webServerSetup();
  webServerSetTargetStage(cfg.targetStage);
  oledSetup();
  oledSetScreenIntervalMs(4000); // 4s per screen
  oledShowMessage("Th-sens", "OLED ok");
}

void loop() {
  static SensorStatus lastStatus{};
  static VpdResult lastVpd{};
  static unsigned long lastSensorMs = 0;
  static unsigned long lastDisplayMs = 0;

  const unsigned long sensorInterval = sensorRecommendedDelayMs();
  const unsigned long displayInterval = 100; // ~10 FPS for smoother animation

  const unsigned long now = millis();

  // Sensor read on its own cadence
  if (now - lastSensorMs >= sensorInterval) {
    lastSensorMs = now;
    SensorStatus status = sensorReadCurrent();
    lastStatus = status;
    lastVpd = computeVpd(status);

    webServerSetStatus(status);

    if (!status.temperatureValid || !status.humidityValid) {
      Serial.println(F("Error reading sensor!"));
    } else {
      Serial.print(F("Temperature: "));
      Serial.print(status.temperatureC);
      Serial.println(F(" °C"));

      Serial.print(F("Humidity: "));
      Serial.print(status.humidityPct);
      Serial.println(F(" %"));

      if (lastVpd.valid) {
        Serial.print(F("VPD: "));
        Serial.print(lastVpd.kPa, 2);
        Serial.print(F(" kPa"));
        if (lastVpd.stageValid) {
          Serial.print(F(" - "));
          Serial.print(vpdStageLabel(lastVpd.stage));
        }
        Serial.println();
      }
    }
  }

  // Display refresh decoupled from sensor cadence
  if (now - lastDisplayMs >= displayInterval) {
    lastDisplayMs = now;
    oledShowStatus(lastStatus, lastVpd);
  }

  webServerUpdate();
  delay(2); // yield to WiFi/RTOS
}