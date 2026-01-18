#include <Arduino.h>
#if defined(ESP8266)
#include <FS.h>
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <LittleFS.h>
using WebServerType = ESP8266WebServer;
#else
#include <FS.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>
using WebServerType = WebServer;
#endif

#include "web_server_module.h"
#include "fs_module.h"
#include "config_module.h"

namespace {
  WebServerType server(80);
  SensorStatus lastStatus{};
  VpdResult::Stage userStage = VpdResult::Stage::LateVegEarlyFlower;

  String formatValue(bool valid, float value, uint8_t decimals, const char* suffix) {
    if (!valid) {
      return String("N/A");
    }
    String out = String(value, static_cast<unsigned int>(decimals));
    if (suffix) {
      out += suffix;
    }
    return out;
  }

  String buildHtml() {
    String html;
    html.reserve(512);
    VpdResult vpd = computeVpd(lastStatus);
    String vpdVal = vpd.valid ? String(vpd.kPa, 2) + " kPa" : String("N/A");
    String vpdStage = (vpd.valid && vpd.stageValid) ? String(vpdStageLabel(vpd.stage)) : String("N/A");
    float targetMin = 0.0f, targetMax = 0.0f;
    bool haveTarget = vpdTargetRange(userStage, targetMin, targetMax);
    const char* targetLabel = vpdStageLabel(userStage);
    html += F("<!DOCTYPE html><html><head><meta charset='utf-8'><meta name='viewport' content='width=device-width,initial-scale=1'><title>Th-sens</title>");
    html += F("<style>body{font-family:Arial,Helvetica,sans-serif;margin:16px;}h1{font-size:22px;margin-bottom:12px;}section{margin-bottom:12px;}span.v{font-weight:bold;}</style></head><body>");
    html += F("<h1>Th-sens</h1>");
    html += F("<section>Temperatura: <span class='v'>");
    html += formatValue(lastStatus.temperatureValid, lastStatus.temperatureC, 2, " °C");
    html += F("</span></section>");
    html += F("<section>Humedad: <span class='v'>");
    html += formatValue(lastStatus.humidityValid, lastStatus.humidityPct, 2, " %");
    html += F("</span></section>");
    html += F("<section>VPD: <span class='v'>");
    html += vpdVal;
    html += F("</span></section>");
    html += F("<section>VPD stage: <span class='v'>");
    html += vpdStage;
    html += F("</span></section>");
    html += F("<section>Stage seleccionado: <span class='v'>");
    html += targetLabel;
    html += F("</span></section>");
    if (haveTarget) {
      html += F("<section>Rango recomendado: <span class='v'>");
      html += String(targetMin, 2) + " - " + String(targetMax, 2) + " kPa";
      html += F("</span></section>");
    }
    html += F("<section><a href='/status'>/status</a> (JSON)</section>");
    html += F("</body></html>");
    return html;
  }

  bool streamFile(const char* path, const __FlashStringHelper* contentType) {
    File file = LittleFS.open(path, "r");
    if (!file) {
      return false;
    }
    server.streamFile(file, contentType);
    file.close();
    return true;
  }

  String buildJson() {
    String json;
    VpdResult vpd = computeVpd(lastStatus);
    json.reserve(192);
    json += F("{");
    json += F("\"temperature\":");
    if (lastStatus.temperatureValid) {
      json += String(lastStatus.temperatureC, 2);
    } else {
      json += F("null");
    }
    json += F(",\"humidity\":");
    if (lastStatus.humidityValid) {
      json += String(lastStatus.humidityPct, 2);
    } else {
      json += F("null");
    }
    json += F(",\"vpdValid\":");
    json += vpd.valid ? F("true") : F("false");
    json += F(",\"vpd\":");
    if (vpd.valid) {
      json += String(vpd.kPa, 2);
    } else {
      json += F("null");
    }
    json += F(",\"vpdStageValid\":");
    json += vpd.stageValid ? F("true") : F("false");
    json += F(",\"vpdStage\":");
    if (vpd.stageValid) {
      json += F("\"");
      json += vpdStageLabel(vpd.stage);
      json += F("\"");
    } else {
      json += F("null");
    }

    float targetMin = 0.0f, targetMax = 0.0f;
    bool haveTarget = vpdTargetRange(userStage, targetMin, targetMax);
    json += F(",\"targetStageKey\":\"");
    json += vpdStageKey(userStage);
    json += F("\",\"targetStageLabel\":\"");
    json += vpdStageLabel(userStage);
    json += F("\"");
    json += F(",\"targetRangeValid\":");
    json += haveTarget ? F("true") : F("false");
    json += F(",\"targetMin\":");
    json += haveTarget ? String(targetMin, 2) : F("null");
    json += F(",\"targetMax\":");
    json += haveTarget ? String(targetMax, 2) : F("null");

    const char* relation = "unknown";
    if (vpd.valid && haveTarget) {
      if (vpd.kPa < targetMin) relation = "below";
      else if (vpd.kPa > targetMax) relation = "above";
      else relation = "within";
    }
    json += F(",\"vpdRelation\":\"");
    json += relation;
    json += F("\"");
    json += F("}");
    return json;
  }
}

void webServerSetup(const char* apSsid, const char* apPassword) {
  WiFi.mode(WIFI_AP);
  const char* ssid = (apSsid && apSsid[0]) ? apSsid : "Th-sens-AP";
  const char* password = (apPassword && apPassword[0]) ? apPassword : nullptr;

  if (password) {
    WiFi.softAP(ssid, password);
  } else {
    WiFi.softAP(ssid);
  }

  IPAddress ip = WiFi.softAPIP();
  Serial.print(F("AP SSID: ")); Serial.println(ssid);
  Serial.print(F("AP IP: ")); Serial.println(ip);

  if (!fsSetup()) {
    Serial.println(F("Filesystem not mounted; serving fallback page"));
  }

  server.on("/", []() {
    if (!streamFile("/index.html", F("text/html"))) {
      server.send(200, F("text/html"), buildHtml());
    }
  });

  server.on("/app.js", []() {
    if (!streamFile("/app.js", F("application/javascript"))) {
      server.send(404, F("text/plain"), F("app.js not found"));
    }
  });

  server.on("/info.html", []() {
    if (!streamFile("/info.html", F("text/html"))) {
      server.send(404, F("text/plain"), F("info.html not found"));
    }
  });

  server.on("/status", []() {
    server.send(200, F("application/json"), buildJson());
  });

  server.on("/config", HTTP_GET, []() {
    UserConfig cfg{};
    cfg.targetStage = userStage;
    String json = F("{\"stage\":\"");
    json += vpdStageKey(cfg.targetStage);
    json += F("\",\"stageLabel\":\"");
    json += vpdStageLabel(cfg.targetStage);
    json += F("\"}");
    server.send(200, F("application/json"), json);
  });

  server.on("/config", HTTP_POST, []() {
    if (!server.hasArg("stage")) {
      server.send(400, F("text/plain"), F("Missing stage"));
      return;
    }
    VpdResult::Stage newStage = vpdStageFromKey(server.arg("stage"));
    if (newStage == VpdResult::Stage::Unknown) {
      server.send(400, F("text/plain"), F("Invalid stage"));
      return;
    }
    userStage = newStage;
    UserConfig cfg{}; cfg.targetStage = userStage;
    configSave(cfg);
    server.send(200, F("text/plain"), F("ok"));
  });

  server.begin();
  Serial.println(F("Web server iniciado"));
}

void webServerUpdate() {
  server.handleClient();
}

void webServerSetStatus(const SensorStatus& status) {
  lastStatus = status;
}

void webServerSetTargetStage(VpdResult::Stage stage) {
  userStage = stage;
}

VpdResult::Stage webServerGetTargetStage() {
  return userStage;
}
