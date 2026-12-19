#include "hardware.h"

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <DHT.h>
#include <Wire.h>
#include <math.h>

#include "config.h"

namespace {

DHT dht(DHT_PIN, DHT22);
Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET_PIN);

SensorData latestSensorData;
bool oledReady = false;
bool buzzerReady = false;
bool hasAttemptedRead = false;
uint32_t lastReadAtMs = 0;

void drawStartupMessage() {
  if (!oledReady) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("Weather Station");
  display.println();
  display.println("Starting sensors...");
  display.display();
}

void drawSensorReadings() {
  if (!oledReady) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("ESP32 Weather Station");
  display.drawFastHLine(0, 12, OLED_WIDTH, SSD1306_WHITE);

  if (!latestSensorData.valid) {
    display.setCursor(0, 24);
    display.println("DHT22 read failed");
    display.println("Check sensor wiring");
    display.display();
    return;
  }

  display.setCursor(0, 22);
  display.print("Temperature: ");
  display.print(latestSensorData.temperature, 1);
  display.println(" C");

  display.setCursor(0, 40);
  display.print("Humidity: ");
  display.print(latestSensorData.humidity, 1);
  display.println(" %");
  display.display();
}

}  // namespace

void hardwareInit() {
#if WEATHER_BUZZER_TYPE == WEATHER_BUZZER_TYPE_PASSIVE
  buzzerReady = ledcAttach(BUZZER_PIN, BUZZER_FREQUENCY_HZ, 8);
  if (!buzzerReady) {
    Serial.println("Passive buzzer PWM setup failed.");
  }
#else
  pinMode(BUZZER_PIN, OUTPUT);
  buzzerReady = true;
#endif
  hardwareSetBuzzer(false);

  dht.begin();

  Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_I2C_ADDRESS);
  if (oledReady) {
    drawStartupMessage();
  } else {
    Serial.println("OLED initialization failed; sensor reads will continue.");
  }
}

bool hardwareUpdate() {
  const uint32_t now = millis();
  if (hasAttemptedRead && now - lastReadAtMs < SENSOR_READ_INTERVAL_MS) {
    return false;
  }

  hasAttemptedRead = true;
  lastReadAtMs = now;

  const float humidity = dht.readHumidity();
  const float temperature = dht.readTemperature();

  if (isnan(humidity) || isnan(temperature)) {
    latestSensorData.valid = false;
  } else {
    latestSensorData.temperature = temperature;
    latestSensorData.humidity = humidity;
    latestSensorData.sampledAtMs = now;
    latestSensorData.valid = true;
  }

  drawSensorReadings();
  return true;
}

SensorData hardwareGetSensorData() {
  return latestSensorData;
}

void hardwareSetBuzzer(bool enabled) {
#if WEATHER_BUZZER_TYPE == WEATHER_BUZZER_TYPE_PASSIVE
  if (buzzerReady) {
    ledcWriteTone(BUZZER_PIN, enabled ? BUZZER_FREQUENCY_HZ : 0);
  }
#else
  if (!buzzerReady) {
    return;
  }

  const bool outputHigh = enabled == BUZZER_ACTIVE_HIGH;
  digitalWrite(BUZZER_PIN, outputHigh ? HIGH : LOW);
#endif
}

void buzzerOn() {
  hardwareSetBuzzer(true);
}

void buzzerOff() {
  hardwareSetBuzzer(false);
}
