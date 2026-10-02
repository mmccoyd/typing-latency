# Rust PWM arch

The sketch for the HID-to-LED path with a PWM slice driving the pin and
the USB arrival interrupt deciding what it does.
It replaces the PIO sketch in `old/rust_pio_plan.md` for the LED side; the
host bus, class handler, and logging notes there still apply.
Status: sketch, not yet built.

## Shape

-   The LED pin is a PWM slice channel.
    The divider is 125, so the counter ticks at 1 MHz, and TOP is
    `LED_REFRESH_INTERVAL_US` minus one, so every allowed interval is
    exact and the counter counts the same microseconds as the system
    timer, both from the crystal.
    Compare 0 is `off` and TOP plus 1 is `on`, both glitch-free.
-   The compare register is double-buffered in hardware: a write takes
    effect at the next wrap and only then.
    So the register *is* the coming tick's plan, and the last write
    before the wrap wins, which is the spec's rule.
-   One held word is the plan for the tick after next.
    At each wrap it's copied into the compare register by the wrap
    interrupt, which also bumps the tick counter and stamps the tick.
    A DMA channel paced by the slice's wrap DREQ can take over the copy
    later if a measurement asks for it.
    Invariant: every press writes the held word; a press for the coming
    tick also writes the register.
    Then a stale held word always means "repeat the current level" and
    never a spurious edge.
-   At boot, write the slice counter to the clock modulo the interval
    before enabling, so wraps land on multiples of the interval from
    clock zero.

## Arrival handler

A handler chained ahead of the host driver's on the USB interrupt.
It runs from RAM and never logs.

Interrupt priority order: the wrap interrupt highest, the USB
interrupt second, everything else below.
The wrap handler is a few dozen instructions, so putting it first
delays the arrival handler by at most a couple of hundred nanoseconds,
and the held word is always copied before any press is judged against
the new period.
With the order reversed, a press arriving between the wrap and the
copy would write the register and then be overwritten by the stale
held word.

1.  Read the timer low word as the arrival stamp.
2.  Check `BUFF_STATUS` for the HID endpoint's slot;
    return if it's not set.
    Don't clear the bit; the driver's handler does.
3.  Read the eight bytes from DPRAM at the buffer address the driver
    programmed into the endpoint control word.
4.  Decide the level: `#` with a shift present, or backspace with none.
    "Present" is enough here; a rewrite to the same level makes no edge.
5.  Read the slice counter for the microseconds into the period.
    If the delay fits in the remainder, the press is for the coming
    tick: write the register and the held word.
    Otherwise it's for the tick after: write the held word.
    The planned tick time is the arrival plus the remainder, plus one
    interval in the second case.
6.  Read the slice counter again.
    If it's smaller than the first read, a wrap landed inside the
    handler and the copy has already run, so a press judged "tick
    after" is now "coming": redo step 5 against the new period, which
    writes the register as well as the held word.
    At 1 kHz polling over hours this happens, so the harness tests it
    rather than the design hoping it away.
7.  Push a record to the bookkeeping task: arrival, key, planned tick.

About two microseconds of straight-line code.

## Bookkeeping task

Thread mode, woken by the handler's record.
It keeps the previous report to drop repeats, derives `replaced_press`
when two records target one tick, prints the `press` line after the
tick, and handles everything the spec logs.
Nothing it does is on the press path.

## What can delay the press path

Only the handler's start, bounded by:

-   Interrupt entry, 15 cycles worst case.
-   The longest critical section on the core, since each masks all
    interrupts.
    Embassy's own are tens of cycles.
    `defmt-rtt` holds one for each frame's copy into the RTT buffer,
    about a microsecond for a short line.
    Its `drop-on-contention` feature would avoid that, but needs
    compare-and-swap, which the M0+ lacks.
    So the bookkeeping task keeps lines short and prints after the tick.
-   A flash cache miss, avoided by placing the handler in RAM.

Expect a microsecond or so, against a spec of a few microseconds
and a processing delay of at least a thousand microseconds.
Thread-mode work, the UART, and CDC forwarding can't reach it.

## Detach

Write `BLANK` through the same path.
It lands at the next wrap, which the spec allows.

## Late press

A press whose target tick has already wrapped by the time of the write
would land one tick late.
The handler can't be that slow, but the check is cheap: a tick counter
kept by the wrap interrupt, compared before the write, and a loss is
logged as `late_press`.

## Checks and measurements

-   Double buffering on the part in hand, with no probe: run the slice
    with a long TOP, write the compare register mid-period, spin on the
    pin's input bit, and log the counter when it flips.
    Near zero every time is the expected result.
-   Tick sync: stamp the wrap interrupt and compare with the planned
    tick times; zero drift, since both come from the crystal.
-   Handler start jitter: the arrival stamp modulo 1000 is a constant
    for an attach, because the host polls the HID endpoint right after
    each start-of-frame.
    Departures from it are the handler starting late, by that much.
-   Both ends together: the spread of fake arrival minus tester
    acknowledgment across a run is the two interrupt latencies combined.

## Testable core

The decision in step 5 as a pure function of the report, the previous
level, the counter values before and after, and the two build
parameters, so the native harness covers the tick math, the hold
case, the late case, and the wrap-during-handler case.
