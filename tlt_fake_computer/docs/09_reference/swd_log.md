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
The one exception is the `sys_check` results line, below, whose
value is a struct printed as `Name { field: value, ... }`.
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
    A detach between a press's write and its tick resets the LED to
    `BLANK` instead, and the line still prints as planned, since the
    [System reference](system.md) lets a detach drop pending updates.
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
    the LED pin's level then, and the current time:<br>
    `event=debug_press key=hash tick_us=350000 wrap_us=350000 pin=high fake_us=350120`.<br>
    A `wrap_us` equal to `tick_us` means the tick landed when planned.
    One later by whole intervals means the print ran late,
    which `fake_us` shows; the remainder is the tick's offset.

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
    -   `sys_check`, only in a debug build, since the check itself is
        compiled out of a release build:
        the [system check](../10_internals/sys_check.md) of the LED
        path, a bracket of lines at `info` level.
        `sys_check_start` and `sys_check_end` carry the path's state,
        the register's key, the held word's, the pin, and the Keypress
        channel's length, with the same fields on both:<br>
        `event=sys_check_start next=blank held=blank pin=low waiting=0`.<br>
        `sys_check_expect` is what the check's one press through
        Scribe should log, in `press`'s fields:<br>
        `event=sys_check_expect key=backspace arrival_us=322000 tick_us=330000 latency_us=8000`.<br>
        A `press` and a `debug_press` inside the bracket are that
        press, not the tester's; the `debug_press` shows only with
        the filter at `debug`.
        The results line is the check's struct, so its fields are
        `field: value` in braces:<br>
        `event=sys_check SysCheck { wrap_step_us: 10000, offset_us: 1, copy_cycles: Count(31), copy_flip_at: 1, write_flip_at: 1 }`.<br>
        Expected: the step equals the interval, the offset is 0 or 1,
        the count is well under a microsecond (150 cycles), or
        `Unavailable` on a chip with no cycle counter,
        and each flip is at 0 or 1.
        The Scribe check has no field: a mismatch halts the board
        after an `error` line, before the results line,
        and the bracket never closes.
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
