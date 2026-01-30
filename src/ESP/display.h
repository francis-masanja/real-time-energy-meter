#ifndef DISPLAY_H
#define DISPLAY_H

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include "config.h"

class DisplayHandler {
private:
    Adafruit_SSD1306* display;
    
    // Display state
    bool initialized;
    uint32_t lastUpdateTime;
    uint32_t updateInterval;
    
    // Current values for display
    float currentPower;
    float currentCurrent;
    float currentVoltage;
    float currentEnergy;
    float currentCost;
    float powerFactor;
    bool alertActive;
    
    // Display modes
    enum DisplayMode {
        MODE_POWER,
        MODE_ENERGY,
        MODE_STATS,
        MODE_COST,
        MODE_COUNT
    };
    
    DisplayMode currentMode;
    uint8_t modeButtonPin;
    bool modeButtonPressed;
    
    // Private methods
    void updatePowerDisplay();
    void updateEnergyDisplay();
    void updateStatsDisplay();
    void updateCostDisplay();
    void drawMeter(int x, int y, int width, float value, float maxValue, uint16_t color);
    void drawGauge(int cx, int cy, int radius, float value, float minVal, float maxVal, uint16_t color);
    void drawText(int x, int y, const char* text, uint16_t color, uint8_t size = 1);
    void drawValue(int x, int y, float value, const char* unit, uint16_t color);
    void drawDivider(int y);
    
public:
    DisplayHandler(uint8_t sda = PIN_DISPLAY_SDA, uint8_t scl = PIN_DISPLAY_SCL);
    ~DisplayHandler();
    
    bool begin();
    void end();
    void update();
    void setUpdateInterval(uint32_t interval);
    
    // Value updates
    void setPower(float power);
    void setCurrent(float current);
    void setVoltage(float voltage);
    void setEnergy(float energy);
    void setCost(float cost);
    void setPowerFactor(float pf);
    void setAlert(bool alert);
    
    // Display control
    void nextMode();
    void previousMode();
    void setMode(DisplayMode mode);
    
    // Animation
    void animateTransition();
    void showBootScreen();
    void showCalibrationScreen();
    void showAlertScreen(const char* message);
    
    // Status
    bool isInitialized();
    
    // Power saving
    void dimDisplay(bool dim);
    void turnOff();
    void turnOn();
};

#endif // DISPLAY_H

