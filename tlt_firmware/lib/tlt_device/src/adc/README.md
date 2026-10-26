# ADC stream

The sensor's ADC, fed by DMA into a ring from boot,
and the dev tool that reads the ring raw.
Both use the pico-sdk ADC and DMA directly, not Arduino's `analogRead`.

-   `stream.{h|cpp}`: the always-on ring, DMA-fed from the ADC
    at 500 kS/s, with each read's time by arithmetic from one
    boot-time pairing of index and `micros()`.
    Once started it owns the ADC: `adc_init` would reset it, and
    `analogRead` would wait forever on `READY` under free-running
    conversions, so every sensor read comes from the ring, through
    `Board::CopyReads` in `../board/board.cpp`.
    How to use it is at the top of the `.h`; how it's wired, the `.cpp`.
-   `raw_capture.{h|cpp}`: a dev tool behind `kAdcRawCapture` in
    `config.h`, copying bursts of raw reads out of the ring and
    sending them to the host as `adc_raw` documents; the stream's test
    harness, run by its own button.
