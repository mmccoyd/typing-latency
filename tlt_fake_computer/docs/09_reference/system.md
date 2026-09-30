# System

The fake boots the board, establishes external connections,
and shows some status updates on the on-board LED.

## Booting

1.  Starts the system clock at zero.
1.  Sets the LED to `BLANK`.
1.  Flashes the on-board LED green for half a second, without blocking,
    as a booting indicator.
1.  Sets the SWD logging mode to drop,
    to not block processing if its buffer is full.
1.  Logs the boot and config events to SWD.
1.  Starts the USB host and waits for attach.

## Outputs

-   LED: the external LED only shows what's been typed.
-   On-board LED: shows some board-status states.
-   UART: only sends the forwarded CDC messages, doesn't receive.
-   SWD: only sends the fake's log messages. (Other than flash and debug.)

## Bidirectional USB (inputs)

-   HID: keyboard input from the tester.
-   CDC: latency results from the tester.

## USB lifecycle

-   On USB attach, the fake:
    -   Enumerates the tester
    -   Opens the HID and CDC interfaces.
        For the details, see [HID](hid.md) and [CDC](cdc.md).
-   On USB detach, the fake:
    -   Drops the HID and CDC interfaces.
    -   Resets the LED to `BLANK`.
    -   Drops pending LED updates.
-   Normal fake boot may involve attach, detach,
    and reattach as the tester comes up.
-   Logs attach and detach events at each interface change.

## On-board LED

The on-board LED is always referred to as the "on-board LED,"
to save bare "LED" for the HID driven external LED.

In priority order, the on-board LED shows:

-   Red: `0xFF0000`, severe degrade,
    set in [Reference HID](hid.md).
-   Blue: `0x0000FF`, degraded,
    set in [Reference CDC](cdc.md).
-   Green: `0x00FF00`,
    set at boot, above.
-   Off: `0x000000`, the normal state.

The on-board LED doesn't mirror the HID driven LED's brightness.
