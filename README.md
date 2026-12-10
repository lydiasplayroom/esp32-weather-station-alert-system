
# ESP32 Weather Station & Alert System

An ESP32-based IoT weather monitoring system that measures temperature and humidity, displays real-time environmental data, and sends remote alerts when predefined thresholds are exceeded.

## Project Overview

This project uses an ESP32 microcontroller to collect environmental data through a DHT22 sensor. The collected data is displayed on an OLED screen and a web-based dashboard accessible from computers and smartphones.

When temperature or humidity exceeds predefined limits, the system activates an alarm and sends notifications via Telegram and email.

## Features

- Real-time temperature and humidity monitoring
- DHT22 sensor integration
- OLED display for local monitoring
- Wi-Fi connectivity (Station Mode)
- Embedded HTTP web server
- Responsive web dashboard
- Automatic dashboard refresh
- Temperature and humidity threshold detection
- Buzzer alarm
- Telegram notifications
- Email notifications via SMTP
- 5-minute alert cooldown mechanism

## Hardware Components

| Component | Quantity |
|---|---:|
| ESP32 DevKit | 1 |
| DHT22 Temperature & Humidity Sensor | 1 |
| SSD1306 OLED Display | 1 |
| Buzzer | 1 |
| 220 Ω Resistor | 1 |
| Breadboard and Jumper Wires | 1 set |

## Default Alarm Thresholds

| Condition | Threshold |
|---|---|
| High Temperature | Above 30 °C |
| Low Humidity | Below 40% |
| Alert Cooldown | 5 minutes |

## Project Structure

The project is organized into three main development modules:

- **Hardware Module:** Sensor readings, OLED display and buzzer integration.
- **Web Module:** Wi-Fi connection, HTTP server and web dashboard.
- **Alarm Module:** Threshold checking, Telegram and email notifications.

## Technologies

- ESP32
- PlatformIO IDE with the Arduino framework
- C/C++
- HTML
- CSS
- JavaScript
- Wi-Fi
- HTTP
- Telegram Bot API
- SMTP

## Team Responsibilities

| Role | Responsibility |
|---|---|
| Hardware Developer | Sensors, OLED and physical circuit |
| Web Developer | Wi-Fi connectivity and web interface |
| Alarm Developer | Alarm logic and remote notifications |

## Security

Wi-Fi passwords, Telegram bot tokens and email credentials must never be committed to the public or shared repository.

Sensitive configuration files are excluded from version control.

## Project Status

Development in progress.

## Deliverables

- Working ESP32 source code
- Circuit diagram
- Web dashboard
- Telegram and email notification system
- Project report
- Demonstration video
