# Wiring and power

This page covers the connections for the full build. The web version uses everything except the SIM800L. The GSM version uses everything except the Wi-Fi link.

![FarSaver wiring schematic](images/farsaver-schematic.png)

The image above comes from the editable KiCad file in [../hardware/farsaver-wiring.kicad_sch](../hardware/farsaver-wiring.kicad_sch). A larger version is available at [images/farsaver-schematic.svg](images/farsaver-schematic.svg).

The power tree and the voltage dividers are on a separate sheet.

![FarSaver power and divider schematic](images/farsaver-power.png)

The source for that sheet is [../hardware/farsaver-power.kicad_sch](../hardware/farsaver-power.kicad_sch).

## Pin map

| Module | Module pin | ESP32 pin | Notes |
| --- | --- | --- | --- |
| MQ-2 gas sensor | VCC | 5V | The heater needs 5V |
| MQ-2 gas sensor | GND | GND | Common ground |
| MQ-2 gas sensor | AOUT | GPIO34 | Use a divider, see below |
| HC-SR04 ultrasonic | VCC | 5V | 5V gives a better range |
| HC-SR04 ultrasonic | GND | GND | Common ground |
| HC-SR04 ultrasonic | TRIG | GPIO18 | 3.3V logic is fine |
| HC-SR04 ultrasonic | ECHO | GPIO19 | 5V output, use a divider |
| Tilt sensor | VCC | 3.3V | Most modules work at 3.3V |
| Tilt sensor | GND | GND | Common ground |
| Tilt sensor | OUT | GPIO26 | Set `TILT_ACTIVE_HIGH` to match your module |
| IR obstacle sensor | VCC | 3.3V | |
| IR obstacle sensor | GND | GND | Common ground |
| IR obstacle sensor | OUT | GPIO27 | Set `IR_ACTIVE_LOW` to match your module |
| DHT11 | VCC | 3.3V | Add a 10k pull-up on DATA |
| DHT11 | GND | GND | Common ground |
| DHT11 | DATA | GPIO25 | |
| Buzzer | + | GPIO15 | Use a transistor for a loud buzzer |
| Buzzer | - | GND | |
| SIM800L | VCC | 4.0V buck output | Needs at least 2A available |
| SIM800L | GND | GND | Common ground |
| SIM800L | TX | GPIO16 | ESP32 receive pin |
| SIM800L | RX | GPIO17 | Use a divider, see below |

## Voltage dividers

The ESP32 pins are not 5V tolerant. Two signals need a divider.

### HC-SR04 echo

```
ECHO ---- 1k ----+---- GPIO19
                 |
                2k
                 |
                GND
```

This turns a 5V echo pulse into about 3.3V.

### MQ-2 analog output

```
AOUT ---- 10k ----+---- GPIO34
                  |
                 10k
                  |
                 GND
```

This halves the sensor output so the ADC stays in range. Check the divider with a multimeter before connecting the ESP32.

### SIM800L RX

The SIM800L RX pin expects a lower voltage than the ESP32 TX pin provides.

```
GPIO17 ---- 1k ----+---- SIM800L RX
                   |
                  2k
                   |
                  GND
```

## Power

The ESP32 and the sensors can share a 5V supply. The SIM800L should not. It draws short bursts of current that can reach 2A, and a weak supply will make it reset or drop the network.

A safe setup is:

1. A 5V adapter rated for at least 2A feeds the ESP32 and the 5V sensors.
2. A buck converter set to 4.0V feeds the SIM800L from the same 5V source.
3. Put a 1000uF electrolytic capacitor across the SIM800L VCC and GND, close to the module.
4. Connect all grounds together.

Do not power the SIM800L from the ESP32 3.3V pin or from the 5V pin directly. Both will cause unstable behaviour.

## Mounting notes

- Fix the ultrasonic sensor at the top of the manhole, facing the floor. Keep the cone clear of pipes and cables.
- Use a waterproof ultrasonic sensor for a real installation. The HC-SR04 is fine for a bench prototype but will not survive a wet manhole.
- Place the MQ-2 near the top of the manhole where gas collects. Leave the vent open.
- Fix the tilt sensor to the cover, not the frame.
- Point the IR sensor at the underside of the cover so a lifted lid is detected.
- Keep the SIM800L antenna away from the ESP32 antenna. The GSM transmit burst can disturb Wi-Fi if the antennas are too close.

## First power up

1. Connect the ESP32 alone and upload the sketch.
2. Open the Serial Monitor at 115200 baud and check for startup messages.
3. Add the DHT11 and confirm temperature and humidity.
4. Add the ultrasonic sensor and check the distance reading against a tape measure.
5. Add the gas sensor and let it warm up before setting a threshold.
6. Add the tilt and IR sensors and check that the values change when you move a lid or a hand.
7. Add the SIM800L last, with the buck converter and capacitor in place.
