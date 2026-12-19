#include "web_ui.h"
#include "hardware.h"
#include "alarm.h"

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

static WebServer server(80);
static bool filesReady = false;

static void serveFile(const char* path, const char* contentType) {
    if (!filesReady) {
        server.send(503, "text/plain", "Dashboard unavailable. Upload the LittleFS image.");
        return;
    }
    File file = LittleFS.open(path, "r");

    if (!file) {
        server.send(404, "text/plain", "File not found");
        return;
    }

    server.streamFile(file, contentType);
    file.close();
}
static void handleApiStatus() {
    const SensorData data = hardwareGetSensorData();

    server.sendHeader("Cache-Control", "no-store");
    if (!data.valid) {
        server.send(
            503,
            "application/json",
            "{\"error\":\"Sensor data unavailable\"}"
        );
        return;
    }

    String json = "{";

    json += "\"temperature\":";
    json += String(data.temperature, 1);

    json += ",\"humidity\":";
    json += String(data.humidity, 1);

    json += ",\"alarmActive\":";
    json += (isAlarmActive() ? "true" : "false");

    json += ",\"wifiConnected\":";
    json += (WiFi.status() == WL_CONNECTED ? "true" : "false");

    json += ",\"sampleAgeMs\":";
    json += String(static_cast<uint32_t>(millis() - data.sampledAtMs));
    json += "}";

    server.send(200, "application/json", json);
}
void initWebUI() {

    filesReady = LittleFS.begin(false);
    if (!filesReady) {
        Serial.println("LittleFS unavailable. Starting API only.");
    }

    server.on("/", HTTP_GET, []() {
        serveFile("/index.html", "text/html");
    });

    server.on("/style.css", HTTP_GET, []() {
        serveFile("/style.css", "text/css");
    });

    server.on("/script.js", HTTP_GET, []() {
        serveFile("/script.js", "application/javascript");
    });

    server.on("/api/health", HTTP_GET, []() {
        server.send(200, "application/json",
                    "{\"status\":\"ok\"}");
    });

    server.onNotFound([]() {
        server.send(404, "text/plain", "Not found");
    });
    server.on("/api/status", HTTP_GET, handleApiStatus);
    server.begin();

    Serial.println("Web server started!");
    Serial.println(WiFi.localIP());
}

void handleWebUI() {
    server.handleClient();
}
