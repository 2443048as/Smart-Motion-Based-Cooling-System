/*
 * PROJECT: Smart Temperature & Motion Controlled Fan (Continuous Motion Trigger)
 * BOARD: ESP32 Dev Module
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>
#include <ESP32Servo.h>

// ==========================================
// USER CONFIGURATION
// ==========================================

const int SERVO_MIN_ANGLE = 0;
const int SERVO_MAX_ANGLE = 130;

const int TEMP_THRESHOLD_LOW = 25;
const int TEMP_THRESHOLD_HIGH = 32;

const long MOTION_REQUIRED_DURATION = 4000;
const long FAN_ON_DURATION = 10000;

// ==========================================
// PIN DEFINITIONS
// ==========================================

#define DHTPIN 21
#define DHTTYPE DHT11
#define PIR_PIN 18
#define SERVO_PIN 19

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

DHT dht(DHTPIN, DHTTYPE);
Servo fanServo;

// ==========================================
// VARIABLES
// ==========================================

unsigned long lastDHTRead = 0;
unsigned long motionStartMillis = 0;
unsigned long activeStartTime = 0;

float temperature = 0;
float humidity = 0;

int currentServoAngle = SERVO_MIN_ANGLE;

bool systemActive = false;
bool isDetectingMotion = false;

// ==========================================
// SETUP
// ==========================================

void setup() {

  Serial.begin(115200);

  Wire.begin(23, 22);

  pinMode(PIR_PIN, INPUT);

  fanServo.attach(SERVO_PIN);
  fanServo.write(SERVO_MIN_ANGLE);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    while (true);
  }

  display.clearDisplay();
  display.setTextColor(WHITE);
  display.display();

  Serial.println("System Initialized: Waiting for Continuous Motion...");
}

// ==========================================
// LOOP
// ==========================================

void loop() {

  bool currentPIR = digitalRead(PIR_PIN);

  // Motion Detection
  if (currentPIR == HIGH && !systemActive) {

    if (!isDetectingMotion) {
      motionStartMillis = millis();
      isDetectingMotion = true;
    }

  } else {

    isDetectingMotion = false;
    motionStartMillis = 0;

  }

  // Read Temperature every 2 seconds

  if (millis() - lastDHTRead > 2000) {

    lastDHTRead = millis();

    float t = dht.readTemperature();
    float h = dht.readHumidity();

    if (!isnan(t) && !isnan(h)) {
      temperature = t;
      humidity = h;
    }

    Serial.print("TEMP: ");
    Serial.print(temperature);

    Serial.print(" C | PIR HIGH FOR: ");

    if (isDetectingMotion)
      Serial.print(millis() - motionStartMillis);
    else
      Serial.print("0");

    Serial.println(" ms");
  }

  String statusText = "";

  // Activate fan after continuous motion

  if (isDetectingMotion &&
      (millis() - motionStartMillis >= MOTION_REQUIRED_DURATION) &&
      !systemActive) {

    systemActive = true;
    activeStartTime = millis();
    isDetectingMotion = false;

    Serial.println("Continuous Motion Detected - Fan ON");
  }

  if (systemActive) {

    if (millis() - activeStartTime < FAN_ON_DURATION) {

      if (temperature <= TEMP_THRESHOLD_LOW) {

        currentServoAngle = SERVO_MIN_ANGLE;
        statusText = "RUN : LOW TEMP";

      } else if (temperature >= TEMP_THRESHOLD_HIGH) {

        currentServoAngle = SERVO_MAX_ANGLE;
        statusText = "RUN : MAX SPEED";

      } else {

        currentServoAngle = map(
            (int)temperature,
            TEMP_THRESHOLD_LOW,
            TEMP_THRESHOLD_HIGH,
            SERVO_MIN_ANGLE,
            SERVO_MAX_ANGLE);

        statusText = "RUN : " + String((int)temperature) + " C";
      }

    } else {

      systemActive = false;
      Serial.println("Fan OFF");

    }

  }

  if (!systemActive) {

    currentServoAngle = SERVO_MIN_ANGLE;

    if (isDetectingMotion) {

      long progress = millis() - motionStartMillis;

      statusText = "SENSING : " + String(progress / 1000.0, 1) + " s";

    } else {

      statusText = "WAITING...";

    }

  }

  fanServo.write(currentServoAngle);

  updateDisplay(statusText, systemActive);

  delay(50);
}

// ==========================================
// OLED DISPLAY
// ==========================================

void updateDisplay(String status, bool active) {

  display.clearDisplay();

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("SMART FAN");

  if (active) {

    display.setCursor(100, 0);
    display.print("[ON]");

  }

  display.drawLine(0, 10, 128, 10, WHITE);

  display.setTextSize(2);

  display.setCursor(0, 20);
  display.print(temperature, 1);

  display.setTextSize(1);
  display.print(" C");

  display.setCursor(80, 28);
  display.print(humidity, 0);
  display.print("%");

  display.setCursor(0, 50);
  display.print(status);

  display.display();
}