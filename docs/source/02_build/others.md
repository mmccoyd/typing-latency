# Adapting to other boards

There are many RP2040 and RP2350 microcontroller boards
that you could use for the tester.
The practical constraint for easier use
is that they need to be included in the
[arduino-pico](
https://github.com/earlephilhower/arduino-pico)
core created by
[earlephilhower](https://github.com/earlephilhower).

## Overview

You'll need to research some settings for your board,
plan how you want to wire it,
and make changes to two firmware file sections.
The file sections start out as:

```ini
; === User custom board: env template (my_foo_board)
; [env:my_foo_board]                   ; name as my_<something>
; extends = env:earlephilhower_common  ; leave as is
; board = pimoroni_tiny2350-But-what-platformio-needs-for-your-board
```

```C
// === User custom board (my_foo_board)
#ifdef ARDUINO_SOME_SUPPORTED_BOARD_BUT_FIND_WHAT_IS_NEEDED
constexpr auto kBoardName = "My custom board modeled on Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
constexpr Pin kButtonDevPin = 29;    // A3, row 4 on left for a top left button
#endif
```


## Plan

First check that the board you want to use is supported by the
[arduino-pico](https://github.com/earlephilhower/arduino-pico)
Arduino core.
Their README lists what they support.
Though the more definitive list is the folder names in the
[arduino-pico/variants](https://github.com/earlephilhower/arduino-pico/tree/master/variants).

Then you need to find your board's
[pinout](https://en.wikipedia.org/wiki/Pinout)
diagram and reference.
The reference describes what each pin on your board can do and
how to set that up if needed.

Then plan how you want to wire up the latency tester
{doc}`circuit <../02_build/index>`
using your board and
pick the pins you want for the buttons and sensor.
The firmware pages for the recommended boards may be useful
examples.

## Make changes

Adapting to a board requires changing two files in the firmware
code
(`tlt_firmware/platformio.ini` for the board and
`tlt_firmware/lib/tlt_device/src/board/pins.h` for the pins)
and building the new firmware.
This walkthrough uses the GitHub web interface code editor.

After editing those files, GitHub can build the firmware for you,
with no local toolchain to install.
The GitHub Actions result page provides a ready-to-flash `.uf2`.

### Setup

**Fork the project** with the **Fork** button on its GitHub page.
The build runs in your own fork, so you need no special access.
If you don't have a GitHub account,
either create one,
or download the repository and build it locally in VS Code.

**Enable Actions on your fork.**
Open the fork's **Actions** tab once
and confirm you want to run the workflows.
Forks start with Actions paused.
You can review what the Actions will do by reading
the `.github/workflows/build.yml` file.


<!-- vale Google.Headings = NO -->

### File `platformio.ini`

The repository is configured to run a short build
every time a new commit (push) is saved to GitHub,
partly to test if the build system is working properly.
Normally it just builds the default microcontroller's firmware.
But it will also build firmware for any boards with a
build environment name starting with `my_`,
such as `my_foo_board`, `my_funny_timer`, etc.

To build for your board, you will edit a `my_foo_board`
custom build-environment template to match what your board needs.
You can rename it to anything starting with `my_`,
or add more `my_` environments after getting the first working.

Every commit in the web editor builds the default board
plus any `my_*` environment,
so your `[env:my_foo_board]` is picked up automatically.

From **your fork's** Code tab, navigate to the
`tlt_firmware/platformio.ini` file.
This file defines the build environments for creating firmware.

In your fork's `platformio.ini` file is the template section you'll edit

```ini
; === User custom board: env template (my_foo_board)
;
; ... <description that mirrors the discussion here> ...
;
; [env:my_foo_board]                   ; name as my_<something>
; extends = env:earlephilhower_common  ; leave as is
; board = pimoroni_tiny2350-But-what-platformio-needs-for-your-board

```

#### Add a new build result

The first step is to generate a new firmware file by
creating your `my_foo_board` environment, but with it
initially just building a second copy of the default board's firmware.
To do that:

-   Click the pencil edit icon in the top right of the file view
    to edit this file in place.
-   Paste an uncommented copy of the last three lines after it.
-   Trim down the board name to just the `pimoroni_tiny2350` part.

```ini
; [env:my_foo_board]                   ; name as my_<something>
; extends = env:earlephilhower_common  ; leave as is
; board = pimoroni_tiny2350-But-what-platformio-needs-for-your-board

[env:my_foo_board]                   ; name as my_<something>
extends = env:earlephilhower_common  ; leave as is
board = pimoroni_tiny2350

```

Click "Commit changes …" in the top right and give a brief description
of your change.
GitHub will run a new build
and the Actions tab should show a new workflow run in progress.
Click the workflow run's title link to open a run details page.
After about three minutes it should show two `.uf2` firmware files
in the Artifacts section.
Though you may need to refresh the page.
Both of the `.uf2` files are for the default board,
but one is named for your `my_foo_board`.

If the build fails,
open the red step in the run log:
it usually points to a typo in the environment.


#### Customize to your board

Now you need to set the `board =` line in `[env:my_foo_board]`
using the specifics for your board from the `arduino-pico` core.
Use the folder name of your board from the
`arduino-pico`
[variants folder](https://github.com/earlephilhower/arduino-pico/tree/master/variants).

For example, the QT Py RP2040 from Adafruit has the folder name
in
[variants](
https://github.com/earlephilhower/arduino-pico/tree/master/variants)
of `adafruit_qtpy`.

So you would customize the environment to:

```ini
[env:my_foo_board]                   ; name as my_<something>
extends = env:earlephilhower_common  ; leave as is
board = adafruit_qtpy  ; which here already has matching pins.h code for it...
```

But look up the
`arduino-pico`
[variants folder](https://github.com/earlephilhower/arduino-pico/tree/master/variants)
name for your board, and use that.

Committing this edit with `board = your_board`
triggers a build that fails
until you finish the `pins.h` edits described next.
It's the `#ifdef` define matching the `board = `,
not the `my_foo_board` environment name,
that links the board environment to its `pins.h` block.


### File `pins.h`

The `pins.h` file is internal to the firmware
and sets the pin numbers that connect to the buttons and the sensor.
You need to pick those pins based on your reading of the pinout
diagram for your board and your decisions on
how you want to wire the breadboard for your board.

In the `tlt_firmware/lib/tlt_device/src/board/pins.h` file,
there is a custom user board section.
You need to edit that for your board and your wiring plan.

```C
// === User custom board (my_foo_board)
//
// ... <description that mirrors the discussion here> ...
//
#ifdef ARDUINO_SOME_SUPPORTED_BOARD_BUT_FIND_WHAT_IS_NEEDED
constexpr auto kBoardName = "My custom board modeled on Pimoroni Tiny 2350";
constexpr Pin kSensorPin = 28;  // Analog input A2 is GPIO pin 28
constexpr Pin kButtonMainPin = 4;
constexpr Pin kButtonSecondPin = 6;
constexpr Pin kButtonThirdPin = 27;  // A1 is GPIO pin 27
constexpr Pin kButtonDevPin = 29;    // A3, row 4 on left for a top left button
#endif
```

#### `ifdef` define

For the `#ifdef FOO` flag to control its inclusion,
look in the `extra_flags` field in the `arduino-pico` core
[JSON file](https://github.com/earlephilhower/arduino-pico/tree/master/tools/json)
for your board.
Use the one that looks like `ARDUINO_MAKER_BOARD`.

For example,
the
[adafruit_qtpy.json](https://github.com/earlephilhower/arduino-pico/blob/master/tools/json/adafruit_qtpy.json)
has `-DARDUINO_ADAFRUIT_QTPY_RP2040` in the `extra_flags` defines,
so you would use `ARDUINO_ADAFRUIT_QTPY_RP2040` in the `ifdef` guard,
stripping out the `-D` at the start of it, which was just saying "define this".

So that portion would look like

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
// ...
#endif
```

#### Name

Next, give your board a name for use in the logs and the graph utility.
That's up to you, but creator and board are a good default.

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";
// ...
#endif
```

#### Pins

Finally, consult the pinout for your board and decide how you want
to wire the sensor and button circuits.
Then use the pinout diagram to find the pin numbering
for those pins to fill in the sensor and button pin assignment lines
for your board.

For example,
if, from looking at the Adafruit QT Py RP2040
[pinout](https://learn.adafruit.com/adafruit-qt-py-2040/pinouts),
you decided to use the same physical wiring plan as the XIAO boards,
you would pick pins of

-   Sensor: A2 pin 27, third down on left
-   **Test** button (main): pin 4, third up from bottom
-   **Pattern** button (second): pin 6, second up from bottom
-   **Hz** button (third): pin 3, pin below power pin
-   **Dev** button (fourth): pin 24, third up from bottom on left

(Which is what was decided for the already prebuilt Adafruit QT Py firmware.)

The **Dev** button
needs a pin that nothing else on your board uses,
but needn't be physically wired up by those doing latency tests only.
It's available as an extra if needed, or for those
tweaking the firmware as a debug aid.

So you would edit the pin assignments to:

```C
#ifdef ARDUINO_ADAFRUIT_QTPY_RP2040
constexpr auto kBoardName = "Adafruit QT Py RP2040";
constexpr Pin kSensorPin = 27;       // Labeled A2, chip pin 27
constexpr Pin kButtonMainPin = 4;    // Labeled MI, chip pin 4
constexpr Pin kButtonSecondPin = 6;  // Labeled SCK, chip pin 6
constexpr Pin kButtonThirdPin = 3;   // Labeled MO, chip pin 3
constexpr Pin kButtonDevPin = 24;    // Labeled SDA, chip pin 24
#endif
```

With handy end-of-line comments to help
future you understand how you came up with those numbers.

#### Build

Click "Commit changes …" on the editor page
to build your firmware over in the Actions tab.

In the **Actions** tab, open the run
for your commit and wait for it to finish.

If the build fails,
open the red step in the run log:
it usually points to a typo or a pin number in the `pins.h`.


## Download your firmware

In that run's **Artifacts** section,
download the `tlt-my_foo_board-<version>-<date>.uf2` file.

Then flash it with the {doc}`drag-and-drop steps <firmware>`.

<!-- spellchecker:ignore DARDUINO -->
