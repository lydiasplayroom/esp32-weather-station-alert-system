#pragma once

// Latest DHT22 sample shared with the web and alarm modules.
struct SensorData {
  float temperature = 0.0F;
  float humidity = 0.0F;
  bool valid = false;
};

struct AlarmStatus {
  bool alarmActive = false;
};
