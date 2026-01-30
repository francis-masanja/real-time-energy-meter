/**
 * Real-Time Energy Meter with AI Prediction
 * 
 * A comprehensive energy monitoring solution for ESP32 with:
 * - Real-time power/current/voltage monitoring using SCT-013-000 and ZMPT101B
 * - Web dashboard with live charts
 * - MQTT integration for home automation
 * - AI-powered predictions and anomaly detection
 * - OLED display support
 * 
 * Hardware:
 * - ESP32 DevKit V1
 * - SCT-013-000 Current Sensor (GPIO34)
 * - ZMPT101B Voltage Sensor (GPIO35)
 * - SSD1306 OLED Display (I2C: GPIO21-SDA, GPIO22-SCL)
 * 
 * Author: Energy Meter Project
 * Version: 1.0.0
 * License: MIT
 */

#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "config.h"
#include "secrets.h"
#include "energy.h"
#include "webserver.h"
#include "mqtt.h"
#include "display.h"

// ============================================
// Global Instances
// ============================================

// Energy monitoring
EnergyMonitor energyMonitor(PIN_CURRENT_SENSOR, PIN_VOLTAGE_SENSOR);
EnergyPredictor energyPredictor;

// Web server
WebServerHandler webServer;

// MQTT handler (enabled/disabled based on config)
#if MQTT_ENABLED
MQTTHandler mqttHandler;
#endif

// Display
DisplayHandler display;

// ============================================
// WiFi Configuration
// ============================================

const char* wifi_ssid = WIFI_SSID;
const char* wifi_password = WIFI_PASSWORD;

// WiFi event handler
void WiFiEvent(WiFiEvent_t event) {
    switch (event) {
        case ARDUINO_EVENT_WIFI_READY:
            Serial.println(F("WiFi interface ready"));
            break;
        case ARDUINO_EVENT_WIFI_SCAN_DONE:
            Serial.println(F("WiFi scan completed"));
            break;
        case ARDUINO_EVENT_WIFI_STA_START:
            Serial.println(F("WiFi station started"));
            WiFi.setHostname(WIFI_HOSTNAME);
            break;
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.println(F("WiFi station connected to AP"));
            break;
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.print(F("WiFi got IP address: "));
            Serial.println(WiFi.localIP());
            break;
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            Serial.println(F("WiFi lost IP address"));
            break;
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println(F("WiFi station disconnected from AP"));
            break;
        default:
            break;
    }
}

// ============================================
// MQTT Command Callback
// ============================================

#if MQTT_ENABLED
void mqttCommandCallback(char* topic, byte* payload, unsigned int length) {
    // Handle MQTT commands
    StaticJsonDocument<256> doc;
    DeserializationError error = deserializeJson(doc, payload, length);
    
    if (!error) {
        if (doc.containsKey("reset_energy")) {
            energyMonitor.resetAllEnergy();
            Serial.println(F("Energy counters reset via MQTT"));
        }
        if (doc.containsKey("calibrate")) {
            energyMonitor.autoCalibrate(100);
            Serial.println(F("Calibration triggered via MQTT"));
        }
        if (doc.containsKey("tariff")) {
            energyMonitor.setTariff(doc["tariff"]);
            Serial.println(F("Tariff updated via MQTT"));
        }
    }
}
#endif

// ============================================
// Setup
// ============================================

void setup() {
    // Initialize serial port
    Serial.begin(DEBUG_SERIAL_SPEED);
    while (!Serial) {
        delay(100);
    }
    
    Serial.println(F("\n========================================"));
    Serial.println(F("  Real-Time Energy Meter"));
    Serial.print(F("  Version: ")); Serial.println(VERSION_STRING);
    Serial.println(F("========================================\n"));
    
    // Initialize EEPROM for energy storage
    EEPROM.begin(512);
    
    // Load saved energy data
    energyMonitor.loadFromEEPROM(0);
    
    // Initialize energy monitor
    energyMonitor.begin();
    
    // Configure thresholds
    energyMonitor.setTariff(TARIFF_PER_KWH);
    energyMonitor.setMaxPowerThreshold(MAX_POWER_THRESHOLD);
    energyMonitor.setMaxCurrentThreshold(MAX_CURRENT_THRESHOLD);
    energyMonitor.setVoltageThresholds(MIN_VOLTAGE_THRESHOLD, MAX_VOLTAGE_THRESHOLD);
    energyMonitor.setPowerFactorThreshold(POWER_FACTOR_THRESHOLD);
    
    // Initialize display
    display.begin();
    delay(500);
    
    // Initialize WiFi
    Serial.print(F("Connecting to WiFi"));
    WiFi.onEvent(WiFiEvent);
    WiFi.begin(wifi_ssid, wifi_password);
    
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < WIFI_MAX_ATTEMPTS) {
        delay(500);
        Serial.print(F("."));
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println(F(" Connected!"));
        Serial.print(F("IP Address: "));
        Serial.println(WiFi.localIP());
        
        // Configure time
        configTime(0, 0, "pool.ntp.org", "time.google.com", "time.cloudflare.com");
        Serial.println(F("Time synchronized"));
    } else {
        Serial.println(F(" Failed to connect to WiFi"));
        Serial.println(F("Running in offline mode"));
    }
    
    // Initialize web server
    webServer.begin(&energyMonitor, &energyPredictor);
    
#if MQTT_ENABLED
    // Initialize MQTT
    if (MQTT_ENABLED) {
        mqttHandler.begin(MQTT_SERVER, MQTT_PORT, MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS);
        mqttHandler.setCommandCallback(mqttCommandCallback);
        Serial.println(F("MQTT handler initialized"));
    }
#endif
    
    // Initialize display with current values
    EnergyReading reading = energyMonitor.getReading();
    display.setPower(reading.power);
    display.setCurrent(reading.current);
    display.setVoltage(reading.voltage);
    display.setEnergy(reading.energy);
    display.setCost(reading.dailyCost);
    display.setPowerFactor(reading.powerFactor);
    
    // Print startup info
    Serial.println(F("\n========================================"));
    Serial.println(F("  Setup Complete!"));
    Serial.println(F("========================================"));
    Serial.print(F("Web Dashboard: http://"));
    Serial.println(WiFi.localIP());
    Serial.println(F("\nAPI Endpoints:"));
    Serial.println(F("  /api/v1/realtime - Get current readings"));
    Serial.println(F("  /api/v1/history  - Get historical data"));
    Serial.println(F("  /api/v1/stats    - Get statistics"));
    Serial.println(F("  /api/v1/settings - Get/Set settings"));
    Serial.println(F("  /api/v1/calibrate - Calibrate sensors"));
    Serial.println(F("  /api/v1/predict  - Get AI predictions"));
    Serial.println(F("========================================\n"));
}

// ============================================
// Main Loop
// ============================================

uint32_t lastReadingTime = 0;
uint32_t lastMQTTTime = 0;
uint32_t lastPredictTime = 0;
uint32_t lastDisplayTime = 0;
uint32_t lastStatTime = 0;

void loop() {
    uint32_t now = millis();
    
    // Take energy readings at specified interval
    if (now - lastReadingTime >= DELAY_BETWEEN_READINGS) {
        lastReadingTime = now;
        
        // Take new reading
        energyMonitor.takeReading();
        
        // Get current values
        EnergyReading reading = energyMonitor.getReading();
        
        // Update display
        display.setPower(reading.power);
        display.setCurrent(reading.current);
        display.setVoltage(reading.voltage);
        display.setEnergy(reading.energy);
        display.setCost(reading.dailyCost);
        display.setPowerFactor(reading.powerFactor);
        display.setAlert(energyMonitor.isAlertActive());
        
        // Reset alert after handling
        if (energyMonitor.isAlertActive()) {
            energyMonitor.resetAlert();
        }
        
        // Print readings to serial (for debugging)
#if DEBUG_LEVEL >= 3
        energyMonitor.printReadings();
#endif
    }
    
    // Update display at specified interval
    if (now - lastDisplayTime >= DISPLAY_UPDATE_INTERVAL) {
        lastDisplayTime = now;
        display.update();
    }
    
    // Update web server
    webServer.handleClient();
    
    // Update MQTT at specified interval
#if MQTT_ENABLED
    if (now - lastMQTTTime >= DATA_SEND_INTERVAL) {
        lastMQTTTime = now;
        
        if (mqttHandler.isConnected()) {
            EnergyReading reading = energyMonitor.getReading();
            mqttHandler.publishAll(reading.power, reading.current, reading.voltage, 
                                   reading.energy, reading.dailyCost);
        }
        
        mqttHandler.update();
    }
#endif
    
    // Update AI predictions every 5 minutes
    if (now - lastPredictTime >= 300000) {
        lastPredictTime = now;
        
        // Add current reading to predictor history
        EnergyReading reading = energyMonitor.getReading();
        energyPredictor.addDataPoint(now, reading.power, reading.energy, reading.dailyCost);
        
        // Update model periodically
        energyPredictor.updateModel();
    }
    
    // Print statistics every minute
    if (now - lastStatTime >= 60000) {
        lastStatTime = now;
        
#if DEBUG_ENABLED
        energyMonitor.printStatistics();
#endif
        
        // Save energy data to EEPROM
        energyMonitor.saveToEEPROM(0);
    }
    
    // Small delay to prevent watchdog timer issues
    delay(10);
}

