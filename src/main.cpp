#include <Arduino.h>

#include "hardware.h"

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("Starting ESP32 hardware module...");

  hardwareInit();
}

void loop() {
  if (hardwareUpdate()) {
    const SensorData sample = hardwareGetSensorData();
    if (sample.valid) {
      Serial.printf("Temperature: %.1f C | Humidity: %.1f %%\n",
                    sample.temperature, sample.humidity);
    } else {
      Serial.println("DHT22 read failed; check sensor type and wiring.");
    }
  }

  // Give background ESP32/Arduino tasks time to run between sensor reads.
  delay(10);
}
