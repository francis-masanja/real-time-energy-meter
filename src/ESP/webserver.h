#ifndef WEBSERVER_H
#define WEBSERVER_H

#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>
#include <FS.h>
#include <SPIFFS.h>
#include <ArduinoJson.h>
#include "energy.h"

#define WEB_SERVER_PORT 80
#define API_BUFFER_SIZE 4096

// Web server class
class WebServerHandler {
private:
    WebServer* server;
    EnergyMonitor* energyMonitor;
    EnergyPredictor* energyPredictor;
    
    // HTML templates
    String dashboardHTML;
    String apiResponseJSON;
    
    // Timing
    uint32_t lastUpdateTime;
    uint32_t updateInterval;
    
    // Status
    bool spiffsMounted;
    bool serverRunning;
    
    // Private methods
    void handleRoot();
    void handleApiRealtime();
    void handleApiHistory();
    void handleApiStats();
    void handleApiSettings();
    void handleApiCalibrate();
    void handleApiPredict();
    void handleSettingsPost();
    void handleUpdate();
    void handleFileUpload();
    void handleNotFound();
    
    void generateDashboardHTML();
    String getCSS();
    String getJavaScript();
    String getDashboardBody();
    String getStatusPanel();
    String getChartPanel();
    String getStatsPanel();
    String getSettingsPanel();
    String getAlertPanel();
    
    void sendJSONResponse(JsonDocument& doc);
    void sendErrorResponse(int errorCode, String message);
    
public:
    WebServerHandler();
    ~WebServerHandler();
    
    bool begin(EnergyMonitor* monitor, EnergyPredictor* predictor = nullptr);
    void end();
    void handleClient();
    void setUpdateInterval(uint32_t interval);
    bool isRunning();
    
    // Static callback handlers
    static void handleRootStatic();
    static void handleApiRealtimeStatic();
    static void handleApiHistoryStatic();
    static void handleApiStatsStatic();
    static void handleApiSettingsStatic();
    static void handleApiCalibrateStatic();
    static void handleApiPredictStatic();
    static void handleSettingsPostStatic();
    static void handleUpdateStatic();
    static void handleUploadStatic();
    static void handleNotFoundStatic();
};

// HTML/CSS/JS Resources
const char DASHBOARD_CSS[] = R"rawliteral(
    * { margin: 0; padding: 0; box-sizing: border-box; }
    body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: linear-gradient(135deg, #1a1a2e 0%, #16213e 100%); color: #eee; min-height: 100vh; }
    .container { max-width: 1400px; margin: 0 auto; padding: 20px; }
    header { display: flex; justify-content: space-between; align-items: center; padding: 20px 0; border-bottom: 2px solid #0f3460; margin-bottom: 20px; }
    h1 { font-size: 24px; color: #00d4ff; }
    .status-indicator { display: flex; align-items: center; gap: 10px; }
    .status-dot { width: 12px; height: 12px; border-radius: 50%; background: #00ff88; animation: pulse 2s infinite; }
    @keyframes pulse { 0%, 100% { opacity: 1; } 50% { opacity: 0.5; } }
    .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); gap: 20px; margin-bottom: 20px; }
    .card { background: linear-gradient(145deg, #1f4068, #162447); border-radius: 15px; padding: 20px; box-shadow: 0 10px 30px rgba(0,0,0,0.3); transition: transform 0.3s; }
    .card:hover { transform: translateY(-5px); }
    .card h2 { font-size: 16px; color: #00d4ff; margin-bottom: 15px; display: flex; align-items: center; gap: 10px; }
    .reading-large { font-size: 48px; font-weight: bold; color: #fff; }
    .reading-unit { font-size: 20px; color: #888; }
    .reading-label { font-size: 14px; color: #aaa; margin-top: 5px; }
    .power-meter { width: 100%; height: 30px; background: #0a0a1a; border-radius: 15px; overflow: hidden; margin: 15px 0; position: relative; }
    .power-fill { height: 100%; background: linear-gradient(90deg, #00d4ff, #00ff88, #ffcc00, #ff4444); border-radius: 15px; transition: width 0.5s ease; }
    .power-markers { position: absolute; top: 0; left: 0; width: 100%; height: 100%; display: flex; justify-content: space-between; padding: 0 10px; align-items: center; font-size: 10px; color: #666; }
    canvas { width: 100%; height: 250px; background: #0a0a1a; border-radius: 10px; }
    .stats-grid { display: grid; grid-template-columns: repeat(2, 1fr); gap: 15px; }
    .stat-item { background: #0a0a1a; padding: 15px; border-radius: 10px; }
    .stat-value { font-size: 24px; font-weight: bold; color: #00d4ff; }
    .stat-label { font-size: 12px; color: #888; margin-top: 5px; }
    .form-group { margin-bottom: 15px; }
    .form-group label { display: block; margin-bottom: 5px; color: #aaa; }
    .form-group input, .form-group select { width: 100%; padding: 10px; background: #0a0a1a; border: 1px solid #333; border-radius: 8px; color: #fff; }
    .btn { padding: 12px 24px; background: linear-gradient(135deg, #00d4ff, #0099cc); border: none; border-radius: 8px; color: #fff; cursor: pointer; font-weight: bold; transition: all 0.3s; }
    .btn:hover { transform: scale(1.05); box-shadow: 0 5px 20px rgba(0,212,255,0.4); }
    .btn-danger { background: linear-gradient(135deg, #ff4444, #cc0000); }
    .alert { padding: 15px; background: linear-gradient(135deg, #ff6b6b, #ee5a24); border-radius: 10px; margin-bottom: 20px; display: none; }
    .alert.show { display: block; animation: slideIn 0.3s ease; }
    @keyframes slideIn { from { transform: translateX(-100%); opacity: 0; } to { transform: translateX(0); opacity: 1; } }
    .prediction-card { background: linear-gradient(145deg, #2d1b4e, #1a1a2e); border: 1px solid #4a2c82; }
    .prediction-value { font-size: 36px; font-weight: bold; background: linear-gradient(135deg, #a855f7, #6366f1); -webkit-background-clip: text; -webkit-text-fill-color: transparent; }
    .confidence-bar { width: 100%; height: 8px; background: #0a0a1a; border-radius: 4px; margin-top: 10px; overflow: hidden; }
    .confidence-fill { height: 100%; background: linear-gradient(90deg, #6366f1, #a855f7); border-radius: 4px; }
    .trend-up { color: #ff4444; }
    .trend-down { color: #00ff88; }
    .trend-stable { color: #ffcc00; }
    .footer { text-align: center; padding: 20px; color: #666; font-size: 12px; }
    @media (max-width: 768px) { .grid { grid-template-columns: 1fr; } .reading-large { font-size: 36px; } }
)rawliteral";

const char DASHBOARD_JS[] = R"rawliteral(
    // Global variables
    let chart = null;
    let historyData = [];
    let updateInterval = null;
    let isSettingsOpen = false;
    
    // Initialize on load
    document.addEventListener('DOMContentLoaded', function() {
        initChart();
        startAutoUpdate();
        updateAll();
    });
    
    // Initialize chart
    function initChart() {
        const ctx = document.getElementById('powerChart').getContext('2d');
        chart = new Chart(ctx, {
            type: 'line',
            data: {
                labels: [],
                datasets: [{
                    label: 'Power (W)',
                    data: [],
                    borderColor: '#00d4ff',
                    backgroundColor: 'rgba(0, 212, 255, 0.1)',
                    fill: true,
                    tension: 0.4,
                    pointRadius: 0
                }]
            },
            options: {
                responsive: true,
                maintainAspectRatio: false,
                scales: {
                    x: { display: true, grid: { color: 'rgba(255,255,255,0.1)' }, ticks: { color: '#888' } },
                    y: { display: true, grid: { color: 'rgba(255,255,255,0.1)' }, ticks: { color: '#888' }, beginAtZero: true }
                },
                plugins: {
                    legend: { display: false }
                },
                animation: { duration: 500 }
            }
        });
    }
    
    // Start auto-update
    function startAutoUpdate() {
        updateInterval = setInterval(updateAll, 2000);
    }
    
    // Update all data
    async function updateAll() {
        await Promise.all([
            updateRealtimeData(),
            updateStats(),
            updatePredictions(),
            updateAlerts()
        ]);
    }
    
    // Update realtime data
    async function updateRealtimeData() {
        try {
            const response = await fetch('/api/v1/realtime');
            const data = await response.json();
            
            document.getElementById('powerReading').textContent = data.power.toFixed(1);
            document.getElementById('currentReading').textContent = data.current.toFixed(2);
            document.getElementById('voltageReading').textContent = data.voltage.toFixed(1);
            document.getElementById('pfReading').textContent = data.power_factor.toFixed(2);
            document.getElementById('energyReading').textContent = data.energy_total.toFixed(2);
            document.getElementById('costReading').textContent = '$' + data.cost_estimate.toFixed(2);
            
            // Update power meter
            const powerPercent = Math.min(100, (data.power / 5000) * 100);
            document.getElementById('powerFill').style.width = powerPercent + '%';
            
            // Update chart
            updateChart(data.power);
            
            // Update status
            document.getElementById('statusText').textContent = 'Online';
            document.getElementById('statusText').style.color = '#00ff88';
        } catch (error) {
            console.error('Error fetching realtime data:', error);
            document.getElementById('statusText').textContent = 'Offline';
            document.getElementById('statusText').style.color = '#ff4444';
        }
    }
    
    // Update chart
    function updateChart(power) {
        const now = new Date().toLocaleTimeString();
        chart.data.labels.push(now);
        chart.data.datasets[0].data.push(power);
        
        // Keep last 30 points
        if (chart.data.labels.length > 30) {
            chart.data.labels.shift();
            chart.data.datasets[0].data.shift();
        }
        
        chart.update('none');
    }
    
    // Update statistics
    async function updateStats() {
        try {
            const response = await fetch('/api/v1/stats');
            const data = await response.json();
            
            document.getElementById('minPower').textContent = data.min_power.toFixed(1) + ' W';
            document.getElementById('maxPower').textContent = data.max_power.toFixed(1) + ' W';
            document.getElementById('avgPower').textContent = data.avg_power.toFixed(1) + ' W';
            document.getElementById('peakPower').textContent = data.peak_power.toFixed(1) + ' W';
            document.getElementById('totalEnergy').textContent = data.total_energy.toFixed(2) + ' kWh';
            document.getElementById('operationTime').textContent = formatTime(data.operation_time);
        } catch (error) {
            console.error('Error fetching stats:', error);
        }
    }
    
    // Update predictions
    async function updatePredictions() {
        try {
            const response = await fetch('/api/v1/predict');
            const data = await response.json();
            
            document.getElementById('monthlyPred').textContent = data.monthly_usage.toFixed(1) + ' kWh';
            document.getElementById('monthlyCostPred').textContent = '$' + data.monthly_cost.toFixed(2);
            document.getElementById('confidence').textContent = data.confidence.toFixed(0) + '%';
            document.getElementById('confidenceFill').style.width = data.confidence + '%';
            
            const trendEl = document.getElementById('trend');
            if (data.trend > 0) {
                trendEl.textContent = '📈 +' + (data.trend * 100).toFixed(0) + '%';
                trendEl.className = 'trend-up';
            } else if (data.trend < 0) {
                trendEl.textContent = '📉 ' + (data.trend * 100).toFixed(0) + '%';
                trendEl.className = 'trend-down';
            } else {
                trendEl.textContent = '➡️ Stable';
                trendEl.className = 'trend-stable';
            }
        } catch (error) {
            console.error('Error fetching predictions:', error);
        }
    }
    
    // Update alerts
    async function updateAlerts() {
        try {
            const response = await fetch('/api/v1/realtime');
            const data = await response.json();
            
            const alertEl = document.getElementById('alertPanel');
            if (data.alerts && data.alerts.length > 0) {
                alertEl.innerHTML = data.alerts.map(a => '<div class="alert show">' + a + '</div>').join('');
            } else {
                alertEl.innerHTML = '';
            }
        } catch (error) {
            console.error('Error fetching alerts:', error);
        }
    }
    
    // Format time
    function formatTime(ms) {
        const hours = Math.floor(ms / 3600000);
        const minutes = Math.floor((ms % 3600000) / 60000);
        return hours + 'h ' + minutes + 'm';
    }
    
    // Toggle settings
    function toggleSettings() {
        const settingsEl = document.getElementById('settingsPanel');
        isSettingsOpen = !isSettingsOpen;
        settingsEl.style.display = isSettingsOpen ? 'block' : 'none';
    }
    
    // Save settings
    async function saveSettings() {
        const settings = {
            tariff: parseFloat(document.getElementById('tariff').value),
            max_power: parseFloat(document.getElementById('maxPower').value),
            max_current: parseFloat(document.getElementById('maxCurrent').value),
            budget_daily: parseFloat(document.getElementById('dailyBudget').value),
            budget_monthly: parseFloat(document.getElementById('monthlyBudget').value)
        };
        
        try {
            const response = await fetch('/api/v1/settings', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(settings)
            });
            
            if (response.ok) {
                alert('Settings saved successfully!');
                toggleSettings();
            } else {
                alert('Error saving settings');
            }
        } catch (error) {
            console.error('Error saving settings:', error);
            alert('Error saving settings');
        }
    }
    
    // Reset energy
    async function resetEnergy() {
        if (confirm('Are you sure you want to reset all energy counters?')) {
            try {
                const response = await fetch('/api/v1/settings', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' },
                    body: JSON.stringify({ reset_energy: true })
                });
                
                if (response.ok) {
                    alert('Energy counters reset!');
                    updateAll();
                }
            } catch (error) {
                console.error('Error resetting energy:', error);
            }
        }
    }
    
    // Calibrate sensors
    async function calibrateSensors() {
        if (confirm('Start sensor calibration? This will take a few seconds.')) {
            try {
                const response = await fetch('/api/v1/calibrate', { method: 'POST' });
                const data = await response.json();
                
                if (data.success) {
                    alert('Calibration complete! New values: Current=' + data.current_cal + ', Voltage=' + data.voltage_cal);
                    updateAll();
                } else {
                    alert('Calibration failed: ' + data.error);
                }
            } catch (error) {
                console.error('Error calibrating:', error);
            }
        }
    }
    
    // Export data
    async function exportData() {
        try {
            const response = await fetch('/api/v1/history?period=30d');
            const data = await response.json();
            
            const csv = convertToCSV(data);
            downloadFile(csv, 'energy_data.csv', 'text/csv');
        } catch (error) {
            console.error('Error exporting data:', error);
        }
    }
    
    // Convert to CSV
    function convertToCSV(data) {
        let csv = 'Timestamp,Power(W),Energy(kWh),Cost($)\n';
        data.history.forEach(row => {
            csv += new Date(row.timestamp).toISOString() + ',' + row.power + ',' + row.energy + ',' + row.cost + '\n';
        });
        return csv;
    }
    
    // Download file
    function downloadFile(content, filename, type) {
        const blob = new Blob([content], { type: type });
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a');
        a.href = url;
        a.download = filename;
        a.click();
        URL.revokeObjectURL(url);
    }
    
    // Manual refresh
    function manualRefresh() {
        clearInterval(updateInterval);
        updateAll();
        startAutoUpdate();
    }
    
    // Prevent form submission
    document.addEventListener('submit', function(e) { e.preventDefault(); });
)rawliteral";

#endif // WEBSERVER_H

