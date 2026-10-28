#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>

// --- Pin Definitions ---
#define GAS_ADC_PIN       34
#define LED_SAFE_PIN      16    // Green LED: Normal / Safe
#define LED_WATCH_PIN     17    // Yellow LED: Watch / Caution
#define LED_ALARM_PIN     18    // Red LED: Alarm / Danger
#define BUZZER_PIN        19    // Piezo Siren

// --- Responsive Sensitivity Tuning ---
#define SAMPLE_WINDOW     5
#define WATCH_DELTA       250   // Sensitive: quick transition to WATCH
#define ALARM_DELTA       700   // Responsive: triggers ALARM smoothly
#define HYSTERESIS_COUNT  3     // Fast recovery once gas clears

// --- GPS & Cloud Telemetry (Gabes Chemical Complex, Tunisia) ---
const float NODE_LAT      = 33.9145f;
const float NODE_LON      = 10.0880f;
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASS     = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "toxalert/tunisia/sector_b";
const char* NODE_ID       = "SENTINEL_01";

enum class SystemState { NORMAL, WATCH, ALARM };
SystemState currentState = SystemState::NORMAL;

float runningBaseline = 500.0f;
int clearRecoveryCounter = 0;
unsigned long lastMqttPublish = 0;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

// Rapid 5-sample median filter to reject electrical ADC spikes
int getMedianSample() {
    int buffer[SAMPLE_WINDOW];
    for (int i = 0; i < SAMPLE_WINDOW; i++) {
        buffer[i] = analogRead(GAS_ADC_PIN);
        delayMicroseconds(50);
    }
    // Insertion sort
    for (int i = 1; i < SAMPLE_WINDOW; i++) {
        int key = buffer[i];
        int j = i - 1;
        while (j >= 0 && buffer[j] > key) {
            buffer[j + 1] = buffer[j];
            j--;
        }
        buffer[j + 1] = key;
    }
    return buffer[SAMPLE_WINDOW / 2];
}

// Ultra-fast hardware output update
void applyIndicators(SystemState state) {
    digitalWrite(LED_SAFE_PIN,  state == SystemState::NORMAL ? HIGH : LOW);
    digitalWrite(LED_WATCH_PIN, state == SystemState::WATCH  ? HIGH : LOW);
    digitalWrite(LED_ALARM_PIN, state == SystemState::ALARM  ? HIGH : LOW);

    if (state == SystemState::ALARM) {
        tone(BUZZER_PIN, 950);
    } else {
        noTone(BUZZER_PIN);
    }
}

void connectWiFi() {
    Serial.print(F("[WIFI] Connecting to Wokwi-GUEST"));
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 15) {
        delay(200);
        Serial.print('.');
        attempts++;
    }
    if (WiFi.status() == WL_CONNECTED) {
        Serial.println(F("\n[WIFI] Connected!"));
    }
}

void ensureMQTT() {
    if (!mqttClient.connected()) {
        String clientId = String("ToxAlert-") + String(random(0xffff), HEX);
        if (mqttClient.connect(clientId.c_str())) {
            Serial.println(F("[MQTT] Cloud Sync Active!"));
        }
    }
}

void publishTelemetry(int rawGas, float baseline, SystemState state) {
    if (!mqttClient.connected()) return;

    const char* stateStr = (state == SystemState::NORMAL) ? "NORMAL" :
                           (state == SystemState::WATCH)  ? "WATCH"  : "ALARM";

    char payload[220];
    snprintf(payload, sizeof(payload),
             "{\"node\":\"%s\",\"lat\":%.4f,\"lon\":%.4f,\"state\":\"%s\",\"raw\":%d,\"baseline\":%.1f,\"excess\":%d}",
             NODE_ID, NODE_LAT, NODE_LON, stateStr, rawGas, baseline, (int)(rawGas - baseline));

    mqttClient.publish(MQTT_TOPIC, payload);
    Serial.printf("[TX] %s\n", payload);
}

void setup() {
    Serial.begin(115200);
    analogReadResolution(12);

    pinMode(LED_SAFE_PIN, OUTPUT);
    pinMode(LED_WATCH_PIN, OUTPUT);
    pinMode(LED_ALARM_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    runningBaseline = (float)analogRead(GAS_ADC_PIN);
    applyIndicators(currentState);

    Serial.println(F("\n--- ToxAlert TN High-Speed Sentinel Node ---"));
    connectWiFi();
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    ensureMQTT();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    } else {
        ensureMQTT();
        mqttClient.loop();
    }

    // 1. Instant Signal Acquisition
    int currentSample = getMedianSample();
    float excess = (float)currentSample - runningBaseline;
    SystemState nextState = currentState;

    // 2. High-Speed Decision Engine
    switch (currentState) {
        case SystemState::NORMAL:
            // Slow adaptive baseline tracking only when safe
            runningBaseline = (0.998f * runningBaseline) + (0.002f * (float)currentSample);

            if (excess > ALARM_DELTA) {
                nextState = SystemState::ALARM;
            } else if (excess > WATCH_DELTA) {
                nextState = SystemState::WATCH;
            }
            clearRecoveryCounter = 0;
            break;

        case SystemState::WATCH:
            if (excess > ALARM_DELTA) {
                nextState = SystemState::ALARM;
                clearRecoveryCounter = 0;
            } else if (excess < WATCH_DELTA) {
                if (++clearRecoveryCounter >= HYSTERESIS_COUNT) {
                    nextState = SystemState::NORMAL;
                    clearRecoveryCounter = 0;
                }
            } else {
                clearRecoveryCounter = 0;
            }
            break;

        case SystemState::ALARM:
            if (excess < (ALARM_DELTA - 150)) {
                if (++clearRecoveryCounter >= HYSTERESIS_COUNT) {
                    nextState = SystemState::WATCH;
                    clearRecoveryCounter = 0;
                }
            } else {
                clearRecoveryCounter = 0;
            }
            break;
    }

    // 3. Instantaneous LED & Siren update (Zero lag)
    bool stateChanged = (nextState != currentState);
    currentState = nextState;
    applyIndicators(currentState);

    // 4. Non-blocking Telemetry Dispatch
    unsigned long interval = (currentState == SystemState::NORMAL) ? 2500 : 800;
    if (stateChanged || (millis() - lastMqttPublish >= interval)) {
        publishTelemetry(currentSample, runningBaseline, currentState);
        lastMqttPublish = millis();
    }

    delay(15);
}
