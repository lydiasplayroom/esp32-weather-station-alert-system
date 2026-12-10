#pragma once

#include <stdint.h>

// Pin plan based on the assignment reference. DHT DATA is marked GPIO27 and
// OLED SDA is marked GPIO21 in that image. GPIO22 (OLED SCL) and GPIO26
// (buzzer) are proposed defaults; verify the labels on your actual parts and
// board before wiring. Keep all pin choices here so they can be changed once.
constexpr uint8_t DHT_PIN = 27;
constexpr uint8_t OLED_SDA_PIN = 21;
constexpr uint8_t OLED_SCL_PIN = 22;
constexpr uint8_t BUZZER_PIN = 26;

constexpr uint8_t OLED_I2C_ADDRESS = 0x3C;
constexpr uint16_t OLED_WIDTH = 128;
constexpr uint16_t OLED_HEIGHT = 64;
constexpr int8_t OLED_RESET_PIN = -1;

constexpr uint32_t SENSOR_READ_INTERVAL_MS = 2500;
constexpr uint32_t BUZZER_FREQUENCY_HZ = 2200;
constexpr bool BUZZER_ACTIVE_HIGH = true;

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
