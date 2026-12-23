# Computer and data safety

The firmware turns a suitable microcontroller into a
boringly repetitive but instrumented USB keyboard.
Because your computer treats anything
the firmware types as if you had typed it,
the following describes what the tester firmware
and graph utility do and don't do,
when built from the released source
in the
[typing-latency](https://github.com/mmccoyd/typing-latency)
tester repository.

## Firmware

### What it is

When plugged into a computer USB port,
the computer registers the microcontroller as
a USB device with keyboard (HID) and serial port (CDC) connections.

-   USB HID keyboard:
    When the microcontroller types keypresses and releases,
    they're treated like those from any other connected keyboard.
    The operating system generally sends them
    to whatever app has the current text cursor focus.
-   USB serial port (CDC):
    The tester sends test details and a final report over this port
    as JSON text for the computer to log or graph.
    A serial port can send data both ways,
    but the tester never reads bytes from the serial port.
    It checks if the port is open and if there's room
    for the tester to send more data.

The firmware retains the Arduino convention
of rebooting into bootloader mode
if the computer closes the USB serial port after setting it to 1200 baud.
Entering bootloader mode means the computer can reflash the microcontroller
to do other things.
A microcontroller that might have been compromised
can be restored as the tester
by holding down the `BOOTSEL` button
while plugging it in
and then [flashing the firmware](../02_build/firmware.md) again,
assuming it wasn't locked against reflashing.

### Keys it types

To limit its effect beyond where the cursor is,
the tester types only printable characters and Backspace,
listed below.

-   Unshifted or with left Shift
    -   Letters (`0x04`–`0x1D`)
        -   `a` to `z`
        -   `A` to `Z`
    -   Digits or symbols (`0x1E`–`0x27`)
        -   `1234567890`
        -   `!@#$%^&*()`
    -   Symbols (`0x2D`–`0x38`)
        -   `` -=[]\#;'`,./ `` (including `0x32`: `\` or non-US `#`)
        -   `` _+{}|~:"~<>? `` (including `0x32`: `|` or non-US `~`)

-   Unshifted only
    -   Backspace `0x2A`
    -   Space `0x2C`

That excludes Enter/Return and Tab,
as those could submit a text field or command,
or change where the typing focus is;
it also excludes Arrow keys,
as those could move the cursor within any preexisting text.
It excludes all modifiers except left Shift.
It includes symbol keys for typing result summaries
and for measuring the latency of semantically highlighted words,
not just generic characters.

Any request to type a key plus modifier not in this list
is logged and dropped by the
methods that all typing goes through
(`tlt_firmware/lib/tlt_device/src/board/board.cpp`
`Type()` and `TypeFromAscii()`).

Both the lack of other keys in the prebuilt patterns and the send-guards
can be checked easily in the source.
However, it would be harder to formally verify that nothing in the code,
or libraries used,
sends other keys or key plus modifier combinations over the HID connection.

The keycodes are defined in the
[HID Usage Tables for Universal Serial Bus (USB)]
(version 1.7 of January 27, 2026)
section 10,
Keyboard/Keypad Page (`0x07`),
page 86.
The list shows the US keyboard layout interpretation of the keycodes.

### What it types

The tester types to measure the latency
and as a simple user interface to show
the summary latency report
and
any changes the user has made to the tester's settings.

The tester types only on user request.

-   Backspace and Space:
    The typed patterns use Backspace,
    so a few characters of text before the cursor may be deleted.
    The patterns and report also type Space,
    so the input focus should be in a text field,
    not on a button or checkbox that could be activated or changed.

-   Pattern name selected:
    When you press the **Pattern** button,
    the firmware internally changes the pattern used for the next
    test and types the name of the new pattern.
    The pattern names
    are set in the firmware at compile time,
    in `tlt_firmware/lib/tlt_common/src/pattern/patterns_defined.cpp`,
    and don't change after that.
    The list of them that the **Pattern** button cycles through
    is set at compile time,
    in `tlt_firmware/lib/tlt_common/src/config.h`,
    and doesn't change after that.

-   Hz selected:
    When you press the **Hz** button,
    the firmware internally changes the Hz initially used for the next
    test and types the new Hz rate.
    The user-selectable Hz options
    are set in the firmware at compile time,
    in `tlt_firmware/lib/tlt_common/src/config.h`,
    and don't change after that.

-   Repetitive pattern
    and a latency report or a brightness warning:
    When you press the **Test** button,
    the firmware sends a sequence of keypresses and key releases.
    The sequence causes the text around the cursor on the current line
    to alternate between some text `A` and some text `B`.

    If there is a sensor reading failure during the baseline sampling,
    it types a "Baseline sampling failed" message with the failure
    and the ranges it saw.
    If it doesn't see enough brightness separation between `A` and `B`,
    it types a "Not enough AB brightness separation: " message
    followed by the brightness ranges seen for `A` and `B`.

    Otherwise, the full test runs, changing from `A` to `B` and back
    many times,
    recording the brightness over time as seen by its light sensor.
    The AB patterns are described in
    [Patterns](../04_use/patterns.md)
    and coded in
    `tlt_firmware/lib/tlt_common/src/pattern/patterns_defined.cpp`.

    After it's finished alternating between `A` and `B`,
    the firmware types a report of
    how long it took after typing for the
    observed brightness to go from `A` to `B`.

-   Pattern and raw sensor data:
    If the fourth, **Dev**, button is enabled and pressed,
    the firmware types the current pattern three times and
    sends the raw analog-to-digital converter (ADC)
    sensor data to the computer over USB serial.
    The button is enabled by setting `kAdcRawCapture` to true in
    `tlt_firmware/lib/tlt_common/src/config.h`.

### What it gets from the computer

What it gets directly from the computer:

-   Information for setting up the HID and CDC connections,
    including the serial port open or closed state and its baud rate.
-   Computer-generated USB frame number:
    0 to 2,047, wrapping every 2.048 seconds, sent with each USB frame.
-   USB acknowledgments of the HID key reports
    the tester sent to the computer.
-   USB acknowledgments of CDC traffic the tester sent.
-   Computer's keyboard LED status output report:
    This is sent from the computer in any standard HID exchange.
    The tester never reads it.

What it gets from its light sensor:

-   Brightness:
    After startup, the firmware is always
    recording the brightness its sensor sees,
    keeping the most recent 16 milliseconds' worth.

What it learns from that:

-   The monitor refresh rate.
-   How long it takes for the brightness under the sensor
    to change when the tester types things.

### What it keeps

Between reboots, it keeps:

-   Nothing. Nothing is stored to flash,
    other than the firmware code itself.

Between tests, it keeps for its future use:

-   User-selected Hz.
-   User-selected pattern to type.
-   Observed fit of the monitor's refresh period.

Between tests, memory still holds:

-   The most recent 16 milliseconds of sensor readings.
-   Prior summarized brightness data.

### What it sends

Over the USB serial port (CDC), as JSON text,
with examples in `tlt_protocol/src/tlt_protocol/examples`,
details in `tlt_protocol/src/tlt_protocol/messages`,
and code in `tlt_firmware/lib/tlt_common/src/report`:

-   A board boot self-description:
    If a computer program has the port open at tester startup,
    the tester sends the board name, firmware version,
    and the data format version.
-   For each test, what was set, measured, and concluded:
    -   Settings: the pattern name, selected Hz,
        the refresh period the test started with,
        the board name, and the firmware version.
    -   Measurements:
        -   The baseline `A` and `B` brightness levels.
        -   For each AB transition,
            when the first key's press and release reports
            were queued and acknowledged,
            the USB frame number for the computer's acknowledgment
            of the press report,
            and the sensor brightness over time.
    -   Results: the latency of each `A` to `B` transition,
        the latency summary and histogram,
        and the refresh period the tester observed.
-   Raw sensor readings, if the **Dev** button is enabled and pressed.
-   A timestamp from boot on the tester's clock on every message.

Other than those measurements,
none of it comes from or identifies the computer.

Over the hardware UART serial:

-   Program execution status:
    For program debugging, the firmware creates a second serial port
    using two hardware pins on the microcontroller, those for `UART0`.
    To get the signal from those, you need to connect wires to those pins;
    it isn't sent over the USB connection.

    On startup, it sends a short banner and a "hardware metrics" report on
    that UART port:
    device-side numbers such as board name, build date and time,
    commit hash, free memory, clock timestamps, and timing benchmarks.
    The report includes 15 ms of sensor brightness readings
    to demonstrate that the sensor works.

    Other than the brightness readings,
    none of it comes from or identifies the computer.
    If something fails internally, it can send more detailed messages
    about its execution state.
    If enabled at compile time, it can send trace messages
    of it entering and exiting functions to help debug the firmware.

-   Per-test start and refresh:
    For debugging, the firmware reports the
    per-test start time and refresh fit metrics,
    including the observed monitor refresh period.

Over USB, when it connects:

-   The USB product description,
    including the
    board manufacturer, unique chip serial number,
    and product name `Typing Latency Tester`.

Over the LED:

-   Startup status:
    On some boards, the on-board LED shows
    startup state such as started, serial connected, or no serial connection
    found.

Over Bluetooth or Wi-Fi:

-   Nothing.
    Some boards that the firmware runs on provide means other
    than USB to communicate.
    This firmware doesn't use those abilities.

## Graph and logging utility

-   Lists available serial ports.
-   Listens to a requested serial port and graphs or logs from it:
    It logs the serial port data to a file in the directory it was run from.
    It also creates a graph from that data in the same directory.

-   Collects and adds to the log and graph
    basic computer information including
    CPU architecture, model, frequency, core count,
    total RAM, uptime, local time, Python version,
    one-minute load average, and CPU and RAM use.
    These provide the basic context of the system setup and load during
    the typing test.

    It doesn't send them anywhere else.
    It doesn't collect information about what other programs are running.
    It uses the Python packages `cpuinfo` and `psutil` to collect the
    information that it does,
    and does so in `src/typing_latency/context.py`.

-   Adds user-provided `--app` and `--note` strings to the log and graph.
-   Reads a logfile from disk and creates a new graph file
    when given a logfile path.

-   Never sends data to the tester.
-   Doesn't import any modules for network access
    and doesn't access the network in its code.

% Links

[HID Usage Tables for Universal Serial Bus (USB)]: https://usb.org/document-library/hid-usage-tables-17
