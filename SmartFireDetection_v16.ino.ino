/*************************************************************
 * Project  : Smart Vehicle Fire Detection and
 *            Automated Emergency Response System
 * Board    : Arduino Uno / Nano (ATmega328P)
 * Team     : SoC SS 06 (Batch-09) — Vel Tech R&D Institute
 * Version  : v16 — Flame triggers at 46, Smoke 100, Temp 40C
 *************************************************************/

#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <DHT.h>

// ─── PIN DEFINITIONS ─────────────────────────────────────────
#define MQ2_PIN     A0
#define FLAME_PIN   A1
#define DHT_PIN     A2
#define BUZZER_PIN  4
#define SERVO_PIN   9
#define MOTOR_EN    5
#define MOTOR_DIR   6
#define GSM_RX      7
#define GSM_TX      8
#define GPS_RX      10
#define GPS_TX      11

// ─── DHT11 ───────────────────────────────────────────────────
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// ─── THRESHOLDS ──────────────────────────────────────────────
// Smoke  normal=37  → trigger ABOVE 100
// Flame  normal=41  → trigger ABOVE 46 (your real fire value)
// Temp   normal=34.7 → trigger ABOVE 40C
#define SMOKE_THRESH   100
#define FLAME_THRESH   46
#define TEMP_THRESH    40.0

// ─── WARM-UP ─────────────────────────────────────────────────
#define WARMUP_SECONDS  10

// ─── OBJECTS ─────────────────────────────────────────────────
Servo exitDoor;
LiquidCrystal_I2C lcd(0x27, 16, 2);

SoftwareSerial gsmSerial(GSM_RX, GSM_TX);
SoftwareSerial gpsSerial(GPS_RX, GPS_TX);

const char* CONTACT = "+91XXXXXXXXXX";  // <- Replace with real number

bool alertActive = false;

// ─────────────────────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  Serial.println("=== Smart Fire Detection v16 ===");

  lcd.init();
  lcd.backlight();
  dht.begin();

  exitDoor.attach(SERVO_PIN);
  exitDoor.write(0);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(MOTOR_EN,   OUTPUT);
  pinMode(MOTOR_DIR,  OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  analogWrite(MOTOR_EN, 200);
  digitalWrite(MOTOR_DIR, HIGH);

  gsmSerial.begin(9600);
  delay(500);
  gsmSerial.println("AT+CMGF=1");
  delay(500);

  // ── 10 SECOND WARM-UP ────────────────────────────────────
  for (int i = WARMUP_SECONDS; i > 0; i--) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Warming up...   ");
    lcd.setCursor(0, 1);
    lcd.print("Wait: ");
    lcd.print(i);
    lcd.print("s        ");
    Serial.print("Warmup: ");
    Serial.print(i);
    Serial.print("s | Smoke=");
    Serial.print(analogRead(MQ2_PIN));
    Serial.print(" Flame=");
    Serial.println(analogRead(FLAME_PIN));
    delay(1000);
  }

  lcdPrint("System Ready", "Monitoring...");
  Serial.println("Ready. Monitoring started.");
}

// ─────────────────────────────────────────────────────────────
void loop() {
  if (alertActive) return;

  int   smokeVal = analogRead(MQ2_PIN);
  int   flameVal = analogRead(FLAME_PIN);
  float tempVal  = readDHT11Temperature();

  // ── Serial Monitor ───────────────────────────────────────
  Serial.print("Smoke:"); Serial.print(smokeVal);
  Serial.print(" Flame:"); Serial.print(flameVal);
  Serial.print(" Temp:"); Serial.print(tempVal, 1);
  Serial.print("C");

  bool smokeDetected = (smokeVal > SMOKE_THRESH);
  bool flameDetected = (flameVal > FLAME_THRESH);
  bool heatDetected  = (tempVal  > TEMP_THRESH);

  if (smokeDetected) Serial.print(" [SMOKE!]");
  if (flameDetected) Serial.print(" [FLAME!]");
  if (heatDetected)  Serial.print(" [HEAT!]");
  Serial.println();

  // ── LCD ──────────────────────────────────────────────────
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("S:");
  lcd.print(smokeVal);
  lcd.print(" F:");
  lcd.print(flameVal);
  lcd.setCursor(0, 1);
  lcd.print("T:");
  lcd.print(tempVal, 1);
  lcd.print("C");

  if (!smokeDetected && !flameDetected && !heatDetected) {
    lcd.print(" SAFE");
  } else {
    lcd.print(" FIRE!");
  }

  // ── ANY ONE SENSOR TRIGGERS ───────────────────────────────
  if (smokeDetected || flameDetected || heatDetected) {
    Serial.println(">>> FIRE DETECTED!");
    triggerEmergency(smokeDetected, flameDetected, heatDetected, tempVal);
  }

  delay(2000);
}

// ─────────────────────────────────────────────────────────────
void triggerEmergency(bool smoke, bool flame, bool heat, float temp) {
  alertActive = true;

  digitalWrite(BUZZER_PIN, HIGH);
  analogWrite(MOTOR_EN, 70);
  exitDoor.write(90);

  lcdPrint("!! FIRE ALERT !!", "Getting GPS...");

  String gpsData = getGPSCoordinates();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("FIRE DETECTED!");
  lcd.setCursor(0, 1);
  lcd.print(gpsData == "GPS_FAIL" ? "No GPS signal" : gpsData.substring(0, 16));

  String sms = "FIRE ALERT!\n";
  if (smoke) sms += "Smoke detected.\n";
  if (flame) sms += "Flame detected.\n";
  if (heat)  sms += "Temp: " + String(temp, 1) + "C\n";
  sms += "Location: ";
  sms += (gpsData == "GPS_FAIL") ? "GPS unavailable" : gpsData;

  sendSMS(sms);
  Serial.println("Emergency done. Press RESET to restart.");
}

// ─── DHT11 TEMPERATURE ───────────────────────────────────────
float readDHT11Temperature() {
  float temp = dht.readTemperature();
  if (isnan(temp)) {
    Serial.println("DHT11 read failed!");
    return 0.0;
  }
  return temp;
}

// ─── GPS ─────────────────────────────────────────────────────
String getGPSCoordinates() {
  gsmSerial.end();
  delay(100);
  gpsSerial.begin(9600);
  delay(200);

  String line = "";
  unsigned long t = millis();

  while (millis() - t < 5000) {
    if (gpsSerial.available()) {
      char c = gpsSerial.read();
      if (c == '\n') {
        if (line.startsWith("$GPRMC")) {
          String coords = parseGPRMC(line);
          gpsSerial.end();
          delay(100);
          gsmSerial.begin(9600);
          return coords;
        }
        line = "";
      } else if (c != '\r') {
        line += c;
      }
    }
  }

  gpsSerial.end();
  delay(100);
  gsmSerial.begin(9600);
  return "GPS_FAIL";
}

String parseGPRMC(String s) {
  int idx[13];
  int count = 0;
  idx[count++] = 0;
  for (int i = 0; i < (int)s.length() && count < 13; i++) {
    if (s.charAt(i) == ',') idx[count++] = i + 1;
  }
  if (count < 7) return "GPS_FAIL";

  String status = s.substring(idx[1], idx[2] - 1);
  if (status != "A") return "No GPS fix";

  String rawLat = s.substring(idx[2], idx[3] - 1);
  String latDir = s.substring(idx[3], idx[4] - 1);
  String rawLon = s.substring(idx[4], idx[5] - 1);
  String lonDir = s.substring(idx[5], idx[6] - 1);

  if (rawLat.length() < 4 || rawLon.length() < 5) return "GPS_FAIL";

  float latDeg = rawLat.substring(0, 2).toFloat()
               + rawLat.substring(2).toFloat() / 60.0;
  float lonDeg = rawLon.substring(0, 3).toFloat()
               + rawLon.substring(3).toFloat() / 60.0;

  if (latDir == "S") latDeg = -latDeg;
  if (lonDir == "W") lonDeg = -lonDeg;

  return "Lat:" + String(latDeg, 5) + " Lon:" + String(lonDeg, 5);
}

// ─── SMS ─────────────────────────────────────────────────────
void sendSMS(String message) {
  Serial.println("Sending SMS...");
  gsmSerial.println("AT+CMGF=1");
  delay(500);
  gsmSerial.print("AT+CMGS=\"");
  gsmSerial.print(CONTACT);
  gsmSerial.println("\"");
  delay(500);
  gsmSerial.print(message);
  delay(200);
  gsmSerial.write(26);
  delay(4000);
  Serial.println("SMS sent.");
}

// ─── LCD helper ──────────────────────────────────────────────
void lcdPrint(String line1, String line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}
