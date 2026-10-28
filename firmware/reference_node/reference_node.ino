#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- Pin Definitions ---
#define GAS_ADC_PIN       34
#define LED_STROBE_PIN    18
#define BUZZER_PIN        19

// --- OLED Display (I2C) ---
#define SCREEN_WIDTH      128
#define SCREEN_HEIGHT     64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- Sensitivity ---
#define SAMPLE_WINDOW     5
#define WATCH_DELTA       250
#define ALARM_DELTA       700
#define HYSTERESIS_COUNT  3

// --- GPS & Network (Reference Node at Factory Gate) ---
const float NODE_LAT      = 33.9100f;
const float NODE_LON      = 10.0820f;
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASS     = "";
const char* MQTT_BROKER   = "broker.hivemq.com";
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "toxalert/tunisia/sector_b";
const char* NODE_ID       = "REFERENCE_01";

enum class SystemState { NORMAL, WATCH, ALARM };
SystemState currentState = SystemState::NORMAL;

float runningBaseline = 500.0f;
int clearRecoveryCounter = 0;
unsigned long lastMqttPublish = 0;
bool strobeToggle = false;

WiFiClient espClient;
PubSubClient mqttClient(espClient);

int getMedianSample() {
    int buffer[SAMPLE_WINDOW];
    for (int i = 0; i < SAMPLE_WINDOW; i++) {
        buffer[i] = analogRead(GAS_ADC_PIN);
        delayMicroseconds(50);
    }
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

void applyIndicators(SystemState state) {
    if (state == SystemState::ALARM) {
        strobeToggle = !strobeToggle;
        digitalWrite(LED_STROBE_PIN, strobeToggle ? HIGH : LOW);
        tone(BUZZER_PIN, strobeToggle ? 1200 : 800);
    } else {
        digitalWrite(LED_STROBE_PIN, LOW);
        noTone(BUZZER_PIN);
    }
}

void renderOLED(int rawGas, float baseline, float excess, SystemState state) {
    display.clearDisplay();

    // Header Bar
    display.fillRect(0, 0, 128, 14, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK);
    display.setTextSize(1);
    display.setCursor(2, 3);
    display.print("TOXALERT REF-01");

    display.setCursor(108, 3);
    display.print(mqttClient.connected() ? "[OK]" : "[--]");

    display.setTextColor(SSD1306_WHITE);

    // State Banner
    const char* stateStr = (state == SystemState::NORMAL) ? "SAFE" :
                           (state == SystemState::WATCH)  ? "WATCH" : "!! ALARM !!";
    display.setTextSize(2);
    display.setCursor(4, 18);
    display.print(stateStr);

    // Metrics
    display.setTextSize(1);
    display.setCursor(0, 38);
    display.print("SO2: ");
    display.print(rawGas);
    display.print(" raw");

    display.setCursor(0, 48);
    display.print("Excess: ");
    if (excess >= 0) display.print("+");
    display.print((int)excess);
    display.print(" ppm eq");

    display.setCursor(0, 57);
    display.print("GPS:");
    display.print(NODE_LAT, 4);
    display.print(",");
    display.print(NODE_LON, 4);

    display.display();
}

void connectWiFi() {
    Serial.print(F("[WIFI] Connecting"));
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
        String clientId = String("ToxRef-") + String(random(0xffff), HEX);
        if (mqttClient.connect(clientId.c_str())) {
            Serial.println(F("[MQTT] Reference Node Synced!"));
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

    pinMode(LED_STROBE_PIN, OUTPUT);
    pinMode(BUZZER_PIN, OUTPUT);

    if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
        Serial.println(F("[OLED] Initialization failed!"));
    }
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);
    display.setTextSize(1);
    display.setCursor(10, 25);
    display.print("ToxAlert REF-01");
    display.setCursor(10, 40);
    display.print("Booting...");
    display.display();

    runningBaseline = (float)analogRead(GAS_ADC_PIN);

    Serial.println(F("\n--- ToxAlert Reference Node ---"));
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

    int currentSample = getMedianSample();
    float excess = (float)currentSample - runningBaseline;
    SystemState nextState = currentState;

    switch (currentState) {
        case SystemState::NORMAL:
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

    bool stateChanged = (nextState != currentState);
    currentState = nextState;
    applyIndicators(currentState);

    renderOLED(currentSample, runningBaseline, excess, currentState);

    unsigned long interval = (currentState == SystemState::NORMAL) ? 2500 : 800;
    if (stateChanged || (millis() - lastMqttPublish >= interval)) {
        publishTelemetry(currentSample, runningBaseline, currentState);
        lastMqttPublish = millis();
    }

    delay(15);
}
