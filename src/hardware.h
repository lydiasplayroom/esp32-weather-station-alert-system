#pragma once

#include "types.h"

// Call once from setup() to initialize the DHT22, OLED, and buzzer pin.
void hardwareInit();

// Call repeatedly from loop(). Returns true when a new DHT22 read was
// attempted (including a failed read), false between scheduled reads.
bool hardwareUpdate();

// Returns the latest cached sensor values. Check .valid before using them.
SensorData hardwareGetSensorData();

// The alarm module decides when the buzzer should sound and calls this function.
void hardwareSetBuzzer(bool enabled);

// Compatibility functions used by the current alarm branch.
void buzzerOn();
void buzzerOff();
