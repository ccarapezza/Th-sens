#pragma once

#include <Arduino.h>
#include "sensor_module.h"

void oledSetup();
void oledShowMessage(const char* line1, const char* line2 = nullptr);
void oledShowStatus(const SensorStatus& status, const VpdResult& vpd);
void oledSetScreenIntervalMs(unsigned long ms);
