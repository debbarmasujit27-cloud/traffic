#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

struct TrafficTelemetry {
  const char* state;
  bool pedRequested;
  uint32_t uptimeSec;
  int rssi;
};

class IoTLink {
public:
  IoTLink(const char* ssid, const char* password, uint16_t port = 80)
    : _ssid(ssid), _password(password), _server(port) {}

  void begin(const TrafficTelemetry* telemetryPtr) {
    _telemetry = telemetryPtr;
    WiFi.mode(WIFI_STA);
    WiFi.begin(_ssid, _password);

    uint32_t start = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
      delay(250);
    }

    _server.on("/api/status", [this]() {
      if (!_telemetry) {
        _server.send(503, "application/json", "{\"error\":\"no telemetry\"}");
        return;
      }
      String json = "{";
      json += "\"state\":\"" + String(_telemetry->state) + "\",";
      json += "\"pedRequested\":" + String(_telemetry->pedRequested ? "true" : "false") + ",";
      json += "\"uptimeSec\":" + String(_telemetry->uptimeSec) + ",";
      json += "\"rssi\":" + String(WiFi.isConnected() ? WiFi.RSSI() : 0);
      json += "}";
      _server.sendHeader("Access-Control-Allow-Origin", "*");
      _server.send(200, "application/json", json);
    });

    _server.on("/api/ped-request", HTTP_POST, [this]() {
      if (_onPedRequest) _onPedRequest();
      _server.sendHeader("Access-Control-Allow-Origin", "*");
      _server.send(200, "application/json", "{\"ok\":true}");
    });

    _server.begin();
  }

  void loop() {
    _server.handleClient();
  }

  void onPedRequest(void (*cb)()) {
    _onPedRequest = cb;
  }

  String ipString() const {
    return WiFi.isConnected() ? WiFi.localIP().toString() : String("DISCONNECTED");
  }

private:
  const char* _ssid;
  const char* _password;
  WebServer _server;
  const TrafficTelemetry* _telemetry = nullptr;
  void (*_onPedRequest)() = nullptr;
};
