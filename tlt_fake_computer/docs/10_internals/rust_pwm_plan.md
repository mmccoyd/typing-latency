# Rust PWM arch

The sketch for the HID-to-LED path with a PWM slice driving the pin,
the USB arrival interrupt deciding what the press does,
and DMA carrying each plan forward at the wrap.
Status: first cut is in code, with bodies pending, and it builds.

(pwm-terms)=
## Terms

At any moment, three ticks matter,
each named for the LED level it carries:

```{list-table}
:header-rows: 1
:widths: 12 40 48

* - Term
  - Tick time
  - Where its level is
* - Now
  - The wrap stamp, the tick just passed
  - On the pin
* - Next
  - Wrap stamp + interval
  - The compare register
* - After
  - Wrap stamp + 2 × interval
  - The held word
```

At each wrap they shift down one, Next → Now and After → Next,
and the copy channel moves the held word into the register to match.
The processing delay is at most one interval,
so a press always plans Next or After.

Times are the timer's low word and are written here counting forward,
as `arrival + delay <= next`;
the code compares them wrap-safe.

## Shape

How the HID-to-LED path is mapped onto the hardware.
These choices rest on the hardware facts in
[Implementation background](background.md),
under PWM slice and Timer and DMA.

-   The LED pin is the output of a PWM slice channel,
    whose counter counts microseconds, from a cycle divider of 150,
    the same microseconds as the system timer,
    from the same crystal.
-   The LED refresh interval is the slice's period, one wrap per
    refresh, so TOP is `LED_REFRESH_INTERVAL_US` minus one,
    and every allowed interval comes out exact.
    The spec's 20 ms refresh interval cap sits well inside the 16-bit TOP.
-   The LED level, full on or full off,
    comes from the slice's compare register,
    which sets the duty cycle.
    Compare 0 is `off` and compare TOP plus 1 is `on`,
    the two levels the slice holds without a pulse.
-   The Next LED level is the slice's
    double-buffered compare register,
    which is taken at the wrap.
    The last write before the wrap wins, which is the spec's rule.
-   The After LED level is a held word the copy channel, below,
    moves into the compare register at each slice wrap.
    Invariant: every press writes the held word;
    a press for Next also writes the register.
    Then a stale held word always means "repeat Now's level" and
    never a spurious edge.
-   Wrap: two DMA channels move After into Next
    and the system time into a wrap stamp,
    both at the wrap.

    -   The copy channel moves the held word into the compare register,
        paced by the LED slice's DREQ.
    -   The stamp channel moves the time low word
        into the wrap stamp, paced by a twin slice's DREQ,
        reading from `TIMERAWL`, the timer read with no side effect.

    The stamp has a slice of its own
    because one DREQ can only pace one channel.
    The twin has the same divider and TOP, drives no pin,
    and wraps in the same cycle as the LED slice:
    both counters are written, then both enable bits are set in one
    write to the `EN` register.

    Both channels are set up once at boot, with fixed addresses,
    in the DMA's endless mode, so no transfer count runs out mid-run.
    No code runs at the wrap,
    and no critical section can delay it, since masking interrupts
    doesn't stop DMA.
-   The compare register holds both of the slice's channels in one word,
    and the copy writes the whole word,
    so the held word carries the unused channel's half too.
-   At boot, write both slice counters to the clock modulo the interval
    before enabling, so wraps land on multiples of the interval from
    clock zero.

## Around a wrap

What happens, in order, from the cycle the counter wraps:

1.  The counter goes from TOP to 0,
    and the slice latches the buffered compare value,
    so the pin takes Next's level.
    That cycle is the tick: Next → Now.
2.  Both slices raise their wrap DREQs.
3.  A few cycles later, both channels transfer.
    The copy channel writes the held word into the compare register:
    After → Next.
    The stamp channel writes the timer into the wrap stamp,
    so the stamp names the new Now.
    Their order between themselves doesn't matter.
4.  From then until the next wrap,
    the terms hold as the table says, which is what Arrival relies on.

Between steps 1 and 3 they don't:
the register and stamp still describe the old ticks,
and a press written then for Next would be overwritten by the copy.
The gap is a fraction of a microsecond,
so the counter still reads 0 for all of it.
Arrival treats a 0 as "the copy may be pending"
and spins until the counter reads 1, then decides.
That costs at most a microsecond, and only for a report landing in the
first microsecond of a period.

Where a wrap can fall relative to Arrival's own steps, below:

-   Before its first counter read: Arrival sees the new period,
    after the spin if it's that close, and decides normally.
-   After the first read, with the press planned for After:
    step 7's second read is smaller, so that tick is now Next,
    and the redo writes the register as well.
-   After the first read, with the press planned for Next:
    can't happen in a working handler.
    A press plans Next only when `arrival + delay <= next`,
    so at least the processing delay, a millisecond or more,
    remains before Next,
    and the wrap would need Arrival stalled for that long.
    That's the late press below.
    A debug build asserts it never happens.
    In a release build the redo reports the press late,
    though the register may already have been written.

## Arrival handler

A handler chained ahead of the host driver's on the USB interrupt.
It runs from RAM and never logs.

The USB interrupt is the highest priority, and nothing on the LED path
has an interrupt of its own,
so nothing but interrupt entry and critical sections delays Arrival's
start.

1.  Get the arrival timestamp, by reading the timer low word.
2.  Check HID caused the interrupt, by
    reading `BUFF_STATUS` for the HID endpoint's slot;
    return if it's not set.
    A NAKed poll completes no buffer, so it never sets the bit,
    and a CDC completion enters here and returns.
    Don't clear the bit; the driver's handler does.
    The slot is interrupt endpoint 1:
    the HID pipe is the only interrupt pipe the fake opens,
    and the driver hands out the lowest free slot.
    So the bits are 2 and 3 of `BUFF_STATUS`,
    and the buffer address is in endpoint control word 1.
    A hub, or a second interrupt pipe, would break this.
3.  Get the HID report, by reading the
    eight bytes from DPRAM at the buffer address the driver
    programmed into the endpoint control word.
4.  Get the USB frame number, by reading `SOF_RD`,
    the 11-bit count of the start-of-frame the report followed.
    It's read for every report, not only in a debug build,
    so the path has one shape.
    The tester sends the same number as `hid_press_ack_frame` in each
    `ab` document, which is what links a `press` line to its `ab`.
    On the RP2350 the driver's handler
    doesn't depend on the `SOF_RD` register, so the read costs it nothing.
    The RP2040 differs: there a read acknowledges the start-of-frame
    interrupt, which the driver uses to hand over the shared endpoint.
5.  Decide whether the report is a new press.
    -   Find the key: `#` with a shift present, or backspace with none.
    -   It's new when the prior report didn't have that same key.
    -   Store this report's key, or none, as the prior key.
        An `ErrorRollOver` report stores none,
        since the spec clears the memory of held keys.
    -   Return if it isn't new,
        so a held key or a repeat neither writes the LED nor reaches Scribe.
6.  Plan and write the press.
    -   Read the slice counter, spinning while it reads 0,
        so Wrap has landed and the terms hold.
    -   Read the *wrap stamp*.
    -   Now or earlier:
        If `arrival + delay <= wrap stamp`, the spec's tick is Now or
        earlier, so it has already happened and the press is late.
        But which tick isn't computed.
        Flag it as late and skip to pushing the Keypress.
        Its Plan::Late variant has no tick.
        Don't write the held word or register.
    -   Next:
        The next tick is `wrap stamp + interval`.
        If `arrival + delay <= next`, the planned tick is Next,
        use Next for its tick.
    -   After:
        Otherwise, the planned tick is After, at `next + interval`,
        as structurally it can't be beyond that.
        Use After as its tick.
    -   Write the held word.
        If the planned tick is Next, write the register too, after it.
7.  Check whether a wrap landed during step 6.
    -   Read the slice counter again.
        If it's no smaller than the first read, there was no wrap.
    -   If it's smaller, the terms have shifted:
        the planned tick, if it was After, is now Next,
        and the copy may have carried the old held word forward.
    -   Redo step 6 against the new stamp,
        its wait for the counter to pass 0 included,
        since the stamp may not have landed yet.
        The planned tick comes out the same,
        since it's counted from the arrival,
        and the redo writes the register as well as the held word.
    -   At 1 kHz polling over hours this happens,
        so the harness tests it rather than the design hoping it away.
8.  Push a Keypress to Scribe: arrival, frame number, key,
    planned tick, whether late.

About two microseconds of straight-line code.

## Scribe

Thread mode, woken by Arrival's Keypress.
Every Keypress it gets is a new press, as Arrival drops repeats.
It decides each press's fate, `press`, `replaced_press`, or
`late_press`, and prints everything the spec logs for HID.
Nothing it does is on the press path.

The task, in `src/led/scribe.rs`, holds everything with a side effect:
the channel, the clock and its one timer, the stamp and pin reads,
and the print.
`core::led::scribe::Scribe` holds the state, up to two waiting presses,
Next's and After's, and the rules, and reads no clock.
The task calls it three ways, each returning at most one line to
print: `observe` with each Keypress, `next_tick` for when to wake,
and `tick_passed` when the wait runs out with no Keypress ready.
The rules the calls rely on are the header of `core/src/led/scribe.rs`.

A press that holds its tick prints as `press` just after it.
In a debug build the task also reads the wrap stamp and the LED pin's level
and prints them as `debug_press`,
the record of what the hardware did at the tick.
It reads them after the fact,
so a press for the following tick can already have changed the pin;
the next Keypress's planned tick shows when that's the case.

## What can delay the press path

Only Arrival's start, bounded by:

-   Interrupt entry, about a dozen cycles.
-   The longest critical section on the core, since each masks all
    interrupts.
    The ones left are tens of cycles: the Keypress channel's,
    the time driver's, and the host driver's.
    The executor takes none, as the M33 has compare-and-swap.
    `defmt-rtt` takes none either, in its `drop-on-contention` mode,
    with `disable-blocking-mode` so a full buffer drops a frame
    rather than stalls.
    Scribe still prints after the tick.
-   A flash cache miss, reduced by placing the handler in RAM.
    The vector table and the `bind_interrupts!` trampoline stay in
    flash, so a miss there still lands ahead of Arrival;
    the start-jitter check below shows whether relocating the vector
    table is worth it.

Then, inside the handler, the spin at a counter of 0,
at most a microsecond.

Expect a microsecond or so, against a spec of a few microseconds
and a processing delay of at least a thousand microseconds.
Thread-mode work, the UART, and CDC forwarding can't reach it,
and none of it can reach the wrap, which runs in hardware.

## Detach

Write `BLANK` through the same path, the held word first.
Whichever way the copy interleaves, both end up `BLANK`.
It lands at the next wrap or the one after, which the spec allows.

## Late press

A press whose target tick has already happened by the time of the
write would land one tick late.
In step 6, before choosing a tick, Arrival compares `arrival + delay`
with the wrap stamp.
The spec's tick is the first tick at or after that sum,
and the stamp is the latest tick that has happened,
so a stamp at or past the sum means the tick has gone.
The planned tick itself can't be the test:
it's built from the stamp, so it's always ahead of it.
Then Arrival drops the press without writing, as the spec requires,
and Scribe logs it as `late_press`.
As above, only a handler stalled for the processing delay gets here.

## Checks and measurements

Hardware facts the design builds on,
checked at boot in a debug build and reported as `sys_check`.
They run before USB starts, so no test is under way,
and take a few refresh periods; the LED may blink once.
Boot stands in for Arrival, feeding synthetic presses through the real
decision function and write path,
so the check covers the code against the hardware, not the hardware
alone.
The code stays in, gated on the build profile, a debug build,
so any board can report them again by reflashing.
Its `sys_check` line is at `debug` level as well,
so the log filter has to admit it.

-   The two slices wrap together and each DREQ paces its channel,
    one transfer per wrap:
    the two counters read equal, allowing for the cycles between the
    reads, and over a few wraps with no presses
    the wrap stamp steps by the interval each time.
-   DMA can read the timer's low word and write the compare register:
    the stamp is a real timer value,
    and a synthetic press planned for After reaches the register
    at the next wrap.
-   The gap from the wrap to the copy is well under a microsecond:
    after that press's wrap, spin reading the compare register and
    count the cycles until the held value appears.
-   Double buffering, with no probe: run the slice with a long TOP,
    passed to the decision function as the interval,
    make a synthetic press planned for Next mid-period,
    spin on the pin's input bit, and note the counter when it flips.
    Zero is the expected result.
    The on word is built from the build's TOP, so under the long TOP the
    pin rises at 0 and falls at the build's TOP plus 1; the check reads
    the rise.
    Boot then sets the slice up for real.

Then, running:

-   Tick sync: the wrap stamp against the planned tick times, from
    `debug_press`; zero drift, since both come from the crystal.
-   Handler start jitter: the arrival stamp modulo 1000 is a constant
    for an attach, because the host polls the HID endpoint right after
    each start-of-frame.
    Departures from it are the handler starting late, by that much.
-   Both ends together: the spread of fake arrival minus tester
    acknowledgment across a run is the two interrupt latencies combined.

## Testable core

The decision in step 6 is a pure function.
Its arguments are:

-   the report,
-   the prior level,
-   the arrival stamp,
-   the wrap stamp,
-   the counter values before and after,
-   and the two build parameters.

So the native harness covers the tick math, the hold case,
the late case, and the wrap-during-handler case.

The spin at 0 stays on the device; the function never sees a 0.
