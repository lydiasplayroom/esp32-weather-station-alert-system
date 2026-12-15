#pragma once

#include <stdint.h>

// Pin plan follows the written project brief. A separate breadboard reference
// image labels DHT DATA as GPIO27, so resolve that conflict before wiring.
constexpr uint8_t DHT_PIN = 4;
constexpr uint8_t OLED_SDA_PIN = 21;
constexpr uint8_t OLED_SCL_PIN = 22;
constexpr uint8_t BUZZER_PIN = 5;

constexpr uint8_t OLED_I2C_ADDRESS = 0x3C;
constexpr uint16_t OLED_WIDTH = 128;
constexpr uint16_t OLED_HEIGHT = 64;
constexpr int8_t OLED_RESET_PIN = -1;

constexpr uint32_t SENSOR_READ_INTERVAL_MS = 2500;
constexpr uint32_t BUZZER_FREQUENCY_HZ = 2200;
// The pictured buzzer module is marked "Low level trigger".
constexpr bool BUZZER_ACTIVE_HIGH = false;

// The assignment only says "buzzer" and does not show its type. Active
// buzzers use a digital on/off output. For a passive buzzer, change the
// setting below to WEATHER_BUZZER_TYPE_PASSIVE; it will use ESP32 LEDC tone.
#define WEATHER_BUZZER_TYPE_ACTIVE 1
#define WEATHER_BUZZER_TYPE_PASSIVE 2
#ifndef WEATHER_BUZZER_TYPE
#define WEATHER_BUZZER_TYPE WEATHER_BUZZER_TYPE_ACTIVE
#endif
#if WEATHER_BUZZER_TYPE != WEATHER_BUZZER_TYPE_ACTIVE && \
    WEATHER_BUZZER_TYPE != WEATHER_BUZZER_TYPE_PASSIVE
#error "WEATHER_BUZZER_TYPE must be ACTIVE or PASSIVE"
#endif

// SMTP server settings used by the alarm module. Account details belong in
// the ignored local secrets.h file, never in the shared repository.
#ifndef SMTP_HOST
#define SMTP_HOST "smtp.gmail.com"
#endif
#ifndef SMTP_PORT
#define SMTP_PORT 465
#endif
