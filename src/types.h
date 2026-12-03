#pragma once

struct SensorData {
    float temperature;  // Sıcaklık, °C
    float humidity;     // Nem, %
};

struct AlarmStatus {
    bool alarmActive;   // Alarm koşulu şu anda devam ediyor mu?
};