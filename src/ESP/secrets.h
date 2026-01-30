#ifndef SECRETS_H
#define SECRETS_H

// ============================================
// WiFi Credentials
// ============================================

// Replace with your actual WiFi network name
const char* WIFI_SSID = "YOUR_WIFI_NETWORK_NAME";

// Replace with your actual WiFi password
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

// ============================================
// MQTT Credentials (if using MQTT)
// ============================================

// Replace with your MQTT broker address
const char* MQTT_SERVER = "YOUR_MQTT_BROKER_IP_OR_HOSTNAME";

// MQTT port (usually 1883 for non-SSL, 8883 for SSL)
const int MQTT_PORT = 1883;

// MQTT username (if required)
const char* MQTT_USER = "YOUR_MQTT_USERNAME";

// MQTT password (if required)
const char* MQTT_PASSWORD = "YOUR_MQTT_PASSWORD";

// ============================================
// API Keys (if using external services)
// ============================================

// Weather API for temperature-based predictions
const char* WEATHER_API_KEY = "YOUR_WEATHER_API_KEY";

// Email/SMS service API key (for alerts)
const char* ALERT_API_KEY = "YOUR_ALERT_SERVICE_API_KEY";

// ============================================
// Home Automation Integration
// ============================================

// Home Assistant URL (if using)
const char* HOME_ASSISTANT_URL = "http://YOUR_HASSIO_IP:8123/api/events";
const char* HOME_ASSISTANT_TOKEN = "YOUR_HASSIO_LONG_LIVED_TOKEN";

// ============================================
// Firebase Configuration (optional)
// ============================================

const char* FIREBASE_HOST = "YOUR_FIREBASE_PROJECT.firebaseio.com";
const char* FIREBASE_AUTH = "YOUR_FIREBASE_AUTH_TOKEN";

// ============================================
// Custom Configuration
// ============================================

// Custom server for data backup
const char* BACKUP_SERVER_URL = "http://YOUR_BACKUP_SERVER/api/energy";
const char* BACKUP_USER = "BACKUP_USERNAME";
const char* BACKUP_PASS = "BACKUP_PASSWORD";

#endif // SECRETS_H

