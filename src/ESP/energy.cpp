#include "energy.h"
#include "config.h"
#include <EEPROM.h>
#include <algorithm>

// ============================================
// EnergyMonitor Implementation
// ============================================

EnergyMonitor::EnergyMonitor(int currentPinNum, int voltagePinNum) 
    : currentPin(currentPinNum)
    , voltagePin(voltagePinNum)
    , currentCalibration(CURRENT_CALIBRATION)
    , voltageCalibration(VOLTAGE_CALIBRATION)
    , burdenResistor(BURDEN_RESISTOR)
    , currentRMS(0)
    , voltageRMS(0)
    , apparentPower(0)
    , realPower(0)
    , powerFactor(0)
    , frequency(FREQUENCY)
    , totalEnergy(0)
    , dailyEnergy(0)
    , monthlyEnergy(0)
    , dailyCost(0)
    , monthlyCost(0)
    , lastReadingTime(0)
    , dailyResetTime(0)
    , monthlyResetTime(0)
    , operationStartTime(0)
    , maxHistorySize(DATA_LOG_SIZE)
    , minPower(0)
    , maxPower(0)
    , peakPower(0)
    , peakPowerTime(0)
    , sumPower(0)
    , readingCount(0)
    , filterEnabled(FILTER_ENABLED)
    , filterAlpha(FILTER_ALPHA)
    , filteredCurrent(0)
    , filteredVoltage(0)
    , filteredPower(0)
    , tariffPerKWh(TARIFF_PER_KWH)
    , maxPowerThreshold(MAX_POWER_THRESHOLD)
    , maxCurrentThreshold(MAX_CURRENT_THRESHOLD)
    , minVoltageThreshold(MIN_VOLTAGE_THRESHOLD)
    , maxVoltageThreshold(MAX_VOLTAGE_THRESHOLD)
    , powerFactorThreshold(POWER_FACTOR_THRESHOLD)
    , alertTriggered(false)
    , lastAlertTime(0) {}

EnergyMonitor::~EnergyMonitor() {
    historyBuffer.clear();
}

void EnergyMonitor::begin() {
    begin(currentCalibration, voltageCalibration, burdenResistor);
}

void EnergyMonitor::begin(float currentCal, float voltageCal, float burden) {
    currentCalibration = currentCal;
    voltageCalibration = voltageCal;
    burdenResistor = burden;
    
    // Initialize EmonLib
    emon.current(currentPin, currentCalibration);
    emon.voltage(voltagePin, voltageCalibration, 1.7); // 1.7 is phase shift for ZMPT101B
    
    // Initialize timing
    lastReadingTime = millis();
    operationStartTime = millis();
    dailyResetTime = getMidnightTimestamp();
    monthlyResetTime = getFirstOfMonthTimestamp();
    
    // Initialize statistics
    minPower = 999999.0f;
    maxPower = 0;
    peakPower = 0;
    peakPowerTime = 0;
    sumPower = 0;
    readingCount = 0;
    
    // Reserve history buffer
    historyBuffer.reserve(maxHistorySize);
    
    // Initialize filtered values
    filteredCurrent = 0;
    filteredVoltage = 0;
    filteredPower = 0;
    
#if DEBUG_ENABLED
    Serial.println(F("Energy Monitor initialized"));
    Serial.print(F("Current Pin: ")); Serial.println(currentPin);
    Serial.print(F("Voltage Pin: ")); Serial.println(voltagePin);
    Serial.print(F("Current Calibration: ")); Serial.println(currentCalibration);
    Serial.print(F("Voltage Calibration: ")); Serial.println(voltageCalibration);
#endif
}

void EnergyMonitor::setCurrentCalibration(float cal) {
    currentCalibration = cal;
    emon.current(currentPin, currentCalibration);
}

void EnergyMonitor::setVoltageCalibration(float cal) {
    voltageCalibration = cal;
    emon.voltage(voltagePin, voltageCalibration, 1.7);
}

void EnergyMonitor::setBurdenResistor(float ohm) {
    burdenResistor = ohm;
    // Recalculate calibration if needed
    // currentCalibration = (1000 * 100) / (50 * ohm);
}

void EnergyMonitor::autoCalibrate(int samples) {
#if DEBUG_ENABLED
    Serial.println(F("Starting auto-calibration..."));
    Serial.print(F("Taking ")); Serial.print(samples); Serial.println(F(" samples"));
#endif

    float sumCurrent = 0;
    float sumVoltage = 0;
    
    for (int i = 0; i < samples; i++) {
        sumCurrent += emon.calcIrms(NUMBER_OF_SAMPLES);
        sumVoltage += emon.calcVrms(NUMBER_OF_SAMPLES);
        delay(10);
    }
    
    float avgCurrent = sumCurrent / samples;
    float avgVoltage = sumVoltage / samples;
    
#if DEBUG_ENABLED
    Serial.print(F("Average Current: ")); Serial.print(avgCurrent, 4); Serial.println(F(" A"));
    Serial.print(F("Average Voltage: ")); Serial.print(avgVoltage, 2); Serial.println(F(" V"));
#endif

    // Adjust calibration if readings are off from expected values
    // This is a basic implementation - real calibration requires known loads
}

void EnergyMonitor::takeReading() {
    // Take multiple samples for accuracy
    float sampleCurrent = 0;
    float sampleVoltage = 0;
    
    for (int i = 0; i < 5; i++) {
        sampleCurrent += emon.calcIrms(NUMBER_OF_SAMPLES);
        sampleVoltage += emon.calcVrms(NUMBER_OF_SAMPLES);
    }
    
    currentRMS = sampleCurrent / 5.0f;
    voltageRMS = sampleVoltage / 5.0f;
    
    // Calculate power
    apparentPower = voltageRMS * currentRMS;
    realPower = apparentPower * powerFactor; // Will be updated by calculatePowerFactor()
    
    // Estimate frequency from voltage waveform timing
    estimateFrequency();
    
    // Apply filtering if enabled
    if (filterEnabled) {
        filteredCurrent = filterAlpha * currentRMS + (1 - filterAlpha) * filteredCurrent;
        filteredVoltage = filterAlpha * voltageRMS + (1 - filterAlpha) * filteredVoltage;
        filteredPower = filterAlpha * (voltageRMS * filteredCurrent) + (1 - filterAlpha) * filteredPower;
        
        currentRMS = filteredCurrent;
        voltageRMS = filteredVoltage;
        realPower = filteredPower;
    }
    
    // Calculate power factor
    calculatePowerFactor();
    
    // Recalculate real power with actual power factor
    realPower = voltageRMS * currentRMS * powerFactor;
    
    // Update energy accumulation
    calculateEnergy();
    
    // Update statistics
    updateStatistics();
    
    // Check thresholds
    checkThresholds();
    
    // Manage history buffer
    manageHistoryBuffer();
    
    lastReadingTime = millis();
}

EnergyReading EnergyMonitor::getReading() {
    EnergyReading reading;
    reading.timestamp = millis();
    reading.current = currentRMS;
    reading.voltage = voltageRMS;
    reading.power = realPower;
    reading.apparentPower = apparentPower;
    reading.reactivePower = apparentPower * sqrt(1 - powerFactor * powerFactor);
    reading.powerFactor = powerFactor;
    reading.frequency = frequency;
    reading.energy = totalEnergy;
    reading.dailyEnergy = dailyEnergy;
    reading.monthlyEnergy = monthlyEnergy;
    reading.dailyCost = dailyCost;
    reading.monthlyCost = monthlyCost;
    
    return reading;
}

void EnergyMonitor::calculatePowerFactor() {
    // Simple power factor calculation
    // In a real implementation, this would use phase angle measurement
    if (apparentPower > 0) {
        // Assume mostly resistive load with slight inductive/capacitive component
        powerFactor = min(1.0f, realPower / apparentPower);
        
        // Minimum power factor clamp
        powerFactor = max(0.5f, powerFactor);
    } else {
        powerFactor = 1.0f;
    }
}

void EnergyMonitor::estimateFrequency() {
    // Estimate frequency from zero-crossing intervals
    // This is a simplified estimation
    // Real implementation would measure actual waveform timing
    frequency = 60.0f; // Default for North America, adjustable
}

void EnergyMonitor::updateStatistics() {
    if (realPower < minPower) {
        minPower = realPower;
    }
    if (realPower > maxPower) {
        maxPower = realPower;
    }
    if (realPower > peakPower) {
        peakPower = realPower;
        peakPowerTime = millis();
    }
    
    sumPower += realPower;
    readingCount++;
}

void EnergyMonitor::checkThresholds() {
    uint32_t currentTime = millis();
    
    // Check cooldown period
    if (currentTime - lastAlertTime < ALERT_COOLDOWN) {
        return;
    }
    
    // Check power threshold
    if (realPower > maxPowerThreshold) {
        alertTriggered = true;
        lastAlertTime = currentTime;
#if DEBUG_ENABLED
        Serial.print(F("ALERT: Power exceeded threshold: "));
        Serial.print(realPower); Serial.print(F(" W > ")); Serial.println(maxPowerThreshold);
#endif
    }
    
    // Check current threshold
    if (currentRMS > maxCurrentThreshold) {
        alertTriggered = true;
        lastAlertTime = currentTime;
#if DEBUG_ENABLED
        Serial.print(F("ALERT: Current exceeded threshold: "));
        Serial.print(currentRMS); Serial.print(F(" A > ")); Serial.println(maxCurrentThreshold);
#endif
    }
    
    // Check voltage thresholds
    if (voltageRMS < minVoltageThreshold || voltageRMS > maxVoltageThreshold) {
        alertTriggered = true;
        lastAlertTime = currentTime;
#if DEBUG_ENABLED
        Serial.print(F("ALERT: Voltage out of range: "));
        Serial.print(voltageRMS); Serial.println(F(" V"));
#endif
    }
    
    // Check power factor
    if (powerFactor < powerFactorThreshold) {
        alertTriggered = true;
        lastAlertTime = currentTime;
#if DEBUG_ENABLED
        Serial.print(F("ALERT: Low power factor: "));
        Serial.println(powerFactor);
#endif
    }
}

void EnergyMonitor::manageHistoryBuffer() {
    // Add current reading to history
    EnergyDataPoint point(millis(), realPower, totalEnergy, dailyCost);
    historyBuffer.push_back(point);
    
    // Remove old entries if buffer is full
    if (historyBuffer.size() > maxHistorySize) {
        historyBuffer.erase(historyBuffer.begin());
    }
}

void EnergyMonitor::calculateEnergy() {
    uint32_t timeDelta = millis() - lastReadingTime;
    
    if (timeDelta > 0) {
        // Energy in Wh = Power (W) * Time (s) / 3600
        float energyIncrement = realPower * (timeDelta / 1000.0f) / 3600.0f;
        
        totalEnergy += energyIncrement;
        dailyEnergy += energyIncrement;
        monthlyEnergy += energyIncrement;
        
        // Calculate cost
        float costIncrement = energyIncrement * tariffPerKWh;
        dailyCost += costIncrement;
        monthlyCost += costIncrement;
    }
    
    // Check for daily reset
    uint32_t currentMidnight = getMidnightTimestamp();
    if (currentMidnight > dailyResetTime) {
        resetDailyEnergy();
        dailyResetTime = currentMidnight;
    }
    
    // Check for monthly reset
    uint32_t firstOfMonth = getFirstOfMonthTimestamp();
    if (firstOfMonth > monthlyResetTime) {
        resetMonthlyEnergy();
        monthlyResetTime = firstOfMonth;
    }
}

void EnergyMonitor::resetDailyEnergy() {
#if DEBUG_ENABLED
    Serial.println(F("Resetting daily energy counter"));
#endif
    dailyEnergy = 0;
    dailyCost = 0;
}

void EnergyMonitor::resetMonthlyEnergy() {
#if DEBUG_ENABLED
    Serial.println(F("Resetting monthly energy counter"));
#endif
    monthlyEnergy = 0;
    monthlyCost = 0;
}

void EnergyMonitor::resetTotalEnergy() {
#if DEBUG_ENABLED
    Serial.println(F("Resetting total energy counter"));
#endif
    totalEnergy = 0;
    dailyEnergy = 0;
    monthlyEnergy = 0;
    dailyCost = 0;
    monthlyCost = 0;
}

void EnergyMonitor::resetAllEnergy() {
    resetTotalEnergy();
    dailyResetTime = getMidnightTimestamp();
    monthlyResetTime = getFirstOfMonthTimestamp();
}

void EnergyMonitor::setTariff(float dollarsPerKWh) {
    tariffPerKWh = dollarsPerKWh;
}

float EnergyMonitor::getCurrentTariff() {
    return tariffPerKWh;
}

void EnergyMonitor::setMaxPowerThreshold(float watts) {
    maxPowerThreshold = watts;
}

void EnergyMonitor::setMaxCurrentThreshold(float amps) {
    maxCurrentThreshold = amps;
}

void EnergyMonitor::setVoltageThresholds(float minV, float maxV) {
    minVoltageThreshold = minV;
    maxVoltageThreshold = maxV;
}

void EnergyMonitor::setPowerFactorThreshold(float pf) {
    powerFactorThreshold = pf;
}

EnergyStats EnergyMonitor::getStatistics() {
    EnergyStats stats;
    
    stats.minPower = minPower;
    stats.maxPower = maxPower;
    stats.avgPower = (readingCount > 0) ? (sumPower / readingCount) : 0;
    stats.totalEnergy = totalEnergy;
    stats.totalCost = dailyCost;
    stats.peakPower = peakPower;
    stats.avgPowerFactor = powerFactor;
    stats.peakTime = peakPowerTime;
    stats.operationTime = millis() - operationStartTime;
    
    return stats;
}

void EnergyMonitor::resetStatistics() {
    minPower = 999999.0f;
    maxPower = 0;
    peakPower = 0;
    peakPowerTime = 0;
    sumPower = 0;
    readingCount = 0;
}

std::vector<EnergyDataPoint> EnergyMonitor::getHistory(size_t points) {
    if (points == 0 || points >= historyBuffer.size()) {
        return historyBuffer;
    }
    
    // Return last 'points' entries
    std::vector<EnergyDataPoint> result(points);
    auto it = historyBuffer.end() - points;
    std::copy(it, historyBuffer.end(), result.begin());
    return result;
}

size_t EnergyMonitor::getHistorySize() {
    return historyBuffer.size();
}

void EnergyMonitor::clearHistory() {
    historyBuffer.clear();
}

bool EnergyMonitor::isAlertActive() {
    return alertTriggered;
}

void EnergyMonitor::resetAlert() {
    alertTriggered = false;
}

uint32_t EnergyMonitor::getLastAlertTime() {
    return lastAlertTime;
}

float EnergyMonitor::getCurrentRMS() {
    return currentRMS;
}

float EnergyMonitor::getVoltageRMS() {
    return voltageRMS;
}

float EnergyMonitor::getRealPower() {
    return realPower;
}

float EnergyMonitor::getApparentPower() {
    return apparentPower;
}

float EnergyMonitor::getPowerFactor() {
    return powerFactor;
}

float EnergyMonitor::getFrequency() {
    return frequency;
}

float EnergyMonitor::getTotalEnergy() {
    return totalEnergy;
}

float EnergyMonitor::getDailyEnergy() {
    return dailyEnergy;
}

float EnergyMonitor::getMonthlyEnergy() {
    return monthlyEnergy;
}

float EnergyMonitor::getDailyCost() {
    return dailyCost;
}

float EnergyMonitor::getMonthlyCost() {
    return monthlyCost;
}

bool EnergyMonitor::isPowerQualityGood() {
    return (voltageRMS >= minVoltageThreshold && 
            voltageRMS <= maxVoltageThreshold &&
            powerFactor >= powerFactorThreshold);
}

float EnergyMonitor::getTotalHarmonicDistortion() {
    // Simplified THD calculation
    // Real implementation would use FFT
    return 5.0f; // Assume 5% THD for now
}

void EnergyMonitor::printReadings() {
    Serial.println(F("\n=== Energy Monitor Readings ==="));
    Serial.print(F("Current: ")); Serial.print(currentRMS, 2); Serial.println(F(" A"));
    Serial.print(F("Voltage: ")); Serial.print(voltageRMS, 1); Serial.println(F(" V"));
    Serial.print(F("Real Power: ")); Serial.print(realPower, 1); Serial.println(F(" W"));
    Serial.print(F("Apparent Power: ")); Serial.print(apparentPower, 1); Serial.println(F(" VA"));
    Serial.print(F("Power Factor: ")); Serial.println(powerFactor, 3);
    Serial.print(F("Frequency: ")); Serial.print(frequency, 1); Serial.println(F(" Hz"));
    Serial.print(F("Total Energy: ")); Serial.print(totalEnergy, 4); Serial.println(F(" kWh"));
    Serial.print(F("Daily Energy: ")); Serial.print(dailyEnergy, 4); Serial.println(F(" kWh"));
    Serial.print(F("Daily Cost: $")); Serial.println(dailyCost, 2);
    Serial.println(F("================================\n"));
}

void EnergyMonitor::printStatistics() {
    EnergyStats stats = getStatistics();
    
    Serial.println(F("\n=== Energy Statistics ==="));
    Serial.print(F("Min Power: ")); Serial.print(stats.minPower, 1); Serial.println(F(" W"));
    Serial.print(F("Max Power: ")); Serial.print(stats.maxPower, 1); Serial.println(F(" W"));
    Serial.print(F("Avg Power: ")); Serial.print(stats.avgPower, 1); Serial.println(F(" W"));
    Serial.print(F("Peak Power: ")); Serial.print(stats.peakPower, 1); Serial.println(F(" W"));
    Serial.print(F("Total Energy: ")); Serial.print(stats.totalEnergy, 4); Serial.println(F(" kWh"));
    Serial.print(F("Operation Time: ")); Serial.print(stats.operationTime / 3600000.0f, 1); Serial.println(F(" hours"));
    Serial.println(F("==========================\n"));
}

void EnergyMonitor::saveToEEPROM(uint16_t address) {
    EEPROM.begin(512);
    EEPROM.put(address, totalEnergy);
    EEPROM.put(address + sizeof(float), dailyEnergy);
    EEPROM.put(address + 2*sizeof(float), monthlyEnergy);
    EEPROM.put(address + 3*sizeof(float), dailyCost);
    EEPROM.put(address + 4*sizeof(float), monthlyCost);
    EEPROM.put(address + 5*sizeof(float), tariffPerKWh);
    EEPROM.put(address + 6*sizeof(float), maxPowerThreshold);
    EEPROM.put(address + 7*sizeof(float), maxCurrentThreshold);
    EEPROM.commit();
}

bool EnergyMonitor::loadFromEEPROM(uint16_t address) {
    EEPROM.begin(512);
    
    // Check if data is valid (not all 0xFF)
    float testValue;
    EEPROM.get(address, testValue);
    
    if (testValue == 0xFFFFFFFF) {
#if DEBUG_ENABLED
        Serial.println(F("No valid EEPROM data found"));
#endif
        return false;
    }
    
    EEPROM.get(address, totalEnergy);
    EEPROM.get(address + sizeof(float), dailyEnergy);
    EEPROM.get(address + 2*sizeof(float), monthlyEnergy);
    EEPROM.get(address + 3*sizeof(float), dailyCost);
    EEPROM.get(address + 4*sizeof(float), monthlyCost);
    EEPROM.get(address + 5*sizeof(float), tariffPerKWh);
    EEPROM.get(address + 6*sizeof(float), maxPowerThreshold);
    EEPROM.get(address + 7*sizeof(float), maxCurrentThreshold);
    
    return true;
}

// Helper function to get midnight timestamp
uint32_t getMidnightTimestamp() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return 0;
    }
    
    // Set to midnight
    timeinfo.tm_hour = 0;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    timeinfo.tm_mday += 1; // Next midnight
    
    time_t timestamp = mktime(&timeinfo);
    return (uint32_t)timestamp;
}

// Helper function to get first of month timestamp
uint32_t getFirstOfMonthTimestamp() {
    struct tm timeinfo;
    if (!getLocalTime(&timeinfo)) {
        return 0;
    }
    
    // Set to first of next month
    timeinfo.tm_mday = 1;
    timeinfo.tm_hour = 0;
    timeinfo.tm_min = 0;
    timeinfo.tm_sec = 0;
    timeinfo.tm_mon += 1; // Next month
    
    time_t timestamp = mktime(&timeinfo);
    return (uint32_t)timestamp;
}

// ============================================
// EnergyPredictor Implementation
// ============================================

EnergyPredictor::EnergyPredictor()
    : learningRate(0.01)
    , windowSize(24)
    , slope(0)
    , intercept(0)
    , rSquared(0)
    , confidenceInterval(0) {
    
    // Initialize seasonal factors (1.0 = average)
    for (int i = 0; i < 12; i++) {
        seasonalFactors[i] = 1.0f;
    }
    
    // Initialize day of week factors (1.0 = average)
    for (int i = 0; i < 7; i++) {
        dayOfWeekFactors[i] = 1.0f;
    }
}

void EnergyPredictor::addDataPoint(EnergyDataPoint point) {
    historicalData.push_back(point);
    
    // Keep only last 365 days of data
    const uint32_t oneYear = 365 * 24 * 60 * 60 * 1000UL;
    uint32_t now = millis();
    
    while (!historicalData.empty() && 
           (now - historicalData.front().timestamp) > oneYear) {
        historicalData.erase(historicalData.begin());
    }
}

void EnergyPredictor::addDataPoint(uint32_t timestamp, float power, float energy, float cost) {
    addDataPoint(EnergyDataPoint(timestamp, power, energy, cost));
}

void EnergyPredictor::clearData() {
    historicalData.clear();
}

void EnergyPredictor::trainModel() {
    if (historicalData.size() < 10) {
#if DEBUG_ENABLED
        Serial.println(F("Not enough data to train model"));
#endif
        return;
    }
    
    // Simple linear regression
    float sumX = 0, sumY = 0, sumXY = 0, sumX2 = 0;
    int n = historicalData.size();
    
    for (int i = 0; i < n; i++) {
        float x = historicalData[i].timestamp;
        float y = historicalData[i].energy;
        
        sumX += x;
        sumY += y;
        sumXY += x * y;
        sumX2 += x * x;
    }
    
    // Calculate slope and intercept
    slope = (n * sumXY - sumX * sumY) / (n * sumX2 - sumX * sumX);
    intercept = (sumY - slope * sumX) / n;
    
    // Calculate R-squared
    float sumY2 = 0;
    for (int i = 0; i < n; i++) {
        sumY2 += historicalData[i].energy * historicalData[i].energy;
    }
    
    float meanY = sumY / n;
    float ssTot = 0, ssRes = 0;
    
    for (int i = 0; i < n; i++) {
        float predicted = slope * historicalData[i].timestamp + intercept;
        ssTot += (historicalData[i].energy - meanY) * (historicalData[i].energy - meanY);
        ssRes += (historicalData[i].energy - predicted) * (historicalData[i].energy - predicted);
    }
    
    rSquared = (ssTot > 0) ? 1 - (ssRes / ssTot) : 0;
    
    // Calculate confidence interval
    float stdDev = sqrt(ssRes / (n - 2));
    confidenceInterval = 1.96 * stdDev; // 95% confidence
    
#if DEBUG_ENABLED
    Serial.print(F("Model trained - R²: ")); Serial.println(rSquared, 4);
    Serial.print(F("Slope: ")); Serial.println(slope, 8);
    Serial.print(F("Confidence interval: ")); Serial.println(confidenceInterval);
#endif
}

void EnergyPredictor::trainWithSeasonality() {
    // First train basic model
    trainModel();
    
    // Calculate seasonal factors
    if (historicalData.size() < 30) return;
    
    float monthlyTotals[12] = {0};
    int monthlyCounts[12] = {0};
    
    for (const auto& point : historicalData) {
        time_t t = point.timestamp / 1000;
        struct tm* tm = localtime(&t);
        int month = tm->tm_mon;
        
        monthlyTotals[month] += point.energy;
        monthlyCounts[month]++;
    }
    
    float totalAverage = 0;
    for (int i = 0; i < 12; i++) {
        if (monthlyCounts[i] > 0) {
            monthlyTotals[i] /= monthlyCounts[i];
            totalAverage += monthlyTotals[i];
        }
    }
    totalAverage /= 12;
    
    if (totalAverage > 0) {
        for (int i = 0; i < 12; i++) {
            seasonalFactors[i] = monthlyTotals[i] / totalAverage;
        }
    }
    
    // Calculate day of week factors
    float dailyTotals[7] = {0};
    int dailyCounts[7] = {0};
    
    for (const auto& point : historicalData) {
        time_t t = point.timestamp / 1000;
        struct tm* tm = localtime(&t);
        int day = tm->tm_wday;
        
        dailyTotals[day] += point.energy;
        dailyCounts[day]++;
    }
    
    float dailyAverage = 0;
    for (int i = 0; i < 7; i++) {
        if (dailyCounts[i] > 0) {
            dailyTotals[i] /= dailyCounts[i];
            dailyAverage += dailyTotals[i];
        }
    }
    dailyAverage /= 7;
    
    if (dailyAverage > 0) {
        for (int i = 0; i < 7; i++) {
            dayOfWeekFactors[i] = dailyTotals[i] / dailyAverage;
        }
    }
}

void EnergyPredictor::updateModel() {
    // Retrain with new data
    if (historicalData.size() >= 10) {
        trainWithSeasonality();
    }
}

float EnergyPredictor::predictDailyUsage() {
    if (historicalData.size() < 7) {
        return getDailyAverage();
    }
    
    // Get average of last 7 days
    return getDailyAverage();
}

float EnergyPredictor::predictWeeklyUsage() {
    return predictDailyUsage() * 7;
}

float EnergyPredictor::predictMonthlyUsage() {
    if (historicalData.size() < 30) {
        return getDailyAverage() * 30;
    }
    
    // Use linear trend prediction
    float predicted = intercept + slope * millis();
    
    // Apply seasonal adjustment
    time_t t = time(nullptr);
    struct tm* tm = localtime(&t);
    int currentMonth = tm->tm_mon;
    
    predicted *= seasonalFactors[currentMonth];
    
    return max(0.0f, predicted);
}

float EnergyPredictor::predictMonthlyCost() {
    return predictMonthlyUsage() * 0.15f; // Assuming $0.15/kWh
}

float EnergyPredictor::predictPeakPower() {
    if (historicalData.empty()) {
        return 0;
    }
    
    float maxPower = 0;
    for (const auto& point : historicalData) {
        if (point.power > maxPower) {
            maxPower = point.power;
        }
    }
    
    // Add 10% safety margin
    return maxPower * 1.1f;
}

float EnergyPredictor::getPredictionLowerBound() {
    return predictMonthlyUsage() - confidenceInterval;
}

float EnergyPredictor::getPredictionUpperBound() {
    return predictMonthlyUsage() + confidenceInterval;
}

float EnergyPredictor::getPredictionConfidence() {
    return rSquared * 100; // Convert to percentage
}

float EnergyPredictor::getUsageTrend() {
    if (historicalData.size() < 48) return 0; // Not enough data
    
    // Compare recent average to overall average
    int recentCount = min((int)historicalData.size(), 24);
    float recentSum = 0;
    float totalSum = 0;
    
    for (int i = 0; i < recentCount; i++) {
        recentSum += historicalData[historicalData.size() - 1 - i].energy;
    }
    
    for (const auto& point : historicalData) {
        totalSum += point.energy;
    }
    
    float recentAvg = recentSum / recentCount;
    float overallAvg = totalSum / historicalData.size();
    
    if (recentAvg > overallAvg * 1.1f) return 1.0f;  // Increasing
    if (recentAvg < overallAvg * 0.9f) return -1.0f; // Decreasing
    return 0;                                        // Stable
}

float EnergyPredictor::getDailyAverage() {
    if (historicalData.empty()) return 0;
    
    float sum = 0;
    for (const auto& point : historicalData) {
        sum += point.energy;
    }
    
    return sum / historicalData.size();
}

float EnergyPredictor::getWeeklyAverage() {
    return getDailyAverage() * 7;
}

bool EnergyPredictor::isAnomaly(float currentPower) {
    return getAnomalyScore(currentPower) > 0.8f;
}

float EnergyPredictor::getAnomalyScore(float currentPower) {
    if (historicalData.empty()) return 0;
    
    // Calculate average and standard deviation
    float sum = 0;
    for (const auto& point : historicalData) {
        sum += point.power;
    }
    float mean = sum / historicalData.size();
    
    float sumSqDiff = 0;
    for (const auto& point : historicalData) {
        float diff = point.power - mean;
        sumSqDiff += diff * diff;
    }
    float stdDev = sqrt(sumSqDiff / historicalData.size());
    
    if (stdDev < 0.001f) stdDev = 0.001f;
    
    // Calculate z-score
    float zScore = abs(currentPower - mean) / stdDev;
    
    // Convert to 0-1 score (clamped)
    return min(1.0f, zScore / 3.0f);
}

String EnergyPredictor::getOptimizationTips() {
    String tips = "";
    
    // Check for peak hour usage
    time_t t = time(nullptr);
    struct tm* tm = localtime(&t);
    int hour = tm->tm_hour;
    
    if (hour >= 17 && hour <= 21) {
        tips += "💡 Try to shift high-power activities to off-peak hours (before 5PM or after 9PM)\n";
    }
    
    // Check trend
    float trend = getUsageTrend();
    if (trend > 0.5f) {
        tips += "📈 Usage is trending upward. Consider reviewing recent changes in appliance usage.\n";
    } else if (trend < -0.5f) {
        tips += "📉 Great job! Your energy conservation efforts are paying off.\n";
    }
    
    // Check power factor
    tips += "🔌 Consider power factor correction if your power factor is consistently below 0.9.\n";
    
    // Phantom load suggestion
    tips += "🔋 Unplug devices when not in use to eliminate phantom loads.\n";
    
    // HVAC suggestion
    tips += "🌡️ Optimize HVAC settings - each degree can save 3-5% on heating/cooling costs.\n";
    
    return tips;
}

String EnergyPredictor::getPeakHourRecommendation() {
    time_t t = time(nullptr);
    struct tm* tm = localtime(&t);
    int hour = tm->tm_hour;
    int day = tm->tm_wday;
    
    // Check if currently in peak hours
    if (hour >= 17 && hour <= 21 && day >= 1 && day <= 5) {
        return "⚠️ Currently in peak demand hours (5PM-9PM, Mon-Fri). Rates may be higher.";
    }
    
    // Find best times
    int bestHour = 0;
    int worstHour = 0;
    float bestUsage = 999999;
    float worstUsage = 0;
    
    // This is simplified - real implementation would analyze historical data
    // to find actual peak/off-peak hours
    if (hour >= 0 && hour < 7) {
        return "✅ Current time is off-peak. Good time for high-energy activities.";
    }
    
    return "⏰ Best times for high-energy activities: 10PM - 7AM (off-peak hours)";
}

void EnergyPredictor::saveModel() {
    // Save model coefficients to EEPROM
    // Implementation would save slope, intercept, and factors
}

void EnergyPredictor::loadModel() {
    // Load model coefficients from EEPROM
    // Implementation would load saved values
}

