const STORAGE_KEY = "farsaver-api";
const REFRESH_MS = 3000;
const GAS_ALERT = 1500;
const WATER_ALERT = 60;

const el = {
  mode: document.getElementById("mode"),
  alert: document.getElementById("alert"),
  alertList: document.getElementById("alert-list"),
  device: document.getElementById("device-name"),
  gasValue: document.getElementById("gas-value"),
  gasState: document.getElementById("gas-state"),
  waterValue: document.getElementById("water-value"),
  waterState: document.getElementById("water-state"),
  coverValue: document.getElementById("cover-value"),
  coverState: document.getElementById("cover-state"),
  motionValue: document.getElementById("motion-value"),
  motionState: document.getElementById("motion-state"),
  tempValue: document.getElementById("temp-value"),
  tempState: document.getElementById("temp-state"),
  humidityValue: document.getElementById("humidity-value"),
  humidityState: document.getElementById("humidity-state"),
  updated: document.getElementById("updated"),
  location: document.getElementById("location"),
  form: document.getElementById("connection-form"),
  api: document.getElementById("api"),
  help: document.getElementById("help"),
  meta: document.getElementById("meta"),
  demoButton: document.getElementById("demo-button")
};

const state = {
  mode: "demo",
  apiUrl: "",
  online: false,
  busy: false,
  demo: {
    gas: 340,
    water: 24,
    temperature: 28.4,
    humidity: 57,
    tick: 0
  }
};

function clamp(value, min, max) {
  return Math.min(max, Math.max(min, value));
}

function toNumber(value, fallback = 0) {
  const number = Number(value);
  return Number.isFinite(number) ? number : fallback;
}

function random(min, max) {
  return min + Math.random() * (max - min);
}

function normalizeUrl(value) {
  let url = value.trim();
  if (!url) return "";
  if (!/^https?:\/\//i.test(url)) {
    url = "http://" + url;
  }
  return url.replace(/\/+$/, "");
}

function formatUptime(seconds) {
  const total = Math.max(0, Math.floor(toNumber(seconds)));
  if (total < 60) return total + "s";
  if (total < 3600) return Math.floor(total / 60) + "m";
  return Math.floor(total / 3600) + "h " + Math.floor((total % 3600) / 60) + "m";
}

function setMode() {
  if (state.mode === "demo") {
    el.mode.textContent = "Demo data";
    return;
  }
  el.mode.textContent = state.online ? "Live" : "Offline";
}

function setHelp(message, isError = false) {
  el.help.textContent = message;
  el.help.classList.toggle("error", isError);
}

function setRow(valueElement, stateElement, value, stateText, bad = false) {
  valueElement.textContent = value;
  stateElement.textContent = stateText;
  stateElement.className = bad ? "state bad" : "state";
}

function demoReading() {
  const demo = state.demo;
  demo.tick += 1;

  demo.gas += random(-40, 40);
  if (Math.random() < 0.04) demo.gas += random(450, 1100);
  demo.gas = clamp(demo.gas, 150, 2600);

  demo.water += random(-1.2, 1.4);
  if (Math.random() < 0.03) demo.water += random(10, 28);
  demo.water = clamp(demo.water, 2, 90);

  demo.temperature = clamp(demo.temperature + random(-0.2, 0.2), 24, 35);
  demo.humidity = clamp(demo.humidity + random(-1, 1), 42, 82);

  const gas = Math.round(demo.gas);
  const water = Math.round(demo.water);
  const distance = 120 - (water / 100) * 120;

  return {
    device: "FarSaver demo node",
    gas: gas,
    gasPercent: Math.round((gas / 4095) * 100),
    gasAlert: gas >= GAS_ALERT,
    water: water,
    waterAlert: water >= WATER_ALERT,
    distance: Math.round(distance * 10) / 10,
    tilt: Math.random() < 0.02,
    intrusion: Math.random() < 0.02,
    temperature: Number(demo.temperature.toFixed(1)),
    humidity: Math.round(demo.humidity),
    latitude: 17.385044,
    longitude: 78.486671,
    uptime: demo.tick * 3,
    rssi: -52
  };
}

function render(data) {
  const gas = toNumber(data.gas);
  const water = clamp(toNumber(data.water), 0, 100);
  const distance = toNumber(data.distance, -1);
  const temperature = toNumber(data.temperature);
  const humidity = toNumber(data.humidity);
  const gasAlert = typeof data.gasAlert === "boolean" ? data.gasAlert : gas >= GAS_ALERT;
  const waterAlert = typeof data.waterAlert === "boolean" ? data.waterAlert : water >= WATER_ALERT;
  const tilt = Boolean(data.tilt);
  const intrusion = Boolean(data.intrusion);
  const lat = toNumber(data.latitude, 17.385044);
  const lon = toNumber(data.longitude, 78.486671);

  el.device.textContent = data.device || "FarSaver node";
  el.location.href = "https://maps.google.com/?q=" + lat + "," + lon;

  setRow(el.gasValue, el.gasState, gas + " raw", gasAlert ? "High" : "Normal", gasAlert);

  const waterNote = (waterAlert ? "High" : "Normal") + (distance >= 0 ? ", " + distance.toFixed(1) + " cm" : "");
  setRow(el.waterValue, el.waterState, Math.round(water) + "%", waterNote, waterAlert);

  setRow(el.coverValue, el.coverState, tilt ? "Tilted" : "Closed", tilt ? "Check" : "Stable", tilt);
  setRow(el.motionValue, el.motionState, intrusion ? "Detected" : "Clear", intrusion ? "Check" : "Quiet", intrusion);
  setRow(el.tempValue, el.tempState, temperature.toFixed(1) + " C", temperature > 40 ? "Warm" : "Normal", temperature > 40);
  setRow(el.humidityValue, el.humidityState, Math.round(humidity) + "%", humidity > 90 ? "High" : "Normal", humidity > 90);

  const alerts = [];
  if (gasAlert) alerts.push("Gas is above " + GAS_ALERT + " raw.");
  if (waterAlert) alerts.push("Water level is at " + Math.round(water) + "%.");
  if (tilt) alerts.push("The cover is tilted or open.");
  if (intrusion) alerts.push("Movement detected inside the manhole.");

  el.alert.hidden = alerts.length === 0;
  el.alertList.replaceChildren(
    ...alerts.map((text) => {
      const item = document.createElement("li");
      item.textContent = text;
      return item;
    })
  );

  el.updated.textContent = "Updated " + new Date().toLocaleTimeString();
  el.meta.textContent = "Uptime " + formatUptime(data.uptime) + " | Signal " + toNumber(data.rssi) + " dBm";

  setMode();
}

async function refresh() {
  if (state.mode === "demo") {
    render(demoReading());
    return;
  }

  if (state.busy || !state.apiUrl) {
    return;
  }

  state.busy = true;
  const controller = new AbortController();
  const timeout = setTimeout(() => controller.abort(), 5000);

  try {
    const response = await fetch(state.apiUrl + "/data", {
      cache: "no-store",
      signal: controller.signal
    });
    if (!response.ok) {
      throw new Error("HTTP " + response.status);
    }
    const data = await response.json();
    state.online = true;
    setHelp("Connected to " + state.apiUrl + ".", false);
    render(data);
  } catch (error) {
    state.online = false;
    setHelp("Could not reach " + state.apiUrl + ". Check the address and the network.", true);
    setMode();
  } finally {
    clearTimeout(timeout);
    state.busy = false;
  }
}

function startDemo() {
  state.mode = "demo";
  state.online = false;
  state.busy = false;
  setHelp("Demo data is shown until you connect to a device.", false);
  render(demoReading());
}

function startLive(url) {
  state.mode = "live";
  state.apiUrl = url;
  state.online = false;
  state.busy = false;
  localStorage.setItem(STORAGE_KEY, url);
  el.api.value = url;
  setHelp("Connecting to " + url + " ...", false);
  setMode();
  refresh();
}

el.form.addEventListener("submit", (event) => {
  event.preventDefault();
  const url = normalizeUrl(el.api.value);
  if (!url) {
    setHelp("Enter the address shown on the ESP32 serial monitor.", true);
    el.api.focus();
    return;
  }
  startLive(url);
});

el.demoButton.addEventListener("click", () => {
  startDemo();
});

const savedUrl = localStorage.getItem(STORAGE_KEY);
if (savedUrl) {
  state.apiUrl = savedUrl;
  state.mode = "live";
  el.api.value = savedUrl;
  setHelp("Connecting to " + savedUrl + " ...", false);
}

setMode();
refresh();
setInterval(refresh, REFRESH_MS);
