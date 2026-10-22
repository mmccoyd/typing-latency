# Typing-latency entry code with Arduino (device) backed PAL

Library providing the typing-latency entry point on device.
It passes an Arduino (device) backed PAL to the core common code.

It depends on Arduino includes.

It contains:

-   Main entry point functions in `typing_latency_tester.[h|cpp]`
-   Low level link to the Arduino libraries in `board.[h|cpp]` and `print_impl.[h|cpp]`
-   The sensor's ADC, fed by DMA, in `adc/`:
    -   `stream.[h|cpp]`: the always-on ring, DMA-fed from the ADC
        at 500 kS/s, with each read's time by arithmetic from one
        boot-time pairing of index and `micros()`.
        Once started it owns the ADC: `adc_init` would reset it, and
        `analogRead` would wait forever on `READY` under free-running
        conversions, so with the capture built `Board::Read` serves
        the stream's newest read instead, until phase 4 moves
        sampling onto the stream.
    -   `raw_capture.[h|cpp]`: a dev tool behind `kAdcRawCapture` in
        `config.h`, copying bursts of raw reads out of the ring and
        sending them to the host; the stream's test harness.

