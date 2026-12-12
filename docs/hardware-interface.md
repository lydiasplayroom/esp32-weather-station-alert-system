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

The assignment reference image labels DHT22 DATA as GPIO27 and OLED SDA as
GPIO21. The other values below are configurable defaults, not confirmed facts
about the physical parts:

| Signal | Default | Confidence |
|---|---:|---|
| DHT22 DATA | GPIO27 | Labeled in the assignment image |
| OLED SDA | GPIO21 | Labeled in the assignment image |
| OLED SCL | GPIO22 | Proposed ESP32 I2C pin |
| Buzzer signal | GPIO26 | Proposed free output pin |
| OLED I2C address | `0x3C` | Common default; may be `0x3D` |
| OLED size | 128x64 | Common SSD1306 module size |

Change these settings in `src/config.h` after checking the ESP32 board and the
labels/type of the actual sensor, display and buzzer. The assignment image does
not show the buzzer or confirm its active/passive type. `src/config.h` selects
an active buzzer by default; set `WEATHER_BUZZER_TYPE` to
`WEATHER_BUZZER_TYPE_PASSIVE` for a passive buzzer. Passive mode uses the ESP32
LEDC tone output.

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
