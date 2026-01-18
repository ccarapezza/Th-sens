#pragma once

#include <Arduino.h>

#include "sensor_module.h"

void webServerSetup(const char* apSsid = nullptr, const char* apPassword = nullptr);
void webServerUpdate();
void webServerSetStatus(const SensorStatus& status);
void webServerSetTargetStage(VpdResult::Stage stage);
VpdResult::Stage webServerGetTargetStage();
