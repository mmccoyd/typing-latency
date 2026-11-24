# System

The fake boots the board, establishes external connections,
and shows some status updates on an RGB LED.

## Booting

1.  Starts the system clock at zero.
1.  Sets the LED to `BLANK`.
1.  Flashes the status LED green for half a second, without blocking,
    as a booting indicator.
1.  Logs the `sys_boot` and `sys_config` messages.
1.  In debug: runs the LED path's system check and logs its
    `sys_check` lines.
1.  Starts the USB host and waits for attach.

## Outputs

-   LED: the external LED only shows the typing
    and, in debug, the system check of the HID to LED path.
-   RGB status LED: shows some board-status states.
-   UART: only sends the forwarded CDC messages, doesn't receive.
-   SWD: only sends the fake's log messages, other than when flashing.

## USB inputs

-   HID: keyboard input from the tester.
-   CDC: latency results from the tester.

## USB lifecycle

-   On USB attach, the fake:
    -   Logs a `usb_attach` message.
    -   Enumerates the tester.
    -   Opens the HID and CDC interfaces.
        For the details, see [HID](hid.md) and [CDC](cdc.md).
-   On USB detach, the fake:
    -   Logs a `usb_detach` message.
    -   Drops the HID and CDC interfaces.
    -   Resets the LED to `BLANK`.
    -   May drop pending LED updates or let them complete.
-   Normal fake boot may involve attach, detach,
    and reattach as the tester comes up.
-   The status LED shows errors within the current USB attach,
    and the log shows the state history.

## Status LED

The status LED is always referred to as the "status LED",
to save bare "LED" for the HID-driven "display screen" LED.

In priority order, the status LED shows:

-   Red: `0xFF0000`, severely degraded,
    set in [HID to LED reference](hid.md).
-   Blue: `0x0000FF`, degraded,
    set in [CDC forwarding reference](cdc.md).
-   Green: `0x00FF00`,
    set at boot, above.
-   Off: `0x000000`, the normal state.

The status LED doesn't mirror the HID-driven LED's brightness.
