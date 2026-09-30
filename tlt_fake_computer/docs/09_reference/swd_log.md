(fake-swd-log)=
# SWD logging

The fake logs latency data and the fake's own status
to the real computer over SWD with `defmt`.

Logging never delays HID processing or an LED update.
If the buffer is full, from no one reading it, new lines are dropped,
until a reader drains it.
The fake doesn't log fast enough to outrun a reader,
so the main risk is having no reader.

## Message payloads

From HID:

-   For each keypress that's applied to the LED:
    the key, its arrival time, its tick time, and the
    [created latency](../01_overview/fake_intro.md)
    are printed:<br>
    `event=press key=hash arrival_us=339000 tick_us=350000 latency_us=11000`,<br>
    `event=press key=back arrival_us=375000 tick_us=390000 latency_us=15000`.<br>
    With PIO setting the LED pin,
    the created latency, `latency_us`, is `tick_us - arrival_us`.
-   For each keypress that would have changed the LED,
    but was replaced by a later keypress:
    what the press was and its arrival time are printed:<br>
    `event=replaced_press key=hash arrival_us=337000 tick_us=350000`.<br>
    What replaced it isn't printed, as that's the next press.
-   For each keypress that was processed after its expected LED tick:
    what the press was, its arrival time, the tick it should have used,
    and the current time are printed:<br>
    `event=late_press key=hash arrival_us=377000 tick_us=390000 fake_us=392000`.

Linking CDC and SWD logs:

-   On CDC `pre_start` messages,
    the `device_message_us` from the message and the fake's clock
    are printed:<br>
    `event=pre_start tester_us=200000 fake_us=300000`.<br>
    This provides points in the SWD log stream and
    the CDC JSON messages to look at for aligning the created
    and observed latency reports.
    It doesn't factor in the actual latency calculations.
-   For a malformed or cutoff `pre_start` message:<br>
    `event=pre_start_error fake_us=300000`.

Fake's status:

-   On fake boot:
    the version and build parameters are printed:<br>
    `event=boot version=0.1.0-alpha.1`<br>
    `event=config delay_us=6000 interval_us=10000 background=dark baud=115200`.
-   For USB attach:<br>
    `event=usb_attach fake_us=123456`.
-   For USB detach, which drops pending LED updates:<br>
    `event=usb_detach fake_us=123456`.
-   On CDC or HID connect, or loss:<br>
    `event=hid_connect fake_us=123456`,<br>
    `event=hid_loss fake_us=123456`,<br>
    `event=cdc_connect fake_us=123456`,<br>
    `event=cdc_loss fake_us=123456`.
-   If no HID or CDC interface opens within their timeouts:<br>
    `event=error message="No HID connection" fake_us=123456`,<br>
    `event=error message="No CDC connection" fake_us=123456`.

