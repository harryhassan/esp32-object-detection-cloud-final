#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ============================================================================
// EC-435 Lab Final - Task 1: ESP32 Object Detection System
// Detects object presence (HC-SR04 ultrasonic sensor), displays status/count
// on a common-cathode 7-segment display (pins a..g), and publishes JSON
// telemetry over MQTT to a cloud broker.
// ============================================================================

// Wi-Fi & MQTT Cloud Configuration
static constexpr const char* WIFI_SSID = "YOUR_WIFI_SSID";
static constexpr const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
static constexpr const char* MQTT_BROKER = "broker.hivemq.com";
static constexpr uint16_t MQTT_PORT = 1883;
static constexpr const char* MQTT_CLIENT_ID = "ec435_esp32_obj_det_01";
static constexpr const char* MQTT_TOPIC = "ec435/labfinal/task1/object_detection";

// Ultrasonic Sensor (HC-SR04) & Status LED Pins
static constexpr int TRIG_PIN = 5;
static constexpr int ECHO_PIN = 18;
static constexpr int DETECT_LED_PIN = 2;

// 7-Segment Display Segment Pins: {a, b, c, d, e, f, g}
// Common-cathode: HIGH turns segment ON, LOW turns segment OFF
static constexpr int SEG_PINS[7] = {13, 12, 14, 27, 26, 25, 33};

// Patterns for '0'..'9' and 'E' (error/no-object indicator if needed)
// Bit order: bit6=a, bit5=b, bit4=c, bit3=d, bit2=e, bit1=f, bit0=g
static constexpr uint8_t DIGIT_PATTERNS[10] = {
  0b1111110, // 0
  0b0110000, // 1
  0b1101101, // 2
  0b1111001, // 3
  0b0110011, // 4
  0b1011011, // 5
  0b1011111, // 6
  0b1110000, // 7
  0b1111111, // 8
  0b1111011  // 9
};

static constexpr float DETECTION_THRESHOLD_CM = 25.0f;
static constexpr unsigned long SAMPLE_INTERVAL_MS = 500UL;
static constexpr unsigned long PUBLISH_INTERVAL_MS = 2000UL;

static WiFiClient wifiClient;
static PubSubClient mqttClient(wifiClient);

static unsigned long lastSampleMs = 0;
static unsigned long lastPublishMs = 0;
static uint32_t objectCount = 0;
static bool objectPresent = false;
static float lastDistanceCm = -1.0f;

static void writeSevenSegmentDigit(uint8_t digit) {
  uint8_t mask = DIGIT_PATTERNS[digit % 10];
  for (int i = 0; i < 7; i++) {
    bool segOn = ((mask >> (6 - i)) & 0x01) != 0;
    digitalWrite(SEG_PINS[i], segOn ? HIGH : LOW);
  }
}

static float measureDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long durationUs = pulseIn(ECHO_PIN, HIGH, 30000UL);
  if (durationUs == 0UL) {
    return -1.0f;
  }
  return (static_cast<float>(durationUs) * 0.0343f) / 2.0f;
}

static void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;
  Serial.printf("Connecting to Wi-Fi SSID: %s\n", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startMs = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - startMs < 15000UL)) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Wi-Fi connected. IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection timed out; retrying in loop.");
  }
}

static void ensureMqttConnected() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) return;

  if (mqttClient.connect(MQTT_CLIENT_ID)) {
    Serial.println("MQTT broker connected.");
  }
}

static void publishTelemetry() {
  if (!mqttClient.connected()) return;

  JsonDocument doc;
  doc["device"] = "esp32_task1";
  doc["object_detected"] = objectPresent;
  doc["object_count"] = objectCount;
  if (lastDistanceCm >= 0.0f) {
    doc["distance_cm"] = round(lastDistanceCm * 100.0f) / 100.0f;
  } else {
    doc["distance_cm"] = nullptr;
  }
  doc["uptime_s"] = millis() / 1000UL;

  char payload[256];
  size_t len = serializeJson(doc, payload, sizeof(payload));
  if (mqttClient.publish(MQTT_TOPIC, payload, len)) {
    Serial.printf("Cloud publish [%s]: %s\n", MQTT_TOPIC, payload);
  } else {
    Serial.println("Cloud publish failed.");
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(DETECT_LED_PIN, OUTPUT);
  digitalWrite(DETECT_LED_PIN, LOW);

  for (int i = 0; i < 7; i++) {
    pinMode(SEG_PINS[i], OUTPUT);
    digitalWrite(SEG_PINS[i], LOW);
  }
  writeSevenSegmentDigit(0);

  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  connectWiFi();
  ensureMqttConnected();
  Serial.println("Task 1 Object Detection System initialized.");
}

void loop() {
  connectWiFi();
  ensureMqttConnected();
  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastSampleMs >= SAMPLE_INTERVAL_MS) {
    lastSampleMs = now;

    lastDistanceCm = measureDistanceCm();
    bool currentlyDetected = (lastDistanceCm > 0.0f) && (lastDistanceCm <= DETECTION_THRESHOLD_CM);

    // Rising edge increments detected object counter
    if (currentlyDetected && !objectPresent) {
      objectCount++;
    }
    objectPresent = currentlyDetected;

    digitalWrite(DETECT_LED_PIN, objectPresent ? HIGH : LOW);
    writeSevenSegmentDigit(static_cast<uint8_t>(objectCount % 10));

    Serial.printf("Distance: %.2f cm | Detected: %s | Count: %lu | 7-Seg Digit: %lu\n",
                  lastDistanceCm,
                  objectPresent ? "YES" : "NO",
                  static_cast<unsigned long>(objectCount),
                  static_cast<unsigned long>(objectCount % 10));
  }

  if (now - lastPublishMs >= PUBLISH_INTERVAL_MS) {
    lastPublishMs = now;
    publishTelemetry();
  }
}
