# Common TLT code

This library is the core platform independent code.
Its parts are created and called into by code in either
tlt_device, tlt_native, or testing code.

There are still a few bits that aren't independent.

There are two include file exceptions:

-   `pal/rgb_led.cpp`: In a `ifdef` uses `<Adafruit_NeoPixel.h>`
-   `system/error_out.cpp`: Uses `<Adafruit_USBD_CDC.h>`

There is one framework exception:

-   Sampler relies on `board.wait()` running the `tinyusb.task()`
    to update the USB stack state.

<!-- spellchecker:ignore USBD -->
