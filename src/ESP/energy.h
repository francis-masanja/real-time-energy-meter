#ifndef ENERGY_H
#define ENERGY_H

#include <Arduino.h>
#include <EmonLib.h>
#include <vector>

// Structure to hold real-time readings
struct EnergyReading {
    uint32_t timestamp;
    float current;           // Amperes (A)
    float voltage;           // Volts (V)
    float power;             // Watts (W)
    float apparentPower;     // Volt-Amperes (VA)
    float reactivePower;     // Volt-Amperes Reactive (VAR)
    float powerFactor;       // Unitless (0-1)
    float frequency;         // Hertz (Hz)
    float energy;            // Kilowatt-hours (kWh)
    float dailyEnergy;       // Daily kWh
    float monthlyEnergy;     // Monthly kWh
    float dailyCost;         // Daily cost in $
    float monthlyCost;       // Monthly cost in $
    
    EnergyReading() : 
        timestamp(0), current(0), voltage(0), power(0),
        apparentPower(0), reactivePower(0), powerFactor(0),
        frequency(60), energy(0), dailyEnergy(0), monthlyEnergy(0),
        dailyCost(0), monthlyCost(0) {}
};

// Structure for historical data
struct EnergyDataPoint {
    uint32_t timestamp;
    float power;
    float energy;
    float cost;
    
    EnergyDataPoint() : timestamp(0), power(0), energy(0), cost(0) {}
    EnergyDataPoint(uint32_t ts, float p, float e, float c) : 
        timestamp(ts), power(p), energy(e), cost(c) {}
};

// Structure for statistics
struct EnergyStats {
    float minPower;
    float maxPower;
    float avgPower;
    float totalEnergy;
    float totalCost;
    float peakPower;
    float avgPowerFactor;
    uint32_t peakTime;
    uint32_t operationTime;
    
    EnergyStats() :
        minPower(0), maxPower(0), avgPower(0), totalEnergy(0),
        totalCost(0), peakPower(0), avgPowerFactor(0),
        peakTime(0), operationTime(0) {}
};

// Class for energy monitoring
class EnergyMonitor {
private:
    // EmonLib instance
    EnergyMonitorClass emon;
    
    // Pin configurations
    int currentPin;
    int voltagePin;
    
    // Calibration values
    float currentCalibration;
    float voltageCalibration;
    float burdenResistor;
    
    // Reading values
    float currentRMS;
    float voltageRMS;
    float apparentPower;
    float realPower;
    float powerFactor;
    float frequency;
    
    // Energy accumulation
    float totalEnergy;        // kWh
    float dailyEnergy;        // kWh
    float monthlyEnergy;      // kWh
    float dailyCost;          // $
    float monthlyCost;        // $
    
    // Timing
    uint32_t lastReadingTime;
    uint32_t dailyResetTime;
    uint32_t monthlyResetTime;
    uint32_t operationStartTime;
    
    // Historical data
    std::vector<EnergyDataPoint> historyBuffer;
    size_t maxHistorySize;
    
    // Statistics
    float minPower;
    float maxPower;
    float peakPower;
    uint32_t peakPowerTime;
    float sumPower;
    uint32_t readingCount;
    
    // Filtering
    bool filterEnabled;
    float filterAlpha;
    float filteredCurrent;
    float filteredVoltage;
    float filteredPower;
    
    // Tariff settings
    float tariffPerKWh;
    
    // Thresholds
    float maxPowerThreshold;
    float maxCurrentThreshold;
    float minVoltageThreshold;
    float maxVoltageThreshold;
    float powerFactorThreshold;
    
    // Alert state
    bool alertTriggered;
    uint32_t lastAlertTime;
    
    // Private methods
    void calculatePowerFactor();
    void estimateFrequency();
    void updateStatistics();
    void checkThresholds();
    void manageHistoryBuffer();
    
public:
    // Constructor
    EnergyMonitor(int currentPinNum = 34, int voltagePinNum = 35);
    
    // Destructor
    ~EnergyMonitor();
    
    // Initialization
    void begin();
    void begin(float currentCal, float voltageCal, float burden = 62.0f);
    
    // Calibration
    void setCurrentCalibration(float cal);
    void setVoltageCalibration(float cal);
    void setBurdenResistor(float ohm);
    void autoCalibrate(int samples = 100);
    
    // Reading methods
    void takeReading();
    EnergyReading getReading();
    
    // Filter control
    void enableFiltering(bool enable);
    void setFilterAlpha(float alpha);
    
    // Energy calculation
    void calculateEnergy();
    void resetDailyEnergy();
    void resetMonthlyEnergy();
    void resetTotalEnergy();
    void resetAllEnergy();
    
    // Tariff settings
    void setTariff(float dollarsPerKWh);
    float getCurrentTariff();
    
    // Threshold settings
    void setMaxPowerThreshold(float watts);
    void setMaxCurrentThreshold(float amps);
    void setVoltageThresholds(float minV, float maxV);
    void setPowerFactorThreshold(float pf);
    
    // Statistics
    EnergyStats getStatistics();
    void resetStatistics();
    
    // Historical data
    std::vector<EnergyDataPoint> getHistory(size_t points = 0);
    size_t getHistorySize();
    void clearHistory();
    
    // Alert methods
    bool isAlertActive();
    void resetAlert();
    uint32_t getLastAlertTime();
    
    // Utility methods
    float getCurrentRMS();
    float getVoltageRMS();
    float getRealPower();
    float getApparentPower();
    float getPowerFactor();
    float getFrequency();
    float getTotalEnergy();
    float getDailyEnergy();
    float getMonthlyEnergy();
    float getDailyCost();
    float getMonthlyCost();
    
    // Power quality analysis
    bool isPowerQualityGood();
    float getTotalHarmonicDistortion();
    
    // Debug methods
    void printReadings();
    void printStatistics();
    
    // EEPROM storage
    void saveToEEPROM(uint16_t address);
    bool loadFromEEPROM(uint16_t address);
};

// Class for AI-based predictions
class EnergyPredictor {
private:
    std::vector<EnergyDataPoint> historicalData;
    float learningRate;
    int windowSize;
    
    // Linear regression coefficients
    float slope;
    float intercept;
    float rSquared;
    
    // Seasonal factors
    float seasonalFactors[12];
    float dayOfWeekFactors[7];
    
    // Prediction confidence
    float confidenceInterval;
    
public:
    EnergyPredictor();
    
    // Data management
    void addDataPoint(EnergyDataPoint point);
    void addDataPoint(uint32_t timestamp, float power, float energy, float cost);
    void clearData();
    
    // Model training
    void trainModel();
    void trainWithSeasonality();
    void updateModel();
    
    // Predictions
    float predictDailyUsage();
    float predictWeeklyUsage();
    float predictMonthlyUsage();
    float predictMonthlyCost();
    float predictPeakPower();
    
    // Confidence intervals
    float getPredictionLowerBound();
    float getPredictionUpperBound();
    float getPredictionConfidence();
    
    // Trend analysis
    float getUsageTrend();  // Returns trend: -1 (decreasing), 0 (stable), 1 (increasing)
    float getDailyAverage();
    float getWeeklyAverage();
    
    // Anomaly detection
    bool isAnomaly(float currentPower);
    float getAnomalyScore(float currentPower);
    
    // Optimization suggestions
    String getOptimizationTips();
    String getPeakHourRecommendation();
    
    // Model persistence
    void saveModel();
    void loadModel();
};

#endif // ENERGY_H

