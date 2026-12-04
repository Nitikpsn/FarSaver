# KiCad files

This folder holds the editable schematics for the FarSaver node.

- `farsaver-wiring.kicad_sch` shows the ESP32, every sensor, the SIM800L, the buzzer and the power notes.
- `farsaver-power.kicad_sch` shows the power tree and the voltage dividers for the HC-SR04 echo, the MQ-2 output and the SIM800L RX line.

Open either file in KiCad 9 or newer. KiCad will create a project file the first time you save.

## Exporting images

The PNG and SVG images in `docs/images` were built from these files with the KiCad command line tool.

```bash
kicad-cli sch export svg --exclude-drawing-sheet --output docs/images/farsaver-schematic.svg hardware/farsaver-wiring.kicad_sch
kicad-cli sch export pdf --exclude-drawing-sheet --output /tmp/farsaver-schematic.pdf hardware/farsaver-wiring.kicad_sch
pdftoppm -png -r 150 -singlefile /tmp/farsaver-schematic.pdf docs/images/farsaver-schematic
```

The same commands work for `farsaver-power.kicad_sch`. Change the input and output names.

## Changing the schematic

The sheets are drawn with plain wires, boxes and text so they are easy to edit. If you change a pin or add a module, update the matching pin in the firmware and the table in `docs/wiring.md` as well.

The divider values are only a guide. Measure the output with a multimeter before connecting the ESP32.
