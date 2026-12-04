# FarSaver

FarSaver is a smart manhole monitoring system built on the ESP32. It keeps an eye on the conditions inside a manhole and warns the right people before a small problem turns into a dangerous one.

The system reads gas, water level, cover tilt, lid movement, temperature and humidity. It can report those readings in two ways: a live Wi-Fi dashboard that runs on the ESP32 itself, or SMS alerts sent through a SIM800L module. Both versions use the same sensor set, so you can build one and add the other later.

This project was built by Nitik Paswan.

## Why this exists

Manholes are everywhere, but most of them are only checked when someone complains. Gas can build up quietly, rainwater can rise fast, and a missing or tilted cover is easy to miss until an accident happens. FarSaver puts a low cost sensor node inside the manhole and sends an alert as soon as something looks wrong.

## Features

- Gas detection using an MQ-2 sensor
- Water level measurement using an HC-SR04 ultrasonic sensor
- Cover tilt detection using a tilt switch
- Lid or intrusion detection using an IR sensor
- Temperature and humidity readings using a DHT11
- Local buzzer for anyone standing nearby
- Wi-Fi dashboard with live readings and a JSON API
- SMS alerts through SIM800L with a cooldown so the phone does not get spammed
- Fixed location link in alerts and on the dashboard

## Two ways to run it

### Wi-Fi dashboard

The ESP32 connects to your router, hosts a small web page and exposes a JSON endpoint. Open the IP address in a browser on the same network and you get live readings. You can also open the standalone dashboard in the `Websites` folder and point it at the ESP32.

Best for homes, apartments, campuses and any place with Wi-Fi coverage.

### GSM alerts

The ESP32 talks to a SIM800L module and sends an SMS when gas, water or tilt crosses a threshold. No router is needed. The phone number and location link are set at the top of the sketch.

Best for remote sites where Wi-Fi is not available.

## Folder structure

```
FarSaver/
  Arduino IDE Codes/
    FarSaver_Web_Dashboard/
      FarSaver_Web_Dashboard.ino
    FarSaver_GSM_Alert/
      FarSaver_GSM_Alert.ino
  Websites/
    dashboard/
      index.html
      style.css
      script.js
  Reports/
    Abstract.md
    Project_Report.md
  hardware/
    farsaver-wiring.kicad_sch
    farsaver-power.kicad_sch
  docs/
    images/
      farsaver-schematic.png
      farsaver-schematic.svg
      farsaver-power.png
      farsaver-power.svg
    wiring.md
    system-architecture.svg
  README.md
```

## Hardware

| Part | Quantity | Notes |
| --- | --- | --- |
| ESP32 DevKit V1 | 1 | Any ESP32 board with enough GPIO pins will work |
| MQ-2 gas sensor | 1 | Analog output |
| HC-SR04 ultrasonic sensor | 1 | Use a waterproof version such as JSN-SR04T for real manholes |
| Tilt switch or tilt sensor module | 1 | Detects a lifted or tilted cover |
| IR obstacle sensor | 1 | Detects movement under the lid |
| DHT11 | 1 | Temperature and humidity |
| SIM800L | 1 | Only needed for the SMS version |
| Buzzer | 1 | Optional but useful during testing |
| 5V power supply | 1 | The SIM800L needs a stable supply that can handle short current spikes |
| Buck converter | 1 | Set it to about 4.0V for the SIM800L |

## Wiring

Full pin details and power notes are in [docs/wiring.md](docs/wiring.md). The short version:

| Sensor | ESP32 pin |
| --- | --- |
| MQ-2 analog out | GPIO34 |
| HC-SR04 trigger | GPIO18 |
| HC-SR04 echo | GPIO19 |
| Tilt sensor out | GPIO26 |
| IR sensor out | GPIO27 |
| DHT11 data | GPIO25 |
| Buzzer | GPIO15 |
| SIM800L TX to ESP32 RX | GPIO16 |
| SIM800L RX from ESP32 TX | GPIO17 |

The HC-SR04 echo pin outputs 5V while the ESP32 expects 3.3V, so use a voltage divider on that line. The SIM800L is the other part that needs care. It draws sudden bursts of current, so power it from a supply that can deliver at least 2A and never from the ESP32 3.3V pin.

## Schematic diagrams

The editable KiCad source for the full node is in [hardware/farsaver-wiring.kicad_sch](hardware/farsaver-wiring.kicad_sch). The exported image is below. Click the image or open the SVG for a version you can zoom into.

[![FarSaver wiring schematic](docs/images/farsaver-schematic.png)](docs/images/farsaver-schematic.svg)

The power tree and the three voltage dividers have their own sheet in [hardware/farsaver-power.kicad_sch](hardware/farsaver-power.kicad_sch).

[![FarSaver power and divider schematic](docs/images/farsaver-power.png)](docs/images/farsaver-power.svg)

Both files open in KiCad. The export steps are in [hardware/README.md](hardware/README.md).

## Getting started

### 1. Install the Arduino IDE

Install the Arduino IDE and add ESP32 board support. Under Boards Manager, search for `esp32` and install the package by Espressif.

### 2. Install the libraries

Open Library Manager and install:

- `DHT sensor library` by Adafruit
- `Adafruit Unified Sensor`
- `ESPAsyncWebServer` by ESP32Async
- `AsyncTCP` by ESP32Async

If you are using the GSM version you only need the DHT libraries.

### 3. Open a sketch

For the web version, open `Arduino IDE Codes/FarSaver_Web_Dashboard/FarSaver_Web_Dashboard.ino` and fill in your Wi-Fi name and password near the top.

For the GSM version, open `Arduino IDE Codes/FarSaver_GSM_Alert/FarSaver_GSM_Alert.ino` and set:

- `ALERT_NUMBER` to the phone number that should receive alerts, in international format
- `DEVICE_NAME` to a name for this manhole
- `MAP_LINK` to the Google Maps link for the location

### 4. Upload

Select your ESP32 board and the correct port, then upload. Open the Serial Monitor at 115200 baud to watch the readings and any error messages.

### 5. Open the dashboard

The serial monitor prints the ESP32 IP address after it connects. Open that address in a browser.

You can also open `Websites/dashboard/index.html` directly. It starts in demo mode with simulated readings. Enter the ESP32 address in the connection box to switch to live data. The browser saves the address for next time.

## Dashboard

The standalone dashboard has:

- A plain table for gas, water, cover, movement, temperature and humidity
- A short alert message when something needs attention
- A location link
- A connection form for the ESP32 address
- A demo mode so the page is useful without hardware

The page uses a white background, system fonts and simple borders. There are no gradients, shadows or animations.

The ESP32 also serves the same simple layout at `/`. That page is handy when you only have a phone and want a quick check.

## JSON API

The web dashboard sketch exposes one endpoint:

```
GET http://<esp32-ip>/data
```

Example response:

```json
{
  "gas": 412,
  "gasAlert": false,
  "water": 38,
  "waterAlert": false,
  "distance": 74,
  "tilt": false,
  "intrusion": false,
  "temperature": 29.4,
  "humidity": 61,
  "uptime": 1820,
  "rssi": -58
}
```

`gas` is the raw analog value from the MQ-2. It is not a calibrated ppm reading. `water` is the estimated water level as a percentage of the sensor depth. `distance` is the measured air gap in centimetres.

The response includes a CORS header so the dashboard can be opened from a file or another host.

## Thresholds

All thresholds live near the top of each sketch. Change them to suit your manhole.

| Setting | Default | Meaning |
| --- | --- | --- |
| `GAS_THRESHOLD` | 1500 | Raw MQ-2 value that counts as a gas alert |
| `WATER_ALERT_PERCENT` | 60 | Water level that counts as a flood alert |
| `TILT_ACTIVE_HIGH` | true | Set to false if your tilt module outputs low when tilted |
| `IR_ACTIVE_LOW` | true | Most IR modules pull low when they see an object |
| `ALERT_COOLDOWN` | 10 minutes | Minimum time between repeated SMS alerts |
| `MANHOLE_DEPTH_CM` | 120 | Distance from the ultrasonic sensor to the manhole floor |

Gas sensors need a warm up time and a clean air baseline. Let the MQ-2 run for a few hours, note the value in clean air, and set the threshold above that. A number copied from someone else will not fit your sensor.

## Testing without hardware

The standalone dashboard has a demo mode that generates realistic readings and fires random alerts. This is useful for showing the project in a review or presentation when the hardware is not available.

The ESP32 web sketch has a `DEMO_MODE` flag. Turn it on to publish simulated values over the API without connecting sensors. Turn it off when the real sensors are wired.

## What I would add next

- A GPS module so the location updates automatically
- MQTT support for a city wide dashboard
- Solar power and a battery
- A history database so trends can be reviewed
- Multiple manhole nodes on one map

## Project report

The written report and abstract are in the `Reports` folder. They cover the problem, the design, the circuit, the software and the test results in more detail.

## License

MIT. See [LICENSE](LICENSE).
