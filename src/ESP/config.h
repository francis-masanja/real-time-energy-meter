#ifndef CONFIG_H
#define CONFIG_H

// ============================================
// Hardware Configuration
// ============================================

// Pin Definitions
#define PIN_CURRENT_SENSOR    34      // ADC1 Channel 6 (GPIO34)
#define PIN_VOLTAGE_SENSOR    35      // ADC1 Channel 7 (GPIO35)
#define PIN_DISPLAY_SDA       21      // I2C SDA
#define PIN_DISPLAY_SCL       22      // I2C SCL

// I2C Display Configuration
#define DISPLAY_ADDRESS       0x3C    // SSD1306 I2C address
#define DISPLAY_WIDTH         128
#define DISPLAY_HEIGHT        64

// ============================================
// Calibration Constants
// ============================================

// SCT-013-000 Current Sensor Calibration
// Typical calibration: 60.6 for 100A/50mA sensor
// Formula: Calibration = (100A * 1000) / (50mA * Burden_Resistance)
// For 62Ω burden: (100000) / (50 * 62) = 32.26
// Use higher value for better accuracy
#define CURRENT_CALIBRATION   60.6f

// ZMPT101B Voltage Sensor Calibration
// Typical calibration: 420.0 for 230V systems
// Adjust based on your voltage transformer ratio
#define VOLTAGE_CALIBRATION   420.0f

// Burden Resistor Value (Ω)
// Most SCT-013-000 use 62Ω burden resistor
#define BURDEN_RESISTOR       62.0f

// ============================================
// Measurement Settings
// ============================================

// ADC Settings
#define ADC_BITS              12
#define ADC_MAX_VALUE         4095.0f

// Sampling Settings
#define SAMPLES_PER_CYCLE     1480    // Approx 1000 samples/sec at 50Hz
#define NUMBER_OF_SAMPLES     2000    // Total samples per reading
#define DELAY_BETWEEN_READINGS 1000   // ms

// Filtering Settings
#define FILTER_ALPHA          0.1f    // Low-pass filter coefficient
#define FILTER_ENABLED        true

// ============================================
// WiFi Configuration
// ============================================

#define WIFI_HOSTNAME         "EnergyMeter"
#define WIFI_RECONNECT_DELAY  5000    // ms between reconnection attempts
#define WIFI_MAX_ATTEMPTS     10

// ============================================
// MQTT Configuration
// ============================================

#define MQTT_ENABLED          true
#define MQTT_SERVER           "mqtt://your-broker.com"
#define MQTT_PORT             1883
#define MQTT_USER             "username"
#define MQTT_PASS             "password"
#define MQTT_CLIENT_ID        "energy-meter-esp32"
#define MQTT_TOPIC_BASE       "home/energy/meter"
#define MQTT_QOS              1
#define MQTT_RETAIN           false
#define MQTT_KEEPALIVE        60
#define MQTT_RECONNECT_DELAY  5000

// MQTT Topics
#define MQTT_TOPIC_POWER      MQTT_TOPIC_BASE "/power"
#define MQTT_TOPIC_CURRENT    MQTT_TOPIC_BASE "/current"
#define MQTT_TOPIC_VOLTAGE    MQTT_TOPIC_BASE "/voltage"
#define MQTT_TOPIC_ENERGY     MQTT_TOPIC_BASE "/energy"
#define MQTT_TOPIC_COST       MQTT_TOPIC_BASE "/cost"
#define MQTT_TOPIC_ALERT      MQTT_TOPIC_BASE "/alert"
#define MQTT_TOPIC_STATUS     MQTT_TOPIC_BASE "/status"

// ============================================
// Web Server Configuration
// ============================================

#define WEB_SERVER_PORT       80
#define WEB_UPDATE_INTERVAL   2000    // ms between auto-refreshes

// ============================================
// Energy & Cost Settings
// ============================================

// Electricity tariff (adjust to your rate)
#define TARIFF_PER_KWH        0.15f   // $0.15 per kWh (adjust as needed)
#define DAILY_BUDGET          5.00f   // $5.00 daily budget
#define MONTHLY_BUDGET        150.00f // $150.00 monthly budget

// Energy calculation
#define WATTS_TO_KW           0.001f
#define SECONDS_TO_HOURS      0.000277778f
#define WS_TO_KWH             0.000000277778f

// ============================================
// Threshold Settings
// ============================================

#define MAX_POWER_THRESHOLD   5000.0f // 5kW warning
#define MAX_CURRENT_THRESHOLD 20.0f   // 20A warning
#define MIN_VOLTAGE_THRESHOLD 200.0f  // 200V minimum
#define MAX_VOLTAGE_THRESHOLD 250.0f  // 250V maximum
#define POWER_FACTOR_THRESHOLD 0.7f   // Low power factor warning

// ============================================
// Alert Settings
// ============================================

#define ALERTS_ENABLED        true
#define ALERT_COOLDOWN        60000   // ms between alerts
#define BUZZER_PIN            25      // Optional buzzer pin

// ============================================
// Data Logging Settings
// ============================================

#define DATA_LOGGING_ENABLED  true
#define DATA_LOG_INTERVAL     60000   // ms between data points
#define DATA_LOG_SIZE         1000    // Number of data points to store
#define DATA_SEND_INTERVAL    30000   // ms between MQTT updates

// ============================================
// Display Settings
// ============================================

#define DISPLAY_UPDATE_INTERVAL 1000  // ms between display updates
#define DISPLAY_ROTATION        0     // 0, 1, 2, 3 for SSD1306

// ============================================
// Debug Settings
// ============================================

#define DEBUG_ENABLED         true
#define DEBUG_SERIAL_SPEED    115200
#define DEBUG_LEVEL           4       // 0=ERROR, 1=WARN, 2=INFO, 3=DEBUG, 4=VERBOSE

// ============================================
// Version Information
// ============================================

#define VERSION_MAJOR         1
#define VERSION_MINOR         0
#define VERSION_PATCH         0
#define VERSION_STRING        "1.0.0"

#endif // CONFIG_H

