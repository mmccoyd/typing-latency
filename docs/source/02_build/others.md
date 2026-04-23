# Adapting to other boards

There are many RP2040 and RP2350 microcontroller boards
that you could use for the tester.
The practical constraint for easier adaption
is that they need to be included in the
[arduino-pico](
https://github.com/earlephilhower/arduino-pico)
core created by
[earlephilhower](https://github.com/earlephilhower),
as we assume that core exists.


The boards supported by the earlephilhower core are those that have folder names
in
[arduino-pico/variants](https://github.com/earlephilhower/arduino-pico/tree/master/variants).
So first check there to see if your board is supported.

Then you need to find the
[pinout](https://en.wikipedia.org/wiki/Pinout)
diagram and reference for the board you want to use.
The reference describes what each pin on your board can do and
how to set that up if needed.



Then plan how you want to wire up the latency tester
{doc}`circuit <../02_build/index>`
using that board and pick the pins you want to use
for the buttons and sensor.


Next add entries in `tlt_firmware/platformio.ini` for the board
and in `tlt_firmware/lib/tlt_common/src/config.h` for the pins.

<!-- vale Google.Headings = NO -->

## platform.ini

The `platform.io` [file](
https://docs.platformio.org/en/latest/projectconf/index.html)
is how PlatformIO sets up a build environment.
Here you set up a new environment to build like the others, but
using the specifics for your board from the `arduino-pico` core.

In the `tlt_firmware/platform.ini` file,
create a new build environment for your board
following the pattern of the ones already there
that extend `env:earlephilhower_common`.

For the `board = foo` line
in your build environment,
use the folder name of your board from the
`arduino-pico`
[variants folder](https://github.com/earlephilhower/arduino-pico/tree/master/variants).

For example, the QT PY RP2040 from Adafruit has the folder name
in
[variants](
https://github.com/earlephilhower/arduino-pico/tree/master/variants)
of `adafruit_qtpy`.

So you would create an environment:

```ini
; My favorite other board... (which here already existed ...)
[env:my_favorite_board_env_name]
extends = env:earlephilhower_common
board = adafruit_qtpy
```

The environment name, here `my_favorite_board_env_name`,
shows up in the PlatformIO user interface to select this build
and in the build logs,
but doesn't create the link to the next step.
That link is described below.

## config.h

The `config.h` file is internal to the firmware
and is read to find the pin assignments to use for the buttons
and the sensor.
Here you configure those pins based on your reading of the pinout
diagram for your board and your decisions of what pins to use
based on how you decide to wire the breadboard for your board.

In the `tlt_firmware/lib/tlt_common/src/config.h` file,
create a `ifdef` guarded section for your board.

For the flag to control its inclusion,
the `#ifdef FOO`,
look in the `extra_flags` field in the `arduino-pico` core
[json file](https://github.com/earlephilhower/arduino-pico/tree/master/tools/json)
for your board.
Use the one that looks like `ARDUINO_MAKER_BOARD`.

For example,
the
[adafruit_qtpy.json](https://github.com/earlephilhower/arduino-pico/blob/master/tools/json/adafruit_qtpy.json)
has `-DARDUINO_ADAFRUIT_QTPY_RP2040` in the `extra_flags` defines,
so you would use `ARDUINO_ADAFRUIT_QTPY_RP2040` in the `ifdef` guard.
Stripping out the `-D` at the start of it, which is just saying define this.

Create a `ifdef` guarded section using that flag, such as

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040

#endif
```

Next, you need to give your board a name, for use in the logs and the graph utility.
That's up to you, but company and board are a good default format.

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";

#endif
```

Next, consult the pinout for your board and decide how you want
to wire the sensor and button circuits.
Then use the pinout diagram to find the pin numbering
for those pins to fill in the sensor and button pin assignment lines
for your board.

For example,
if, from looking at the Adafruit QT Py 2040
[pinout](https://learn.adafruit.com/adafruit-qt-py-2040/pinouts),
you decided to use the same physical wiring plan as the XIAO boards,
you would pick pins of

-   Sensor: A2 pin 27, third down on left
-   Button main: pin 4, third up from bottom
-   Button second: pin 6, second up from bottom
-   Button third: pin 3, pin below power pin

(Which is what was decided for the already existing Adafruit QTPy.)

So you would create:

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";
constexpr Pin kSensorPin = 27;       // Labeled A2, chip pin 27
constexpr Pin kButtonMainPin = 4;    // Labeled MI, chip pin 4
constexpr Pin kButtonSecondPin = 6;  // Labeled SCK, chip pin 6
constexpr Pin kButtonThirdPin = 3;   // Labeled MO, chip pin 3
#endif
```

With handy end of line comments to help
future you understand how you came up with those numbers.

<!-- spellchecker:ignore DARDUINO -->
