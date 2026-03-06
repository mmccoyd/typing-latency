# Common TLT code

This library contains the core platform independent code.
It's parts are created and called into by code in either
tlt_device, tlt_native, or testing code.

There are still a few bits that are not independent.

There are two include file exceptions:

-   pal/rgb_led.cpp: In an ifdef uses <Adafruit_NeoPixel.h>
-   system/error_out.cpp: Uses <Adafruit_USBD_CDC.h>

There is one framework exception:

-   Sampler relies on board.wait() running the tinyusb.task()
    to update the USB stack state.

