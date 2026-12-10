/*
 * ToxAlert TN - Sentinel Node Firmware
 * Target: ESP32 DevKit V1
 * Subsystem: Ambient Air Screening & Local Acoustic Signaling
 */

#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

#define PIN_GAS_ADC       34
#define PIN_LED_SAFE      16
#define PIN_LED_WATCH     17
#define PIN_LED_ALARM     18
#define PIN_BUZZER        19

#define FILTER_WINDOW     5
#define THRESHOLD_WATCH   250
#define THRESHOLD_ALARM   700
#define HYSTERESIS_CYCLES 3
#define BUZZER_FREQ_HIGH  2700
#define BUZZER_FREQ_ALT   3100

const float NODE_LAT    = 33.9145f;
const float NODE_LON    = 10.0880f;
const char* WIFI_SSID   = "Wokwi-GUEST";
const char* WIFI_PASS   = "";
const char* MQTT_HOST   = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "toxalert/tunisia/sector_b";
const char* NODE_ID     = "SENTINEL_01";

enum NodeState {
    STATE_NORMAL = 0,
    STATE_WATCH  = 1,
    STATE_ALARM  = 2
};

NodeState state = STATE_NORMAL;
float baseline = 500.0f;
int recoveryTicks = 0;
uint32_t lastTx = 0;
uint32_t lastSirenToggle = 0;
bool sirenHighPhase = false;
bool buzzerRunning = false;

WiFiClient netClient;
PubSubClient mqtt(netClient);

int readFilteredGas() {
    int samples[FILTER_WINDOW];
    for (int i = 0; i < FILTER_WINDOW; ++i) {
        samples[i] = analogRead(PIN_GAS_ADC);
        delayMicroseconds(50);
    }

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
    digitalWrite(PIN_LED_SAFE,  s == STATE_NORMAL ? HIGH : LOW);
    digitalWrite(PIN_LED_WATCH, s == STATE_WATCH  ? HIGH : LOW);
    digitalWrite(PIN_LED_ALARM, s == STATE_ALARM  ? HIGH : LOW);

    if (s == STATE_ALARM) {
        uint32_t now = millis();
        if (!buzzerRunning || (now - lastSirenToggle >= 240)) {
            sirenHighPhase = buzzerRunning ? !sirenHighPhase : true;
            tone(PIN_BUZZER, sirenHighPhase ? BUZZER_FREQ_HIGH : BUZZER_FREQ_ALT);
            lastSirenToggle = now;
            buzzerRunning = true;
        }
    } else if (buzzerRunning) {
        noTone(PIN_BUZZER);
        buzzerRunning = false;
        sirenHighPhase = false;
    }
}

void connectWiFi() {
    Serial.print("[net] connecting to ");
    Serial.println(WIFI_SSID);
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    int retries = 0;
    while (WiFi.status() != WL_CONNECTED && retries < 20) {
        delay(200);
        Serial.print('.');
        retries++;
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("[net] ip: ");
        Serial.println(WiFi.localIP());
    }
}

void checkMqtt() {
    if (mqtt.connected()) return;

    char cid[32];
    snprintf(cid, sizeof(cid), "tox-snt-%04X", (uint16_t)random(0xFFFF));
    if (mqtt.connect(cid)) {
        Serial.println("[mqtt] connected");
    }
}

void sendTelemetry(int raw, float base, NodeState s) {
    if (!mqtt.connected()) return;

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

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);

    pinMode(PIN_LED_SAFE, OUTPUT);
    pinMode(PIN_LED_WATCH, OUTPUT);
    pinMode(PIN_LED_ALARM, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    baseline = (float)analogRead(PIN_GAS_ADC);
    setIndicators(state);

    connectWiFi();
    mqtt.setServer(MQTT_HOST, MQTT_PORT);
    checkMqtt();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    } else {
        checkMqtt();
        mqtt.loop();
    }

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

    uint32_t interval = (state == STATE_NORMAL) ? 2500 : 800;
    if (stateChanged || (millis() - lastTx >= interval)) {
        sendTelemetry(raw, baseline, state);
        lastTx = millis();
    }

    delay(15);
}
