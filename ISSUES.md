# Issues

This is a non-exhaustive list of issues, limitations,
and possible future features.
GitHub tracks a subset of them for easier community upvoting.

-   Enabling heavy UART debug logging can hang the wait-for timing.
    It isn't an issue in normal use, as reaching it takes a source
    edit and a rebuild above the default log level, and it's on the
    to-fix list.
    The timing to wait for the next sub-interval before typing
    allows a 500 µs budget for the planned future typing time
    and the real time to meet back up.
    But heavy debug logging can make that catch-up occur in the
    future of the planned for time.
    The unsigned subtraction then underflows.
    The 32-bit times capped the resulting delay at one 71 minute
    rollover; the 64-bit rollover is 584,000 years.

## Features that are missing

### Core

-   Abort testing if A brightness range isn't returned to.
-   Read a config file instead of requiring a recompile.

-   More tests.
-   Better developer documentation.

### Augments

-   Handle strobe backlight monitors—keep the max, not the median.
-   Finer reporting resolution for very low latency setups.

-   Use the host clock to limit device timestamp drift.
-   Verify end-to-end accuracy with mock host firmware and an LED
    "screen."
