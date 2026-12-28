# Issues

This is a non-exhaustive list of issues, limitations,
and possible future features.
GitHub may have a subset of them for easier community upvoting.

## Features that are missing

### Core

-   Stop testing if A brightness range isn't returned to.
-   Read a config file instead of requiring a recompile.

-   More tests.
-   Better developer documentation.

### Augments

-   Handle strobe backlight monitors—keep the max, not the median.
-   Finer reporting resolution for very low latency setups.

-   Use the host clock to limit device timestamp drift.
-   Verify end-to-end accuracy with a fake microcontroller "computer"
    and an LED "screen".

## Known problems

-   The tester can lock up if the host closes the serial port
    while a message is being sent, for example by quitting `tlt-graph`
    partway through a test.
    It stops typing, may leave the test characters in the editor,
    and stops answering on USB until it's reset.
    A single quit rarely triggers it; closing the port repeatedly
    mid-message does.
    To recover, reset or remove and reconnect the tester.
    To avoid it, quit `tlt-graph` between tests.
