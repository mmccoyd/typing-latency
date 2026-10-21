# Typing-latency entry code with Arduino (device) backed PAL

Library providing the typing-latency entry point on device.
It passes an Arduino (device) backed PAL to the core common code.

It depends on Arduino includes.

It contains:

-   Main entry point functions in `typing_latency_tester.[h|cpp]`
-   Low level link to the Arduino libraries in `board.[h|cpp]` and `print_impl.[h|cpp]`
-   The sensor's ADC, fed by DMA, in `adc/`:
    -   `raw_capture.[h|cpp]`: a dev tool behind `kAdcRawCapture` in
        `config.h`, sending bursts of raw reads to the host.
        It owns the ADC per burst until the stream exists,
        then reads the stream's ring like any other consumer.
    -   `stream.[h|cpp]`, next: the always-on ring behind sampling.
        It alone owns the ADC; nothing else calls `adc_init` or
        `analogRead`, since either reconfigures it.

