(fake-swd-log)=
# SWD logging

The fake logs latency data and the fake's own status
to the real computer over SWD with `defmt`.

Logging never delays HID processing or an LED update.
If the buffer is full,
the oldest unread bytes are overwritten,
and the decoder flags the damaged frames when a reader next drains it.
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
    the key, its arrival time, its tick time, and the
    [created latency](../01_overview/fake_intro.md)<br>
    `event=press key=hash arrival_us=339000 tick_us=350000 latency_us=11000`.<br>
    With hardware setting the LED pin,
    the created latency, `latency_us`, is `tick_us - arrival_us`.
-   `replaced_press`:
    what the press was, its arrival time, and the tick:<br>
    `event=replaced_press key=hash arrival_us=337000 tick_us=350000`.<br>
    What replaced it isn't printed, as that's the next press.
-   `late_press`:
    what the press was, its arrival time, the tick it should have used,
    and the current time:<br>
    `event=late_press key=hash arrival_us=377000 tick_us=390000 fake_us=392000`.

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
