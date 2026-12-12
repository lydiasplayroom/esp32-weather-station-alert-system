
#include <Arduino.h>
#include <WiFi.h>

#include "hardware.h"
#include "alarm.h"
#include "web_ui.h"
#include "secrets.h"

// Wi-Fi connection
void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting to Wi-Fi");

    unsigned long startTime = millis();

    while (WiFi.status() != WL_CONNECTED &&
           millis() - startTime < 20000UL) {
        delay(500);
        Serial.print(".");
    }

    if (WiFi.status() == WL_CONNECTED) {
        Serial.println("\nWi-Fi connected!");
        Serial.print("IP address: ");
        Serial.println(WiFi.localIP());
    } else {
        Serial.println("\nWi-Fi connection failed!");
    }
}

// System initialization
void setup() {
    Serial.begin(115200);
    delay(200);

    Serial.println("Starting Weather Station...");

    hardwareInit();
    connectWiFi();
    alarmInit();
    initWebUI();

    Serial.println("System initialized.");
}

// Main system loop
void loop() {
    handleWebUI();

    if (hardwareUpdate()) {
        const SensorData data = hardwareGetSensorData();

        if (data.valid) {
            Serial.printf(
                "Temperature: %.1f C | Humidity: %.1f %%\n",
                data.temperature,
                data.humidity
            );

            checkAlarm(data.temperature, data.humidity);
        } else {
            Serial.println("Sensor read failed.");
        }
    }

    delay(10);
}
