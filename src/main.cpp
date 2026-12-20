
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

#include "config.h"

// HTTP server
WebServer server(HTTP_PORT);

// Temporary test readings
// These will eventually come from the INA219.
float voltage = 18.42;
float current = 245.6;
float power = 4.52;
float energy = 12.84;


// Serve frontend files from LittleFS
void serveFile(const char* path, const char* contentType) {
    File file = LittleFS.open(path, "r");

    if (!file || file.isDirectory()) {
        Serial.printf("File not found: %s\n", path);
        server.send(404, "text/plain", "File not found");
        return;
    }

    server.streamFile(file, contentType);
    file.close();
}


// API endpoint: /api/data
void handleApiData() {
    String json = "{";

    json += "\"voltage\":" + String(voltage, 2) + ",";
    json += "\"current\":" + String(current, 2) + ",";
    json += "\"power\":" + String(power, 2) + ",";
    json += "\"energy\":" + String(energy, 2);

    json += "}";

    server.send(200, "application/json", json);
}


// Configure HTTP routes
void configureRoutes() {

    server.on("/", HTTP_GET, []() {
        serveFile("/index.html", "text/html");
    });

    server.on("/style.css", HTTP_GET, []() {
        serveFile("/style.css", "text/css");
    });

    server.on("/script.js", HTTP_GET, []() {
        serveFile("/script.js", "application/javascript");
    });

    server.on(API_ENDPOINT, HTTP_GET, handleApiData);

    server.onNotFound([]() {
        server.send(404, "text/plain", "404 - Not Found");
    });
}


// Initialize hardware and services
void setup() {
    Serial.begin(115200);

    Serial.println();
    Serial.println("Starting Solar Monitor...");


    // Initialize filesystem
    if (!LittleFS.begin(true)) {
        Serial.println("ERROR: LittleFS initialization failed!");
        return;
    }

    Serial.println("LittleFS initialized.");


    // Initialize Wi-Fi Access Point
    WiFi.mode(WIFI_AP);

    if (!WiFi.softAP(WIFI_SSID, WIFI_PASSWORD)) {
        Serial.println("ERROR: Wi-Fi Access Point failed!");
        return;
    }

    Serial.println("Wi-Fi Access Point started.");

    Serial.print("Network: ");
    Serial.println(WIFI_SSID);

    Serial.print("IP Address: ");
    Serial.println(WiFi.softAPIP());


    // Initialize HTTP server
    configureRoutes();

    server.begin();

    Serial.println("HTTP server started.");
}


// Main execution loop
void loop() {
    server.handleClient();
}
