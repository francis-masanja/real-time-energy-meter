# Wiring Diagrams

## Overview

This document provides detailed wiring instructions for the Real-Time Energy Meter project.

## Pinout Diagram

### ESP32 DevKit V1 Pin Layout

```
        +-------------------+
        |      USB          |
        |      [PWR]        |
    GND | [GND]      [3.3V] | 3.3V
    Vin | [VIN]      [EN ]  | 
 GPIO36 | [VP  ]      [SVP]| GPIO39
 GPIO39 | [VN  ]      [SVN]| GPIO38
 GPIO34 | [D34]      [D32]| GPIO32
 GPIO35 | [D35]      [D33]| GPIO33
 GPIO25 | [D25]      [D26]| GPIO26
 GPIO26 | [D26]      [D27]| GPIO27
 GPIO14 | [D14]      [D25]| GPIO25
 GPIO12 | [D12]      [D23]| GPIO23
 GPIO13 | [D13]      [D22]| GPIO22  <-- SCL
 GPIO9  | [D9 ]      [D19]| GPIO19  <-- MISO
 GPIO10 | [D10]      [D21]| GPIO21  <-- SDA
 GPIO11 | [D11]      [D17]| GPIO17  <-- TX0
 GPIO6  | [D6 ]      [D16]| GPIO16  <-- RX0
 GPIO7  | [D7 ]      [D4 ]| GPIO4
 GPIO8  | [D8 ]      [D2 ]| GPIO2
        | [CMD]      [D15]| GPIO15
        | [CLK]      [D13]| GPIO13  <-- MOSI
        +-------------------+
              |        |
             GND      3.3V
```

## Sensor Connections

### Current Sensor (SCT-013-000)

**GPIO34 (ADC1_CH6)**

```
SCT-013-000 Pinout:
    Yellow (Signal) --------[33Ω Resistor]-------- GPIO34
                                   |
                                  [10μF Cap]
                                   |
                                  GND
    Black (Ground) ------------------------------ GND
```

**Important Notes:**
- The 33Ω burden resistor is crucial for proper operation
- Capacitor provides filtering for stable readings
- Never connect/disconnect while AC power is on
- The yellow wire is the signal output

### Voltage Sensor (ZMPT101B)

**GPIO35 (ADC1_CH7)**

```
ZMPT101B Module Pinout:
    VCC (5V) ----------------- 5V
    GND ---------------------- GND
    Vout -------------------- GPIO35
    (AC Input connected to transformer)
```

**AC Voltage Connection (use transformer for isolation):**

```
AC Line (Live) -----+
                   |
            [9V AC-AC Transformer]
                   |
    Secondary + ----+------------------ ZMPT101B AC Input
                   |
    Secondary - ----+------------------ GND
```

### OLED Display (SSD1306)

**I2C Connection (GPIO21 = SDA, GPIO22 = SCL)**

```
SSD1306 Pinout:
    VCC -------------------- 3.3V
    GND -------------------- GND
    SCL -------------------- GPIO22
    SDA -------------------- GPIO21
```

**I2C Address:**
- Default: 0x3C
- Alternative: 0x3D (rare)

### Complete Wiring Table

| Component | ESP32 Pin | Purpose |
|-----------|-----------|---------|
| SCT-013 Yellow | GPIO34 | Current measurement (ADC) |
| ZMPT101B Vout | GPIO35 | Voltage measurement (ADC) |
| Display SDA | GPIO21 | I2C data |
| Display SCL | GPIO22 | I2C clock |
| Display VCC | 3.3V | Power |
| Display GND | GND | Ground |
| Buzzer (optional) | GPIO25 | Audio alerts |
| Mode Button (optional) | GPIO0 | Display mode switch |

## Breadboard Layout

### Recommended Layout

```
                    ┌─────────────────────────┐
                    │     ESP32 DevKit V1      │
                    │                         │
                    │  GPIO34 ───────┬────────│
                    │  GPIO35 ───────┤────────│
                    │  GPIO21 ───────┼────────│
                    │  GPIO22 ───────┼────────│
                    │  3.3V  ────────┼────────│
                    │  GND   ────────┼────────│
                    │  GPIO25 ───────┼────────│
                    └────────────────┼────────┘
                                     │
          ┌─────────────────────────┼─────────────────────────┐
          │                         │                         │
          │  ┌─────────────┐        │         ┌─────────────┐ │
          │  │   SCT-013   │        │         │  ZMPT101B   │ │
          │  │   000       │        │         │             │ │
          │  │             │        │         │             │ │
          │  │  Yellow ────┼────────┼─────────┼──── Vout    │ │
          │  │  Black ─────┼────────┼─────────┼──── GND     │ │
          │  └─────────────┘        │         └─────────────┘ │
          │                         │                         │
          │                         │                         │
          │  ┌─────────────┐        │         ┌─────────────┐ │
          │  │  33Ω       │        │         │   9V AC     │ │
          │  │  Resistor  │        │         │ Transformer │ │
          │  │             │        │         │             │ │
          │  └─────────────┘        │         └─────────────┘ │
          │                         │                         │
          │  ┌─────────────┐        │                         │
          │  │  10µF      │        │                         │
          │  │  Capacitor │        │                         │
          │  │             │        │                         │
          │  └─────────────┘        │                         │
          │                         │                         │
          │  ┌─────────────┐        │                         │
          │  │ SSD1306    │        │                         │
          │  │  Display   │        │                         │
          │  │             │        │                         │
          │  │  VCC ──3.3V │        │                         │
          │  │  GND ──GND  │        │                         │
          │  │  SCL ──GPIO22       │                         │
          │  │  SDA ──GPIO21       │                         │
          │  └─────────────┘        │                         │
          │                         │                         │
          └─────────────────────────┴─────────────────────────┘
```

## Step-by-Step Wiring Instructions

### Step 1: Prepare the Current Sensor Circuit

1. Connect a 33Ω resistor between GPIO34 and GND
2. Connect a 10µF capacitor between GPIO34 and GND (polarized, negative to GND)
3. The yellow wire of SCT-013-000 goes to GPIO34
4. The black wire of SCT-013-000 goes to GND

### Step 2: Prepare the Voltage Sensor Circuit

1. Connect the ZMPT101B Vout to GPIO35
2. Connect ZMPT101B GND to ESP32 GND
3. Connect ZMPT101B VCC to 5V (if using 5V version) or 3.3V (if using 3.3V version)
4. Connect AC voltage through a proper isolation transformer

### Step 3: Connect the Display

1. Connect SSD1306 VCC to ESP32 3.3V
2. Connect SSD1306 GND to ESP32 GND
3. Connect SSD1306 SDA to GPIO21
4. Connect SSD1306 SCL to GPIO22

### Step 4: Optional Components

**Buzzer (for alerts):**
- Buzzer positive → GPIO25
- Buzzer negative → GND

**Mode Button:**
- One terminal → GPIO0
- Other terminal → GND

## Testing Connections

### Voltage Check

1. With ESP32 powered but AC disconnected:
   - Check 3.3V on display VCC
   - Check 5V if using 5V display
   - Verify all GND connections

2. With ESP32 powered and AC connected:
   - GPIO34 should read ~0V (no load)
   - GPIO35 should read ~1.5V (half of 3.3V for 230V system)

### Code Verification

Upload a simple test sketch to verify:

```cpp
void setup() {
    Serial.begin(115200);
    analogReadResolution(12);
}

void loop() {
    int currentValue = analogRead(34);
    int voltageValue = analogRead(35);
    
    Serial.print("Current: ");
    Serial.println(currentValue);
    Serial.print("Voltage: ");
    Serial.println(voltageValue);
    
    delay(1000);
}
```

## Common Wiring Issues

| Issue | Cause | Solution |
|-------|-------|----------|
| No current reading | Sensor not closed | Close SCT-013 clamp |
| Random values | Floating ADC pin | Add pull-down resistor |
| Wrong voltage | ADC reference issue | Check analogReadResolution |
| Display blank | Wrong I2C address | Check address in code |
| WiFi not working | Wrong credentials | Verify WiFi settings |
| Fuse blowing | Short circuit | Check all connections |

## Safety Checklist

⚠️ **Before powering on:**

- [ ] All GND connections are secure
- [ ] No loose wires
- [ ] Current sensor clamp is closed
- [ ] Voltage transformer is connected properly
- [ ] Components are not overheating
- [ ] No exposed mains connections
- [ ] Proper ventilation for ESP32

