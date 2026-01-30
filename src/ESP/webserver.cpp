#include "webserver.h"
#include "config.h"
#include "secrets.h"

// ============================================
// WebServerHandler Implementation
// ============================================

WebServerHandler::WebServerHandler()
    : server(nullptr)
    , energyMonitor(nullptr)
    , energyPredictor(nullptr)
    , lastUpdateTime(0)
    , updateInterval(WEB_UPDATE_INTERVAL)
    , spiffsMounted(false)
    , serverRunning(false) {}

WebServerHandler::~WebServerHandler() {
    end();
}

bool WebServerHandler::begin(EnergyMonitor* monitor, EnergyPredictor* predictor) {
    energyMonitor = monitor;
    energyPredictor = predictor;
    
    // Initialize server
    server = new WebServer(WEB_SERVER_PORT);
    
    // Register routes
    server->on("/", HTTP_GET, [this]() { handleRoot(); });
    server->on("/api/v1/realtime", HTTP_GET, [this]() { handleApiRealtime(); });
    server->on("/api/v1/history", HTTP_GET, [this]() { handleApiHistory(); });
    server->on("/api/v1/stats", HTTP_GET, [this]() { handleApiStats(); });
    server->on("/api/v1/settings", HTTP_GET, [this]() { handleApiSettings(); });
    server->on("/api/v1/settings", HTTP_POST, [this]() { handleSettingsPost(); });
    server->on("/api/v1/calibrate", HTTP_POST, [this]() { handleApiCalibrate(); });
    server->on("/api/v1/predict", HTTP_GET, [this]() { handleApiPredict(); });
    server->on("/update", HTTP_POST, [this]() { handleUpdate(); }, [this]() { handleFileUpload(); });
    server->onNotFound([this]() { handleNotFound(); });
    
    // Start server
    server->begin();
    serverRunning = true;
    
#if DEBUG_ENABLED
    Serial.println(F("Web server started on port 80"));
#endif
    
    return true;
}

void WebServerHandler::end() {
    if (server) {
        server->stop();
        delete server;
        server = nullptr;
    }
    serverRunning = false;
}

void WebServerHandler::handleClient() {
    if (serverRunning && server) {
        server->handleClient();
    }
}

void WebServerHandler::setUpdateInterval(uint32_t interval) {
    updateInterval = interval;
}

bool WebServerHandler::isRunning() {
    return serverRunning;
}

void WebServerHandler::handleRoot() {
    generateDashboardHTML();
    server->send(200, "text/html", dashboardHTML);
}

void WebServerHandler::handleApiRealtime() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    EnergyReading reading = energyMonitor->getReading();
    
    StaticJsonDocument<API_BUFFER_SIZE> doc;
    doc["timestamp"] = reading.timestamp;
    doc["current"] = reading.current;
    doc["voltage"] = reading.voltage;
    doc["power"] = reading.power;
    doc["apparent_power"] = reading.apparentPower;
    doc["reactive_power"] = reading.reactivePower;
    doc["power_factor"] = reading.powerFactor;
    doc["frequency"] = reading.frequency;
    doc["energy_total"] = reading.energy;
    doc["energy_daily"] = reading.dailyEnergy;
    doc["energy_monthly"] = reading.monthlyEnergy;
    doc["cost_estimate"] = reading.dailyCost;
    doc["cost_monthly"] = reading.monthlyCost;
    doc["power_quality_good"] = energyMonitor->isPowerQualityGood();
    doc["is_alert"] = energyMonitor->isAlertActive();
    
    // Add alerts if active
    JsonArray alerts = doc.createNestedArray("alerts");
    if (reading.power > maxPowerThreshold) {
        alerts.add("Power consumption exceeded threshold: " + String(reading.power, 1) + "W");
    }
    if (reading.current > maxCurrentThreshold) {
        alerts.add("Current exceeded threshold: " + String(reading.current, 2) + "A");
    }
    if (reading.voltage < minVoltageThreshold || reading.voltage > maxVoltageThreshold) {
        alerts.add("Voltage out of range: " + String(reading.voltage, 1) + "V");
    }
    if (reading.powerFactor < powerFactorThreshold) {
        alerts.add("Low power factor: " + String(reading.powerFactor, 3));
    }
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleApiHistory() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    // Parse query parameters
    String period = server->arg("period") ? server->arg("period") : "24h";
    size_t points = server->arg("points") ? server->arg("points").toInt() : 100;
    
    std::vector<EnergyDataPoint> history = energyMonitor->getHistory(points);
    
    StaticJsonDocument<API_BUFFER_SIZE> doc;
    doc["period"] = period;
    doc["count"] = history.size();
    
    JsonArray historyArray = doc.createNestedArray("history");
    
    for (const auto& point : history) {
        JsonObject pointObj = historyArray.createNestedObject();
        pointObj["timestamp"] = point.timestamp;
        pointObj["power"] = point.power;
        pointObj["energy"] = point.energy;
        pointObj["cost"] = point.cost;
    }
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleApiStats() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    EnergyStats stats = energyMonitor->getStatistics();
    
    StaticJsonDocument<512> doc;
    doc["min_power"] = stats.minPower;
    doc["max_power"] = stats.maxPower;
    doc["avg_power"] = stats.avgPower;
    doc["total_energy"] = stats.totalEnergy;
    doc["total_cost"] = stats.totalCost;
    doc["peak_power"] = stats.peakPower;
    doc["peak_time"] = stats.peakTime;
    doc["operation_time"] = stats.operationTime;
    doc["avg_power_factor"] = stats.avgPowerFactor;
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleApiSettings() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    StaticJsonDocument<512> doc;
    doc["tariff"] = energyMonitor->getCurrentTariff();
    doc["max_power_threshold"] = MAX_POWER_THRESHOLD;
    doc["max_current_threshold"] = MAX_CURRENT_THRESHOLD;
    doc["daily_budget"] = DAILY_BUDGET;
    doc["monthly_budget"] = MONTHLY_BUDGET;
    doc["version"] = VERSION_STRING;
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleSettingsPost() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    // Parse JSON body
    String body = server->arg("plain");
    StaticJsonDocument<512> doc;
    DeserializationError error = deserializeJson(doc, body);
    
    if (error) {
        sendErrorResponse(400, "Invalid JSON: " + String(error.c_str()));
        return;
    }
    
    // Update settings
    if (doc.containsKey("tariff")) {
        energyMonitor->setTariff(doc["tariff"]);
    }
    if (doc.containsKey("max_power")) {
        energyMonitor->setMaxPowerThreshold(doc["max_power"]);
    }
    if (doc.containsKey("max_current")) {
        energyMonitor->setMaxCurrentThreshold(doc["max_current"]);
    }
    if (doc.containsKey("reset_energy")) {
        energyMonitor->resetAllEnergy();
    }
    
    StaticJsonDocument<256> response;
    response["success"] = true;
    response["message"] = "Settings updated successfully";
    
    sendJSONResponse(response);
}

void WebServerHandler::handleApiCalibrate() {
    if (!energyMonitor) {
        sendErrorResponse(500, "Energy monitor not initialized");
        return;
    }
    
    // Perform auto-calibration
    energyMonitor->autoCalibrate(100);
    
    StaticJsonDocument<256> doc;
    doc["success"] = true;
    doc["message"] = "Calibration complete";
    doc["current_cal"] = CURRENT_CALIBRATION;
    doc["voltage_cal"] = VOLTAGE_CALIBRATION;
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleApiPredict() {
    if (!energyPredictor) {
        // Return basic predictions without AI
        StaticJsonDocument<512> doc;
        doc["monthly_usage"] = energyMonitor->getMonthlyEnergy() * 30; // Simple projection
        doc["monthly_cost"] = energyMonitor->getMonthlyCost() * 30;
        doc["confidence"] = 50; // Low confidence without history
        doc["trend"] = 0;
        doc["message"] = "AI predictions require more historical data";
        
        sendJSONResponse(doc);
        return;
    }
    
    StaticJsonDocument<512> doc;
    doc["daily_usage"] = energyPredictor->predictDailyUsage();
    doc["weekly_usage"] = energyPredictor->predictWeeklyUsage();
    doc["monthly_usage"] = energyPredictor->predictMonthlyUsage();
    doc["monthly_cost"] = energyPredictor->predictMonthlyCost();
    doc["peak_power"] = energyPredictor->predictPeakPower();
    doc["confidence"] = energyPredictor->getPredictionConfidence();
    doc["trend"] = energyPredictor->getUsageTrend();
    doc["prediction_lower"] = energyPredictor->getPredictionLowerBound();
    doc["prediction_upper"] = energyPredictor->getPredictionUpperBound();
    
    sendJSONResponse(doc);
}

void WebServerHandler::handleUpdate() {
    server->send(200, "text/plain", (Update.hasError()) ? "FAIL" : "OK");
    ESP.restart();
}

void WebServerHandler::handleFileUpload() {
    HTTPUpload& upload = server->upload();
    
    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) {
            Serial.printf("Update Success: %u bytes\n", upload.totalSize);
        } else {
            Update.printError(Serial);
        }
    }
}

void WebServerHandler::handleNotFound() {
    server->send(404, "text/plain", "Not Found");
}

void WebServerHandler::generateDashboardHTML() {
    dashboardHTML = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Energy Monitor - Real-Time Dashboard</title>
    <script src="https://cdn.jsdelivr.net/npm/chart.js"></script>
    <style>)rawliteral;
    
    dashboardHTML += DASHBOARD_CSS;
    
    dashboardHTML += R"rawliteral(
    </style>
</head>
<body>
    <div class="container">
        <header>
            <h1>⚡ Real-Time Energy Meter</h1>
            <div class="status-indicator">
                <div class="status-dot"></div>
                <span id="statusText">Connecting...</span>
            </div>
        </header>
        
        <div id="alertPanel"></div>
        
        <div class="grid">
            <div class="card">
                <h2>💡 Power</h2>
                <div class="reading-large"><span id="powerReading">0</span> <span class="reading-unit">W</span></div>
                <div class="power-meter">
                    <div class="power-fill" id="powerFill" style="width: 0%"></div>
                    <div class="power-markers">
                        <span>0W</span>
                        <span>2.5kW</span>
                        <span>5kW</span>
                    </div>
                </div>
                <div class="reading-label">Real-time power consumption</div>
            </div>
            
            <div class="card">
                <h2>🔌 Current</h2>
                <div class="reading-large"><span id="currentReading">0.00</span> <span class="reading-unit">A</span></div>
                <div class="reading-label">Current draw</div>
            </div>
            
            <div class="card">
                <h2>⚡ Voltage</h2>
                <div class="reading-large"><span id="voltageReading">0.0</span> <span class="reading-unit">V</span></div>
                <div class="reading-label">Line voltage</div>
            </div>
            
            <div class="card">
                <h2>📊 Power Factor</h2>
                <div class="reading-large"><span id="pfReading">0.00</span></div>
                <div class="reading-label">Efficiency indicator</div>
            </div>
        </div>
        
        <div class="grid">
            <div class="card">
                <h2>🔋 Energy Today</h2>
                <div class="reading-large"><span id="energyReading">0.00</span> <span class="reading-unit">kWh</span></div>
                <div class="reading-label">Total consumption today</div>
            </div>
            
            <div class="card">
                <h2>💰 Cost Today</h2>
                <div class="reading-large"><span id="costReading">$0.00</span></div>
                <div class="reading-label">Estimated cost at $0.15/kWh</div>
            </div>
        </div>
        
        <div class="grid">
            <div class="card">
                <h2>📈 Power History</h2>
                <canvas id="powerChart"></canvas>
            </div>
            
            <div class="card">
                <h2>📊 Statistics</h2>
                <div class="stats-grid">
                    <div class="stat-item">
                        <div class="stat-value" id="minPower">0 W</div>
                        <div class="stat-label">Min Power</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-value" id="maxPower">0 W</div>
                        <div class="stat-label">Max Power</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-value" id="avgPower">0 W</div>
                        <div class="stat-label">Avg Power</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-value" id="peakPower">0 W</div>
                        <div class="stat-label">Peak Power</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-value" id="totalEnergy">0 kWh</div>
                        <div class="stat-label">Total Energy</div>
                    </div>
                    <div class="stat-item">
                        <div class="stat-value" id="operationTime">0h 0m</div>
                        <div class="stat-label">Operation Time</div>
                    </div>
                </div>
            </div>
        </div>
        
        <div class="grid">
            <div class="card prediction-card">
                <h2>🤖 AI Predictions</h2>
                <div style="margin: 15px 0;">
                    <div class="reading-label">Monthly Usage Forecast</div>
                    <div class="prediction-value"><span id="monthlyPred">0</span> kWh</div>
                </div>
                <div style="margin: 15px 0;">
                    <div class="reading-label">Estimated Monthly Cost</div>
                    <div class="prediction-value">$<span id="monthlyCostPred">0.00</span></div>
                </div>
                <div style="margin: 15px 0;">
                    <div class="reading-label">Trend: <span id="trend">No data</span></div>
                </div>
                <div class="confidence-bar">
                    <div class="confidence-fill" id="confidenceFill" style="width: 0%"></div>
                </div>
                <div class="reading-label" style="margin-top: 5px;">Confidence: <span id="confidence">0%</span></div>
            </div>
            
            <div class="card">
                <h2>⚙️ Settings</h2>
                <form id="settingsForm">
                    <div class="form-group">
                        <label>Electricity Tariff ($/kWh)</label>
                        <input type="number" id="tariff" value=")"rawliteral;
    
    dashboardHTML += String(TARIFF_PER_KWH, 2);
    
    dashboardHTML += R"rawliteral(" step="0.01">
                    </div>
                    <div class="form-group">
                        <label>Max Power Threshold (W)</label>
                        <input type="number" id="maxPower" value=")"rawliteral;
    
    dashboardHTML += String(MAX_POWER_THRESHOLD, 0);
    
    dashboardHTML += R"rawliteral(">
                    </div>
                    <div class="form-group">
                        <label>Max Current Threshold (A)</label>
                        <input type="number" id="maxCurrent" value=")"rawliteral;
    
    dashboardHTML += String(MAX_CURRENT_THRESHOLD, 0);
    
    dashboardHTML += R"rawliteral(">
                    </div>
                    <div class="form-group">
                        <label>Daily Budget ($)</label>
                        <input type="number" id="dailyBudget" value=")"rawliteral;
    
    dashboardHTML += String(DAILY_BUDGET, 2);
    
    dashboardHTML += R"rawliteral(" step="0.01">
                    </div>
                    <div class="form-group">
                        <label>Monthly Budget ($)</label>
                        <input type="number" id="monthlyBudget" value=")"rawliteral;
    
    dashboardHTML += String(MONTHLY_BUDGET, 2);
    
    dashboardHTML += R"rawliteral(" step="0.01">
                    </div>
                    <button type="button" class="btn" onclick="saveSettings()">Save Settings</button>
                    <button type="button" class="btn btn-danger" onclick="resetEnergy()" style="margin-left: 10px;">Reset Energy</button>
                    <button type="button" class="btn" onclick="calibrateSensors()" style="margin-left: 10px;">Calibrate</button>
                    <button type="button" class="btn" onclick="exportData()" style="margin-left: 10px;">Export</button>
                </form>
            </div>
        </div>
        
        <div class="footer">
            <p>Real-Time Energy Meter v)rawliteral;
    
    dashboardHTML += VERSION_STRING;
    
    dashboardHTML += R"rawliteral(" | ESP32 Energy Monitoring System</p>
            <p>Built with ❤️ for energy efficiency</p>
        </div>
    </div>
    
    <script>)rawliteral;
    
    dashboardHTML += DASHBOARD_JS;
    
    dashboardHTML += R"rawliteral(
    </script>
</body>
</html>
)rawliteral";
}

void WebServerHandler::sendJSONResponse(JsonDocument& doc) {
    String response;
    serializeJson(doc, response);
    server->send(200, "application/json", response);
}

void WebServerHandler::sendErrorResponse(int errorCode, String message) {
    StaticJsonDocument<256> doc;
    doc["error"] = errorCode;
    doc["message"] = message;
    sendJSONResponse(doc);
}

