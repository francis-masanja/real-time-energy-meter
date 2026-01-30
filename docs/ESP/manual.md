# User Manual

## Real-Time Energy Meter with AI Prediction

**Version:** 1.0.0  
**Last Updated:** 2024

---

## Table of Contents

1. [Introduction](#introduction)
2. [Getting Started](#getting-started)
3. [Hardware Setup](#hardware-setup)
4. [Software Installation](#software-installation)
5. [Web Dashboard](#web-dashboard)
6. [Mobile Access](#mobile-access)
7. [Features & Usage](#features--usage)
8. [Settings & Configuration](#settings--configuration)
9. [Troubleshooting](#troubleshooting)
10. [Maintenance](#maintenance)
11. [Safety Information](#safety-information)

---

## Introduction

The Real-Time Energy Meter is an IoT-enabled device that monitors your electrical consumption in real-time. It provides:

- **Live Monitoring**: See your power usage updated every second
- **Cost Tracking**: Track daily and monthly electricity costs
- **AI Predictions**: Get forecasts of your upcoming bills
- **Web Dashboard**: Access from any device with a web browser
- **Home Automation**: Integrate with MQTT-compatible systems

### What You'll Need

Before starting, ensure you have:

- [x] ESP32 DevKit V1 microcontroller
- [x] SCT-013-000 current sensor (100A/50mA)
- [x] ZMPT101B voltage sensor module
- [x] 0.96" OLED display (SSD1306, I2C)
- [x] 5V USB power supply
- [x] AC-AC transformer (9V, for voltage sensing)
- [x] WiFi network with internet access
- [x] Computer with PlatformIO or Arduino IDE installed

---

## Getting Started

### Step 1: Assemble the Hardware

Follow the wiring diagrams in [wiring.md](wiring.md) to connect all components.

### Step 2: Install the Software

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
2. Clone or download this repository
3. Open the project in PlatformIO
4. Edit `src/ESP/secrets.h` with your WiFi credentials
5. Build and upload to your ESP32

### Step 3: Access the Dashboard

1. After uploading, open Serial Monitor (115200 baud)
2. Note the IP address displayed
3. Open a web browser and navigate to `http://<IP_ADDRESS>`

---

## Hardware Setup

### Current Sensor (SCT-013-000)

1. Identify the live wire in your electrical panel
2. Open the sensor clamp
3. Place the live wire through the center of the clamp
4. Close the clamp firmly
5. Connect the sensor wires to the circuit

⚠️ **Warning**: Never open the clamp while power is flowing through the wire.

### Voltage Sensor (ZMPT101B)

1. Connect the AC-AC transformer to your mains
2. Connect the transformer secondary to the ZMPT101B input
3. Connect ZMPT101B output to ESP32

### Display Connection

The OLED display connects via I2C:
- SDA → GPIO21
- SCL → GPIO22
- VCC → 3.3V
- GND → GND

---

## Software Installation

### Using PlatformIO (Recommended)

1. **Install PlatformIO:**
   - VS Code: Install "PlatformIO IDE" extension
   - CLI: `pip install platformio`

2. **Open Project:**
   ```bash
   cd real-time-energy-meter
   code .  # Opens in VS Code
   ```

3. **Configure WiFi:**
   Edit `src/ESP/secrets.h`:
   ```cpp
   const char* WIFI_SSID = "YourNetworkName";
   const char* WIFI_PASSWORD = "YourPassword";
   ```

4. **Build and Upload:**
   ```bash
   pio run -e esp32dev -t upload
   ```

5. **Monitor Output:**
   ```bash
   pio device monitor
   ```

### Using Arduino IDE

1. Install [ESP32 board support](https://github.com/espressif/arduino-esp32)
2. Open `src/ESP/main.cpp`
3. Select "ESP32 Dev Module" as board
4. Upload sketch

---

## Web Dashboard

### Accessing the Dashboard

1. Find the ESP32 IP address from Serial Monitor
2. Open `http://<ESP32_IP>` in your browser
3. The dashboard will auto-refresh every 2 seconds

### Dashboard Sections

#### Real-Time Power Meter
The large display shows current power consumption with a visual meter.

#### Power History Chart
Live chart showing power usage over the last 30 readings.

#### Statistics Panel
- **Min/Max/Avg Power**: Historical power extremes
- **Peak Power**: Highest recorded power spike
- **Total Energy**: Cumulative energy usage
- **Operation Time**: How long the meter has been running

#### AI Predictions
- **Monthly Forecast**: Predicted end-of-month consumption
- **Cost Estimate**: Estimated monthly bill
- **Trend Indicator**: Shows if usage is increasing/decreasing
- **Confidence**: How reliable the predictions are

#### Settings Panel
Configure tariff rates, thresholds, and budgets.

---

## Mobile Access

The dashboard is fully responsive and works on mobile devices:

1. Connect your phone to the same WiFi network
2. Open browser and navigate to the ESP32 IP address
3. The interface will adapt to your screen size

### Adding to Home Screen (iOS/Android)

1. Open dashboard in browser
2. Tap Share button (iOS) or Menu (Android)
3. Select "Add to Home Screen"
4. The dashboard will appear as an app

---

## Features & Usage

### Real-Time Monitoring

The meter samples readings every second and displays:
- **Power** (Watts): Instantaneous power consumption
- **Current** (Amps): Current draw
- **Voltage** (Volts): Line voltage
- **Power Factor**: Efficiency indicator

### Energy Tracking

The system tracks:
- **Daily Energy**: Resets at midnight
- **Monthly Energy**: Resets on the 1st of each month
- **Total Energy**: Cumulative lifetime usage

### Cost Calculation

1. Set your electricity tariff in Settings
2. The system calculates cost based on:
   ```
   Cost = Energy (kWh) × Tariff ($/kWh)
   ```

### AI Predictions

After collecting 24 hours of data, the AI will provide:
- Monthly usage forecast
- Cost predictions
- Usage trend analysis
- Optimization suggestions

### Alerts

The system monitors for:
- **High Power**: Exceeds threshold (default 5kW)
- **High Current**: Exceeds threshold (default 20A)
- **Voltage Issues**: Out of range (200-250V)
- **Low Power Factor**: Below 0.7

---

## Settings & Configuration

### Accessing Settings

1. Click the "Settings" button on the dashboard
2. Adjust values as needed
3. Click "Save Settings"

### Configuration Options

| Setting | Description | Default |
|---------|-------------|---------|
| Tariff ($/kWh) | Electricity rate | 0.15 |
| Max Power (W) | Power alert threshold | 5000 |
| Max Current (A) | Current alert threshold | 20 |
| Daily Budget ($) | Daily cost limit | 5.00 |
| Monthly Budget ($) | Monthly cost limit | 150.00 |

### Calibration

If readings seem inaccurate:

1. Ensure known loads are active
2. Go to Settings
3. Click "Calibrate"
4. Wait for calibration to complete
5. New calibration values will be applied

### Data Export

To export historical data:

1. Go to Settings
2. Click "Export"
3. CSV file will download
4. Open in spreadsheet software

---

## Troubleshooting

### No Readings

**Problem**: Power shows 0W even with loads active

**Solutions:**
- [ ] Check current sensor clamp is closed
- [ ] Verify SCT-013 connections
- [ ] Check 33Ω burden resistor
- [ ] Ensure analog pins are correct (34, 35)

### WiFi Connection Failed

**Problem**: ESP32 won't connect to WiFi

**Solutions:**
- [ ] Verify SSID and password in secrets.h
- [ ] Check router is on same network
- [ ] Ensure 2.4GHz network (ESP32 doesn't support 5GHz)
- [ ] Check MAC address if router has restrictions

### Display Not Working

**Problem**: OLED screen is blank

**Solutions:**
- [ ] Check I2C connections (SDA=21, SCL=22)
- [ ] Verify display address (0x3C)
- [ ] Check 3.3V power
- [ ] Try adjusting contrast in code

### Inaccurate Readings

**Problem**: Values don't match known loads

**Solutions:**
- [ ] Run sensor calibration
- [ ] Adjust calibration constants
- [ ] Check burden resistor value
- [ ] Ensure no nearby electrical interference

### Dashboard Won't Load

**Problem**: Can't access web interface

**Solutions:**
- [ ] Verify ESP32 IP address
- [ ] Check firewall isn't blocking
- [ ] Ensure web server is running (check serial)
- [ ] Try different browser

### MQTT Not Working

**Problem**: Messages not appearing

**Solutions:**
- [ ] Verify MQTT broker is running
- [ ] Check credentials in config
- [ ] Ensure correct topic names
- [ ] Verify port (default 1883)

---

## Maintenance

### Regular Tasks

| Task | Frequency | Notes |
|------|-----------|-------|
| Clean sensors | Monthly | Dust can affect accuracy |
| Check connections | Quarterly | Tighten if loose |
| Update firmware | As needed | Check for new releases |
| Review calibration | Annually | Verify accuracy |

### Firmware Updates

1. Download latest release
2. Open in PlatformIO
3. Build and upload
4. Settings will be preserved

### Data Backup

Energy data is stored in EEPROM:
- Automatically saved every minute
- Preserved through firmware updates
- Can be exported via dashboard

---

## Safety Information

⚠️ **WARNING**: This device involves AC MAINS voltage. Improper installation can result in electric shock, fire, or equipment damage.

### General Safety

1. **Always disconnect power** before making connections
2. **Use appropriate enclosures** for mains-connected components
3. **Never bypass safety components** like fuses or transformers
4. **Consult a qualified electrician** if unsure
5. **Follow local electrical codes** and regulations

### Specific Warnings

#### Current Sensor
- Never open the clamp while power is flowing
- The SCT-013 is isolated, but treat with respect
- Ensure proper connection before energizing

#### Voltage Sensing
- Always use an isolation transformer
- Never connect directly to mains
- Double-check connections before powering

#### ESP32 Power
- Use a quality 5V power supply
- Ensure adequate ventilation
- Don't exceed 3.3V on GPIO pins

### Emergency Procedures

If something goes wrong:

1. **Turn off power** at the source
2. **Disconnect the device**
3. **Inspect for damage**
4. **Don't operate** if damaged
5. **Seek professional help** if needed

---

## Technical Support

### Getting Help

1. **Check this manual** - Answers to common questions
2. **Check wiring diagrams** - Verify connections
3. **Check serial output** - Error messages are helpful
4. **Open an issue** on GitHub with:
   - Description of problem
   - Steps to reproduce
   - Serial output
   - Your setup details

### Community

- **GitHub Issues**: Report bugs and suggest features
- **Discussions**: Ask questions and share projects
- **Wiki**: Community-contributed guides

---

## Specifications

### Electrical

| Parameter | Value |
|-----------|-------|
| Input Voltage | 100-240V AC |
| Current Range | 0-100A |
| Voltage Range | 0-240V AC |
| Accuracy | ±2% |
| Sampling Rate | 1000 samples/sec |

### Communication

| Interface | Specification |
|-----------|---------------|
| WiFi | 802.11 b/g/n (2.4GHz) |
| MQTT | TCP/IP |
| Web Server | HTTP REST API |

### Physical

| Parameter | Value |
|-----------|-------|
| Dimensions | Varies by enclosure |
| Operating Temp | 0-45°C |
| Storage Temp | -20-60°C |
| Humidity | 5-95% RH (non-condensing) |

---

## Warranty & Support

### Warranty

- **Hardware**: 1 year from purchase date
- **Software**: Lifetime updates
- **Support**: Community-supported

### Returns

1. Contact support for RMA number
2. Pack device securely
3. Include proof of purchase
4. Ship to address provided

---

**Thank you for choosing the Real-Time Energy Meter!**  
For the latest updates, visit our [GitHub Repository](https://github.com/yourusername/real-time-energy-meter)

