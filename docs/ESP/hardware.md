# Hardware Documentation

## Overview

This document provides detailed information about the hardware components required for the Real-Time Energy Meter project.

## Required Components

### Main Components

| Component | Specification | Quantity | Purpose |
|-----------|---------------|----------|---------|
| Microcontroller | ESP32 DevKit V1 | 1 | Main processing unit |
| Current Sensor | SCT-013-000 (100A/50mA) | 1 | Non-invasive current measurement |
| Voltage Sensor | ZMPT101B (AC Voltage) | 1 | AC voltage measurement |
| Display | 0.96" OLED (SSD1306) | 1 | Local status display |
| Power Supply | 5V/1A USB | 1 | Power for ESP32 |
| Voltage Transformer | 9V AC-AC | 1 | Isolated voltage sensing |

### Passive Components

| Component | Value | Quantity | Purpose |
|-----------|-------|----------|---------|
| Resistor | 10kΩ | 2 | Voltage divider |
| Resistor | 33Ω | 1 | Burden resistor for SCT-013 |
| Resistor | 470Ω | 2 | LED current limiting |
| Capacitor | 10μF | 1 | Filtering |
| Capacitor | 100nF | 1 | Decoupling |
| PCB/Breadboard | - | 1 | Component mounting |

### Optional Components

| Component | Purpose |
|-----------|---------|
| Buzzer (active) | Audio alerts |
| Button | Mode switching |
| SD Card Module | Data logging |
| RTC Module | Time tracking without WiFi |

## Component Details

### ESP32 DevKit V1

The ESP32 is the main controller providing:
- Dual-core processing for concurrent tasks
- WiFi connectivity for web dashboard and MQTT
- 12-bit ADC for precise measurements
- Multiple GPIO pins for sensors and display

**Pin Configuration:**
- GPIO34: Current sensor input (ADC1_CH6)
- GPIO35: Voltage sensor input (ADC1_CH7)
- GPIO21: Display SDA (I2C)
- GPIO22: Display SCL (I2C)
- GPIO25: Optional buzzer

### SCT-013-000 Current Sensor

The SCT-013-000 is a non-invasive current transformer that clamps around the live wire.

**Specifications:**
- Current Range: 0-100A
- Output: 0-50mA AC
- Turns Ratio: 100A:50mA
- Accuracy: ±1%
- Maximum Diameter: 13mm

**Connection:**
- Yellow wire → ESP32 GPIO34 (via burden resistor)
- Black wire → ESP32 GND
- Never open the transformer while powered - safety hazard

### ZMPT101B Voltage Sensor

The ZMPT101B is an AC voltage sensor module providing electrical isolation.

**Specifications:**
- Input Voltage: 0-250V AC
- Output Voltage: 0-5V AC
- Accuracy: ±0.5%
- Isolation: 1000V

**Connection:**
- Vout → ESP32 GPIO35
- GND → ESP32 GND
- Vin → AC line (via voltage transformer for isolation)

### SSD1306 OLED Display

A 128x64 pixel monochrome OLED display for local status.

**Specifications:**
- Resolution: 128×64 pixels
- Interface: I2C
- Address: 0x3C
- Operating Voltage: 3.3V

**Connection:**
- VCC → ESP32 3.3V
- GND → ESP32 GND
- SCL → ESP32 GPIO22
- SDA → ESP32 GPIO21

## Circuit Diagrams

### Current Sensor Circuit

```
AC Line (Live)
    |
    |  <-- Clamp around this wire
    |
[ SCT-013-000 ]
    |
    | Yellow (Signal)
    +---[33Ω]---+--- GPIO34 (ADC)
    |           |
    |          [10μF]
    |           |
    +-----------+--- GND
    |
    | Black (Ground)
    |
   GND
```

### Voltage Sensor Circuit

```
AC Line (Live)
    |
   [9V AC Transformer]
    |
    | Output
    +---[470Ω]---+
    |            |
    |         [ZMPT101B Module]
    |            |
    +---[10kΩ]---+--- GPIO35 (ADC)
    |            |
   GND          [10kΩ]
                |
               GND
```

### Complete Wiring Diagram

```
                    ESP32 DevKit V1
                    +------------------+
                    |                  |
    +---------------+ 3.3V           GND +-------------------+
    |               |                  |                    |
    |               | GPIO34  (ADC)    |                    |
    |               | GPIO35  (ADC)    |                    |
    |               | GPIO21  (SDA)    |                    |
    |               | GPIO22  (SCL)    |                    |
    |               | GPIO25  (Buzzer) |                    |
    |               |                  |                    |
    +---------------+------------------+--------------------+
                    |                  |
                    |                  |
        +-----------+-----------+      |
        |                       |      |
        |   SSD1306 Display    |      |
        |   +-------------+    |      |
        |   |         SDA+-----+------+
        |   |         SCL+-----+------+
        |   |         VCC+-----+------+
        |   |         GND+-----+------+
        |   +-------------+    |      |
        +----------------------+      |
                                     |
        +---------------------------+ |
        |                           | |
        |   SCT-013-000            | |
        |   +-----------------+    | |
        |   | Yellow (Signal)+-----+-+
        |   | Black (Ground) +-----+--+
        |   +-----------------+    |  |
        +---------------------------+  |
                                       |
        +---------------------------+  |
        |                           |  |
        |   ZMPT101B                |  |
        |   +-----------------+    |  |
        |   | Vout          +-----+--+
        |   | GND           +-----+--+
        |   +-----------------+    |
        +---------------------------+
```

## Power Supply

The ESP32 requires a stable 5V power supply. Options include:

1. **USB Power Supply**
   - 5V/1A USB charger
   - Micro USB cable
   
2. **DC Barrel Jack**
   - 5V DC adapter
   - Barrel jack to micro USB adapter

3. **Battery Power (portable)**
   - 5V power bank
   - LiPo battery with boost converter

## Safety Considerations

⚠️ **WARNING: This project involves working with AC mains voltage.**

1. **Isolation**: Always use an AC-AC transformer for voltage sensing, never connect directly to mains
2. **Current Sensor**: Never open the current sensor clamp while powered
3. **Enclosure**: Use a proper enclosure for all mains-connected components
4. **Ground**: Ensure all grounded points are connected to earth ground
5. **Rating**: Use components rated for appropriate voltage/current
6. **Professional Installation**: If unsure, consult a qualified electrician

## Enclosure Recommendations

Recommended enclosure features:
- ABS plastic construction
- Ventilation slots for heat dissipation
- Display cutout (if using OLED)
- Access hole for USB power
- Mounting holes for wall installation

## Sensor Calibration

### Current Sensor Calibration

The SCT-013-000 calibration constant is calculated as:

```
Calibration = (PrimaryCurrent * TurnsRatio) / (SecondaryCurrent * BurdenResistance)
```

For SCT-013-000 with 62Ω burden resistor:
```
Calibration = (100 * 1000) / (50 * 62) = 32.26
```

Typical value for good accuracy: **60.6**

### Voltage Sensor Calibration

The ZMPT101B calibration constant is calculated as:

```
Calibration = (ExpectedVoltage * ADCReference * TransformerRatio) / ADCResolution
```

For 230V system with 9V transformer:
```
Calibration ≈ 420.0
```

## Troubleshooting

| Problem | Possible Cause | Solution |
|---------|----------------|----------|
| No readings | ADC not configured | Check pin connections |
| Zero current | Sensor not clamped | Ensure clamp is closed |
| Floating voltage | Ground issue | Check GND connections |
| Inaccurate readings | Calibration off | Recalibrate sensors |
| Display not working | I2C address wrong | Check address (0x3C) |
| WiFi not connecting | Wrong credentials | Verify SSID/password |

