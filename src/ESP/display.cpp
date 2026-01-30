#include "display.h"
#include "config.h"

DisplayHandler::DisplayHandler(uint8_t sda, uint8_t scl)
    : display(nullptr)
    , initialized(false)
    , lastUpdateTime(0)
    , updateInterval(DISPLAY_UPDATE_INTERVAL)
    , currentPower(0)
    , currentCurrent(0)
    , currentVoltage(0)
    , currentEnergy(0)
    , currentCost(0)
    , powerFactor(1.0)
    , alertActive(false)
    , currentMode(MODE_POWER)
    , modeButtonPin(0)
    , modeButtonPressed(false) {}

DisplayHandler::~DisplayHandler() {
    end();
}

bool DisplayHandler::begin() {
    // Initialize I2C
    Wire.begin(PIN_DISPLAY_SDA, PIN_DISPLAY_SCL);
    
    // Create display instance
    display = new Adafruit_SSD1306(DISPLAY_WIDTH, DISPLAY_HEIGHT, &Wire, -1);
    
    // Initialize display
    if (!display->begin(SSD1306_SWITCHCAPVCC, DISPLAY_ADDRESS)) {
#if DEBUG_ENABLED
        Serial.println(F("Display initialization failed"));
#endif
        return false;
    }
    
    // Show boot screen
    showBootScreen();
    
    initialized = true;
    lastUpdateTime = millis();
    
#if DEBUG_ENABLED
    Serial.println(F("Display initialized successfully"));
#endif
    
    return true;
}

void DisplayHandler::end() {
    if (display) {
        display->display();
        delay(100);
        delete display;
        display = nullptr;
    }
    initialized = false;
}

void DisplayHandler::update() {
    if (!initialized || !display) return;
    
    // Check if it's time to update
    uint32_t now = millis();
    if (now - lastUpdateTime < updateInterval) {
        return;
    }
    lastUpdateTime = now;
    
    // Check for mode button
    if (modeButtonPin > 0) {
        if (digitalRead(modeButtonPin) == LOW && !modeButtonPressed) {
            modeButtonPressed = true;
            nextMode();
            delay(200); // Debounce
        } else if (digitalRead(modeButtonPin) == HIGH) {
            modeButtonPressed = false;
        }
    }
    
    // Display alert if active
    if (alertActive) {
        if (now % 1000 < 500) {
            display->invertDisplay(true);
        } else {
            display->invertDisplay(false);
        }
    }
    
    // Update based on current mode
    switch (currentMode) {
        case MODE_POWER:
            updatePowerDisplay();
            break;
        case MODE_ENERGY:
            updateEnergyDisplay();
            break;
        case MODE_STATS:
            updateStatsDisplay();
            break;
        case MODE_COST:
            updateCostDisplay();
            break;
        default:
            updatePowerDisplay();
            break;
    }
    
    // Update actual display
    display->display();
}

void DisplayHandler::updatePowerDisplay() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(1);
    
    // Title
    display->setCursor(0, 0);
    display->print(F("POWER"));
    
    // Power value (large)
    display->setTextSize(3);
    display->setCursor(0, 16);
    display->print(currentPower, 0);
    display->setTextSize(1);
    display->print(F(" W"));
    
    // Current and voltage
    display->setTextSize(1);
    display->setCursor(0, 48);
    display->print(F("I: "));
    display->print(currentCurrent, 2);
    display->print(F("A  "));
    display->print(F("U: "));
    display->print(currentVoltage, 1);
    display->print(F("V"));
    
    // Power factor
    display->setCursor(90, 0);
    display->print(F("PF: "));
    display->print(powerFactor, 2);
    
    // Mini meter
    drawMeter(0, 56, 128, currentPower, 5000.0, WHITE);
}

void DisplayHandler::updateEnergyDisplay() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(1);
    
    // Title
    display->setCursor(0, 0);
    display->print(F("ENERGY"));
    
    // Energy value (large)
    display->setTextSize(3);
    display->setCursor(0, 16);
    display->print(currentEnergy, 2);
    display->setTextSize(1);
    display->print(F(" kWh"));
    
    // Daily usage bar
    display->setTextSize(1);
    display->setCursor(0, 48);
    display->print(F("Today: "));
    display->print(currentEnergy, 2);
    display->print(F(" kWh"));
    
    // Mini progress bar for daily budget (assuming $5 budget = 33.33 kWh at $0.15/kWh)
    float dailyBudget = 5.0 / 0.15; // kWh for $5 at $0.15/kWh
    float percent = min(100.0f, (currentEnergy / dailyBudget) * 100);
    
    display->drawRect(0, 58, 128, 6, WHITE);
    display->fillRect(1, 59, min((int)(percent * 1.28), 126), 4, WHITE);
}

void DisplayHandler::updateStatsDisplay() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(1);
    
    // Title
    display->setCursor(0, 0);
    display->print(F("STATS"));
    
    // Average power
    display->setCursor(0, 16);
    display->print(F("Avg: "));
    display->print(F("--")); // Would need to store this
    display->println(F(" W"));
    
    // Peak power
    display->print(F("Peak: "));
    display->print(F("--")); // Would need to store this
    display->println(F(" W"));
    
    // Power factor
    display->print(F("PF: "));
    display->print(powerFactor, 2);
    
    // Mode indicator
    display->setCursor(90, 0);
    display->print(F("PF: "));
    display->print(powerFactor, 2);
}

void DisplayHandler::updateCostDisplay() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(1);
    
    // Title
    display->setCursor(0, 0);
    display->print(F("COST"));
    
    // Cost value (large)
    display->setTextSize(3);
    display->setCursor(0, 16);
    display->print(F("$"));
    display->print(currentCost, 2);
    
    // Today's cost
    display->setTextSize(1);
    display->setCursor(0, 48);
    display->print(F("Today: $"));
    display->print(currentCost, 2);
    
    // Monthly projection
    display->print(F("  Mo: $"));
    display->print(currentCost * 30, 2); // Simple projection
}

void DisplayHandler::drawMeter(int x, int y, int width, float value, float maxValue, uint16_t color) {
    // Background
    display->drawRect(x, y, width, 8, color);
    
    // Fill based on value
    float percent = min(1.0f, value / maxValue);
    int fillWidth = (int)(width * percent);
    
    // Color gradient based on load
    uint16_t fillColor;
    if (percent < 0.5) {
        fillColor = WHITE;
    } else if (percent < 0.75) {
        fillColor = WHITE;
    } else {
        fillColor = WHITE;
    }
    
    display->fillRect(x + 1, y + 1, fillWidth - 2, 6, fillColor);
}

void DisplayHandler::drawGauge(int cx, int cy, int radius, float value, float minVal, float maxVal, uint16_t color) {
    float startAngle = 135.0;  // Bottom left
    float endAngle = 405.0;    // Bottom right (270 degree sweep)
    
    float percent = (value - minVal) / (maxVal - minVal);
    percent = constrain(percent, 0, 1);
    
    float angle = startAngle + (endAngle - startAngle) * percent;
    float angleRad = angle * PI / 180.0;
    
    // Draw gauge arc
    for (float a = startAngle; a <= endAngle; a += 5) {
        float rad = a * PI / 180.0;
        int x1 = cx + (radius - 2) * cos(rad);
        int y1 = cy + (radius - 2) * sin(rad);
        int x2 = cx + radius * cos(rad);
        int y2 = cy + radius * sin(rad);
        display->drawLine(x1, y1, x2, y2, color);
    }
    
    // Draw needle
    int needleLen = radius - 5;
    int nx = cx + needleLen * cos(angleRad);
    int ny = cy + needleLen * sin(angleRad);
    display->drawLine(cx, cy, nx, ny, color);
    
    // Center dot
    display->fillCircle(cx, cy, 3, color);
}

void DisplayHandler::drawText(int x, int y, const char* text, uint16_t color, uint8_t size) {
    display->setTextSize(size);
    display->setTextColor(color);
    display->setCursor(x, y);
    display->print(text);
}

void DisplayHandler::drawValue(int x, int y, float value, const char* unit, uint16_t color) {
    display->setTextSize(2);
    display->setTextColor(color);
    display->setCursor(x, y);
    display->print(value, 1);
    display->setTextSize(1);
    display->print(unit);
}

void DisplayHandler::drawDivider(int y) {
    display->drawLine(0, y, DISPLAY_WIDTH, y, WHITE);
}

void DisplayHandler::setPower(float power) {
    currentPower = power;
}

void DisplayHandler::setCurrent(float current) {
    currentCurrent = current;
}

void DisplayHandler::setVoltage(float voltage) {
    currentVoltage = voltage;
}

void DisplayHandler::setEnergy(float energy) {
    currentEnergy = energy;
}

void DisplayHandler::setCost(float cost) {
    currentCost = cost;
}

void DisplayHandler::setPowerFactor(float pf) {
    powerFactor = pf;
}

void DisplayHandler::setAlert(bool alert) {
    alertActive = alert;
    if (alert) {
        display->invertDisplay(true);
    } else {
        display->invertDisplay(false);
    }
}

void DisplayHandler::nextMode() {
    currentMode = (DisplayMode)((currentMode + 1) % MODE_COUNT);
}

void DisplayHandler::previousMode() {
    currentMode = (DisplayMode)((currentMode + MODE_COUNT - 1) % MODE_COUNT);
}

void DisplayHandler::setMode(DisplayMode mode) {
    currentMode = mode;
}

void DisplayHandler::showBootScreen() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(2);
    
    // Title
    display->setCursor(20, 20);
    display->print(F("Energy"));
    display->setCursor(35, 40);
    display->print(F("Meter"));
    
    // Version
    display->setTextSize(1);
    display->setCursor(40, 56);
    display->print(F("v"));
    display->print(VERSION_STRING);
    
    display->display();
    delay(2000);
}

void DisplayHandler::showCalibrationScreen() {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(1);
    
    display->setCursor(0, 0);
    display->print(F("Calibrating..."));
    display->setCursor(0, 16);
    display->print(F("Please wait"));
    
    display->display();
}

void DisplayHandler::showAlertScreen(const char* message) {
    display->clearDisplay();
    display->setTextColor(WHITE);
    display->setTextSize(2);
    
    display->setCursor(10, 20);
    display->print(F("ALERT!"));
    
    display->setTextSize(1);
    display->setCursor(0, 45);
    display->print(message);
    
    display->display();
}

bool DisplayHandler::isInitialized() {
    return initialized;
}

void DisplayHandler::dimDisplay(bool dim) {
    if (!display) return;
    
    if (dim) {
        display->dim(true);
    } else {
        display->dim(false);
    }
}

void DisplayHandler::turnOff() {
    if (!display) return;
    display->display();
    display->ssd1306_command(SSD1306_DISPLAYOFF);
}

void DisplayHandler::turnOn() {
    if (!display) return;
    display->ssd1306_command(SSD1306_DISPLAYON);
}

