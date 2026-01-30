# API Documentation

## Overview

The Real-Time Energy Meter provides a REST API for accessing real-time data, historical data, statistics, and managing settings. All endpoints return JSON responses.

## Base URL

```
http://<ESP32_IP_ADDRESS>/
```

## Endpoints

### 1. Get Real-Time Readings

**Endpoint:** `/api/v1/realtime`

**Method:** `GET`

**Description:** Returns current power, current, voltage, and energy readings.

**Response:**
```json
{
  "timestamp": 1234567890,
  "current": 5.23,
  "voltage": 230.1,
  "power": 1203.5,
  "apparent_power": 1205.0,
  "reactive_power": 50.0,
  "power_factor": 0.998,
  "frequency": 60.0,
  "energy_total": 45.67,
  "energy_daily": 12.34,
  "energy_monthly": 45.67,
  "cost_estimate": 1.85,
  "cost_monthly": 6.85,
  "power_quality_good": true,
  "is_alert": false,
  "alerts": []
}
```

**Parameters:** None

---

### 2. Get Historical Data

**Endpoint:** `/api/v1/history`

**Method:** `GET`

**Description:** Returns historical energy data points.

**Query Parameters:**
| Parameter | Type | Default | Description |
|-----------|------|---------|-------------|
| period | string | "24h" | Time period (e.g., "1h", "24h", "7d", "30d") |
| points | integer | 100 | Number of data points to return |

**Response:**
```json
{
  "period": "24h",
  "count": 100,
  "history": [
    {
      "timestamp": 1234567890,
      "power": 1200.5,
      "energy": 0.333,
      "cost": 0.05
    },
    {
      "timestamp": 1234567990,
      "power": 1300.0,
      "energy": 0.361,
      "cost": 0.054
    }
  ]
}
```

**Example:**
```bash
curl http://192.168.1.100/api/v1/history?period=24h&points=50
```

---

### 3. Get Statistics

**Endpoint:** `/api/v1/stats`

**Method:** `GET`

**Description:** Returns energy monitoring statistics.

**Response:**
```json
{
  "min_power": 0.0,
  "max_power": 5500.0,
  "avg_power": 1250.0,
  "total_energy": 45.67,
  "total_cost": 6.85,
  "peak_power": 5500.0,
  "peak_time": 1234567890,
  "operation_time": 86400000,
  "avg_power_factor": 0.95
}
```

---

### 4. Get Settings

**Endpoint:** `/api/v1/settings`

**Method:** `GET`

**Description:** Returns current system settings.

**Response:**
```json
{
  "tariff": 0.15,
  "max_power_threshold": 5000.0,
  "max_current_threshold": 20.0,
  "daily_budget": 5.00,
  "monthly_budget": 150.00,
  "version": "1.0.0"
}
```

---

### 5. Update Settings

**Endpoint:** `/api/v1/settings`

**Method:** `POST`

**Description:** Updates system settings.

**Request Body:**
```json
{
  "tariff": 0.15,
  "max_power": 5000.0,
  "max_current": 20.0,
  "daily_budget": 5.00,
  "monthly_budget": 150.00,
  "reset_energy": false
}
```

**Response:**
```json
{
  "success": true,
  "message": "Settings updated successfully"
}
```

**Example:**
```bash
curl -X POST http://192.168.1.100/api/v1/settings \
  -H "Content-Type: application/json" \
  -d '{"tariff": 0.12, "max_power": 6000.0}'
```

---

### 6. Calibrate Sensors

**Endpoint:** `/api/v1/calibrate`

**Method:** `POST`

**Description:** Triggers sensor calibration routine.

**Response:**
```json
{
  "success": true,
  "message": "Calibration complete",
  "current_cal": 60.6,
  "voltage_cal": 420.0
}
```

**Example:**
```bash
curl -X POST http://192.168.1.100/api/v1/calibrate
```

---

### 7. Get AI Predictions

**Endpoint:** `/api/v1/predict`

**Method:** `GET`

**Description:** Returns AI-powered usage predictions.

**Response:**
```json
{
  "daily_usage": 15.5,
  "weekly_usage": 108.5,
  "monthly_usage": 465.0,
  "monthly_cost": 69.75,
  "peak_power": 6050.0,
  "confidence": 85.5,
  "trend": 0.05,
  "prediction_lower": 420.0,
  "prediction_upper": 510.0
}
```

**Parameters:**
- `daily_usage`: Predicted daily energy consumption (kWh)
- `weekly_usage`: Predicted weekly consumption (kWh)
- `monthly_usage`: Predicted monthly consumption (kWh)
- `monthly_cost`: Predicted monthly cost at current tariff
- `peak_power`: Predicted peak power usage with 10% margin
- `confidence`: Prediction confidence percentage (0-100)
- `trend`: Usage trend (-1 decreasing, 0 stable, 1 increasing)
- `prediction_lower/upper`: 95% confidence interval

---

## Web Dashboard

**Endpoint:** `/`

**Method:** `GET`

**Description:** Returns the web dashboard HTML page.

**Access:** Open `http://<ESP32_IP_ADDRESS>/` in a web browser.

**Features:**
- Real-time power meter with live chart
- Statistics panel
- AI predictions
- Settings management
- Export data to CSV

---

## MQTT Topics

If MQTT is enabled, the following topics are published:

| Topic | Description | Format |
|-------|-------------|--------|
| `home/energy/meter/power` | Real-time power (W) | Float |
| `home/energy/meter/current` | Real-time current (A) | Float |
| `home/energy/meter/voltage` | Real-time voltage (V) | Float |
| `home/energy/meter/energy` | Total energy (kWh) | Float |
| `home/energy/meter/cost` | Daily cost ($) | Float |
| `home/energy/meter/alert` | Alert messages | String |
| `home/energy/meter/status` | Status JSON | JSON |
| `home/energy/meter/all` | All readings JSON | JSON |

**Subscribe Topics:**
- `home/energy/meter/command` - Receive commands
- `home/energy/meter/set` - Set values

**Example Command:**
```json
{
  "reset_energy": true,
  "tariff": 0.15
}
```

---

## Error Responses

**400 Bad Request**
```json
{
  "error": 400,
  "message": "Invalid JSON: ..."
}
```

**404 Not Found**
```json
{
  "error": 404,
  "message": "Not Found"
}
```

**500 Internal Server Error**
```json
{
  "error": 500,
  "message": "Energy monitor not initialized"
}
```

---

## Rate Limits

- Web API: No rate limit
- MQTT: Published at 30-second intervals by default
- Dashboard auto-refresh: 2 seconds

---

## Integration Examples

### Python

```python
import requests
import json

ESP32_IP = "192.168.1.100"

# Get realtime data
def get_realtime():
    response = requests.get(f"http://{ESP32_IP}/api/v1/realtime")
    return response.json()

# Get history
def get_history(period="24h", points=100):
    response = requests.get(
        f"http://{ESP32_IP}/api/v1/history",
        params={"period": period, "points": points}
    )
    return response.json()

# Update settings
def update_tariff(new_tariff):
    response = requests.post(
        f"http://{ESP32_IP}/api/v1/settings",
        json={"tariff": new_tariff}
    )
    return response.json()

# Get predictions
def get_predictions():
    response = requests.get(f"http://{ESP32_IP}/api/v1/predict")
    return response.json()
```

### JavaScript (Node.js)

```javascript
const axios = require('axios');
const ESP32_IP = '192.168.1.100';

async function getRealtime() {
    const response = await axios.get(`http://${ESP32_IP}/api/v1/realtime`);
    return response.data;
}

async function getHistory(period = '24h', points = 100) {
    const response = await axios.get(`http://${ESP32_IP}/api/v1/history`, {
        params: { period, points }
    });
    return response.data;
}

async function updateSettings(settings) {
    const response = await axios.post(`http://${ESP32_IP}/api/v1/settings`, settings);
    return response.data;
}
```

### Home Assistant Configuration

```yaml
# configuration.yaml
sensor:
  - platform: rest
    name: Energy Meter Power
    resource: http://192.168.1.100/api/v1/realtime
    value_template: "{{ value_json.power }}"
    unit_of_measurement: "W"
    
  - platform: rest
    name: Energy Meter Current
    resource: http://192.168.1.100/api/v1/realtime
    value_template: "{{ value_json.current }}"
    unit_of_measurement: "A"
    
  - platform: rest
    name: Energy Meter Voltage
    resource: http://192.168.1.100/api/v1/realtime
    value_template: "{{ value_json.voltage }}"
    unit_of_measurement: "V"
    
  - platform: rest
    name: Energy Meter Energy
    resource: http://192.168.1.100/api/v1/realtime
    value_template: "{{ value_json.energy_total }}"
    unit_of_measurement: "kWh"
```

