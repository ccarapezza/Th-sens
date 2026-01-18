#pragma once

#include <Arduino.h>
#include "sensor_module.h"

struct UserConfig {
  VpdResult::Stage targetStage;
};

bool configLoad(UserConfig& cfg);
bool configSave(const UserConfig& cfg);
UserConfig configDefault();
