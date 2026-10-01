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
    -   Default 10,000 us.
-   `INPUT_PROCESSING_DELAY_US`:
    -   1 ms to at most the LED refresh interval, in microseconds.
    -   The 1 ms minimum ensures that the fake has that much time
        to handle a press that takes effect with the next
        LED refresh tick.
    -   Default 6,000 us.
-   `LED_BACKGROUND`:
    -   `dark` or `light`.
    -   Whether `#` turns the LED on or off.
    -   Default `dark`: `#` turns the LED on.

## System constants

Code constants, not usually changed by users.

```rust
// Boot

/// How long the on-board LED shows green at power on.
pub const BOOT_FLASH_MS: u64 = 500;

// Connections

/// Time, after attach, on-board LED goes red if HID doesn't open.
pub const HID_CONNECT_TIMEOUT_MS: u64 = 8_000;

/// Time, after attach, on-board LED goes blue if CDC doesn't open.
pub const CDC_CONNECT_TIMEOUT_MS: u64 = 8_000;

/// UART baud rate to the debug probe. 8N1 with no flow control.
pub const UART_BAUD_RATE: u32 = 115_200;

// Colors (for the on-board LED)

/// An RGB on-board LED color, one byte per channel.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Rgb(pub u8, pub u8, pub u8);

// On-board LED colors, highest priority first.
pub const ONBOARD_RED: Rgb = Rgb(0xFF, 0x00, 0x00); // No HID connection
pub const ONBOARD_BLUE: Rgb = Rgb(0x00, 0x00, 0xFF); // No CDC connection
pub const ONBOARD_GREEN: Rgb = Rgb(0x00, 0xFF, 0x00); // Booting
pub const ONBOARD_OFF: Rgb = Rgb(0x00, 0x00, 0x00); // Normal
```
