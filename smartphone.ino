/*
  Weather-Dependent Smart Home System + Blynk IoT (ESP32)
    - Temperature-controlled Fan / Bulb
    - Rain, Light, Window, LCD + Blynk Monitoring
    - Secure version - credentials removed
*/

// ========== BLYNK TEMPLATE INFO ==========
#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_TEMPLATE_ID"
#define BLYNK_TEMPLATE_NAME "Smarthouse Project"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ========== WiFi & Blynk Credentials - FILL IN YOUR OWN ==========
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";
char auth[] = "YOUR_BLYNK_AUTH_TOKEN";

// ========== Pin Definitions ==========
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define RELAY_FAN   5
#define RELAY_BULB  18
#define LED_RED     16
#define LED_GREEN   17
#define LED_ORANGE  32
#define LAMP_PIN    19
#define RAIN_SENSOR_PIN 34
#define LDR_PIN 35
#define SERVO_PIN 27

// ========== Thresholds ==========
const float TEMP_HOT_THRESHOLD = 27.0;   // Above 27C -> HOT, Fan ON
const float TEMP_COLD_THRESHOLD = 24.0;  // Below 24C -> COLD, Bulb ON
// IDLE: 24C to 27C, both OFF, Orange LED ON

const int LIGHT_THRESHOLD = 2000;   // Above = NIGHT, Below = DAY
const int HYSTERESIS = 100;

const int WINDOW_OPEN_ANGLE = 90;
const int WINDOW_CLOSED_ANGLE = 0;

// ========== Blynk Reconnection ==========
unsigned long lastBlynkAttempt = 0;
const unsigned long BLYNK_RETRY_INTERVAL = 10000;
bool blynkConnected = false;

// ========== LCD - 16x2 ==========
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ========== Global state ==========
bool fanActive = false;
bool bulbActive = false;
bool systemIdle = false;
bool isNight = false;
Servo windowServo;
unsigned long lastMoveTime = 0;
const unsigned long MOVE_COOLDOWN = 5000;

// ========== Blynk Virtual Pins ==========
#define VIRTUAL_TEMP     V0
#define VIRTUAL_HUMIDITY V1
#define VIRTUAL_RAIN     V2
#define VIRTUAL_LIGHT    V3
#define VIRTUAL_FAN      V4
#define VIRTUAL_BULB     V5
#define VIRTUAL_WINDOW   V6
#define VIRTUAL_SYSTEM_STATUS V7

void handleBlynkConnection() {
  unsigned long now = millis();
  if (Blynk.connected()) {
    if (!blynkConnected) {
      blynkConnected = true;
      Serial.println("Blynk Connected!");
    }
  } else {
    if (blynkConnected) {
      blynkConnected = false;
      Serial.println("Blynk Disconnected!");
    }
    if (now - lastBlynkAttempt > BLYNK_RETRY_INTERVAL) {
      lastBlynkAttempt = now;
      Serial.println("Attempting to reconnect to Blynk...");
      Blynk.connect(3000);
      if (Blynk.connected()) {
        blynkConnected = true;
        Serial.println("Blynk Reconnected!");
      }
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("Weather Smart Home System");
  delay(1000);

  pinMode(RELAY_FAN, OUTPUT);
  pinMode(RELAY_BULB, OUTPUT);
  digitalWrite(RELAY_FAN, HIGH);
  digitalWrite(RELAY_BULB, HIGH);

  pinMode(LED_RED, OUTPUT);
  pinMode(LED_GREEN, OUTPUT);
  pinMode(LED_ORANGE, OUTPUT);
  pinMode(LAMP_PIN, OUTPUT);
  digitalWrite(LED_RED, LOW);
  digitalWrite(LED_GREEN, LOW);
  digitalWrite(LED_ORANGE, LOW);
  digitalWrite(LAMP_PIN, LOW);

  pinMode(RAIN_SENSOR_PIN, INPUT_PULLUP);
  pinMode(LDR_PIN, INPUT);

  windowServo.attach(SERVO_PIN);
  windowServo.write(WINDOW_CLOSED_ANGLE);
  delay(500);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Weather Smart Home");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");
  delay(2000);

  dht.begin();
  delay(500);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Connected!");
    Serial.println("WiFi Connected!");
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi Failed!");
    Serial.println("WiFi Failed!");
  }
  delay(2000);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Blynk Connecting");
  Blynk.config(auth, "blynk-cloud.com", 80);
  Blynk.connect(3000);
  if (Blynk.connected()) {
    lcd.setCursor(0, 1);
    lcd.print("Connected!");
    blynkConnected = true;
    Serial.println("Blynk Connected!");
  } else {
    lcd.setCursor(0, 1);
    lcd.print("Will retry...");
    Serial.println("Blynk connection failed - will retry");
  }
  delay(2000);
  lcd.clear();
  Serial.println("System Ready!");
}

void updateSystemLEDs() {
  if (fanActive) {
    digitalWrite(LED_RED, HIGH);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_ORANGE, LOW);
  } else if (bulbActive) {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, HIGH);
    digitalWrite(LED_ORANGE, LOW);
  } else if (systemIdle) {
    digitalWrite(LED_RED, LOW);
    digitalWrite(LED_GREEN, LOW);
    digitalWrite(LED_ORANGE, HIGH);
  }
}

unsigned long lastSensorRead = 0;
const unsigned long SENSOR_INTERVAL = 2000;

void loop() {
  handleBlynkConnection();
  if (blynkConnected) {
    Blynk.run();
  }

  unsigned long now = millis();
  if (now - lastSensorRead >= SENSOR_INTERVAL) {
    lastSensorRead = now;

    float temperature = dht.readTemperature();
    float humidity = dht.readHumidity();
    int rainDigital = digitalRead(RAIN_SENSOR_PIN);
    bool isRaining = (rainDigital == HIGH);
    int lightLevel = analogRead(LDR_PIN);

    if (lightLevel > (LIGHT_THRESHOLD + HYSTERESIS)) {
      isNight = true;
    } else if (lightLevel < (LIGHT_THRESHOLD - HYSTERESIS)) {
      isNight = false;
    }
    digitalWrite(LAMP_PIN, isNight ? HIGH : LOW);

    if (isnan(temperature) || isnan(humidity)) {
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("DHT11 Error!");
      lcd.setCursor(0, 1);
      lcd.print("Check wiring!");
      return;
    }

    systemIdle = false;
    if (temperature > TEMP_HOT_THRESHOLD) {
      if (!fanActive) {
        digitalWrite(RELAY_FAN, LOW);
        fanActive = true;
      }
      if (bulbActive) {
        digitalWrite(RELAY_BULB, HIGH);
        bulbActive = false;
      }
    } else if (temperature < TEMP_COLD_THRESHOLD) {
      if (!bulbActive) {
        digitalWrite(RELAY_BULB, LOW);
        bulbActive = true;
      }
      if (fanActive) {
        digitalWrite(RELAY_FAN, HIGH);
        fanActive = false;
      }
    } else {
      if (fanActive) {
        digitalWrite(RELAY_FAN, HIGH);
        fanActive = false;
      }
      if (bulbActive) {
        digitalWrite(RELAY_BULB, HIGH);
        bulbActive = false;
      }
      systemIdle = true;
    }

    updateSystemLEDs();

    if (now - lastMoveTime > MOVE_COOLDOWN) {
      int currentAngle = windowServo.read();
      if (isRaining && currentAngle != WINDOW_CLOSED_ANGLE) {
        windowServo.write(WINDOW_CLOSED_ANGLE);
        lastMoveTime = now;
      } else if (!isRaining && currentAngle != WINDOW_OPEN_ANGLE) {
        windowServo.write(WINDOW_OPEN_ANGLE);
        lastMoveTime = now;
      }
    }

    if (blynkConnected) {
      Blynk.virtualWrite(VIRTUAL_TEMP, temperature);
      Blynk.virtualWrite(VIRTUAL_HUMIDITY, humidity);
      Blynk.virtualWrite(VIRTUAL_RAIN, isRaining ? 1 : 0);
      Blynk.virtualWrite(VIRTUAL_LIGHT, isNight ? 1 : 0);
      Blynk.virtualWrite(VIRTUAL_FAN, fanActive ? 1 : 0);
      Blynk.virtualWrite(VIRTUAL_BULB, bulbActive ? 1 : 0);
      Blynk.virtualWrite(VIRTUAL_WINDOW, (windowServo.read() == WINDOW_OPEN_ANGLE) ? 1 : 0);
      int systemStatus = systemIdle ? 0 : (fanActive ? 1 : (bulbActive ? 2 : 0));
      Blynk.virtualWrite(VIRTUAL_SYSTEM_STATUS, systemStatus);
    }

    // LCD - fixed to 16x2, only rows 0 and 1
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(temperature, 1);
    lcd.print("C ");
    if (systemIdle) lcd.print("IDLE");
    else if (fanActive) lcd.print("HOT");
    else if (bulbActive) lcd.print("COLD");

    lcd.setCursor(0, 1);
    lcd.print("H:");
    lcd.print(humidity, 0);
    lcd.print("% ");
    lcd.print(isRaining ? "RAIN " : "DRY ");
    lcd.print(isNight ? "NIGHT" : "DAY");

    Serial.print("Temp: ");
    Serial.print(temperature);
    Serial.print("C | Fan: ");
    Serial.print(fanActive ? "ON" : "OFF");
    Serial.print(" | Bulb: ");
    Serial.println(bulbActive ? "ON" : "OFF");
  }
  delay(50);
}
