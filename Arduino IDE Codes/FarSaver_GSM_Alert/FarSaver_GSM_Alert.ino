/*
  FarSaver GSM Alert
  Reads gas, water level, tilt and temperature inside a manhole and sends
  an SMS through a SIM800L when something crosses a threshold.

  Board: ESP32 DevKit V1
  SIM800L: TX to GPIO16, RX to GPIO17 through a voltage divider
*/

#include <DHT.h>

// Change these before uploading
const char *ALERT_NUMBER = "+910000000000";
const char *DEVICE_NAME = "Manhole 1";
const char *MAP_LINK = "https://maps.google.com/?q=0.000000,0.000000";

// Pin map
const uint8_t GAS_PIN = 34;
const uint8_t TRIG_PIN = 18;
const uint8_t ECHO_PIN = 19;
const uint8_t TILT_PIN = 26;
const uint8_t IR_PIN = 27;
const uint8_t DHT_PIN = 25;
const uint8_t BUZZER_PIN = 15;
const uint8_t SIM_RX_PIN = 16;
const uint8_t SIM_TX_PIN = 17;

// Thresholds
const int GAS_THRESHOLD = 1500;
const int WATER_ALERT_PERCENT = 60;
const int MANHOLE_DEPTH_CM = 120;
const bool TILT_ACTIVE_HIGH = true;
const bool IR_ACTIVE_LOW = true;
const unsigned long ALERT_COOLDOWN = 10UL * 60UL * 1000UL;
const unsigned long READ_INTERVAL = 2000;

HardwareSerial sim800(1);
DHT dht(DHT_PIN, DHT11);

bool gasActive = false;
bool waterActive = false;
bool tiltActive = false;
bool intrusionActive = false;

unsigned long gasLastSent = 0;
unsigned long waterLastSent = 0;
unsigned long tiltLastSent = 0;
unsigned long intrusionLastSent = 0;
unsigned long lastRead = 0;

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(TILT_PIN, INPUT_PULLUP);
  pinMode(IR_PIN, INPUT_PULLUP);
  pinMode(BUZZER_PIN, OUTPUT);

  digitalWrite(BUZZER_PIN, LOW);
  dht.begin();

  sim800.begin(9600, SERIAL_8N1, SIM_RX_PIN, SIM_TX_PIN);
  Serial.println();
  Serial.println("FarSaver GSM Alert starting");
  Serial.println("Waiting for SIM800L");

  delay(3000);
  sim800.println("AT");
  bool ready = waitForResponse("OK", 3000);
  if (ready) {
    sim800.println("AT+CMGF=1");
    ready = waitForResponse("OK", 3000);
  }

  if (ready) {
    Serial.println("SIM800L ready");
  } else {
    Serial.println("SIM800L did not answer. Check power and wiring.");
  }
}

void loop() {
  if (millis() - lastRead < READ_INTERVAL) {
    return;
  }
  lastRead = millis();

  int gas = readGas();
  float distance = readDistance();
  int waterPercent = distanceToWaterPercent(distance);
  bool tilt = readTilt();
  bool intrusion = readIntrusion();
  float temperature = readTemperature();

  Serial.print("Gas ");
  Serial.print(gas);
  Serial.print(" | Water ");
  Serial.print(waterPercent);
  Serial.print("% | Gap ");
  Serial.print(distance, 1);
  Serial.print(" cm | Tilt ");
  Serial.print(tilt ? "yes" : "no");
  Serial.print(" | Motion ");
  Serial.print(intrusion ? "yes" : "no");
  Serial.print(" | Temp ");
  Serial.print(temperature, 1);
  Serial.println(" C");

  handleAlert(
      gas >= GAS_THRESHOLD,
      gasActive,
      gasLastSent,
      "Gas level is high on " + String(DEVICE_NAME) + ". Raw reading " + String(gas));

  handleAlert(
      waterPercent >= WATER_ALERT_PERCENT,
      waterActive,
      waterLastSent,
      "Water level is at " + String(waterPercent) + "% on " + String(DEVICE_NAME));

  handleAlert(
      tilt,
      tiltActive,
      tiltLastSent,
      "The cover looks tilted or open on " + String(DEVICE_NAME));

  handleAlert(
      intrusion,
      intrusionActive,
      intrusionLastSent,
      "Movement detected inside " + String(DEVICE_NAME));

  bool anyAlert = gasActive || waterActive || tiltActive || intrusionActive;
  digitalWrite(BUZZER_PIN, anyAlert && (millis() / 600) % 2 == 0 ? HIGH : LOW);
}

int readGas() {
  long total = 0;
  for (int i = 0; i < 8; i++) {
    total += analogRead(GAS_PIN);
    delay(5);
  }
  return total / 8;
}

float readDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000);
  if (duration == 0) {
    return -1;
  }

  float cm = duration * 0.0343 / 2.0;
  if (cm < 2 || cm > 400) {
    return -1;
  }
  return cm;
}

int distanceToWaterPercent(float distance) {
  if (distance < 0) {
    return 0;
  }
  float waterHeight = MANHOLE_DEPTH_CM - distance;
  int percent = (int)(waterHeight * 100.0 / MANHOLE_DEPTH_CM);
  if (percent < 0) {
    return 0;
  }
  if (percent > 100) {
    return 100;
  }
  return percent;
}

bool readTilt() {
  bool high = digitalRead(TILT_PIN) == HIGH;
  return TILT_ACTIVE_HIGH ? high : !high;
}

bool readIntrusion() {
  bool low = digitalRead(IR_PIN) == LOW;
  return IR_ACTIVE_LOW ? low : !low;
}

float readTemperature() {
  float value = dht.readTemperature();
  if (isnan(value)) {
    return 0;
  }
  return value;
}

void handleAlert(bool condition, bool &wasActive, unsigned long &lastSent, const String &message) {
  if (!condition) {
    wasActive = false;
    return;
  }

  bool firstTime = !wasActive;
  bool cooldownOver = millis() - lastSent >= ALERT_COOLDOWN;

  if (firstTime || cooldownOver) {
    String body = "FarSaver alert\n";
    body += message;
    body += "\nMap: ";
    body += MAP_LINK;
    sendSMS(body);
    lastSent = millis();
  }

  wasActive = true;
}

bool sendSMS(const String &message) {
  Serial.println("Sending SMS");

  sim800.println("AT");
  if (!waitForResponse("OK", 3000)) {
    Serial.println("SIM800L is not responding");
    return false;
  }

  sim800.println("AT+CMGF=1");
  if (!waitForResponse("OK", 3000)) {
    return false;
  }

  sim800.print("AT+CMGS=\"");
  sim800.print(ALERT_NUMBER);
  sim800.println("\"");

  if (!waitForResponse(">", 5000)) {
    Serial.println("SIM800L did not accept the message");
    return false;
  }

  sim800.print(message);
  sim800.write(26);

  if (waitForResponse("+CMGS", 15000)) {
    Serial.println("SMS sent");
    return true;
  }

  Serial.println("SMS failed");
  return false;
}

bool waitForResponse(const char *expected, unsigned long timeout) {
  String response;
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (sim800.available()) {
      response += (char)sim800.read();
      if (response.indexOf(expected) >= 0) {
        return true;
      }
    }
  }

  return false;
}
