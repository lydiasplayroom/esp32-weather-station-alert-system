# Hardware module

The hardware module reads a real DHT22 sensor, updates an SSD1306 OLED, and
exposes buzzer controls for the alarm module. It does not generate simulated
sensor values and does not require the web or alarm modules to run its
standalone hardware sketch.

## Shared data and functions

`SensorData` in `src/types.h` contains:

- `temperature`: most recent temperature in degrees Celsius.
- `humidity`: most recent relative humidity percentage.
- `valid`: whether that sample was read successfully.

`src/hardware.h` provides:

- `hardwareInit()` initializes the DHT22, OLED and buzzer output.
- `hardwareUpdate()` should be called repeatedly. It returns `true` when a
  scheduled sensor read is attempted, including a failed read.
- `hardwareGetSensorData()` returns the latest cached sample.
- `hardwareSetBuzzer(bool)` controls the buzzer.
- `buzzerOn()` and `buzzerOff()` are compatibility wrappers used by the
  current alarm branch.

The alarm caller should only pass the sensor values to `checkAlarm()` when
`SensorData.valid` is true.

## Current standalone firmware

`src/main.cpp` initializes the serial monitor and hardware module, reads the
DHT22 every 2.5 seconds, prints valid readings to Serial, and updates the OLED.
This is a real sensor-reading path; it does not pretend a board or sensor is
connected. A failed read is reported instead of being replaced by fake data.

## Pin plan to verify before wiring

The written project brief recommends DHT DATA on GPIO4, OLED SDA/SCL on the
ESP32 default I2C pins (usually GPIO21/GPIO22), and buzzer signal on GPIO5. A
separate breadboard reference image labels DHT DATA as GPIO27. The written
brief and that image conflict, so confirm which DHT pin your instructor expects
before wiring. The code currently follows the written pin table.

| Signal | Default | Confidence |
|---|---:|---|
| DHT DATA | GPIO4 | Written project brief; breadboard image differs |
| OLED SDA | GPIO21 | Default ESP32 I2C pin |
| OLED SCL | GPIO22 | Default ESP32 I2C pin |
| Buzzer signal | GPIO5 | Written project brief |
| OLED I2C address | `0x3C` | Common default; may be `0x3D` |
| OLED size | 128x64 | Common SSD1306 module size |

The photographed buzzer module is marked "Low level trigger", so
`BUZZER_ACTIVE_HIGH` is `false` and the active alarm signal is driven LOW. The
module's three-pin header order should still be confirmed from its pin labels
before wiring. The photos do not clearly establish whether its buzzer element
is active or passive. `src/config.h` selects active mode by default; set
`WEATHER_BUZZER_TYPE` to `WEATHER_BUZZER_TYPE_PASSIVE` if it is a passive
buzzer. Passive mode uses the ESP32 LEDC tone output.

## Integration points for the team

The web module can read `temperature` and `humidity`, report Wi-Fi state, and
use the alarm module's `isAlarmActive()` result when building its API response.
The alarm module accepts the two sensor values as floats and controls the
buzzer through `buzzerOn()` / `buzzerOff()`.

When the team combines the modules in `main.cpp`, initialize the hardware once,
call `hardwareUpdate()` regularly, and pass readings to the alarm module only
when `SensorData.valid` is true. Keep the web handler responsive by calling it
regularly in the main loop. Its `/api/status` response should provide numeric
`temperature` and `humidity`, boolean `alarmActive`, and boolean
`wifiConnected` fields for the dashboard.
