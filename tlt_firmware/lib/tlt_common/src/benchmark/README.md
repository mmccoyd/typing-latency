# Benchmark

Classes for measuring that the code fits in the device's compute budget.

Simple board metrics:

-   `board_metrics.{h|cpp}`: small boot checks of the clock call,
    print lines, and sensor bursts.

Read stream reduction metrics:

-   `reduce_timing.{h|cpp}`: times `ReduceMs` at boot on the live sensor,
    the regression check against the reduction's budget.
-   `stats.{h|cpp}`: min, mean, and max of timed figures,
    printed the same way on every benchmark line.
