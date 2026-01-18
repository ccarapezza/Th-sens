#include <Arduino.h>
#include <FS.h>
#if defined(ESP8266)
#include <LittleFS.h>
#else
#include <LittleFS.h>
#endif

#include "fs_module.h"

bool fsSetup() {
  if (LittleFS.begin(false)) {
    Serial.println(F("LittleFS mounted"));
    return true;
  }
  Serial.println(F("LittleFS mount failed, attempting format..."));
  if (LittleFS.begin(true)) {
    Serial.println(F("LittleFS formatted and mounted"));
    return true;
  }
  Serial.println(F("LittleFS mount failed"));
  return false;
}

bool fsExists(const char* path) {
  if (!path) return false;
  return LittleFS.exists(path);
}

String fsReadFile(const char* path) {
  if (!path) return String();
  File file = LittleFS.open(path, "r");
  if (!file) {
    return String();
  }
  String data;
  data.reserve(file.size() + 1);
  while (file.available()) {
    data += static_cast<char>(file.read());
  }
  file.close();
  return data;
}

bool fsWriteFile(const char* path, const String& data) {
  if (!path) return false;
  File file = LittleFS.open(path, "w");
  if (!file) {
    return false;
  }
  size_t written = file.print(data);
  file.close();
  return written == data.length();
}
