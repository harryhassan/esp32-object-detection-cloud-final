#include <Arduino.h>
#include <Wire.h>
#include <DHT.h>
#include <LiquidCrystal_I2C.h>
#include <ArduinoJson.h>

// ============================================================================
// EC-435 Lab Final - Task 2: Arduino Temperature & Humidity Monitor
// Reads DHT22 temperature/humidity, displays locally on a 16x2 I2C LCD,
// toggles between NORMAL and ALERT/FAST modes via a push button, and streams
// JSON telemetry over Serial to the cloud gateway/bridge.
// ============================================================================

static constexpr int DHT_PIN = 2;
#define DHT_TYPE DHT22

static constexpr int BUTTON_PIN = 3;
static constexpr int MODE_LED_PIN = 13;
static constexpr uint8_t LCD_I2C_ADDR = 0x27;

static constexpr unsigned long DEBOUNCE_MS = 200UL;
static constexpr unsigned long NORMAL_PERIOD_MS = 3000UL;
static constexpr unsigned long ALERT_MODE_PERIOD_MS = 1000UL;
static constexpr float ALERT_TEMP_THRESHOLD_C = 30.0f;

enum SystemMode {
  MODE_NORMAL = 0,
  MODE_ALERT_FAST = 1
};

static DHT dht(DHT_PIN, DHT_TYPE);
static LiquidCrystal_I2C lcd(LCD_I2C_ADDR, 16, 2);

static SystemMode currentMode = MODE_NORMAL;
static unsigned long lastButtonMs = 0;
static unsigned long lastSampleMs = 0;
static uint32_t sampleSeq = 0;

static const char* modeToString(SystemMode m) {
  return (m == MODE_NORMAL) ? "NORMAL" : "ALERT_FAST";
}

static void handleModeButton() {
  int reading = digitalRead(BUTTON_PIN);
  unsigned long now = millis();

  // Active-LOW button with INPUT_PULLUP
  if (reading == LOW && (now - lastButtonMs >= DEBOUNCE_MS)) {
    lastButtonMs = now;
    currentMode = (currentMode == MODE_NORMAL) ? MODE_ALERT_FAST : MODE_NORMAL;
    digitalWrite(MODE_LED_PIN, (currentMode == MODE_ALERT_FAST) ? HIGH : LOW);

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Mode Switched:");
    lcd.setCursor(0, 1);
    lcd.print(modeToString(currentMode));

    char eventBuf[128];
    snprintf(eventBuf, sizeof(eventBuf),
             "{\"event\":\"mode_toggle\",\"mode\":\"%s\",\"uptime_s\":%lu}",
             modeToString(currentMode), now / 1000UL);
    Serial.println(eventBuf);
  }
}

static void updateLcd(float tempC, float humidity, bool valid, bool highTempAlert) {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (!valid) {
    lcd.print("Sensor Read Err");
  } else {
    lcd.print("T:");
    lcd.print(tempC, 1);
    lcd.print("C H:");
    lcd.print(humidity, 0);
    lcd.print("%");
  }

  lcd.setCursor(0, 1);
  if (currentMode == MODE_NORMAL) {
    lcd.print(highTempAlert ? "NORM | HIGH TEMP" : "MODE: NORMAL");
  } else {
    lcd.print(highTempAlert ? "FAST | HIGH TEMP" : "MODE: ALERT_FAST");
  }
}

static void emitCloudTelemetry(float tempC, float humidity, bool valid, bool highTempAlert) {
  JsonDocument doc;
  doc["device"] = "arduino_uno_task2";
  doc["seq"] = ++sampleSeq;
  doc["mode"] = modeToString(currentMode);
  doc["high_temp_alert"] = highTempAlert;

  if (valid) {
    doc["temperature_c"] = round(tempC * 100.0f) / 100.0f;
    doc["humidity_pct"] = round(humidity * 100.0f) / 100.0f;
  } else {
    doc["temperature_c"] = nullptr;
    doc["humidity_pct"] = nullptr;
    doc["error"] = "dht_read_failed";
  }

  serializeJson(doc, Serial);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(MODE_LED_PIN, OUTPUT);
  digitalWrite(MODE_LED_PIN, LOW);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("EC-435 Task 2");
  lcd.setCursor(0, 1);
  lcd.print("Mode: NORMAL");

  dht.begin();
  Serial.println("{\"event\":\"boot\",\"device\":\"arduino_uno_task2\",\"mode\":\"NORMAL\"}");
}

void loop() {
  handleModeButton();

  unsigned long period = (currentMode == MODE_NORMAL) ? NORMAL_PERIOD_MS : ALERT_MODE_PERIOD_MS;
  unsigned long now = millis();
  if (now - lastSampleMs >= period) {
    lastSampleMs = now;

    float humidity = dht.readHumidity();
    float tempC = dht.readTemperature();
    bool valid = !isnan(humidity) && !isnan(tempC);
    bool highTempAlert = valid && (tempC >= ALERT_TEMP_THRESHOLD_C);

    updateLcd(tempC, humidity, valid, highTempAlert);
    emitCloudTelemetry(tempC, humidity, valid, highTempAlert);
  }
}
