/*
 * ToxAlert TN - Real Hardware Sentinel Node Firmware (ESP32 + MQ-135 + LCD 1602 I2C)
 * Target: ESP32 DevKit V1 / DevKitC (Physical Prototype)
 * Compatible Dashboard: dashboard/index.html & dashboard.html (HiveMQ MQTT)
 *
 * EXACT HARDWARE WIRING:
 *   - MQ-135 VCC   -> ESP32 VIN (5V)
 *   - MQ-135 GND   -> ESP32 GND
 *   - MQ-135 AO    -> Voltage Divider (R1 = 10 kOhm to AO, R2 = 20 kOhm to GND) -> GPIO 34
 *   - Green LED    -> 220 Ohm -> GPIO 25  (LCD: "STATE: SAFE")
 *   - Yellow LED   -> 220 Ohm -> GPIO 26  (LCD: "STATE: WATCH")
 *   - Red LED      -> 220 Ohm -> GPIO 27  (LCD: "STATE: DANGER!")
 *   - Buzzer (+)   -> GPIO 19, (-) -> GND   (High-pitch 2.7/3.1 kHz alarm in DANGER!)
 *   - LCD 1602 I2C -> GND -> GND, VCC -> 5V (VIN), SDA -> GPIO 21, SCL -> GPIO 22
 *
 * BEFORE FLASHING:
 *   1. Replace WIFI_SSID and WIFI_PASS below with your Wi-Fi or Phone Hotspot credentials.
 *   2. Install Arduino Libraries:
 *        - PubSubClient (by Nick O'Leary)
 *        - LiquidCrystal I2C (by Frank de Brabander)
 *   3. Note: If LCD backlight is ON with no letters, turn the small blue screw on
 *      the back of the LCD I2C backpack slowly until text appears clearly!
 */

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ===================== 1. USER CONFIGURATION =====================
const char* WIFI_SSID   = "YOUR_WIFI_NAME";      // <-- Change to your Wi-Fi / Hotspot
const char* WIFI_PASS   = "YOUR_WIFI_PASSWORD";  // <-- Change to your Wi-Fi Password

const char* MQTT_HOST   = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "toxalert/tunisia/sector_b";
const char* NODE_ID     = "SENTINEL_01";
const float NODE_LAT    = 33.9145f;
const float NODE_LON    = 10.0880f;

// ===================== 2. HARDWARE PINS ==========================
#define PIN_GAS_ADC       34   // MQ-135 AO via 10k/20k voltage divider (0-3.33V safe)
#define PIN_LED_SAFE      25   // Green LED (via 220 Ohm to GND) -> SAFE
#define PIN_LED_WATCH     26   // Yellow LED (via 220 Ohm to GND) -> WATCH
#define PIN_LED_ALARM     27   // Red LED (via 220 Ohm to GND) -> DANGER
#define PIN_SDA           21   // LCD 1602 I2C SDA
#define PIN_SCL           22   // LCD 1602 I2C SCL

// High-frequency acoustic alarm settings (change PIN_BUZZER if wired to another GPIO)
#define ENABLE_BUZZER     true
#define PIN_BUZZER        19    // Buzzer (+) -> GPIO 19, (-) -> GND
#define BUZZER_IS_ACTIVE  false // false = passive piezo (2.7/3.1 kHz), true = active DC buzzer
#define BUZZER_FREQ_HIGH  2700  // Primary resonant frequency (Hz) for loud piezo sound
#define BUZZER_FREQ_ALT   3100  // Secondary high-pitch sweep frequency (Hz)

// ===================== 3. TUNING & THRESHOLDS ====================
#define FILTER_WINDOW     5
#define WARMUP_SECONDS    8    // Short warm-up before locking clean baseline
#define THRESHOLD_WATCH   250  // ADC counts above baseline -> WATCH (Yellow)
#define THRESHOLD_ALARM   700  // ADC counts above baseline -> DANGER (Red)
#define HYSTERESIS_CYCLES 3

enum NodeState {
    STATE_NORMAL = 0,
    STATE_WATCH  = 1,
    STATE_ALARM  = 2
};

NodeState state = STATE_NORMAL;
float baseline = 500.0f;
int recoveryTicks = 0;
uint32_t lastTx = 0;
uint32_t lastLcdRefresh = 0;
uint32_t lastMqttAttempt = 0;
uint32_t lastWifiAttempt = 0;
uint32_t lastSirenToggle = 0;
bool sirenHighPhase = false;
bool buzzerRunning = false;

LiquidCrystal_I2C* lcd = nullptr;
WiFiClient netClient;
PubSubClient mqtt(netClient);

uint8_t detectLcdAddress() {
    uint8_t foundAddr = 0;
    Serial.println("[i2c] Scanning I2C bus on SDA=21, SCL=22...");
    for (uint8_t addr = 0x03; addr <= 0x77; ++addr) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission();
        if (err == 0) {
            Serial.print("[i2c] Found device at 0x");
            if (addr < 16) Serial.print("0");
            Serial.println(addr, HEX);
            if (foundAddr == 0 || addr == 0x27 || addr == 0x3F) {
                foundAddr = addr;
            }
        }
    }
    if (foundAddr == 0) {
        Serial.println("[i2c] WARNING: No I2C device found! Check SDA(21), SCL(22), VCC(5V), GND.");
        foundAddr = 0x27; // Default fallback
    }
    return foundAddr;
}

int readFilteredGas() {
    int samples[FILTER_WINDOW];
    for (int i = 0; i < FILTER_WINDOW; ++i) {
        samples[i] = analogRead(PIN_GAS_ADC);
        delayMicroseconds(100);
    }

    // Insertion sort to pick median value (rejects ADC spikes)
    for (int i = 1; i < FILTER_WINDOW; ++i) {
        int key = samples[i];
        int j = i - 1;
        while (j >= 0 && samples[j] > key) {
            samples[j + 1] = samples[j];
            --j;
        }
        samples[j + 1] = key;
    }
    return samples[FILTER_WINDOW / 2];
}

void setIndicators(NodeState s) {
    digitalWrite(PIN_LED_SAFE,  s == STATE_NORMAL ? HIGH : LOW); // Green = SAFE
    digitalWrite(PIN_LED_WATCH, s == STATE_WATCH  ? HIGH : LOW); // Yellow = WATCH
    digitalWrite(PIN_LED_ALARM, s == STATE_ALARM  ? HIGH : LOW); // Red = DANGER

#if ENABLE_BUZZER
    if (s == STATE_ALARM) {
#if BUZZER_IS_ACTIVE
        if (!buzzerRunning) {
            digitalWrite(PIN_BUZZER, HIGH);
            buzzerRunning = true;
        }
#else
        uint32_t now = millis();
        if (!buzzerRunning || (now - lastSirenToggle >= 240)) {
            sirenHighPhase = buzzerRunning ? !sirenHighPhase : true;
            tone(PIN_BUZZER, sirenHighPhase ? BUZZER_FREQ_HIGH : BUZZER_FREQ_ALT);
            lastSirenToggle = now;
            buzzerRunning = true;
        }
#endif
    } else if (buzzerRunning) {
        noTone(PIN_BUZZER);
        digitalWrite(PIN_BUZZER, LOW);
        buzzerRunning = false;
        sirenHighPhase = false;
    }
#endif
}

void lcdPrintRow(uint8_t row, const char* text) {
    if (!lcd) return;
    char padded[17];
    snprintf(padded, sizeof(padded), "%-16.16s", text);
    lcd->setCursor(0, row);
    lcd->print(padded);
}

void updateLcdDisplay(int raw, float excess, NodeState s, bool forceClear) {
    if (!lcd) return;
    if (forceClear) {
        lcd->clear();
        delay(2);
    }

    char line1[17];
    char line2[17];

    // Line 1: State explicitly synchronized with Green / Yellow / Red LEDs
    if (s == STATE_NORMAL) {
        snprintf(line1, sizeof(line1), "STATE: SAFE     ");
    } else if (s == STATE_WATCH) {
        snprintf(line1, sizeof(line1), "STATE: WATCH    ");
    } else {
        snprintf(line1, sizeof(line1), "STATE: DANGER!  ");
    }

    // Line 2: Gas ADC value + Network link status (16 chars max)
    const char* netStr = (WiFi.status() != WL_CONNECTED) ? "OFF" :
                         (mqtt.connected() ? "OK " : "...");
    snprintf(line2, sizeof(line2), "ADC:%4d NET:%-3.3s", raw, netStr);

    lcdPrintRow(0, line1);
    lcdPrintRow(1, line2);
}

void connectWiFiStep() {
    if (WiFi.status() == WL_CONNECTED) return;
    if (millis() - lastWifiAttempt < 5000 && lastWifiAttempt != 0) return;

    lastWifiAttempt = millis();
    Serial.print("[net] connecting to ");
    Serial.println(WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
}

void checkMqttStep() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (mqtt.connected()) {
        mqtt.loop();
        return;
    }
    if (millis() - lastMqttAttempt < 5000 && lastMqttAttempt != 0) return;

    lastMqttAttempt = millis();
    char cid[32];
    snprintf(cid, sizeof(cid), "tox-real-%04X", (uint16_t)random(0xFFFF));
    if (mqtt.connect(cid)) {
        Serial.println("[mqtt] connected to HiveMQ");
    } else {
        Serial.print("[mqtt] connect failed rc=");
        Serial.println(mqtt.state());
    }
}

void sendTelemetry(int raw, float base, NodeState s) {
    if (!mqtt.connected()) return;

    // Dashboard expects NORMAL, WATCH, or ALARM
    const char* strState = (s == STATE_NORMAL) ? "NORMAL" :
                           (s == STATE_WATCH)  ? "WATCH"  : "ALARM";

    char buf[192];
    snprintf(buf, sizeof(buf),
             "{\"node\":\"%s\",\"lat\":%.4f,\"lon\":%.4f,\"state\":\"%s\",\"raw\":%d,\"baseline\":%.1f,\"excess\":%d}",
             NODE_ID, NODE_LAT, NODE_LON, strState, raw, base, (int)(raw - base));

    mqtt.publish(MQTT_TOPIC, buf);
    Serial.print("[tx] ");
    Serial.println(buf);
}

void calibrateBaselineWithWarmup() {
    for (int sec = WARMUP_SECONDS; sec > 0; --sec) {
        int val = readFilteredGas();
        char l1[17], l2[17];
        snprintf(l1, sizeof(l1), "ToxAlert TN Init");
        snprintf(l2, sizeof(l2), "Warm:%2ds ADC:%4d", sec, val);
        lcdPrintRow(0, l1);
        lcdPrintRow(1, l2);

        Serial.print("[init] warmup ");
        Serial.print(sec);
        Serial.print("s raw=");
        Serial.println(val);
        delay(1000);
    }

    // Average 20 clean samples to establish initial adaptive baseline
    long sum = 0;
    for (int i = 0; i < 20; ++i) {
        sum += readFilteredGas();
        delay(25);
    }
    baseline = (float)sum / 20.0f;
    Serial.print("[init] baseline locked at ");
    Serial.println(baseline);
}

void setup() {
    Serial.begin(115200);
    delay(200);
    analogReadResolution(12);

    pinMode(PIN_LED_SAFE, OUTPUT);
    pinMode(PIN_LED_WATCH, OUTPUT);
    pinMode(PIN_LED_ALARM, OUTPUT);
#if ENABLE_BUZZER
    pinMode(PIN_BUZZER, OUTPUT);
#endif

    // Initialize ESP32 I2C at reliable 100 kHz for jumper wires
    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(100000);
    delay(50);

    uint8_t lcdAddr = detectLcdAddress();
    Serial.print("[lcd] Using I2C address: 0x");
    Serial.println(lcdAddr, HEX);

    lcd = new LiquidCrystal_I2C(lcdAddr, 16, 2);
    lcd->init();
    delay(50);
    // Re-ensure ESP32 I2C pins remain bound in case library called Wire.begin()
    Wire.begin(PIN_SDA, PIN_SCL);
    Wire.setClock(100000);
    lcd->backlight();
    lcd->clear();
    delay(10);

    // Immediate LCD boot test message + brief high-frequency buzzer chirp check
    lcdPrintRow(0, "ToxAlert TN Ready");
    lcdPrintRow(1, "Booting Sensor..");
#if ENABLE_BUZZER
    digitalWrite(PIN_BUZZER, LOW);
#if BUZZER_IS_ACTIVE
    digitalWrite(PIN_BUZZER, HIGH);
    delay(120);
    digitalWrite(PIN_BUZZER, LOW);
#else
    tone(PIN_BUZZER, BUZZER_FREQ_HIGH);
    delay(120);
    noTone(PIN_BUZZER);
#endif
#endif
    delay(1100);

    setIndicators(STATE_NORMAL);
    connectWiFiStep();
    mqtt.setServer(MQTT_HOST, MQTT_PORT);

    calibrateBaselineWithWarmup();
    updateLcdDisplay((int)baseline, 0.0f, state, true);
}

void loop() {
    // Non-blocking connectivity (offline-first: local LEDs/LCD never freeze)
    connectWiFiStep();
    checkMqttStep();

    int raw = readFilteredGas();
    float excess = (float)raw - baseline;
    NodeState nextState = state;

    switch (state) {
        case STATE_NORMAL:
            baseline = (0.998f * baseline) + (0.002f * (float)raw);
            if (excess > THRESHOLD_ALARM) {
                nextState = STATE_ALARM;
            } else if (excess > THRESHOLD_WATCH) {
                nextState = STATE_WATCH;
            }
            recoveryTicks = 0;
            break;

        case STATE_WATCH:
            if (excess > THRESHOLD_ALARM) {
                nextState = STATE_ALARM;
                recoveryTicks = 0;
            } else if (excess < THRESHOLD_WATCH) {
                if (++recoveryTicks >= HYSTERESIS_CYCLES) {
                    nextState = STATE_NORMAL;
                    recoveryTicks = 0;
                }
            } else {
                recoveryTicks = 0;
            }
            break;

        case STATE_ALARM:
            if (excess < (THRESHOLD_ALARM - 150)) {
                if (++recoveryTicks >= HYSTERESIS_CYCLES) {
                    nextState = STATE_WATCH;
                    recoveryTicks = 0;
                }
            } else {
                recoveryTicks = 0;
            }
            break;
    }

    bool stateChanged = (nextState != state);
    state = nextState;
    setIndicators(state);

    if (stateChanged || (millis() - lastLcdRefresh >= 350)) {
        updateLcdDisplay(raw, excess, state, stateChanged);
        lastLcdRefresh = millis();
    }

    uint32_t interval = (state == STATE_NORMAL) ? 2000 : 800;
    if (stateChanged || (millis() - lastTx >= interval)) {
        sendTelemetry(raw, baseline, state);
        lastTx = millis();
    }

    delay(20);
}
