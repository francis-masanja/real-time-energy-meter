#ifndef MQTT_HANDLER_H
#define MQTT_HANDLER_H

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "config.h"

#if MQTT_ENABLED

// MQTT callback function type
typedef void (*MQTTCallback)(char* topic, byte* payload, unsigned int length);

// MQTT Client class
class MQTTHandler {
private:
    WiFiClient* wifiClient;
    PubSubClient* mqttClient;
    
    // Configuration
    const char* server;
    int port;
    const char* clientId;
    const char* username;
    const char* password;
    
    // Topics
    const char* topicBase;
    const char* topicPower;
    const char* topicCurrent;
    const char* topicVoltage;
    const char* topicEnergy;
    const char* topicCost;
    const char* topicAlert;
    const char* topicStatus;
    const char* topicCommand;
    
    // State
    bool connected;
    uint32_t lastConnectAttempt;
    uint32_t lastPublishTime;
    uint32_t publishInterval;
    
    // Callbacks
    MQTTCallback commandCallback;
    
    // Private methods
    void connect();
    void subscribeToTopics();
    bool publish(const char* topic, const char* payload);
    bool publish(const char* topic, float value);
    bool publish(const char* topic, int value);
    void handleMessage(char* topic, byte* payload, unsigned int length);
    
public:
    MQTTHandler();
    ~MQTTHandler();
    
    bool begin(const char* mqttServer, int mqttPort, const char* mqttClientId, 
               const char* mqttUser = nullptr, const char* mqttPass = nullptr);
    void end();
    void setBaseTopic(const char* topic);
    void setPublishInterval(uint32_t interval);
    void setCommandCallback(MQTTCallback callback);
    
    void update();
    bool isConnected();
    
    // Publish methods
    void publishPower(float power);
    void publishCurrent(float current);
    void publishVoltage(float voltage);
    void publishEnergy(float energy);
    void publishCost(float cost);
    void publishAlert(const char* alert);
    void publishStatus(bool online, float power, float energy, float cost);
    void publishAll(float power, float current, float voltage, float energy, float cost);
    
    // Discovery for Home Assistant
    void publishHomeAssistantDiscovery();
};

#else

// Stub implementation when MQTT is disabled
class MQTTHandler {
public:
    MQTTHandler() {}
    ~MQTTHandler() {}
    
    bool begin(const char* mqttServer, int mqttPort, const char* mqttClientId, 
               const char* mqttUser = nullptr, const char* mqttPass = nullptr) { return false; }
    void end() {}
    void setBaseTopic(const char* topic) {}
    void setPublishInterval(uint32_t interval) {}
    void setCommandCallback(void (*callback)(char*, byte*, unsigned int)) {}
    void update() {}
    bool isConnected() { return false; }
    void publishPower(float power) {}
    void publishCurrent(float current) {}
    void publishVoltage(float voltage) {}
    void publishEnergy(float energy) {}
    void publishCost(float cost) {}
    void publishAlert(const char* alert) {}
    void publishStatus(bool online, float power, float energy, float cost) {}
    void publishAll(float power, float current, float voltage, float energy, float cost) {}
    void publishHomeAssistantDiscovery() {}
};

#endif // MQTT_ENABLED

#endif // MQTT_HANDLER_H

