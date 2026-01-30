# Real-Time Energy Meter with AI Prediction

A smart, IoT-enabled energy monitoring solution that provides real-time power consumption data, predicts monthly electricity bills, and helps you make informed decisions to reduce energy costs.

![Energy Meter Dashboard](https://img.shields.io/badge/ESP32-Energy%20Meter-blue)
![Version](https://img.shields.io/badge/Version-1.0.0-green)
![License](https://img.shields.io/badge/License-MIT-yellow)

## 🌟 Features

### Core Functionality
- **Real-time Power Monitoring**: Live power consumption tracking with millisecond precision
- **Current & Voltage Sensing**: Accurate measurements using SCT-013-000 current sensor
- **Energy Calculation**: Automatic calculation of Wh, kWh, and cost estimates
- **Power Factor Measurement**: Monitor power quality and efficiency

### Smart Features
- **AI-Powered Predictions**: Machine learning-based monthly bill forecasting
- **Anomaly Detection**: Alert system for unusual consumption patterns
- **Usage Trends**: Historical data analysis and visualization
- **Peak Hour Analysis**: Identify and optimize high-cost usage periods

### Connectivity
- **WiFi Dashboard**: Web-based interface accessible from any device
- **MQTT Integration**: Publish data to home automation systems
- **REST API**: Programmatic access to real-time and historical data
- **OTA Updates**: Wireless firmware updates

### Data Visualization
- **Real-time Graphs**: Live power consumption charts
- **Historical Analysis**: Daily, weekly, and monthly usage reports
- **Multi-User Support**: Family/household usage breakdown
- **Export Capabilities**: Download data in CSV format

## 📊 Technical Specifications

### Hardware Requirements
| Component | Specification | Quantity |
|-----------|---------------|----------|
| Controller | ESP32 DevKit V1 | 1 |
| Current Sensor | SCT-013-000 (100A/50mA) | 1 |
| Voltage Sensor | ZMPT101B (AC Voltage) | 1 |
| Display | 0.96" OLED (SSD1306) | 1 |
| Power Supply | 5V/1A USB | 1 |
| Resistors | 10kΩ, 33Ω | 2 each |
| Capacitors | 10μF, 100nF | 1 each |
| Breadboard/PCB | - | 1 |

### Electrical Characteristics
- **Input Voltage**: 100-240V AC, 50/60Hz
- **Current Range**: 0-100A
- **Voltage Range**: 0-240V AC
- **Accuracy**: ±2%
- **Sampling Rate**: 1000 samples/second
- **Resolution**: 12-bit ADC

### Software Requirements
- **Framework**: Arduino Framework for ESP32
- **Build System**: PlatformIO
- **Libraries**:
  - EmonLib (Energy monitoring)
  - WiFi
  - WebServer
  - MQTT (PubSubClient)
  - ArduinoJSON
  - Adafruit_GFX & Adafruit_SSD1306

## 🚀 Quick Start

### Hardware Setup

1. **Connect Current Sensor (SCT-013-000)**
   ```
   SCT-013 Yellow (Signal) → ESP32 Pin 34 (ADC)
   SCT-013 Black (Ground) → ESP32 GND
   ```

2. **Connect Voltage Sensor (ZMPT101B)**
   ```
   Vout → ESP32 Pin 35 (ADC)
   GND → ESP32 GND
   ```

3. **Connect OLED Display (SSD1306)**
   ```
   VCC → ESP32 3.3V
   GND → ESP32 GND
   SCL → ESP32 Pin 22 (I2C SCL)
   SDA → ESP32 Pin 21 (I2C SDA)
   ```

### Software Installation

1. **Clone the Repository**
   ```bash
   git clone https://github.com/yourusername/real-time-energy-meter.git
   cd real-time-energy-meter
   ```

2. **Install PlatformIO**
   ```bash
   # Using VSCode
   # Install PlatformIO IDE extension
   
   # Or using command line
   pip install platformio
   ```

3. **Configure WiFi Credentials**
   Edit `src/ESP/main.cpp`:
   ```cpp
   const char* wifi_ssid = "YOUR_WIFI_SSID";
   const char* wifi_password = "YOUR_WIFI_PASSWORD";
   ```

4. **Build and Upload**
   ```bash
   pio run -e esp32dev -t upload
   ```

5. **Monitor Output**
   ```bash
   pio device monitor
   ```

## 📱 Web Dashboard

Access the dashboard at `http://<ESP32_IP_ADDRESS>` after successful connection.

### Dashboard Features
- **Live Meter**: Real-time power display with analog-style meter
- **Consumption Graph**: Interactive chart showing power usage over time
- **Statistics Panel**: Current, voltage, power factor, and frequency
- **Cost Calculator**: Estimated monthly bill based on your rate
- **Settings Panel**: Configure thresholds, alarms, and preferences

## 🔧 Configuration

### EmonLib Calibration

Edit calibration constants in `src/ESP/main.cpp`:

```cpp
// Current calibration (based on your SCT-013)
const float CURRENT_CALIBRATION = 60.6;  // Typical for SCT-013-000

// Voltage calibration (based on your ZMPT101B)
const float VOLTAGE_CALIBRATION = 420.0; // Typical for ZMPT101B
```

### MQTT Configuration

```cpp
#define MQTT_SERVER "mqtt://your-broker.com"
#define MQTT_PORT 1883
#define MQTT_USER "username"
#define MQTT_PASS "password"
#define MQTT_TOPIC "home/energy/meter"
```

### Threshold Settings

```cpp
#define MAX_POWER_THRESHOLD 5000.0    // 5kW warning
#define MAX_CURRENT_THRESHOLD 20.0    // 20A warning
#define DAILY_BUDGET 5.00             // $5 daily budget
```

## 📡 API Endpoints

| Endpoint | Method | Description |
|----------|--------|-------------|
| `/api/v1/realtime` | GET | Get current readings |
| `/api/v1/history?period=24h` | GET | Get historical data |
| `/api/v1/stats` | GET | Get statistics |
| `/api/v1/settings` | GET/POST | Get/Set settings |
| `/api/v1/calibrate` | POST | Calibrate sensors |

### Example API Response

```json
{
  "timestamp": "2024-01-15T14:30:00Z",
  "current": 5.2,
  "voltage": 230.1,
  "power": 1196.5,
  "power_factor": 0.95,
  "frequency": 50.0,
  "energy_total": 45.67,
  "cost_estimate": 12.50
}
```

## 🧠 AI Prediction Features

The system includes machine learning-based predictions:

### Monthly Bill Prediction
- Uses linear regression trained on historical data
- Adjusts for seasonal patterns
- Provides confidence intervals

### Anomaly Detection
- Identifies unusual consumption patterns
- Sends alerts via MQTT/Email
- Learns from user feedback

### Usage Optimization
- Suggests optimal usage times
- Identifies phantom loads
- Recommends energy-saving measures

## 📁 Project Structure

```
real-time-energy-meter/
├── README.md                 # This file
├── TODO.md                   # Development notes
├── platformio.ini           # PlatformIO configuration
├── src/
│   └── ESP/
│       ├── main.cpp         # Main application
│       ├── energy.cpp       # Energy monitoring class
│       ├── energy.h         # Energy monitoring header
│       ├── webserver.cpp    # Web dashboard
│       ├── webserver.h      # Web server header
│       ├── mqtt.cpp         # MQTT client
│       ├── mqtt.h           # MQTT header
│       ├── display.cpp      # OLED display
│       ├── display.h        # Display header
│       ├── config.h         # Configuration
│       └── secrets.h        # WiFi & credentials
├── docs/
│   ├── ESP/
│   │   ├── hardware.md      # Hardware documentation
│   │   ├── wiring.md        # Wiring diagrams
│   │   ├── api.md           # API documentation
│   │   └── manual.md        # User manual
│   └── Arduino/             # Arduino version (if available)
└── .gitignore
```

## 🔧 Development

### Building

```bash
# Build for ESP32
pio run -e esp32dev

# Build for ESP8266 (if supported)
pio run -e esp8266
```

### Testing

```bash
# Run unit tests
pio test

# Run integration tests
pio test --env integration
```

### Contributing

1. Fork the repository
2. Create a feature branch
3. Make your changes
4. Submit a pull request

## 📝 License

This project is licensed under the MIT License - see the [LICENSE](LICENSE) file for details.

## 🙏 Acknowledgments

- [OpenEnergyMonitor](https://openenergymonitor.org/) for EmonLib
- [ESP32 Community](https://www.esp32.com/) for support
- [PlatformIO](https://platformio.org/) for excellent development platform

## 📞 Support

- **Issues**: Report bugs and feature requests
- **Discussions**: Ask questions and share ideas
- **Wiki**: Check the [Wiki](https://github.com/yourusername/real-time-energy-meter/wiki) for detailed guides

---

**Made with ❤️ for energy efficiency**

