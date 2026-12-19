# ESP32 Weather Station & Alert System

An ESP32-based IoT weather monitoring and alert system featuring real-time environmental monitoring, a responsive web dashboard, and asynchronous remote notifications using FreeRTOS.

Developers: @lydiasplayroom, @nehircimen, @mcankocak

## Project Overview

This project monitors environmental temperature and humidity using a DHT22 sensor connected to an ESP32 microcontroller.

Sensor measurements are displayed locally on an SSD1306 OLED screen and remotely through a web dashboard hosted directly on the ESP32.

When predefined environmental thresholds are exceeded, the system activates a buzzer and sends notifications through Telegram and email.

FreeRTOS is used to execute notification operations asynchronously, allowing the web server and sensor monitoring system to remain responsive during alarm conditions.

## Features

### Environmental Monitoring

- Real-time temperature and humidity measurements
- DHT22 sensor integration
- Automatic sensor readings every 2.5 seconds
- Local monitoring through an SSD1306 OLED display
- Invalid sensor reading detection

### Web Dashboard

- Responsive interface for computers and smartphones
- Dusty Pink visual theme
- Real-time temperature and humidity indicators
- Live charts using Chart.js
- Recent measurement history
- Dynamic alarm status
- Wi-Fi connection status
- Last update information
- Automatic data refresh
- Connection error detection and automatic recovery
- Preservation of the last valid measurements during temporary connection failures

### Alarm and Notification System

- High-temperature detection
- Low-humidity detection
- Hysteresis-based threshold management
- Local buzzer alarm
- Telegram notifications
- Email notifications via SMTP
- Five-minute notification cooldown
- Asynchronous notification processing using FreeRTOS

## System Architecture

```mermaid
flowchart TD
    A[DHT22 Sensor] --> B[ESP32]
    B --> C[Hardware Module]
    C --> D[OLED Display]
    C --> E[Sensor Data]
    E --> F[Alarm Module]
    E --> G[HTTP Web Server]
    F --> H[Buzzer]
    F --> I[FreeRTOS Queue]
    I --> J[Notification Task]
    J --> K[Telegram]
    J --> L[Email SMTP]
    G --> M[Web Dashboard]
    N[LittleFS] --> G
```

The system consists of three main software modules: hardware, web, and alarm.

These modules are integrated through the main firmware running on the ESP32.

## Hardware Components

| Component | Quantity |
|---|---:|
| ESP32 DevKit | 1 |
| DHT22 Temperature and Humidity Sensor | 1 |
| SSD1306 OLED Display (128x64) | 1 |
| Buzzer | 1 |
| 220 Ohm Resistor | 1 |
| Breadboard and Jumper Wires | 1 set |

## Pin Connections

| Component | Signal | ESP32 Pin |
|---|---|---|
| DHT22 | DATA | GPIO4 |
| OLED | SDA | GPIO21 |
| OLED | SCL | GPIO22 |
| Buzzer | Signal | GPIO5 |

### Hardware Configuration

| Parameter | Value |
|---|---|
| OLED I2C Address | 0x3C |
| OLED Resolution | 128x64 |
| Sensor Reading Interval | 2500 ms |
| Buzzer Trigger | Active LOW |
| Default Buzzer Type | Active |
| Serial Monitor Baud Rate | 115200 |

Pin assignments and hardware parameters are defined in `src/config.h`.

Verify the physical wiring against the configuration before uploading the firmware.

## Alarm Mechanism

The system evaluates temperature and humidity measurements independently.

| Condition | Activation Threshold | Deactivation Threshold |
|---|---|---|
| High Temperature | Above 30 °C | Below 29 °C |
| Low Humidity | Below 40% | Above 42% |

Hysteresis prevents rapid alarm activation and deactivation when sensor measurements fluctuate around the threshold values.

The overall alarm remains active while at least one environmental alarm condition is active.

When an alarm is triggered:

1. The buzzer is activated.
2. The alarm status is updated.
3. Notification data is placed into a FreeRTOS queue.
4. A separate notification task processes Telegram and email notifications.
5. The web server continues responding to dashboard requests.

Repeated notification requests are controlled by a five-minute cooldown mechanism.

## FreeRTOS Implementation

Initially, Telegram and SMTP notification operations were executed synchronously inside the alarm-checking function.

Because these operations involve network communication, they could temporarily block the main execution loop and prevent the HTTP web server from responding.

To address this problem, the notification system was redesigned using FreeRTOS.

### Main Execution Loop

The main execution loop is responsible for:

- Sensor monitoring
- OLED updates
- Wi-Fi connection management
- HTTP request handling
- Alarm condition evaluation
- Buzzer control

### Notification Task

A separate FreeRTOS task is responsible for:

- Receiving notification requests from a queue
- Sending Telegram messages
- Sending email notifications
- Reporting notification results through the serial monitor

### Queue-Based Communication

The alarm module transfers temperature and humidity measurements to the notification task through a FreeRTOS queue.

Non-blocking queue operations prevent the main execution loop from waiting for notification delivery.

```mermaid
flowchart LR
    A[Main Loop] --> B[Alarm Check]
    B --> C[FreeRTOS Queue]
    C --> D[Notification Task]
    D --> E[Telegram]
    D --> F[SMTP Email]
    A --> G[Web Server]
    A --> H[Sensor Monitoring]
```

This architecture improves system responsiveness during network-based notification operations.

## Web Dashboard

The web interface is developed using HTML, CSS, and JavaScript.

Chart.js is used to visualize temperature and humidity measurements.

The dashboard communicates with the ESP32 through the following HTTP endpoint:

`GET /api/status`

Example response:

```json
{
  "temperature": 25.4,
  "humidity": 45.2,
  "alarmActive": false,
  "wifiConnected": true
}
```

The dashboard distinguishes between delayed API responses, sensor errors, HTTP errors, and connection failures.

During temporary communication failures, the last valid measurements remain visible with an appropriate warning.

The dashboard automatically attempts to recover when communication becomes available again.

Measurement history is maintained temporarily in the web interface. Permanent measurement storage is outside the scope of this project.

## Technologies

| Technology | Purpose |
|---|---|
| ESP32 | Main microcontroller |
| PlatformIO | Development and firmware management |
| Arduino Framework | Embedded software development |
| C/C++ | Firmware implementation |
| FreeRTOS | Asynchronous notification processing |
| LittleFS | Web interface file storage |
| HTML | Web page structure |
| CSS | Responsive interface design |
| JavaScript | Dynamic dashboard functionality |
| Chart.js | Real-time data visualization |
| Wi-Fi | Wireless network connectivity |
| HTTP | Web server communication |
| Telegram Bot API | Remote notifications |
| SMTP | Email notifications |
| Python | Mock server and development testing |
| Git and GitHub | Version control and collaboration |

## Project Structure

```text
esp32-weather-station-alert-system/
├── README.md
├── .gitignore
├── platformio.ini
├── mock_server.py
├── docs/
│   └── hardware-interface.md
├── src/
│   ├── main.cpp
│   ├── config.h
│   ├── types.h
│   ├── hardware.cpp
│   ├── hardware.h
│   ├── alarm.cpp
│   ├── alarm.h
│   ├── web_ui.cpp
│   ├── web_ui.h
│   └── secrets.example.h
└── web/
    ├── index.html
    ├── style.css
    └── script.js
```

## Installation and Setup

### Prerequisites

- Visual Studio Code
- PlatformIO IDE extension
- Git
- ESP32 DevKit
- USB data cable
- Required hardware components

### 1. Clone the Repository

```bash
git clone https://github.com/lydiasplayroom/esp32-weather-station-alert-system.git
cd esp32-weather-station-alert-system
```

### 2. Configure Credentials

Create a local `src/secrets.h` file using the provided example:

```bash
cp src/secrets.example.h src/secrets.h
```

Configure the required Wi-Fi, Telegram, and email credentials.

The `secrets.h` file is excluded from version control.

### 3. Connect the Hardware

Connect the DHT22 sensor, OLED display, and buzzer according to the pin configuration.

Connect the ESP32 to the computer using a USB data cable.

### 4. Build the Firmware

```bash
pio run
```

### 5. Upload the Firmware

```bash
pio run --target upload
```

### 6. Upload the Web Interface

The web interface is stored in the ESP32's LittleFS filesystem.

```bash
pio run --target uploadfs
```

### 7. Open the Serial Monitor

```bash
pio device monitor
```

After the ESP32 connects to Wi-Fi, its IP address can be obtained from the serial monitor.

### 8. Access the Dashboard

Connect a computer or smartphone to the same accessible local network and open the ESP32 IP address in a web browser.

```text
http://ESP32_IP_ADDRESS
```

## Flash Memory Configuration

The project uses the `huge_app.csv` partition configuration to provide sufficient application space for the integrated firmware and notification libraries.

LittleFS is used to store and serve the web dashboard files.

Both settings are defined in `platformio.ini`.

## Mock Server

A Python-based mock server is included to support web interface development without requiring a physical ESP32.

Run the mock server:

```bash
python3 mock_server.py
```

Open the dashboard:

```text
http://127.0.0.1:8000
```

Available test scenarios include:

```bash
python3 mock_server.py --scenario normal
python3 mock_server.py --scenario alarm
python3 mock_server.py --scenario sensor
python3 mock_server.py --scenario delay
python3 mock_server.py --scenario offline
python3 mock_server.py --scenario http
python3 mock_server.py --scenario invalid
python3 mock_server.py --scenario random
```

These scenarios allow dashboard behavior to be evaluated under normal operating conditions and communication failures.

## Testing and Validation

The project was evaluated using both simulated API responses and physical ESP32 hardware.

| Test | Result |
|---|---|
| Temperature and humidity monitoring | Passed |
| OLED display operation | Passed |
| Wi-Fi connection | Passed |
| Web dashboard operation | Passed |
| Live measurement updates | Passed |
| Alarm activation | Passed |
| Buzzer operation | Passed |
| Telegram notifications | Passed |
| Email notifications | Passed |
| Web responsiveness during alarm | Passed |
| Asynchronous notification processing | Passed |
| Simulated connection failure and recovery | Passed |

## Team Members

| Team Member | Role | Responsibilities |
|---|---|---|
| Gül İlayda Türkmen | Web and Integration Developer | Web dashboard, HTTP API integration, mock server, connection reliability, FreeRTOS integration and GitHub integration |
| [Team Member Name] | Hardware Developer | Physical circuit, DHT22 sensor, OLED display and buzzer |
| [Team Member Name] | Alarm Developer | Threshold management, alarm logic, Telegram and SMTP notifications |

## Development Workflow

The project was developed collaboratively using Git and GitHub.

Separate development branches were used to implement and test individual modules.

| Branch | Purpose |
|---|---|
| main | Final integrated project |
| hardware | Hardware module development |
| web | Web dashboard development |
| alarm | Alarm and notification development |
| integration | Module integration and testing |
| fix/web-reliability | Web reliability and asynchronous notification improvements |

The integrated and tested implementation is available on the `main` branch.

## Security

Sensitive information must not be committed to the repository.

This includes:

- Wi-Fi passwords
- Telegram bot tokens
- Telegram chat IDs
- Email addresses and authentication credentials
- SMTP application passwords

Local credentials are stored in the ignored `src/secrets.h` file.

The provided `secrets.example.h` file serves as a configuration template.

The current system is intended for educational use within a local network.

## Project Status

Core implementation completed.

The hardware, web dashboard, and alarm modules have been successfully integrated and tested on physical ESP32 hardware.

Asynchronous notification processing has been implemented to improve web server responsiveness during alarm conditions.

## Deliverables

- Integrated ESP32 firmware
- Hardware connection documentation
- Responsive web dashboard
- Telegram and email notification system
- FreeRTOS-based notification architecture
- Python mock server
- Project report
- Demonstration video

## Academic Purpose

This project was developed as a collaborative university engineering project to demonstrate embedded systems, IoT communication, real-time monitoring, concurrent task execution, and modular software development.
