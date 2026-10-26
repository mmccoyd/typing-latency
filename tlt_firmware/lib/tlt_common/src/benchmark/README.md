# Benchmark

Classes for measuring that the code fits in the device's compute budget.

Simple board metrics:

-   `board_metrics.{h|cpp}`: small boot checks of the clock call,
    print lines, and sensor stream.

Read stream reduction metrics:

-   `synthetic_load.{h|cpp}`: times the sampling loop's cost per ms at boot,
    over synthetic scenarios, for the hardware metrics document.
-   `fake_ring_board.{h|cpp}`: a board serving the sensor stream at once
    from a RAM fake ring, timing each copy and each ms.
-   `reduce_timing.{h|cpp}`: times `ReduceMs` at boot on the live sensor,
    the regression check against the reduction's budget.
-   `stats.{h|cpp}`: min, mean, and max of timed figures,
    printed the same way on every benchmark line.
-   `synthetic_sensor.h`: a sensor's reads as a function of time,
    for the fake ring and the native tests' fake stream.
