(fake-swd-log)=
# SWD logging

The fake logs latency data and the fake's own status
to the real computer over SWD with `defmt`.

Logging never delays HID processing or an LED update.
If the buffer is full,
a line that doesn't fit is dropped whole,
so a reader sees missing lines, never damaged ones.
The fake doesn't log fast enough to outrun a reader,
so the main risk is having no reader.

## Message payloads

Message lines are space-separated key=value pairs in a fixed order.
Each `_us` field,
except for `tester_us`,
is microseconds on the fake's clock.
`fake_us` is the time of the logging.

From HID:

-   `press`:
    the key, its arrival time, its USB frame number, its tick time, and the
    [created latency](../01_overview/fake_intro.md)<br>
    `event=press key=hash arrival_us=339019 frame=339 tick_us=350000 latency_us=10981`.<br>
    With hardware setting the LED pin,
    the created latency, `latency_us`, is `tick_us - arrival_us`.
-   `replaced_press`:
    what the press was, its arrival time, and the tick:<br>
    `event=replaced_press key=hash arrival_us=337000 tick_us=350000`.<br>
    What replaced it isn't printed, as that's the next press.
-   `late_press`:
    what the press was, its arrival time, and the current time:<br>
    `event=late_press key=hash arrival_us=377000 fake_us=392000`.<br>
    The tick it should have used had passed when the fake saw the
    press, and which one isn't computed, so no tick is printed.
-   `debug_press`, at `debug` level,
    so only with the [log filter](build_parameters.md) admitting it:
    the key, its tick time, the wrap stamp read after the tick,
    and the LED pin's level then:<br>
    `event=debug_press key=hash tick_us=350000 wrap_us=350000 pin=high`.<br>
    A `wrap_us` equal to `tick_us` means the tick landed when planned.

From CDC:

-   `test_pre_start`:
    the `device_message_us` from the JSON document and the fake's clock:<br>
    `event=test_pre_start tester_us=200000 fake_us=300000`.
-   `error_test_pre_start`:
    `event=error_test_pre_start fake_us=300000`.

Fake's status:

-   System:
    -   `sys_boot`: `event=sys_boot version=0.1.0-alpha.1`.
    -   `sys_config`:<br>
        `event=sys_config delay_us=6000 interval_us=10000 background=dark baud=115200`.
    -   `sys_check`, at `debug` level and only in a debug build,
        since the check itself is compiled out of a release build:
        the boot check of the LED path's hardware,
        the wrap stamp's step, the cycles from a wrap to the copy,
        and the counter when a mid-period write reached the pin:<br>
        `event=sys_check wrap_step_us=10000 copy_cycles=12 flip_at=0`.<br>
        Expected: the step equals the interval,
        the copy is well under a microsecond (150 cycles),
        and `flip_at` is 0.
-   USB:
    -   `usb_attach`: `event=usb_attach fake_us=123456`.
    -   `usb_detach`: `event=usb_detach fake_us=123456`.
-   HID:
    -   `hid_none`: `event=hid_none fake_us=123456`.
    -   `hid_refused`: `event=hid_refused fake_us=123456`.
    -   `hid_connect`: `event=hid_connect fake_us=123456`.
    -   `hid_loss`: `event=hid_loss fake_us=123456`.
-   CDC:
    -   `cdc_none`: `event=cdc_none fake_us=123456`.
    -   `cdc_refused`: `event=cdc_refused fake_us=123456`.
    -   `cdc_connect`: `event=cdc_connect fake_us=123456`.
    -   `cdc_loss`: `event=cdc_loss fake_us=123456`.
    -   `cdc_loss_error`: `event=cdc_loss_error fake_us=123456`.
