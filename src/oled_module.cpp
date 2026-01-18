#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "oled_module.h"
#include "web_server_module.h"
#include "sensor_module.h"

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
#define OLED_RESET -1

#if defined(ESP8266)
#define OLED_SDA_PIN D2
#define OLED_SCL_PIN D5
#else
#define OLED_SDA_PIN 8   // ESP32-C3 default wiring per user
#define OLED_SCL_PIN 9
#endif

namespace {
  Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
  bool displayReady = false;
  unsigned long screenIntervalMs = 4000;
  uint8_t screenIndex = 0; // 0: temp/hum, 1: VPD, 2: stage/reco
  unsigned long lastScreenMs = 0;

  uint8_t textWidthPx(const String& s, uint8_t size = 1) {
    // Each char is ~6px wide at size 1 in Adafruit GFX
    return s.length() * 6 * size;
  }

  const char* stageShortLabel(VpdResult::Stage stage) {
    switch (stage) {
      case VpdResult::Stage::PropagationEarlyVeg: return "Prop / Veg temp";
      case VpdResult::Stage::LateVegEarlyFlower:  return "Veg tard / Flor temp";
      case VpdResult::Stage::MidLateFlower:       return "Flor media / tard";
      case VpdResult::Stage::OutOfRange:          return "Fuera de rango";
      default:                                    return "Desconocido";
    }
  }
}

void oledSetup() {
  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 init failed"));
    return;
  }

  displayReady = true;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.cp437(true); // enable extended glyphs (includes degree symbol at 248)
  oledShowMessage("Th-sens", "OLED listo");
}

void oledShowMessage(const char* line1, const char* line2) {
  if (!displayReady) return;
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println(line1 ? line1 : "");
  if (line2) {
    display.println(line2);
  }
  display.display();
}

void oledShowStatus(const SensorStatus& status, const VpdResult& vpd) {
  if (!displayReady) return;

  VpdResult::Stage targetStage = webServerGetTargetStage();
  float targetMin = 0.0f, targetMax = 0.0f;
  bool haveTarget = vpdTargetRange(targetStage, targetMin, targetMax);

  String relation = "--";
  String recommendation = "--";
  if (vpd.valid && haveTarget) {
    if (vpd.kPa < targetMin) {
      relation = "Bajo";
      recommendation = "Sube T o baja H";
    } else if (vpd.kPa > targetMax) {
      relation = "Alto";
      recommendation = "Baja T o sube H";
    } else {
      relation = "En rango";
      recommendation = "Rango correcto";
    }
  } else if (!haveTarget) {
    relation = "Sin etapa";
    recommendation = "Configura etapa";
  }

  static uint8_t pulseLevel = 0;          // 0..6
  static unsigned long lastPulseMs = 0;
  const unsigned long pulsePeriod = 800;  // ms between peaks (~1.25 Hz)
  const unsigned long now = millis();

  if (now - lastPulseMs >= pulsePeriod) {
    pulseLevel = 6; // kick a new pulse
    lastPulseMs = now;
  } else if (pulseLevel > 0) {
    pulseLevel--; // decay gradually each frame
  }

  if (now - lastScreenMs >= screenIntervalMs) {
    screenIndex = (screenIndex + 1) % 3;
    lastScreenMs = now;
  }

  display.clearDisplay();

  if (screenIndex == 0) {
    // Screen 0: Temperature + Humidity
    String degC = String(" ") + String((char)248) + "C"; // degree symbol via code page 437
    String temp = status.temperatureValid ? String(status.temperatureC, 1) + degC : String("--.-") + degC;
    String hum  = status.humidityValid ? String(status.humidityPct, 1) + " %" : String("--.- %");

    const uint8_t sizeTemp = 2;
    const uint8_t sizeHum = 2;

    uint8_t tempW = textWidthPx(temp, sizeTemp);
    uint8_t humW  = textWidthPx(hum, sizeHum);

    uint8_t tempX = (SCREEN_WIDTH > tempW) ? (SCREEN_WIDTH - tempW) / 2 : 0;
    uint8_t humX  = (SCREEN_WIDTH > humW) ? (SCREEN_WIDTH - humW) / 2 : 0;

    display.setTextSize(sizeTemp);
    display.setCursor(tempX, 0);
    display.print(temp);

    display.setTextSize(sizeHum);
    display.setCursor(humX, 16);
    display.print(hum);
  } else if (screenIndex == 1) {
    // Screen 1: VPD + relation
    String vpdTxt = vpd.valid ? String(vpd.kPa, 2) + " kPa" : String("--.-- kPa");
    String title = "VPD";
    String relTxt = relation;

    const uint8_t sizeTitle = 1;
    uint8_t sizeValue = 2;
    const uint8_t sizeRel = 1;

    if (textWidthPx(vpdTxt, sizeValue) > SCREEN_WIDTH - 2) {
      sizeValue = 1;
    }

    const uint8_t titleH = 8 * sizeTitle;
    const uint8_t valueH = 8 * sizeValue;
    const uint8_t relH = 8 * sizeRel;

    const uint8_t relY = SCREEN_HEIGHT - relH;
    const uint8_t valueY = max<uint8_t>(titleH + 2, (relY - valueH) / 2);

    uint8_t titleW = textWidthPx(title, sizeTitle);
    uint8_t vpdW   = textWidthPx(vpdTxt, sizeValue);
    uint8_t relW   = textWidthPx(relTxt, sizeRel);

    uint8_t titleX = (SCREEN_WIDTH > titleW) ? (SCREEN_WIDTH - titleW) / 2 : 0;
    uint8_t vpdX   = (SCREEN_WIDTH > vpdW) ? (SCREEN_WIDTH - vpdW) / 2 : 0;
    uint8_t relX   = (SCREEN_WIDTH > relW) ? (SCREEN_WIDTH - relW) / 2 : 0;

    display.setTextSize(sizeTitle);
    display.setCursor(titleX, 0);
    display.print(title);

    display.setTextSize(sizeValue);
    display.setCursor(vpdX, valueY);
    display.print(vpdTxt);

    display.setTextSize(sizeRel);
    display.setCursor(relX, relY);
    display.print(relTxt);
  } else {
    // Screen 2: Stage + recommendation
    const char* stageLbl = vpdStageLabel(targetStage);
    String recTxt = recommendation.length() ? recommendation : String("--");

    const uint8_t sizeTitle = 1;
    uint8_t sizeStage = 1;
    const uint8_t sizeRec = 1;

    uint8_t titleW = textWidthPx("Etapa", sizeTitle);
    uint8_t stageW = textWidthPx(stageLbl, sizeStage);
    uint8_t recW   = textWidthPx(recTxt, sizeRec);

    if (stageW > SCREEN_WIDTH - 2) sizeStage = 1; // stay small; truncate visually
    stageW = textWidthPx(stageLbl, sizeStage);

    const uint8_t titleH = 8 * sizeTitle;
    const uint8_t stageH = 8 * sizeStage;
    const uint8_t recH   = 8 * sizeRec;

    const uint8_t recY   = SCREEN_HEIGHT - recH;
    const uint8_t stageY = max<uint8_t>(titleH + 2, (recY - stageH) / 2);

    uint8_t titleX = (SCREEN_WIDTH > titleW) ? (SCREEN_WIDTH - titleW) / 2 : 0;
    uint8_t stageX = (SCREEN_WIDTH > stageW) ? (SCREEN_WIDTH - stageW) / 2 : 0;
    uint8_t recX   = (SCREEN_WIDTH > recW) ? (SCREEN_WIDTH - recW) / 2 : 0;

    display.setTextSize(sizeTitle);
    display.setCursor(titleX, 0);
    display.print("Etapa");

    display.setTextSize(sizeStage);
    display.setCursor(stageX, stageY);
    display.print(stageLbl);

    display.setTextSize(sizeRec);
    display.setCursor(recX, recY);
    display.print(recTxt);
  }

  // Pulsing LED indicator (bottom-right), simulating fade via radius/intensity steps
  const uint8_t ledX = SCREEN_WIDTH - 6;
  const uint8_t ledY = SCREEN_HEIGHT - 6;
  uint8_t r = 1;
  if (pulseLevel >= 5) r = 3;      // bright
  else if (pulseLevel >= 3) r = 2; // medium
  else if (pulseLevel >= 1) r = 1; // dim

  if (pulseLevel > 0) {
    display.fillCircle(ledX, ledY, r, SSD1306_WHITE);
  } else {
    display.drawCircle(ledX, ledY, 3, SSD1306_WHITE);
  }

  display.display();
}

void oledSetScreenIntervalMs(unsigned long ms) {
  if (ms < 500) ms = 500; // prevent flicker
  screenIntervalMs = ms;
}
