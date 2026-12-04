const STORAGE_KEY = "farsaver-api";
const REFRESH_MS = 3000;
const HISTORY_LIMIT = 40;
const GAS_ALERT = 1500;
const WATER_ALERT = 60;

const els = {
  modeBadge: document.getElementById("modeBadge"),
  connectionDot: document.getElementById("connectionDot"),
  connectionText: document.getElementById("connectionText"),
  deviceName: document.getElementById("deviceName"),
  locationLink: document.getElementById("locationLink"),
  lastSeen: document.getElementById("lastSeen"),
  alertBanner: document.getElementById("alertBanner"),
  alertTitle: document.getElementById("alertTitle"),
  alertList: document.getElementById("alertList"),
  gasCard: document.getElementById("gasCard"),
  gasPill: document.getElementById("gasPill"),
  gasValue: document.getElementById("gasValue"),
  gasSub: document.getElementById("gasSub"),
  waterCard: document.getElementById("waterCard"),
  waterPill: document.getElementById("waterPill"),
  waterValue: document.getElementById("waterValue"),
  waterSub: document.getElementById("waterSub"),
  coverCard: document.getElementById("coverCard"),
  coverPill: document.getElementById("coverPill"),
  coverValue: document.getElementById("coverValue"),
  coverSub: document.getElementById("coverSub"),
  motionCard: document.getElementById("motionCard"),
  motionPill: document.getElementById("motionPill"),
  motionValue: document.getElementById("motionValue"),
  motionSub: document.getElementById("motionSub"),
  tempValue: document.getElementById("tempValue"),
  tempSub: document.getElementById("tempSub"),
  humidityValue: document.getElementById("humidityValue"),
  humiditySub: document.getElementById("humiditySub"),
  chart: document.getElementById("historyChart"),
  chartEmpty: document.getElementById("chartEmpty"),
  apiInput: document.getElementById("apiInput"),
  connectBtn: document.getElementById("connectBtn"),
  demoBtn: document.getElementById("demoBtn"),
  connectionHelp: document.getElementById("connectionHelp"),
  deviceMeta: document.getElementById("deviceMeta")
};

const state = {
  mode: "demo",
  apiUrl: "",
  online: false,
  data: null,
  history: [],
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

function formatUptime(seconds) {
  const total = Math.max(0, Math.floor(toNumber(seconds)));
  if (total < 60) return total + "s";
  if (total < 3600) return Math.floor(total / 60) + "m";
  const hours = Math.floor(total / 3600);
  const minutes = Math.floor((total % 3600) / 60);
  return hours + "h " + minutes + "m";
}

function normalizeUrl(value) {
  let url = value.trim();
  if (!url) return "";
  if (!/^https?:\/\//i.test(url)) {
    url = "http://" + url;
  }
  return url.replace(/\/+$/, "");
}

function setHelp(message, isError) {
  els.connectionHelp.textContent = message;
  els.connectionHelp.classList.toggle("error", Boolean(isError));
}

function setPill(element, text, warn) {
  element.textContent = text;
  element.classList.toggle("warn", warn);
}

function updateModeUI() {
  if (state.mode === "demo") {
    els.modeBadge.textContent = "Demo mode";
    els.modeBadge.classList.remove("live");
    els.connectionDot.className = "dot";
    els.connectionText.textContent = "Demo";
    return;
  }

  els.modeBadge.textContent = "Live device";
  els.modeBadge.classList.add("live");

  if (state.online) {
    els.connectionDot.className = "dot live";
    els.connectionText.textContent = "Live";
  } else {
    els.connectionDot.className = "dot offline";
    els.connectionText.textContent = "Offline";
  }
}

function nextDemoReading() {
  const demo = state.demo;
  demo.tick += 1;

  demo.gas += random(-45, 45);
  if (Math.random() < 0.04) demo.gas += random(450, 1100);
  demo.gas = clamp(demo.gas, 120, 2800);

  demo.water += random(-1.4, 1.7);
  if (Math.random() < 0.03) demo.water += random(12, 32);
  demo.water = clamp(demo.water, 3, 92);

  demo.temperature = clamp(demo.temperature + random(-0.2, 0.2), 24, 35);
  demo.humidity = clamp(demo.humidity + random(-1, 1), 42, 82);

  const tilt = Math.random() < 0.02;
  const intrusion = Math.random() < 0.03;
  const gasAlert = demo.gas >= GAS_ALERT;
  const waterAlert = demo.water >= WATER_ALERT;
  const distance = 120 - (demo.water / 100) * 120;

  return {
    device: "FarSaver demo node",
    gas: Math.round(demo.gas),
    gasPercent: Math.round((demo.gas / 4095) * 100),
    gasAlert: gasAlert,
    water: Math.round(demo.water),
    waterAlert: waterAlert,
    distance: Math.round(distance * 10) / 10,
    tilt: tilt,
    intrusion: intrusion,
    temperature: Number(demo.temperature.toFixed(1)),
    humidity: Math.round(demo.humidity),
    latitude: 17.385044,
    longitude: 78.486671,
    uptime: demo.tick * 3,
    rssi: -52,
    demo: true
  };
}

function buildAlerts(data, gasAlert, waterAlert) {
  const alerts = [];
  if (gasAlert) alerts.push("Gas reading is above the safe limit.");
  if (waterAlert) alerts.push("Water has reached " + data.water + "% of the manhole depth.");
  if (data.tilt) alerts.push("The manhole cover is tilted or open.");
  if (data.intrusion) alerts.push("Movement was detected inside the manhole.");
  return alerts;
}

function render(data) {
  state.data = data;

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

  els.deviceName.textContent = data.device || "FarSaver node";
  els.locationLink.href = "https://maps.google.com/?q=" + lat + "," + lon;

  els.gasValue.textContent = gas;
  els.gasSub.textContent = "MQ-2 analog reading, " + Math.round((gas / 4095) * 100) + "% of full scale";
  setPill(els.gasPill, gasAlert ? "High" : "Normal", gasAlert);
  els.gasCard.classList.toggle("warn", gasAlert);

  els.waterValue.textContent = Math.round(water);
  els.waterSub.textContent = distance >= 0 ? "Distance to water " + distance.toFixed(1) + " cm" : "No distance reading";
  setPill(els.waterPill, waterAlert ? "High" : "Normal", waterAlert);
  els.waterCard.classList.toggle("warn", waterAlert);

  els.coverValue.textContent = tilt ? "Tilted" : "Closed";
  els.coverSub.textContent = tilt ? "Check the cover when it is safe" : "Tilt switch reports a closed cover";
  setPill(els.coverPill, tilt ? "Check" : "Stable", tilt);
  els.coverCard.classList.toggle("warn", tilt);

  els.motionValue.textContent = intrusion ? "Detected" : "Clear";
  els.motionSub.textContent = intrusion ? "Something is moving inside" : "IR sensor is quiet";
  setPill(els.motionPill, intrusion ? "Motion" : "Clear", intrusion);
  els.motionCard.classList.toggle("warn", intrusion);

  els.tempValue.textContent = temperature.toFixed(1);
  els.tempSub.textContent = temperature > 40 ? "Warmer than usual inside" : "DHT11 reading";

  els.humidityValue.textContent = Math.round(humidity);
  els.humiditySub.textContent = humidity > 90 ? "Very humid inside" : "Relative humidity";

  els.lastSeen.textContent = "Updated " + new Date().toLocaleTimeString();
  els.deviceMeta.textContent = "Uptime " + formatUptime(data.uptime) + " | Signal " + toNumber(data.rssi) + " dBm";

  const alerts = buildAlerts({ water: Math.round(water), tilt: tilt, intrusion: intrusion }, gasAlert, waterAlert);
  els.alertTitle.textContent = alerts.length === 1 ? "One thing needs attention" : "Attention needed";
  els.alertList.replaceChildren(
    ...alerts.map((text) => {
      const item = document.createElement("li");
      item.textContent = text;
      return item;
    })
  );
  els.alertBanner.classList.toggle("show", alerts.length > 0);

  state.history.push({
    gas: clamp((gas / 2500) * 100, 0, 100),
    water: water
  });
  if (state.history.length > HISTORY_LIMIT) {
    state.history.shift();
  }

  drawChart();
  updateModeUI();
}

async function refresh() {
  if (state.mode === "demo") {
    render(nextDemoReading());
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
    setHelp("Connected to " + state.apiUrl + ". Readings refresh every 3 seconds.", false);
    render(data);
  } catch (error) {
    state.online = false;
    setHelp("Could not reach " + state.apiUrl + ". Check that the ESP32 is on and this device is on the same network.", true);
    updateModeUI();
  } finally {
    clearTimeout(timeout);
    state.busy = false;
  }
}

function drawChart() {
  const canvas = els.chart;
  if (!canvas) return;

  const width = Math.max(320, canvas.clientWidth || 320);
  const height = 260;
  const dpr = window.devicePixelRatio || 1;

  canvas.width = Math.round(width * dpr);
  canvas.height = Math.round(height * dpr);

  const ctx = canvas.getContext("2d");
  ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
  ctx.clearRect(0, 0, width, height);

  const pad = { left: 36, right: 12, top: 16, bottom: 24 };
  const plotWidth = width - pad.left - pad.right;
  const plotHeight = height - pad.top - pad.bottom;

  ctx.font = "11px system-ui, sans-serif";
  ctx.textBaseline = "middle";

  for (let i = 0; i <= 4; i += 1) {
    const label = 100 - i * 25;
    const y = pad.top + (plotHeight * i) / 4;
    ctx.strokeStyle = "#1c2a40";
    ctx.lineWidth = 1;
    ctx.beginPath();
    ctx.moveTo(pad.left, y);
    ctx.lineTo(width - pad.right, y);
    ctx.stroke();
    ctx.fillStyle = "#6f819c";
    ctx.textAlign = "right";
    ctx.fillText(String(label), pad.left - 8, y);
  }

  const alertY = pad.top + plotHeight * (1 - 0.6);
  ctx.setLineDash([4, 4]);
  ctx.strokeStyle = "rgba(255, 100, 128, 0.45)";
  ctx.beginPath();
  ctx.moveTo(pad.left, alertY);
  ctx.lineTo(width - pad.right, alertY);
  ctx.stroke();
  ctx.setLineDash([]);
  ctx.fillStyle = "#ff8ba0";
  ctx.textAlign = "left";
  ctx.fillText("alert", pad.left + 4, alertY - 9);

  const count = state.history.length;
  els.chartEmpty.classList.toggle("show", count < 2);

  if (count === 0) {
    return;
  }

  const xFor = (index) => pad.left + (count === 1 ? 0 : (plotWidth * index) / (count - 1));
  const yFor = (value) => pad.top + plotHeight * (1 - clamp(value, 0, 100) / 100);

  const drawSeries = (key, color) => {
    ctx.beginPath();
    state.history.forEach((point, index) => {
      const x = xFor(index);
      const y = yFor(point[key]);
      if (index === 0) {
        ctx.moveTo(x, y);
      } else {
        ctx.lineTo(x, y);
      }
    });
    ctx.strokeStyle = color;
    ctx.lineWidth = 2;
    ctx.lineJoin = "round";
    ctx.lineCap = "round";
    ctx.shadowColor = color;
    ctx.shadowBlur = 8;
    ctx.stroke();
    ctx.shadowBlur = 0;

    const last = state.history[count - 1];
    ctx.beginPath();
    ctx.arc(xFor(count - 1), yFor(last[key]), 3, 0, Math.PI * 2);
    ctx.fillStyle = color;
    ctx.fill();
  };

  drawSeries("water", "#4cc3ff");
  drawSeries("gas", "#f5b544");
}

function startLive(url) {
  state.apiUrl = url;
  state.mode = "live";
  state.online = false;
  state.history = [];
  localStorage.setItem(STORAGE_KEY, url);
  els.apiInput.value = url;
  updateModeUI();
  setHelp("Trying " + url + "/data", false);
  drawChart();
  refresh();
}

function startDemo() {
  state.mode = "demo";
  state.online = false;
  state.history = [];
  setHelp("Demo mode is on. The readings are simulated. Enter the ESP32 address to switch to live data.", false);
  updateModeUI();
  drawChart();
  refresh();
}

els.connectBtn.addEventListener("click", () => {
  const url = normalizeUrl(els.apiInput.value);
  if (!url) {
    setHelp("Enter the address shown on the ESP32 serial monitor, for example http://192.168.1.42", true);
    els.apiInput.focus();
    return;
  }
  startLive(url);
});

els.apiInput.addEventListener("keydown", (event) => {
  if (event.key === "Enter") {
    els.connectBtn.click();
  }
});

els.demoBtn.addEventListener("click", () => {
  startDemo();
});

window.addEventListener("resize", drawChart);

const savedUrl = localStorage.getItem(STORAGE_KEY);
if (savedUrl) {
  state.apiUrl = savedUrl;
  state.mode = "live";
  els.apiInput.value = savedUrl;
} else {
  setHelp("Demo mode is on. The readings are simulated. Enter the ESP32 address to switch to live data.", false);
}

updateModeUI();
refresh();
setInterval(refresh, REFRESH_MS);
