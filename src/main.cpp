#include <Arduino.h>
#include <WiFi.h>

#include "hardware.h"
#include "alarm.h"
#include "web_ui.h"
#include "secrets.h"

namespace {
constexpr uint32_t WIFI_RETRY_MS = 30000;
uint32_t lastAttemptMs = 0;
bool webStarted = false;
bool wasConnected = false;
bool sensorFault = false;
uint32_t faultStartMs = 0;
bool faultTone = false;

void updateFaultTone() {
    if (!sensorFault) {
        return;
    }
    const bool on = (millis() - faultStartMs) % 2000UL < 200UL;
    if (on != faultTone) {
        hardwareSetBuzzer(on);
        faultTone = on;
    }
}

void startWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    lastAttemptMs = millis();
    Serial.println("Connecting to Wi-Fi in background...");
}

void updateWiFi() {
    const uint32_t now = millis();
    if (WiFi.status() == WL_CONNECTED) {
        if (!wasConnected) {
            Serial.print("Wi-Fi connected. IP address: ");
            Serial.println(WiFi.localIP());
            wasConnected = true;
            if (!webStarted) {
                initWebUI();
                webStarted = true;
            }
        }
        handleWebUI();
        return;
    }

    if (wasConnected) {
        Serial.println("Wi-Fi disconnected. Local monitoring continues.");
        wasConnected = false;
        lastAttemptMs = now;
    }

    // Give automatic reconnection time before retrying explicitly.
    if (now - lastAttemptMs >= WIFI_RETRY_MS) {
        lastAttemptMs = now;
        Serial.println("Retrying Wi-Fi connection...");
        WiFi.reconnect();
    }
}

void updateSensors() {
    if (!hardwareUpdate()) {
        return;
    }

    const SensorData data = hardwareGetSensorData();
    if (!data.valid) {
        if (!sensorFault) {
            Serial.println("Sensor read failed. Sensor fault tone active.");
            sensorFault = true;
            faultStartMs = millis();
        }
        return;
    }

    if (sensorFault) {
        Serial.println("Sensor readings restored.");
        sensorFault = false;
        hardwareSetBuzzer(false);
        faultTone = false;
    }
    Serial.printf("Temperature: %.1f C | Humidity: %.1f %%\n",
                  data.temperature, data.humidity);
    checkAlarm(data.temperature, data.humidity);
}
} // namespace

void setup() {
    Serial.begin(115200);
    Serial.println("Starting Weather Station...");
    hardwareInit();
    alarmInit();
    startWiFi();
    Serial.println("Starting monitoring loop.");
}

void loop() {
    updateWiFi();
    updateSensors();
    updateFaultTone();
    delay(10);
}
