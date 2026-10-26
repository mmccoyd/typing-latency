# Build parameters

These set the fake's behavior
for the [build](../03_build/index.md).

## User parameters

Defined by environment variables read and checked at compile time
via a const parser,
with defaults in `.cargo/config.toml` under `[env]`.

Keyboard-to-LED pipeline parameters:

-   `LED_REFRESH_INTERVAL_US`:
    -   2 ms to 20 ms (500 Hz to 50 Hz), in microseconds.
    -   Default 10,000 µs.
-   `INPUT_PROCESSING_DELAY_US`:
    -   1 ms to at most the LED refresh interval, in microseconds.
    -   The 1 ms minimum ensures that the fake has that much time
        to handle a press that takes effect with the next
        LED refresh tick.
    -   Default 6,000 µs.
-   `LED_BACKGROUND`:
    -   `dark` or `light`.
    -   Whether `#` turns the LED on or off.
    -   Default `dark`: `#` turns the LED on.

(log-filter)=
## Log filter

`DEFMT_LOG` is `defmt`'s own variable, read by its macros at compile
time rather than by the fake's parser,
so a level below the filter compiles to nothing.
Its default is `info`, beside the parameters in `[env]`.

It takes per-crate filters, which matters here:
a bare `debug` also turns on the USB host stack's debug output.
To see the fake's `debug_press` lines alone:

```bash
DEFMT_LOG=info,tlt_fake_computer=debug
```

The system check's lines are at `info`, so they need only a debug
build; the `debug_press` inside its bracket needs the filter too.
See [SWD logging](swd_log.md).

## System constants

Code constants, not usually changed by users.

```rust
// Times, as the timers take them
use embassy_time::Duration;

// Boot

/// How long the status LED shows green at power on.
pub const BOOT_FLASH: Duration = Duration::from_millis(500);

// Connections

/// Time, after attach, status LED goes red if HID doesn't open.
pub const HID_CONNECT_TIMEOUT: Duration = Duration::from_secs(8);

/// Time, after attach, status LED goes blue if CDC doesn't open.
pub const CDC_CONNECT_TIMEOUT: Duration = Duration::from_secs(8);

/// UART baud rate to the debug probe. 8N1 with no flow control.
pub const UART_BAUD_RATE: u32 = 115_200;

// Colors (for the status LED), as the PIO WS2812 driver takes them
use smart_leds_trait::RGB8;

// Status LED colors, highest priority first.
pub const STATUS_RED: RGB8 = RGB8::new(0xFF, 0x00, 0x00); // No HID connection
pub const STATUS_BLUE: RGB8 = RGB8::new(0x00, 0x00, 0xFF); // No CDC connection
pub const STATUS_GREEN: RGB8 = RGB8::new(0x00, 0xFF, 0x00); // Booting
pub const STATUS_OFF: RGB8 = RGB8::new(0x00, 0x00, 0x00); // Normal
```
