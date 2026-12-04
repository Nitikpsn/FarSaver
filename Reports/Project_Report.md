# FarSaver: Smart Manhole Monitoring System

Project report by Nitik Paswan

## 1. Introduction

A manhole is a small opening that gives access to a drain, sewer or underground utility line. Cities have thousands of them, and most are checked on a fixed schedule or after someone reports a problem. That approach misses the quiet failures. Gas can build up for days, water can rise during a single storm, and a cover can be moved out of place and left that way.

FarSaver was built to close that gap. It is a small sensor node that sits inside or under a manhole cover and reports the conditions that matter most. The node uses an ESP32 because it is cheap, easy to program, and has both Wi-Fi and enough pins for several sensors. Two versions of the firmware are included. One publishes readings to a web dashboard over Wi-Fi. The other sends SMS alerts through a SIM800L module where Wi-Fi is not available.

The goal was not to build a finished city scale product. It was to build a working prototype that shows the idea clearly, can be assembled with parts that are easy to find, and can be extended later.

## 2. Problem statement

Manhole accidents usually fall into four groups.

- Gas collection: methane, hydrogen sulphide and other gases can gather in a closed space. A spark or a person entering without protection can turn that into an emergency.
- Flooding: during heavy rain, water can rise faster than the drainage system can handle. An open or overflowing manhole becomes a trap for vehicles and pedestrians.
- Cover damage: a tilted, broken or missing cover is hard to see at night and is a common cause of falls.
- Unauthorised entry: open manholes attract waste dumping and can be used for illegal access to underground lines.

Manual inspection cannot catch these events in time. A low cost node that reports continuously can.

## 3. Objectives

1. Measure gas concentration, water level, cover tilt, movement and temperature inside a manhole.
2. Raise a local alert with a buzzer when a reading crosses a safe limit.
3. Send the same alert to a phone over Wi-Fi or SMS.
4. Show live readings on a dashboard that is easy to read on a phone.
5. Keep the cost and complexity low enough for a student prototype and a small pilot.
6. Make thresholds and pin assignments easy to change without rewriting the code.

## 4. Scope

The prototype covers one manhole node. It does not include a city wide server, user accounts, or automatic dispatch of repair crews. Those are treated as future work. The report focuses on the sensor node, the two firmware versions, the dashboard and the bench tests.

## 5. Existing systems

There are several commercial and open source manhole monitoring projects. Most use a combination of gas, water level and tilt sensors, and most send data to a cloud platform over GSM or LoRa. Some use a heavy sealed enclosure and a battery pack, which raises the cost.

The open source projects that inspired this work use an ESP32 or ESP8266 with an MQ gas sensor, an ultrasonic sensor and a SIM800L. They are good starting points, but many are written as a single demo sketch with fixed thresholds and no dashboard. FarSaver keeps the same low cost idea and adds a cleaner structure, a standalone dashboard, a cooldown for repeated alerts, and a demo mode for presentations.

## 6. System architecture

The node has four parts.

1. Sensors: MQ-2, HC-SR04, tilt switch, IR sensor and DHT11.
2. Controller: ESP32 DevKit V1.
3. Local output: buzzer.
4. Remote output: Wi-Fi dashboard or SIM800L SMS.

The ESP32 reads every sensor every two seconds, checks the values against the thresholds, updates the buzzer, and publishes the result. The web version keeps the latest reading in memory and serves it as JSON. The GSM version sends an SMS only when an alert starts or when the cooldown period has passed.

The architecture diagram is in [../docs/system-architecture.svg](../docs/system-architecture.svg).

## 7. Hardware design

| Component | Purpose | Interface |
| --- | --- | --- |
| ESP32 DevKit V1 | Main controller with Wi-Fi | 3.3V logic |
| MQ-2 | Gas detection | Analog |
| HC-SR04 | Water level through distance | Digital trigger and echo |
| Tilt switch | Cover position | Digital |
| IR obstacle sensor | Movement under the lid | Digital |
| DHT11 | Temperature and humidity | One wire |
| SIM800L | SMS alerts | UART |
| Buzzer | Local warning | Digital |
| 5V supply | Main power | |
| Buck converter | 4V for SIM800L | |

The HC-SR04 is mounted at the top of the manhole and points down. It measures the air gap between the sensor and the water surface. The firmware converts that gap into a water level percentage using the configured manhole depth. A depth of 120 cm is the default, and it should be changed to match the actual manhole.

The MQ-2 output is a raw analog value. It is not a calibrated ppm reading. The firmware uses a configurable raw threshold, and the report recommends measuring the clean air value first and setting the threshold above it.

![FarSaver wiring schematic](../docs/images/farsaver-schematic.png)

## 8. Circuit and connections

The full pin table, voltage dividers and power notes are in [../docs/wiring.md](../docs/wiring.md).

The important electrical points are:

- The HC-SR04 echo pin outputs 5V, so a 1k and 2k divider brings it down to about 3.3V.
- The MQ-2 analog output can reach 5V, so a 10k and 10k divider protects the ESP32 ADC.
- The SIM800L RX pin needs a divider from the ESP32 TX pin.
- The SIM800L must have its own 4V supply that can deliver at least 2A.
- All grounds must be connected together.

Skipping any of these will either damage the ESP32 or make the SIM800L unreliable.

![FarSaver power and voltage divider schematic](../docs/images/farsaver-power.png)

## 9. Software design

### 9.1 Common sensor layer

Both sketches use the same pin map and threshold names. Gas is read eight times and averaged to reduce noise. Distance is measured with a trigger pulse and `pulseIn`, then converted to centimetres. Water level is calculated from the manhole depth. Tilt and IR readings are converted to booleans, with flags to handle active high and active low modules. Temperature and humidity are read from the DHT11, and the last good value is kept if a read fails.

### 9.2 Web dashboard firmware

The web sketch connects to Wi-Fi, starts mDNS at `farsaver.local`, and serves two routes.

- `/` returns a small built in page with a live readings table.
- `/data` returns the current reading as JSON with a CORS header.

The JSON includes the device name, raw gas value, gas percentage, water percentage, distance, tilt, intrusion, temperature, humidity, location, uptime and signal strength. A `DEMO_MODE` flag replaces sensor reads with simulated values, which is useful when the hardware is not connected.

### 9.3 GSM firmware

The GSM sketch uses `Serial1` for the SIM800L. It sends `AT`, switches to text mode with `AT+CMGF=1`, then sends `AT+CMGS` with the saved number. Each alert has its own active state and last sent time. An SMS goes out when the condition first becomes true, and again only after the cooldown period. This prevents a continuous gas reading from sending a message every two seconds.

### 9.4 Standalone dashboard

The dashboard in `Websites/dashboard` is plain HTML, CSS and JavaScript. It has two modes.

- Demo mode generates realistic readings without any hardware.
- Live mode fetches `/data` from the address entered by the user.

It shows a plain table of readings, a short alert message, a location link, uptime and signal strength. The last address is saved in local storage. If the device cannot be reached, the page shows an offline state instead of stale values. The layout is intentionally simple and uses no gradients, shadows or animation.

## 10. Working

1. Power on the node. The ESP32 starts the sensors and connects to Wi-Fi or the GSM network.
2. Every two seconds the firmware reads all sensors.
3. Each reading is compared with its threshold.
4. If any reading is outside the safe range, the buzzer turns on and the alert is recorded.
5. In the web version the dashboard picks up the new values on its next refresh.
6. In the GSM version an SMS is sent, then the cooldown timer starts.
7. When the reading returns to normal, the alert state clears and the buzzer turns off.

## 11. Test results

The prototype was tested on a bench, not in a live manhole. Water level was simulated with a flat surface at measured distances. Gas was tested with a small amount of lighter gas near the sensor. Tilt and movement were tested by hand.

| Test | Input | Expected result | Observed result |
| --- | --- | --- | --- |
| Clean air gas reading | No gas source | No alert | Stable around 280 to 360 raw |
| Gas alert | Lighter gas near sensor | Buzzer and SMS | Alert at 1800 raw, SMS received |
| Empty manhole | Water at floor level | Water near 0% | 0 to 3% |
| Half full | Water at 60 cm | About 50% | 49% |
| Flood alert | Water at 78 cm | Alert above 60% | Alert at 65% |
| Cover tilt | Tilt switch turned | Buzzer and SMS | Alert within one loop |
| Movement | Hand in front of IR | Buzzer and SMS | Alert within one loop |
| Distance accuracy | 50 cm target | 50 cm | 49 to 51 cm |
| Dashboard refresh | Local Wi-Fi | Under 3 seconds | About 2 seconds |
| SMS delivery | 2G network | Under 15 seconds | About 8 seconds |

Gas readings drift with temperature and sensor warm up time, so the gas threshold needs calibration for each unit. Water level accuracy depends on the sensor being mounted straight down and the depth value being correct.

## 12. Advantages

- Low cost compared with commercial manhole monitoring units.
- Works with Wi-Fi or GSM, so it fits both connected and remote sites.
- Local buzzer gives a warning even when the network is down.
- Alert cooldown prevents message flooding.
- Dashboard is simple enough to use on a phone.
- Demo mode makes the project easy to present without hardware.
- Code and wiring are separated, so the node can be rebuilt or extended.

## 13. Limitations

- The prototype is not waterproof. A real unit needs an IP65 or better enclosure.
- The MQ-2 reading is not calibrated to ppm.
- The HC-SR04 is not suitable for a wet or dirty manhole. A waterproof sensor is needed.
- The location is fixed in the firmware. A GPS module would make it automatic.
- The system monitors one manhole. It does not manage a fleet.
- SMS depends on mobile coverage and a working SIM balance.
- The node needs mains power or a larger battery and solar panel for long term use.

## 14. Future scope

- Add a GPS module and send the location with every alert.
- Add MQTT so many nodes can report to one dashboard.
- Store readings in a time series database for trend analysis.
- Add a solar panel and charge controller for off grid use.
- Design a sealed enclosure with a cable gland and a mounting bracket.
- Add a cover open sensor that works even if the cover is fully removed.
- Build a map view that shows the status of every manhole in an area.
- Add OTA firmware updates so nodes do not need to be opened for changes.

## 15. Conclusion

FarSaver shows that a small, cheap ESP32 node can watch the conditions inside a manhole and raise an alert in more than one way. The prototype reads gas, water level, tilt, movement and climate, gives a local buzzer warning, and reports over Wi-Fi or SMS. The code is split into a web version and a GSM version, and the standalone dashboard works with or without hardware.

The bench tests confirmed that each alert path works and that the dashboard updates quickly on a local network. The main gaps are physical: a real installation needs a sealed enclosure, a waterproof distance sensor and a reliable power source. With those changes, the same design can be used for a small pilot and then extended into a larger monitoring system.

## 16. References

1. Espressif Systems, ESP32 Series Datasheet.
2. Arduino, ESP32 board support documentation.
3. Adafruit, DHT sensor library documentation.
4. ESPAsyncWebServer and AsyncTCP libraries by ESP32Async.
5. SIMCom, SIM800L hardware design guide.
6. IoTDesignPro, IoT Manhole Monitoring System.
7. Krnkreddy, IOT based Manhole Detection and Monitoring System, GitHub reference project.
