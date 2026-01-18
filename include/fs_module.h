#pragma once

#include <Arduino.h>

bool fsSetup();
bool fsExists(const char* path);
String fsReadFile(const char* path);
bool fsWriteFile(const char* path, const String& data);
