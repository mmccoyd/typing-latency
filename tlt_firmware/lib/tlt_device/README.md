# Typing-latency entry code with Arduino (device) backed PAL

Library providing the typing-latency entry point on device.
It passes an Arduino (device) backed PAL to the core common code.

It depends on Arduino and `pico-sdk` includes.

It contains:

-   Main entry point functions in `typing_latency_tester.{h,cpp}`
-   Low level link to the Arduino libraries in
    `board/board.{h,cpp}` and `board/print_impl.{h,cpp}`
-   The status LED, NeoPixel or three PWM pins, in `board/rgb_led.cpp`
-   A last-ditch effort to send a fatal error to the user,
    in `system/error_out.{h,cpp}`
-   The sensor's ADC, fed by DMA into an always-on ring, plus a raw
    capture dev tool, in `adc/`; see `src/adc/README.md`

