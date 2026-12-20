# Why things are

Reasons for some choices

-   Repeat filtering is in Arrival, beside the `#` and backspace check:
    Arrival already tests each report for those keys,
    so remembering the key it last found costs one byte
    and keeps the spec's new-press rule in one unit.
    Filtering in Scribe would mean sending it every report,
    releases included, and splitting Arrival's output
    between the LED path and the log.
-   Wrap is DMA rather than an interrupt handler: fewer moving parts.
    There's no handler to run at the wrap, no priority above USB to
    argue for, and no critical section can delay the copy.
    The cost is less to see at the wrap,
    which `debug_press` and the system check's `sys_check` lines give
    back.
-   The wrap stamp paces off a timestamp slice rather than the LED slice's
    DREQ: the RP2350 datasheet says not to connect two channels to
    one DREQ (12.6.4.2).
    A spare slice costs nothing, while deriving the stamp from arrival
    minus the counter would put arithmetic and a ±1 μs rounding into
    Arrival.
-   The three refresh intervals are named Current, Next, and After for clarity:
    "the coming interval" and "the interval after" were easy to lose track of.
    "Current" is used instead of "Now" as the main focus is on
    the interval:
    "Now" is an instant, while "Current" is a span
    or the instant it starts.
-   Late presses don't have a planned tick from the past
    as doing that in the interrupt handler seemed too much and
    the press has its arrival stamp anyway.
-   The code doesn't preserve the spec's `CHAR` and `BLANK` terms
    from `docs/09_reference/hid.md`.
    In the spec they provide an indirection to avoid saying
    "on or off depending on if the background is dark or light"
    all over the place.
    In the code that's handled by the compile-time
    const `params::LED_BACKGROUND` which affects what's sent
    to the LED for `Hash` or `Backspace`,
    in `Key::lights_led`.
