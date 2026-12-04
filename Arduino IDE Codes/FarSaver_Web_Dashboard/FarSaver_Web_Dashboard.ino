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
<title>FarSaver Dashboard</title>
<style>
  :root { color-scheme: dark; }
  * { box-sizing: border-box; }
  body {
    margin: 0; font-family: system-ui, -apple-system, Segoe UI, Roboto, sans-serif;
    background: #0b1220; color: #e8eef8; padding: 20px;
  }
  .wrap { max-width: 920px; margin: 0 auto; }
  header { display: flex; justify-content: space-between; align-items: center; gap: 12px; margin-bottom: 18px; }
  h1 { font-size: 24px; margin: 0; }
  .sub { color: #8ea3bf; font-size: 13px; margin-top: 4px; }
  .dot { width: 9px; height: 9px; border-radius: 50%; display: inline-block; margin-right: 6px; background: #2bd47d; }
  .banner { display: none; background: #3a1119; border: 1px solid #7d2437; color: #ffd7de; padding: 14px 16px; border-radius: 12px; margin-bottom: 18px; }
  .banner.show { display: block; }
  .banner strong { display: block; margin-bottom: 6px; }
  .grid { display: grid; grid-template-columns: repeat(auto-fit, minmax(180px, 1fr)); gap: 14px; }
  .card { background: #121b2c; border: 1px solid #233249; border-radius: 14px; padding: 16px; }
  .card.warn { border-color: #7d2437; background: #1f1520; }
  .label { color: #8ea3bf; font-size: 13px; }
  .value { font-size: 28px; font-weight: 650; margin: 8px 0 4px; }
  .unit { font-size: 14px; color: #8ea3bf; font-weight: 400; }
  .state { font-size: 13px; color: #2bd47d; }
  .state.bad { color: #ff6b81; }
  footer { color: #6f819c; font-size: 12px; margin-top: 22px; display: flex; justify-content: space-between; flex-wrap: wrap; gap: 8px; }
</style>
</head>
<body>
<div class="wrap">
  <header>
    <div>
      <h1>FarSaver</h1>
      <div class="sub" id="device">Manhole monitoring</div>
    </div>
    <div class="sub"><span class="dot"></span><span id="link">Connected</span></div>
  </header>
  <div class="banner" id="banner"></div>
  <div class="grid">
    <div class="card" id="gasCard">
      <div class="label">Gas</div>
      <div class="value"><span id="gas">0</span> <span class="unit">raw</span></div>
      <div class="state" id="gasState">Normal</div>
    </div>
    <div class="card" id="waterCard">
      <div class="label">Water level</div>
      <div class="value"><span id="water">0</span><span class="unit">%</span></div>
      <div class="state" id="waterState">Normal</div>
    </div>
    <div class="card" id="tiltCard">
      <div class="label">Cover</div>
      <div class="value" id="tilt">Closed</div>
      <div class="state" id="tiltState">Stable</div>
    </div>
    <div class="card" id="irCard">
      <div class="label">Movement</div>
      <div class="value" id="ir">Clear</div>
      <div class="state" id="irState">No movement</div>
    </div>
    <div class="card">
      <div class="label">Temperature</div>
      <div class="value"><span id="temp">0</span><span class="unit"> C</span></div>
      <div class="state">Inside manhole</div>
    </div>
    <div class="card">
      <div class="label">Humidity</div>
      <div class="value"><span id="humidity">0</span><span class="unit">%</span></div>
      <div class="state">DHT11 reading</div>
    </div>
  </div>
  <footer>
    <span id="updated">Waiting for data</span>
    <span>FarSaver ESP32 node</span>
  </footer>
</div>
<script>
const gasAlert = 1500;
const waterAlert = 60;

function setCard(id, bad) {
  document.getElementById(id).classList.toggle("warn", bad);
}

function render(d) {
  document.getElementById("device").textContent = d.device || "Manhole monitoring";
  document.getElementById("gas").textContent = d.gas;
  document.getElementById("water").textContent = d.water;
  document.getElementById("tilt").textContent = d.tilt ? "Open" : "Closed";
  document.getElementById("ir").textContent = d.intrusion ? "Detected" : "Clear";
  document.getElementById("temp").textContent = Number(d.temperature).toFixed(1);
  document.getElementById("humidity").textContent = Number(d.humidity).toFixed(0);

  const gasBad = d.gasAlert;
  const waterBad = d.waterAlert;
  setCard("gasCard", gasBad);
  setCard("waterCard", waterBad);
  setCard("tiltCard", d.tilt);
  setCard("irCard", d.intrusion);

  document.getElementById("gasState").textContent = gasBad ? "Above threshold" : "Normal";
  document.getElementById("gasState").className = "state" + (gasBad ? " bad" : "");
  document.getElementById("waterState").textContent = waterBad ? "Flood risk" : "Normal";
  document.getElementById("waterState").className = "state" + (waterBad ? " bad" : "");
  document.getElementById("tiltState").textContent = d.tilt ? "Check the cover" : "Stable";
  document.getElementById("tiltState").className = "state" + (d.tilt ? " bad" : "");
  document.getElementById("irState").textContent = d.intrusion ? "Movement inside" : "No movement";
  document.getElementById("irState").className = "state" + (d.intrusion ? " bad" : "");

  const alerts = [];
  if (gasBad) alerts.push("Gas level has crossed " + gasAlert + " raw.");
  if (waterBad) alerts.push("Water level is above " + waterAlert + "%.");
  if (d.tilt) alerts.push("The cover is tilted or open.");
  if (d.intrusion) alerts.push("Movement detected inside the manhole.");

  const banner = document.getElementById("banner");
  banner.innerHTML = alerts.length ? "<strong>Attention needed</strong>" + alerts.join("<br>") : "";
  banner.classList.toggle("show", alerts.length > 0);

  document.getElementById("updated").textContent = "Updated " + new Date().toLocaleTimeString();
}

async function refresh() {
  try {
    const response = await fetch("/data", { cache: "no-store" });
    if (!response.ok) throw new Error("bad response");
    render(await response.json());
    document.getElementById("link").textContent = "Connected";
  } catch (error) {
    document.getElementById("link").textContent = "Connection lost";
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
