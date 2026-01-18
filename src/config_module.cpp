#include <Arduino.h>
#include "config_module.h"
#include "fs_module.h"

static const char* CONFIG_PATH = "/config.json";

UserConfig configDefault() {
  UserConfig cfg{};
  cfg.targetStage = VpdResult::Stage::LateVegEarlyFlower;
  return cfg;
}

bool configLoad(UserConfig& cfg) {
  cfg = configDefault();
  String raw = fsReadFile(CONFIG_PATH);
  if (raw.length() == 0) {
    return false;
  }
  // Very small parser: look for "stage":"<key>"
  int stagePos = raw.indexOf("\"stage\"");
  if (stagePos < 0) return false;
  int colon = raw.indexOf(':', stagePos);
  if (colon < 0) return false;
  int quote1 = raw.indexOf('"', colon + 1);
  if (quote1 < 0) return false;
  int quote2 = raw.indexOf('"', quote1 + 1);
  if (quote2 < 0) return false;
  String key = raw.substring(quote1 + 1, quote2);
  VpdResult::Stage st = vpdStageFromKey(key);
  if (st == VpdResult::Stage::Unknown) {
    return false;
  }
  cfg.targetStage = st;
  return true;
}

bool configSave(const UserConfig& cfg) {
  String json = F("{\"stage\":\"");
  json += vpdStageKey(cfg.targetStage);
  json += F("\"}");
  return fsWriteFile(CONFIG_PATH, json);
}
