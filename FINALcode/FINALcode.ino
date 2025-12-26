#include <DHT.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Servo.h>

// ===== LCD (I2C) =====
LiquidCrystal_I2C lcd(0x27, 16, 2); // change to 0x3F if needed

// ===== DHT =====
#define DHTPIN 2
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// ===== LDRs & LED =====
#define LDR_LEFT_PIN   A0
#define LDR_RIGHT_PIN  A2
#define LED_PIN        8

// ===== Servo =====
#define SERVO_PIN 9
Servo servoMotor;

// Servo positions (VALID for Arduino servo: 0..180)
const int SERVO_CENTER = 90;   // approx same
const int SERVO_LEFT   = 0;    // turn toward LEFT
const int SERVO_RIGHT  = 180;  // turn toward RIGHT

// If servo moves opposite of what you want, flip this:
const bool REVERSE_SERVO = true;

// "Approx same" deadband
int LDR_DEADBAND = 100;

// LED dark threshold (LED ON if BOTH below this)
int DARK_TH = 600;

// ===== Moisture + Pump (H-bridge) =====
#define SOIL_PIN A1
#define ENA_PIN  5
#define IN1_PIN  6
#define IN2_PIN  7

// Soil calibration
int SOIL_DRY_RAW = 800;
int SOIL_WET_RAW = 350;

// Pump control thresholds (percent)
int SOIL_ON_PCT  = 30;  // pump ON if <= 30%
int SOIL_OFF_PCT = 45;  // pump OFF if >= 45%

// Pump speed (0-255)
int PUMP_PWM = 200;

// Timing
const unsigned long READ_INTERVAL_MS = 1000;
unsigned long lastReadAt = 0;

// State
bool pumpOn = false;
bool ledOn  = false;
int servoAngle = SERVO_CENTER;

// ---------- helpers ----------
int clampInt(int v, int lo, int hi) { if (v < lo) return lo; if (v > hi) return hi; return v; }

int soilPctFromRaw(int raw) {
  long pct = (long)(SOIL_DRY_RAW - raw) * 100L / (long)(SOIL_DRY_RAW - SOIL_WET_RAW);
  return clampInt((int)pct, 0, 100);
}

void pumpSet(bool on) {
  pumpOn = on;
  if (on) {
    digitalWrite(IN1_PIN, HIGH);
    digitalWrite(IN2_PIN, LOW);
    analogWrite(ENA_PIN, PUMP_PWM);
  } else {
    analogWrite(ENA_PIN, 0);
    digitalWrite(IN1_PIN, LOW);
    digitalWrite(IN2_PIN, LOW);
  }
}

void lcdShowTemp(float t) {
  lcd.setCursor(0, 0);
  lcd.print("Temp:           ");
  lcd.setCursor(0, 1);
  lcd.print("                ");
  lcd.setCursor(0, 1);

  if (t < -50) {
    lcd.print("Sensor Error");
  } else {
    lcd.print(t, 1);
    lcd.print((char)223);
    lcd.print("C");
  }
}

int chooseServoAngle(int diff) {
  // diff = ldrLeft - ldrRight, higher value = more light
  if (abs(diff) <= LDR_DEADBAND) return SERVO_CENTER;

  bool leftBrighter = (diff > 0);

  // normally: left brighter => go LEFT, right brighter => go RIGHT
  // reversed: left brighter => go RIGHT, right brighter => go LEFT
  if (!REVERSE_SERVO) {
    return leftBrighter ? SERVO_LEFT : SERVO_RIGHT;
  } else {
    return leftBrighter ? SERVO_RIGHT : SERVO_LEFT;
  }
}

void setup() {
  Serial.begin(9600);

  dht.begin();
  Wire.begin();
  lcd.init();
  lcd.backlight();
  lcd.clear();

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  pinMode(ENA_PIN, OUTPUT);
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);
  pumpSet(false);

  servoMotor.attach(SERVO_PIN);
  servoAngle = SERVO_CENTER;
  servoMotor.write(servoAngle);

  lcdShowTemp(-100);
  Serial.println("READY");
}

void loop() {
  unsigned long now = millis();
  if (now - lastReadAt < READ_INTERVAL_MS) return;
  lastReadAt = now;

  // --- Read sensors ---
  int ldrLeft  = analogRead(LDR_LEFT_PIN);   // HIGHER = more light
  int ldrRight = analogRead(LDR_RIGHT_PIN);

  int soilRaw  = analogRead(SOIL_PIN);
  int soilPct  = 100-soilPctFromRaw(soilRaw);

  float h = dht.readHumidity();
  float t = dht.readTemperature();
  if (isnan(h) || isnan(t)) { h = -1; t = -100; }

  // --- Servo logic ---
  int diff = ldrLeft - ldrRight;
  servoAngle = chooseServoAngle(diff);
  servoMotor.write(servoAngle);

  // --- Dark => LED ON if BOTH below threshold ---
  bool isDark = (ldrLeft < DARK_TH && ldrRight < DARK_TH);
  ledOn = isDark;
  digitalWrite(LED_PIN, ledOn ? HIGH : LOW);

  // --- Moisture -> Pump until wet enough ---
  if (!pumpOn && soilPct <= SOIL_ON_PCT) {
    pumpSet(true);
  } else if (pumpOn && soilPct >= SOIL_OFF_PCT) {
    pumpSet(false);
  }

  // --- LCD shows ONLY temp ---
  lcdShowTemp(t);

  // --- Serial output (key=value pairs) ---
  Serial.print("t="); Serial.print(t, 1);
  Serial.print(" h="); Serial.print(h, 1);
  Serial.print(" ldrL="); Serial.print(ldrLeft);
  Serial.print(" ldrR="); Serial.print(ldrRight);
  Serial.print(" diff="); Serial.print(diff);
  Serial.print(" dark="); Serial.print(isDark ? 1 : 0);
  Serial.print(" led="); Serial.print(ledOn ? 1 : 0);
  Serial.print(" servo="); Serial.print(servoAngle);
  Serial.print(" soilRaw="); Serial.print(soilRaw);
  Serial.print(" soilPct="); Serial.print(soilPct);
  Serial.print(" pump="); Serial.print(pumpOn ? 1 : 0);
  Serial.print("\n");
}
