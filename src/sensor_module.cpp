#include <Arduino.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <DHT_U.h>
#include <math.h>

#include "sensor_module.h"

#if defined(ESP8266)
#define DHTPIN D1
#else
#define DHTPIN 2  // GPIO2 by default on ESP32; adjust if your wiring differs
#endif

#define DHTTYPE DHT22

namespace {
  DHT_Unified dht(DHTPIN, DHTTYPE);
  uint32_t delayMS = 2000;
}

void sensorSetup() {
  pinMode(DHTPIN, INPUT_PULLUP);
  dht.begin();
  Serial.println(F("DHTxx Unified Sensor Example"));

  sensor_t sensor;
  dht.temperature().getSensor(&sensor);
  Serial.println(F("------------------------------------"));
  Serial.println(F("Temperature Sensor"));
  Serial.print(F("Sensor Type: ")); Serial.println(sensor.name);
  Serial.print(F("Driver Ver:  " )); Serial.println(sensor.version);
  Serial.print(F("Unique ID:   " )); Serial.println(sensor.sensor_id);
  Serial.print(F("Max Value:   " )); Serial.print(sensor.max_value); Serial.println(F("°C"));
  Serial.print(F("Min Value:   " )); Serial.print(sensor.min_value); Serial.println(F("°C"));
  Serial.print(F("Resolution:  " )); Serial.print(sensor.resolution); Serial.println(F("°C"));
  Serial.println(F("------------------------------------"));

  dht.humidity().getSensor(&sensor);
  Serial.println(F("Humidity Sensor"));
  Serial.print(F("Sensor Type: ")); Serial.println(sensor.name);
  Serial.print(F("Driver Ver:  " )); Serial.println(sensor.version);
  Serial.print(F("Unique ID:   " )); Serial.println(sensor.sensor_id);
  Serial.print(F("Max Value:   " )); Serial.print(sensor.max_value); Serial.println(F("%"));
  Serial.print(F("Min Value:   " )); Serial.print(sensor.min_value); Serial.println(F("%"));
  Serial.print(F("Resolution:  " )); Serial.print(sensor.resolution); Serial.println(F("%"));
  Serial.println(F("------------------------------------"));

  delayMS = sensor.min_delay / 1000;
  if (delayMS == 0) {
    delayMS = 2000; // fallback for unexpected zero delay
  }
}

unsigned long sensorRecommendedDelayMs() {
  return delayMS;
}

SensorStatus sensorReadCurrent() {
  SensorStatus status{};
  sensors_event_t event;

  dht.temperature().getEvent(&event);
  if (!isnan(event.temperature)) {
    status.temperatureValid = true;
    status.temperatureC = event.temperature;
  }

  dht.humidity().getEvent(&event);
  if (!isnan(event.relative_humidity)) {
    status.humidityValid = true;
    status.humidityPct = event.relative_humidity;
  }

  return status;
}

VpdResult computeVpd(const SensorStatus& status) {
  VpdResult result{false, 0.0f, false, VpdResult::Stage::Unknown};
  if (!status.temperatureValid || !status.humidityValid) {
    return result;
  }
  const double t = static_cast<double>(status.temperatureC);
  const double rh = static_cast<double>(status.humidityPct);
  if (rh < 0.0 || rh > 100.0) {
    return result;
  }

  const double svp = 0.6108 * exp((17.27 * t) / (t + 237.3)); // kPa
  const double vpd = (1.0 - (rh / 100.0)) * svp;

  result.valid = true;
  result.kPa = static_cast<float>(vpd);

   // Stage classification based on typical horticulture VPD targets
  // Propagacion / Veg temprana: 0.4 - 0.8 kPa
  // Veg tardia / Flor temprana: 0.8 - 1.2 kPa
  // Flor media / tardia: 1.2 - 1.6 kPa
  if (vpd >= 0.4 && vpd < 0.8) {
    result.stageValid = true;
    result.stage = VpdResult::Stage::PropagationEarlyVeg;
  } else if (vpd >= 0.8 && vpd < 1.2) {
    result.stageValid = true;
    result.stage = VpdResult::Stage::LateVegEarlyFlower;
  } else if (vpd >= 1.2 && vpd <= 1.6) {
    result.stageValid = true;
    result.stage = VpdResult::Stage::MidLateFlower;
  } else {
    result.stageValid = false;
    result.stage = VpdResult::Stage::OutOfRange;
  }

  return result;
}

const char* vpdStageLabel(VpdResult::Stage stage) {
  switch (stage) {
    case VpdResult::Stage::PropagationEarlyVeg: return "Propagacion / Veg temprana";
    case VpdResult::Stage::LateVegEarlyFlower:  return "Veg tardia / Flor temprana";
    case VpdResult::Stage::MidLateFlower:       return "Flor media / tardia";
    case VpdResult::Stage::OutOfRange:          return "Fuera de rango";
    default:                                    return "Desconocido";
  }
}

const char* vpdStageKey(VpdResult::Stage stage) {
  switch (stage) {
    case VpdResult::Stage::PropagationEarlyVeg: return "prop_early";
    case VpdResult::Stage::LateVegEarlyFlower:  return "lateveg_earlyflr";
    case VpdResult::Stage::MidLateFlower:       return "mid_late_flr";
    case VpdResult::Stage::OutOfRange:          return "out_of_range";
    default:                                    return "unknown";
  }
}

VpdResult::Stage vpdStageFromKey(const String& key) {
  if (key == "prop_early") return VpdResult::Stage::PropagationEarlyVeg;
  if (key == "lateveg_earlyflr") return VpdResult::Stage::LateVegEarlyFlower;
  if (key == "mid_late_flr") return VpdResult::Stage::MidLateFlower;
  if (key == "out_of_range") return VpdResult::Stage::OutOfRange;
  return VpdResult::Stage::Unknown;
}

bool vpdTargetRange(VpdResult::Stage stage, float& minKpa, float& maxKpa) {
  switch (stage) {
    case VpdResult::Stage::PropagationEarlyVeg:
      minKpa = 0.4f; maxKpa = 0.8f; return true;
    case VpdResult::Stage::LateVegEarlyFlower:
      minKpa = 0.8f; maxKpa = 1.2f; return true;
    case VpdResult::Stage::MidLateFlower:
      minKpa = 1.2f; maxKpa = 1.6f; return true;
    default:
      return false;
  }
}
