# Computer and data safety

The firmware turns a suitable microcontroller
into a
boringly repetitive but instrumented USB keyboard.
As the firmware is a program whose typing the computer treats as your own,
the following describes what the tester does and doesn't do.

The tester microcontroller firmware, when built from our source:

-   **Never types Enter/Return or Tab**:
    These are avoided as they could submit a text field or command,
    or change where the typing focus is.
    Specifically, the three Enter/Return variants and Tab
    (`0x28`, `0x58`, `0x9E`, and `0x2B`).
    The patterns and messages we type don't include those keys.
    Additionally, the methods that all typing is sent through
    (`tlt_firmware/lib/tlt_device/src/board/board.cpp` `TypeFromAscii()`
    and `Type()`)
    check against that list, then log and drop any
    requests that would type those banned keys.
    Both the lack of them in the prebuilt patterns and the send-guards
    can be checked easily in the source.
    But, it would be harder to formally verify that nothing in the code,
    or libraries used,
    sends any of those keys' byte patterns over the wire.
-   **Registers as a keyboard**:
    When plugged into a computer USB port,
    the microcontroller gets registered as a
    Human Interface Device (HID) keyboard.
    This means that when the microcontroller sends keypresses and releases,
    they get treated like those from any other connected keyboard,
    and the operating system generally sends them
    to whatever app has the current text cursor focus.
-   **Types repetitive patterns on user request, creating a brightness warning
    or a latency report**:
    When you press the microcontroller main tester button,
    the firmware sends a sequence of keypresses and key releases.
    The sequence causes the text around the cursor on the current line
    to alternate between some text `A` and some text `B`.
    If there isn't enough brightness separation, it types a
    "Not enough AB brightness separation: " message.
    Otherwise, the full test runs,
    recording the brightness over time as seen by its light sensor.
    The AB patterns are described in
    [Patterns](../04_use/patterns.md)
    and coded in
    `tlt_firmware/lib/tlt_common/src/pattern/pattern_list.cpp`.
    After alternating between `A` and `B` several times,
    the firmware types a report of how long it took for the brightness
    seen by its light sensor to change after typing to get from `A` to `B`.
-   **Collects brightness with its light sensor**:
    During a test, the brightness seen by the light sensor is recorded,
    analyzed, and sent to the computer.
-   **Switches pattern on user request**:
    When you press the second tester button,
    the firmware internally changes the pattern used for the next
    test and types the name of the new pattern.
-   **Switches selected monitor Hz on user request**:
    When you press the third tester button,
    the firmware internally changes the Hz initially used for the next
    test and types the new Hz rate.
-   **Sends brightness vs. time data as a serial device over USB**:
    Over the USB port, it registers itself as a serial port.
    After each AB transition it sends a time vs. brightness
    log and the latency it calculated from that data.
    It also sends a start and a final report for the series of
    AB transitions.
    An app such as the graph utility can listen to that serial
    port and log it to disk or create a graph from it.
-   **Gets very little information from the computer**:
    The microcontroller gets very little information from the main
    computer, beyond details to set up the above connections and
    acknowledgments of the above messages that it sent to the computer.
    And it learns the monitor refresh rate
    and how long it takes for the brightness under the sensor
    to change when the tester types things.
-   **Shows startup status using an LED**:
    For some boards, the on-board LED shows
    startup state such as started, serial connected, or no serial connection
    found.
-   **Sends program execution status over a hardware serial port**:
    For program debugging, the firmware creates a second serial port
    using two hardware pins on the microcontroller, those for `UART0`.
    To get the signal from those, you need to connect wires to the pins
    for that `UART0`; it isn't sent over the USB connection.
    On startup, it sends a short banner and a "hardware metrics" report on
    that port: device-side numbers such as board name, built date-time and
    commit hash, free memory, clock
    rate, and timing benchmarks.
    None of it comes from or identifies the host computer.
    If something fails internally, it can send more detailed messages
    about its execution state. Or if enabled at compile time,
    it can send trace messages
    of it entering and exiting functions to help debug the above
    features.
-   **Erases old test data as new data replaces it**:
    Test data is stored only in memory and is replaced as that part of memory
    is filled with data for each new test. It isn't saved to flash storage,
    and consists only of the observed monitor refresh rate,
    the boring pattern that was typed,
    and how long it took for the screen to notice.
-   **Uses neither Bluetooth nor Wi-Fi**:
    Some board hardware that the firmware can run on provides means other
    than USB to communicate. This firmware doesn't use those abilities.
-   **Receives but doesn't process the host's keyboard LED status output report**:
    This is sent from the host in any standard HID exchange.
    The tester never reads it.

The graph and logging utility program:

-   **Lists available serial ports**
-   **Listens to a requested serial port and graphs or logs from it**:
    It listens to a serial port and logs the data from that port
    to a file in the directory it was run from.
    It also creates a graph from that data in the same directory.
-   **Collects basic computer information such as CPU and RAM use**:
    It adds this to the log and graph created from the serial port
    to provide some basic context for the system load during
    the typing test.
    It doesn't send that anywhere else.
    It doesn't collect information about what other programs are running.
    It uses the Python packages `cpuinfo` and `psutil` to collect the
    information that it does,
    and does so in `src/typing_latency/context.py`.
-   **Reads a logfile from disk and creates a new graph file**:
    When given a logfile path, it reads that file and creates a new graph.

