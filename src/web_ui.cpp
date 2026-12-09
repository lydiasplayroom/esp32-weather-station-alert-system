#include "web_ui.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>

static WebServer server(80);

void initWebUI() {
    // Wi-Fi connection

    // HTTP routes

    // Start web server
}

void handleWebUI() {
    server.handleClient();
}