#pragma once
#include <stdint.h>

// Latest DHT22 sample shared with the web and alarm modules.
struct SensorData {
  float temperature = 0.0F;
  float humidity = 0.0F;
  bool valid = false;
  uint32_t sampledAtMs = 0;
};

struct AlarmStatus {
  bool alarmActive = false;
};
