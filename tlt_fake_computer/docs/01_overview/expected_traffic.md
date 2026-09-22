# Input, actions, and output

The fake retrieves two types of polled data
from the tester:

-   HID data to change the LED brightness.
-   CDC data to forward to the real computer as is.

The general pattern of CDC and HID data polled on the tester
and the actions the fake takes are:

-   Repetitions of a latency test consisting of:
    -   CDC "starting" data → forward
    -   Repetitions of typing and deleting consisting of:
        -   HID `#` down → set LED to `CHAR`
        -   Possible CDC data → forward
        -   HID `backspace` down → set LED to `BLANK`
    -   CDC final report → forward

The fake ignores other HID input, including the key up events.

The CDC data and the HID '#' or backspace may occur in other
orders, but the actions are always as above.

Debug or status outputs by the fake are sent over SWD, not the display LED.

Polling for the CDC data
may be delayed as needed for the HID to LED processing.
This might not be perfect fidelity, but fine for what's needed.
This is only an issue if the USB stacks object to it.

The CDC starting data is always provided by the tester.
But the CDC data after the `#` and backspace `A→B` transition
and the final CDC data
only occur if a sufficient brightness change is seen.
If the brightness doesn't change enough,
the tester types a report starting with
"Not enough brightness separation,"
and in that case the tester doesn't send the final CDC report.

