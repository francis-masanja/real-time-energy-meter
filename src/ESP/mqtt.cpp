#include "mqtt.h"
#include "config.h"
#include "secrets.h"

#if MQTT_ENABLED

// ============================================
// MQTTHandler Implementation
// ============================================

MQTTHandler::MQTTHandler()
    : wifiClient(nullptr)
    , mqttClient(nullptr)
    , server(nullptr)
    , port(0)
    , clientId(nullptr)
    , username(nullptr)
    , password(nullptr)
    , topicBase(MQTT_TOPIC_BASE)
    , topicPower(MQTT_TOPIC_POWER)
    , topicCurrent(MQTT_TOPIC_CURRENT)
    , topicVoltage(MQTT_TOPIC_VOLTAGE)
    , topicEnergy(MQTT_TOPIC_ENERGY)
    , topicCost(MQTT_TOPIC_COST)
    , topicAlert(MQTT_TOPIC_ALERT)
    , topicStatus(MQTT_TOPIC_STATUS)
    , topicCommand("home/energy/meter/command")
    , connected(false)
    , lastConnectAttempt(0)
    , lastPublishTime(0)
    , publishInterval(DATA_SEND_INTERVAL)
    , commandCallback(nullptr) {}

MQTTHandler::~MQTTHandler() {
    end();
}

bool MQTTHandler::begin(const char* mqttServer, int mqttPort, const char* mqttClientId,
                        const char* mqttUser, const char* mqttPass) {
    server = mqttServer;
    port = mqttPort;
    clientId = mqttClientId;
    username = mqttUser;
    password = mqttPass;
    
    // Initialize WiFi client
    wifiClient = new WiFiClient();
    
    // Initialize MQTT client
    mqttClient = new PubSubClient(*wifiClient);
    mqttClient->setServer(server, port);
    mqttClient->setCallback([this](char* topic, byte* payload, unsigned int length) {
        handleMessage(topic, payload, length);
    });
    
    // Attempt initial connection
    connect();
    
#if DEBUG_ENABLED
    Serial.print(F("MQTT Handler initialized. Server: "));
    Serial.print(server);
    Serial.print(F(":"));
    Serial.println(port);
#endif
    
    return true;
}

void MQTTHandler::end() {
    if (mqttClient) {
        if (connected) {
            mqttClient->disconnect();
        }
        delete mqttClient;
        mqttClient = nullptr;
    }
    
    if (wifiClient) {
        delete wifiClient;
        wifiClient = nullptr;
    }
    
    connected = false;
}

void MQTTHandler::setBaseTopic(const char* topic) {
    topicBase = topic;
    
    // Update derived topics
    char topicBuf[128];
    snprintf(topicBuf, sizeof(topicBuf), "%s/power", topicBase);
    topicPower = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/current", topicBase);
    topicCurrent = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/voltage", topicBase);
    topicVoltage = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/energy", topicBase);
    topicEnergy = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/cost", topicBase);
    topicCost = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/alert", topicBase);
    topicAlert = strdup(topicBuf);
    
    snprintf(topicBuf, sizeof(topicBuf), "%s/status", topicBase);
    topicStatus = strdup(topicBuf);
}

void MQTTHandler::setPublishInterval(uint32_t interval) {
    publishInterval = interval;
}

void MQTTHandler::setCommandCallback(MQTTCallback callback) {
    commandCallback = callback;
}

void MQTTHandler::update() {
    if (!mqttClient) return;
    
    // Maintain connection
    if (!mqttClient->connected()) {
        connect();
    }
    
    // Process MQTT messages
    mqttClient->loop();
    
    // Check if it's time to publish
    uint32_t now = millis();
    if (now - lastPublishTime >= publishInterval) {
        lastPublishTime = now;
        // Individual publishes will be called from main loop
    }
}

void MQTTHandler::connect() {
    uint32_t now = millis();
    
    // Don't try to reconnect too frequently
    if (now - lastConnectAttempt < MQTT_RECONNECT_DELAY) {
        return;
    }
    
    lastConnectAttempt = now;
    
#if DEBUG_ENABLED
    Serial.print(F("Attempting MQTT connection to "));
    Serial.print(server);
    Serial.print(F(":"));
    Serial.println(port);
#endif
    
    // Attempt to connect
    if (mqttClient->connect(clientId, username, password)) {
        connected = true;
        
#if DEBUG_ENABLED
        Serial.println(F("MQTT connected"));
#endif
        
        // Subscribe to command topic
        mqttClient->subscribe(topicCommand);
        
        // Publish initial status
        publishStatus(true, 0, 0, 0);
        
        // Publish Home Assistant discovery
        publishHomeAssistantDiscovery();
        
    } else {
        connected = false;
        
#if DEBUG_ENABLED
        Serial.print(F("MQTT connection failed, rc="));
        Serial.println(mqttClient->state());
#endif
    }
}

void MQTTHandler::subscribeToTopics() {
    if (!connected || !mqttClient) return;
    
    // Subscribe to various topics
    mqttClient->subscribe("home/energy/meter/command");
    mqttClient->subscribe("home/energy/meter/set");
    mqttClient->subscribe("homeassistant/sensor/energy_meter/config");
}

bool MQTTHandler::publish(const char* topic, const char* payload) {
    if (!connected || !mqttClient) {
        return false;
    }
    
    bool success = mqttClient->publish(topic, payload);
    
#if DEBUG_ENABLED
    if (!success) {
        Serial.print(F("MQTT publish failed: "));
        Serial.println(topic);
    }
#endif
    
    return success;
}

bool MQTTHandler::publish(const char* topic, float value) {
    char payload[32];
    snprintf(payload, sizeof(payload), "%.2f", value);
    return publish(topic, payload);
}

bool MQTTHandler::publish(const char* topic, int value) {
    char payload[16];
    snprintf(payload, sizeof(payload), "%d", value);
    return publish(topic, payload);
}

void MQTTHandler::handleMessage(char* topic, byte* payload, unsigned int length) {
    // Null-terminate the payload
    char message[length + 1];
    memcpy(message, payload, length);
    message[length] = '\0';
    
#if DEBUG_ENABLED
    Serial.print(F("MQTT message received: "));
    Serial.print(topic);
    Serial.print(F(" -> "));
    Serial.println(message);
#endif
    
    // Handle command messages
    if (strstr(topic, "command") != nullptr) {
        if (commandCallback) {
            commandCallback(topic, payload, length);
        }
        
        // Parse JSON command
        StaticJsonDocument<256> doc;
        DeserializationError error = deserializeJson(doc, message);
        
        if (!error) {
            if (doc.containsKey("reset_energy")) {
                // Signal to reset energy - will be handled by main loop
            }
            if (doc.containsKey("calibrate")) {
                // Signal to calibrate - will be handled by main loop
            }
            if (doc.containsKey("tariff")) {
                // Signal to update tariff - will be handled by main loop
            }
        }
    }
}

void MQTTHandler::publishPower(float power) {
    publish(topicPower, power);
}

void MQTTHandler::publishCurrent(float current) {
    publish(topicCurrent, current);
}

void MQTTHandler::publishVoltage(float voltage) {
    publish(topicVoltage, voltage);
}

void MQTTHandler::publishEnergy(float energy) {
    publish(topicEnergy, energy);
}

void MQTTHandler::publishCost(float cost) {
    publish(topicCost, cost);
}

void MQTTHandler::publishAlert(const char* alert) {
    publish(topicAlert, alert);
}

void MQTTHandler::publishStatus(bool online, float power, float energy, float cost) {
    StaticJsonDocument<256> doc;
    doc["online"] = online;
    doc["power"] = power;
    doc["energy"] = energy;
    doc["cost"] = cost;
    doc["timestamp"] = millis();
    
    String payload;
    serializeJson(doc, payload);
    publish(topicStatus, payload.c_str());
}

void MQTTHandler::publishAll(float power, float current, float voltage, float energy, float cost) {
    // Create unified payload
    StaticJsonDocument<512> doc;
    doc["power"] = power;
    doc["current"] = current;
    doc["voltage"] = voltage;
    doc["energy"] = energy;
    doc["cost"] = cost;
    doc["power_factor"] = power / (current * voltage);
    doc["timestamp"] = millis();
    
    String payload;
    serializeJson(doc, payload);
    
    // Publish to unified topic
    char topic[128];
    snprintf(topic, sizeof(topic), "%s/all", topicBase);
    publish(topic, payload.c_str());
    
    // Also publish individual values
    publishPower(power);
    publishCurrent(current);
    publishVoltage(voltage);
    publishEnergy(energy);
    publishCost(cost);
}

void MQTTHandler::publishHomeAssistantDiscovery() {
    // Power sensor discovery
    StaticJsonDocument<512> powerDoc;
    powerDoc["name"] = "Energy Meter Power";
    powerDoc["state_topic"] = topicPower;
    powerDoc["unit_of_measurement"] = "W";
    powerDoc["device_class"] = "power";
    powerDoc["unique_id"] = "energy_meter_power";
    
    String powerPayload;
    serializeJson(powerDoc, powerPayload);
    publish("homeassistant/sensor/energy_meter_power/config", powerPayload.c_str());
    
    // Current sensor discovery
    StaticJsonDocument<512> currentDoc;
    currentDoc["name"] = "Energy Meter Current";
    currentDoc["state_topic"] = topicCurrent;
    currentDoc["unit_of_measurement"] = "A";
    currentDoc["device_class"] = "current";
    currentDoc["unique_id"] = "energy_meter_current";
    
    String currentPayload;
    serializeJson(currentDoc, currentPayload);
    publish("homeassistant/sensor/energy_meter_current/config", currentPayload.c_str());
    
    // Voltage sensor discovery
    StaticJsonDocument<512> voltageDoc;
    voltageDoc["name"] = "Energy Meter Voltage";
    voltageDoc["state_topic"] = topicVoltage;
    voltageDoc["unit_of_measurement"] = "V";
    voltageDoc["device_class"] = "voltage";
    voltageDoc["unique_id"] = "energy_meter_voltage";
    
    String voltagePayload;
    serializeJson(voltageDoc, voltagePayload);
    publish("homeassistant/sensor/energy_meter_voltage/config", voltagePayload.c_str());
    
    // Energy sensor discovery
    StaticJsonDocument<512> energyDoc;
    energyDoc["name"] = "Energy Meter Energy";
    energyDoc["state_topic"] = topicEnergy;
    energyDoc["unit_of_measurement"] = "kWh";
    energyDoc["device_class"] = "energy";
    energyDoc["unique_id"] = "energy_meter_energy";
    
    String energyPayload;
    serializeJson(energyDoc, energyPayload);
    publish("homeassistant/sensor/energy_meter_energy/config", energyPayload.c_str());
    
#if DEBUG_ENABLED
    Serial.println(F("Published Home Assistant discovery messages"));
#endif
}

bool MQTTHandler::isConnected() {
    return connected && mqttClient && mqttClient->connected();
}

#endif // MQTT_ENABLED

