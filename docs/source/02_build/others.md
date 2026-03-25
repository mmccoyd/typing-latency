# Adapting to other boards

For adapting to a different microcontroller board,
you need to find the pinout for that board, pick pins
for the buttons and sensor, and add entries in `platformio.ini`
and `lib/tlt_common/src/config.h`.

The boards supported by the earlephilhower core are those that have folder names
in
[arduino-pico/variants](
https://github.com/earlephilhower/arduino-pico/tree/master/variants).

## platform.ini

In the `platform.ini` file,
create a new build environment for your board
following the pattern of the ones already there
that extend `env:earlephilhower_common`.

Use the folder name of your board from the variants folder for the `board = foo` line
in your build environment.

For example, the QT PY RP2040 from Adafruit has the folder name
in
[arduino-pico/variants](
https://github.com/earlephilhower/arduino-pico/tree/master/variants)
of `adafruit_qtpy`.

So you would create an environment:

```ini
xxx
```

## config.h

In the `lib/tlt_common/src/config.h` file,
create an ifdef guarded section for your board.

For the flag to control its inclusion,
look in the `extra_flags` field in the
[json file
](https://github.com/earlephilhower/arduino-pico/tree/master/tools/json)
for your board.
Use the one that looks like `ARDUINO_MAKER_BOARD`.

Create an ifdef guarded section using that flag.

You need to consult the pinout for your board and decide how you want
to wire the sensor and button circuits.
Then you need to use the pinout diagram to find the pin numbering
for those pins to fill in the sensor and button pin assignment lines
for your board.


For example,
for the QT Py 2040,
the [adafruit_qtpy.json](
https://github.com/earlephilhower/arduino-pico/blob/master/tools/json/adafruit_qtpy.json)
has `-DARDUINO_ADAFRUIT_QTPY_RP2040` in the `extra_flags` defines,
so you would use `ARDUINO_ADAFRUIT_QTPY_RP2040` in the ifdef guard.

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
xxx
#endif
```

For the same physical wiring plan as the XIAO boards,
the Adafruit QT Py [pinout](
https://learn.adafruit.com/adafruit-qt-py-2040/pinouts)
shows pin numbers of

-   Sensor: A2 pin 27 - third down on left
-   Button main: pin 4   - third up from bottom
-   Button second: pin 6 - second up from bottom
-   Button third: pin 3 - pin below power pin
