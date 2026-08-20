# Issues

This is a non-exhaustive list of issues, limitations,
and possible future features.
GitHub tracks a subset of them for easier community upvoting.

-   Enabling heavy UART debug logging can hang the wait-for timing.
    It isn't an issue in normal use and is on our to-fix list.
    The timing to wait for the next sub-interval before typing
    allows a 500 ms window for the planned future typing time
    and the real time to meet back up.
    But heavy debug logging can mean that catch-up occurs in the
    future of the planned for time,
    which hangs until the clock rolls over.
    The logic was built for the original 32-bit times and hasn't
    been fixed yet using the new 64-bit times.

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
