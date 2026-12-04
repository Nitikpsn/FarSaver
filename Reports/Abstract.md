# Abstract

Manholes are a basic part of every city's drainage and utility network, yet most of them are inspected only when a problem is reported. Gas can collect inside a manhole without anyone noticing, water can rise quickly during heavy rain, and a damaged or missing cover can stay open for hours. Each of these situations can injure people and slow down repair work.

FarSaver is a low cost prototype that watches a manhole continuously and sends an alert when something goes wrong. An ESP32 board reads an MQ-2 gas sensor, an HC-SR04 ultrasonic sensor for water level, a tilt switch for the cover position, an IR sensor for movement inside the manhole, and a DHT11 for temperature and humidity. The readings are checked against adjustable thresholds. A buzzer gives a local warning, and the ESP32 can either publish the data on a Wi-Fi dashboard or send an SMS through a SIM800L module.

The project includes two firmware versions and a standalone web dashboard. The dashboard shows live values, a short history graph, a location link and a clear alert banner. It can run in demo mode when the hardware is not available.

The prototype was tested on a bench with simulated manhole conditions. Alerts triggered correctly for gas, water, cover tilt and movement. The web page updated within two seconds on a local network, and SMS messages arrived in about eight seconds on a 2G network. The total component cost is low enough for a small pilot installation. The design can be extended with GPS, solar power and a city wide dashboard in the future.
