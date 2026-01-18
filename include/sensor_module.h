#pragma once

#include <Arduino.h>

struct SensorStatus {
  bool temperatureValid;
  bool humidityValid;
  float temperatureC;
  float humidityPct;
};

struct VpdResult {
  bool valid;
  float kPa;
  bool stageValid;
  enum class Stage {
    Unknown,
    PropagationEarlyVeg,
    LateVegEarlyFlower,
    MidLateFlower,
    OutOfRange
  } stage;
};

void sensorSetup();
unsigned long sensorRecommendedDelayMs();
SensorStatus sensorReadCurrent();
VpdResult computeVpd(const SensorStatus& status);
const char* vpdStageLabel(VpdResult::Stage stage);
const char* vpdStageKey(VpdResult::Stage stage);
VpdResult::Stage vpdStageFromKey(const String& key);
bool vpdTargetRange(VpdResult::Stage stage, float& minKpa, float& maxKpa);
