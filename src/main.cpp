
#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <LittleFS.h>

#include <Adafruit_INA219.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "config.h"

// -------------------- HARDWARE CONFIGURATION --------------------

#define SDA_PIN 21
#define SCL_PIN 22

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

// -------------------- OBJECTS --------------------

WebServer server(HTTP_PORT);

Adafruit_INA219 ina219;
Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    OLED_RESET
);

// -------------------- SENSOR DATA --------------------

float voltage = 0.0;
float current = 0.0;
float power = 0.0;
float energy = 0.0;

bool sensorReady = false;
bool displayReady = false;

unsigned long lastSampleTime = 0;
unsigned long lastDisplayTime = 0;

const unsigned long SAMPLE_INTERVAL = 1000;
const unsigned long DISPLAY_INTERVAL = 500;

// -------------------- FRONTEND FILE SERVER --------------------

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

// -------------------- API --------------------

void handleApiData() {

    String json = "{";

    json += "\"voltage\":" + String(voltage, 2) + ",";
    json += "\"current\":" + String(current, 2) + ",";
    json += "\"power\":" + String(power, 2) + ",";
    json += "\"energy\":" + String(energy, 4) + ",";
    json += "\"sensorReady\":";
    json += sensorReady ? "true" : "false";

    json += "}";

    server.send(200, "application/json", json);
}

// -------------------- ROUTES --------------------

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

// -------------------- SENSOR INITIALIZATION --------------------

void initializeSensor() {

    Serial.println("Initializing INA219...");

    sensorReady = ina219.begin();

    if (sensorReady) {
        Serial.println("INA219 initialized successfully.");
    }
    else {
        Serial.println("ERROR: INA219 not detected.");
    }
}

// -------------------- OLED INITIALIZATION --------------------

void initializeDisplay() {

    Serial.println("Initializing OLED...");

    displayReady = display.begin(
        SSD1306_SWITCHCAPVCC,
        OLED_ADDRESS
    );

    if (!displayReady) {
        Serial.println("ERROR: OLED initialization failed.");
        return;
    }

    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    display.setCursor(20, 20);
    display.println("SOLAR MONITOR");

    display.setCursor(35, 40);
    display.println("Starting...");

    display.display();

    Serial.println("OLED initialized successfully.");
}

// -------------------- SENSOR READING --------------------

void updateSensorReadings() {

    if (!sensorReady) {
        return;
    }

    unsigned long currentTime = millis();

    if (currentTime - lastSampleTime < SAMPLE_INTERVAL) {
        return;
    }

    float elapsedTime = (currentTime - lastSampleTime) / 1000.0;

    lastSampleTime = currentTime;

    voltage = ina219.getBusVoltage_V();
    current = ina219.getCurrent_mA();

    power = ina219.getPower_mW() / 1000.0;

    // Accumulate generated energy in Wh.
    // Ignore negative power readings.
    if (power > 0.0) {
        energy += power * elapsedTime / 3600.0;
    }

    Serial.printf(
        "Voltage: %.2f V | Current: %.2f mA | Power: %.2f W | Energy: %.4f Wh\n",
        voltage,
        current,
        power,
        energy
    );
}

// -------------------- OLED UPDATE --------------------

void updateOLED() {

    if (!displayReady) {
        return;
    }

    unsigned long currentTime = millis();

    if (currentTime - lastDisplayTime < DISPLAY_INTERVAL) {
        return;
    }

    lastDisplayTime = currentTime;

    display.clearDisplay();

    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);

    display.setCursor(0, 0);
    display.println("SOLAR MONITOR");

    display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

    if (!sensorReady) {

        display.setCursor(0, 25);
        display.println("INA219 NOT FOUND");

        display.setCursor(0, 42);
        display.println("Check connections");

        display.display();
        return;
    }

    display.setCursor(0, 16);
    display.print("Voltage: ");
    display.print(voltage, 2);
    display.println(" V");

    display.setCursor(0, 27);
    display.print("Current: ");
    display.print(current, 1);
    display.println(" mA");

    display.setCursor(0, 38);
    display.print("Power:   ");
    display.print(power, 2);
    display.println(" W");

    display.setCursor(0, 49);
    display.print("Energy:  ");
    display.print(energy, 4);
    display.println(" Wh");

    display.display();
}

// -------------------- SETUP --------------------

void setup() {

    Serial.begin(115200);

    Serial.println();
    Serial.println("Starting Solar Monitor...");

    // Initialize shared I2C bus.
    Wire.begin(SDA_PIN, SCL_PIN);

    // Initialize hardware.
    initializeSensor();
    initializeDisplay();

    // Initialize filesystem.
    if (!LittleFS.begin(true)) {
        Serial.println("ERROR: LittleFS initialization failed!");
        return;
    }

    Serial.println("LittleFS initialized.");

    // Initialize Wi-Fi access point.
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

    // Initialize HTTP server.
    configureRoutes();

    server.begin();

    Serial.println("HTTP server started.");

    lastSampleTime = millis();
    lastDisplayTime = millis();
}

// -------------------- MAIN LOOP --------------------

void loop() {

    server.handleClient();

    updateSensorReadings();

    updateOLED();
}
