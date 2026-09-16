# Common TLT code

Library providing the core platform independent code of the latency tester.
Its parts are created and called into by either
tlt_device, tlt_native, or testing code.

The core entry point is
`Sampler(board, refresh, pattern)` and `Sampler::Run()`
to run a latency test.

## Platform independence

There are still a few bits that aren't platform independent.

There are two include file exceptions:

-   `pal/rgb_led.cpp`: In a `ifdef` uses `<Adafruit_NeoPixel.h>`
-   `system/error_out.cpp`: Uses `<Adafruit_USBD_CDC.h>`

There is one framework exception:

-   Sampler relies on `board.wait()` running the `tinyusb.task()`
    to update the USB stack state.

<!-- spellchecker:ignore USBD -->
