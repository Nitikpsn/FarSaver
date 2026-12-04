/*
  FarSaver Web Dashboard
  Reads the manhole sensors and publishes them on a small web server.

  Board: ESP32 DevKit V1
  Open the IP address printed on the serial monitor, or use farsaver.local
*/

#include <WiFi.h>
#include <ESPAsyncWebServer.h>
#include <ESPmDNS.h>
#include <DHT.h>

// Change these before uploading
const char *WIFI_NAME = "YourWiFiName";
const char *WIFI_PASSWORD = "YourWiFiPassword";
const char *DEVICE_NAME = "FarSaver Manhole 1";
const double LATITUDE = 17.385044;
const double LONGITUDE = 78.486671;

// Set to true to publish simulated readings without sensors
const bool DEMO_MODE = false;

// Pin map
const uint8_t GAS_PIN = 34;
const uint8_t TRIG_PIN = 18;
const uint8_t ECHO_PIN = 19;
const uint8_t TILT_PIN = 26;
const uint8_t IR_PIN = 27;
const uint8_t DHT_PIN = 25;
const uint8_t BUZZER_PIN = 15;

// Thresholds
const int GAS_THRESHOLD = 1500;
const int WATER_ALERT_PERCENT = 60;
const int MANHOLE_DEPTH_CM = 120;
const bool TILT_ACTIVE_HIGH = true;
const bool IR_ACTIVE_LOW = true;

struct SensorData {
  int gas = 0;
  float distance = -1;
  int water = 0;
  bool tilt = false;
  bool intrusion = false;
  float temperature = 0;
  float humidity = 0;
};

SensorData data;
AsyncWebServer server(80);
DHT dht(DHT_PIN, DHT11);
unsigned long lastRead = 0;

const char INDEX_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>FarSaver</title>
<style>
body { margin: 0; background: #ffffff; color: #1c1c1c; font-family: system-ui, -apple-system, "Segoe UI", Roboto, sans-serif; line-height: 1.5; }
header { border-bottom: 1px solid #dddddd; }
.wrap { max-width: 760px; margin: 0 auto; padding: 20px 24px; }
.head { display: flex; justify-content: space-between; align-items: baseline; gap: 16px; }
h1 { font-size: 20px; margin: 0; font-weight: 600; }
.sub { color: #666666; font-size: 13px; margin-top: 2px; }
.status { color: #666666; font-size: 13px; white-space: nowrap; }
main { max-width: 760px; margin: 0 auto; padding: 24px; }
section { margin-bottom: 30px; }
h2 { font-size: 13px; font-weight: 600; letter-spacing: 0.04em; text-transform: uppercase; color: #555555; margin: 0 0 10px; }
.device { color: #666666; font-size: 13px; margin-bottom: 6px; }
table { width: 100%; border-collapse: collapse; }
th, td { padding: 10px 0; border-bottom: 1px solid #e4e4e4; text-align: left; vertical-align: top; }
th { width: 42%; font-weight: 400; color: #333333; }
.value { font-family: ui-monospace, SFMono-Regular, Menlo, Consolas, monospace; font-size: 15px; }
.state { text-align: right; color: #666666; font-size: 13px; }
.state.bad { color: #b00020; }
.alert { display: none; border-left: 3px solid #b00020; background: #fff5f5; padding: 12px 14px; margin-bottom: 24px; }
.alert.show { display: block; }
.alert h2 { color: #b00020; margin-bottom: 6px; }
.alert ul { margin: 0; padding-left: 18px; font-size: 14px; }
.updated { color: #777777; font-size: 12px; margin-top: 10px; }
a { color: #0645ad; }
footer { border-top: 1px solid #dddddd; padding-top: 14px; color: #777777; font-size: 12px; display: flex; justify-content: space-between; gap: 12px; flex-wrap: wrap; }
@media (max-width: 520px) { .wrap, main { padding-left: 16px; padding-right: 16px; } .head { flex-direction: column; align-items: flex-start; gap: 6px; } th { width: 46%; } }
</style>
</head>
<body>
<header>
  <div class="wrap head">
    <div>
      <h1>FarSaver</h1>
      <p class="sub">Smart manhole monitoring</p>
    </div>
    <p class="status" id="status">Connected</p>
  </div>
</header>
<main>
  <div class="alert" id="alert">
    <h2>Attention needed</h2>
    <ul id="alert-list"></ul>
  </div>
  <section>
    <h2>Readings</h2>
    <p class="device" id="device">FarSaver manhole node</p>
    <table>
      <tbody>
        <tr><th scope="row">Gas</th><td class="value" id="gas-value">--</td><td class="state" id="gas-state">--</td></tr>
        <tr><th scope="row">Water level</th><td class="value" id="water-value">--</td><td class="state" id="water-state">--</td></tr>
        <tr><th scope="row">Cover</th><td class="value" id="cover-value">--</td><td class="state" id="cover-state">--</td></tr>
        <tr><th scope="row">Movement</th><td class="value" id="motion-value">--</td><td class="state" id="motion-state">--</td></tr>
        <tr><th scope="row">Temperature</th><td class="value" id="temp-value">--</td><td class="state" id="temp-state">--</td></tr>
        <tr><th scope="row">Humidity</th><td class="value" id="humidity-value">--</td><td class="state" id="humidity-state">--</td></tr>
      </tbody>
    </table>
    <p class="updated" id="updated">Waiting for a reading</p>
  </section>
  <section>
    <h2>Location</h2>
    <p><a id="location" href="#" target="_blank" rel="noreferrer">Open in Google Maps</a></p>
  </section>
  <footer>
    <span>FarSaver</span>
    <span>ESP32 manhole node</span>
  </footer>
</main>
<script>
const GAS_ALERT = 1500;
const WATER_ALERT = 60;

function setRow(valueId, stateId, value, text, bad) {
  document.getElementById(valueId).textContent = value;
  const cell = document.getElementById(stateId);
  cell.textContent = text;
  cell.className = bad ? "state bad" : "state";
}

function render(d) {
  const gas = Number(d.gas) || 0;
  const water = Number(d.water) || 0;
  const distance = Number(d.distance);
  const temperature = Number(d.temperature) || 0;
  const humidity = Number(d.humidity) || 0;
  const gasAlert = Boolean(d.gasAlert);
  const waterAlert = Boolean(d.waterAlert);
  const tilt = Boolean(d.tilt);
  const intrusion = Boolean(d.intrusion);

  document.getElementById("device").textContent = d.device || "FarSaver node";
  document.getElementById("location").href = "https://maps.google.com/?q=" + d.latitude + "," + d.longitude;

  setRow("gas-value", "gas-state", gas + " raw", gasAlert ? "High" : "Normal", gasAlert);
  const waterText = (waterAlert ? "High" : "Normal") + (Number.isFinite(distance) && distance >= 0 ? ", " + distance.toFixed(1) + " cm" : "");
  setRow("water-value", "water-state", Math.round(water) + "%", waterText, waterAlert);
  setRow("cover-value", "cover-state", tilt ? "Tilted" : "Closed", tilt ? "Check" : "Stable", tilt);
  setRow("motion-value", "motion-state", intrusion ? "Detected" : "Clear", intrusion ? "Check" : "Quiet", intrusion);
  setRow("temp-value", "temp-state", temperature.toFixed(1) + " C", temperature > 40 ? "Warm" : "Normal", temperature > 40);
  setRow("humidity-value", "humidity-state", Math.round(humidity) + "%", humidity > 90 ? "High" : "Normal", humidity > 90);

  const alerts = [];
  if (gasAlert) alerts.push("Gas is above " + GAS_ALERT + " raw.");
  if (waterAlert) alerts.push("Water level is at " + Math.round(water) + "%.");
  if (tilt) alerts.push("The cover is tilted or open.");
  if (intrusion) alerts.push("Movement detected inside the manhole.");

  document.getElementById("alert").classList.toggle("show", alerts.length > 0);
  const list = document.getElementById("alert-list");
  list.replaceChildren();
  alerts.forEach(function (text) {
    const item = document.createElement("li");
    item.textContent = text;
    list.appendChild(item);
  });

  document.getElementById("updated").textContent = "Updated " + new Date().toLocaleTimeString();
}

async function refresh() {
  try {
    const response = await fetch("/data", { cache: "no-store" });
    if (!response.ok) throw new Error("bad response");
    render(await response.json());
    document.getElementById("status").textContent = "Connected";
  } catch (error) {
    document.getElementById("status").textContent = "Offline";
  }
}

refresh();
setInterval(refresh, 3000);
</script>
</body>
</html>
)HTML";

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

  WiFi.mode(WIFI_STA);
  WiFi.setHostname("farsaver");
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);

  Serial.println();
  Serial.print("Connecting to Wi-Fi");
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 20000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Connected. Open http://");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Wi-Fi connection failed. Check the name and password.");
  }

  if (MDNS.begin("farsaver")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("mDNS ready at http://farsaver.local");
  }

  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", INDEX_HTML);
  });

  server.on("/data", HTTP_GET, [](AsyncWebServerRequest *request) {
    AsyncWebServerResponse *response = request->beginResponse(200, "application/json", buildJson());
    response->addHeader("Access-Control-Allow-Origin", "*");
    response->addHeader("Cache-Control", "no-store");
    request->send(response);
  });

  server.onNotFound([](AsyncWebServerRequest *request) {
    request->send(404, "text/plain", "Not found");
  });

  server.begin();
  Serial.println("Web server started");
  updateSensors();
}

void loop() {
  if (millis() - lastRead >= 2000) {
    lastRead = millis();
    updateSensors();
  }
}

void updateSensors() {
  if (DEMO_MODE) {
    data.gas = 280 + random(0, 900);
    data.water = 15 + random(0, 65);
    data.distance = MANHOLE_DEPTH_CM - (MANHOLE_DEPTH_CM * data.water / 100.0);
    data.tilt = random(0, 10) == 0;
    data.intrusion = random(0, 8) == 0;
    data.temperature = 27.0 + random(0, 60) / 10.0;
    data.humidity = 50 + random(0, 25);
  } else {
    data.gas = readGas();
    data.distance = readDistance();
    data.water = distanceToWaterPercent(data.distance);
    data.tilt = readTilt();
    data.intrusion = readIntrusion();
    readClimate();
  }

  bool alert = data.gas >= GAS_THRESHOLD || data.water >= WATER_ALERT_PERCENT || data.tilt || data.intrusion;
  digitalWrite(BUZZER_PIN, alert ? HIGH : LOW);
}

int readGas() {
  long total = 0;
  for (int i = 0; i < 8; i++) {
    total += analogRead(GAS_PIN);
    delay(3);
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
  return constrain(percent, 0, 100);
}

bool readTilt() {
  bool high = digitalRead(TILT_PIN) == HIGH;
  return TILT_ACTIVE_HIGH ? high : !high;
}

bool readIntrusion() {
  bool low = digitalRead(IR_PIN) == LOW;
  return IR_ACTIVE_LOW ? low : !low;
}

void readClimate() {
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  if (!isnan(temperature)) {
    data.temperature = temperature;
  }
  if (!isnan(humidity)) {
    data.humidity = humidity;
  }
}

String buildJson() {
  bool gasAlert = data.gas >= GAS_THRESHOLD;
  bool waterAlert = data.water >= WATER_ALERT_PERCENT;

  String json = "{";
  json += "\"device\":\"" + String(DEVICE_NAME) + "\",";
  json += "\"gas\":" + String(data.gas) + ",";
  json += "\"gasPercent\":" + String((int)(data.gas * 100.0 / 4095.0)) + ",";
  json += "\"gasAlert\":" + String(gasAlert ? "true" : "false") + ",";
  json += "\"water\":" + String(data.water) + ",";
  json += "\"waterAlert\":" + String(waterAlert ? "true" : "false") + ",";
  json += "\"distance\":" + String(data.distance, 1) + ",";
  json += "\"tilt\":" + String(data.tilt ? "true" : "false") + ",";
  json += "\"intrusion\":" + String(data.intrusion ? "true" : "false") + ",";
  json += "\"temperature\":" + String(data.temperature, 1) + ",";
  json += "\"humidity\":" + String(data.humidity, 1) + ",";
  json += "\"latitude\":" + String(LATITUDE, 6) + ",";
  json += "\"longitude\":" + String(LONGITUDE, 6) + ",";
  json += "\"uptime\":" + String(millis() / 1000) + ",";
  json += "\"rssi\":" + String(WiFi.RSSI()) + ",";
  json += "\"demo\":" + String(DEMO_MODE ? "true" : "false");
  json += "}";
  return json;
}
