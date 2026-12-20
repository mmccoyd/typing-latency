# System check

In a debug build,
the `sys_check` module
confirms the hardware facts the LED path needs,
printing the results as a bracket of SWD `sys_check` lines.
It checks the [Implementation background](background.md)
through the code that relies on them,
so the tick is proven with no probe and the datasheet dependencies are confirmed.
It leaves the path as it found it.
Status: in code and run on the board 2026-10-11, every field as
expected across seven flashes; check 5 and the `press` line of check 6
wait for Scribe's bodies, phase 4.

## When it runs

It runs before USB starts, with the rest of the LED path up: the slices
running, [Wrap]{.led} armed, the Keypress channel in place, and
[Scribe]{.scribe} spawned as the only other task.
`main` awaits `sys_check::run(&slices, &wrap)` once `LedPath::start`
has handed those over.

The executor is already running: `main` is itself a task, the first
one, and the check runs inside it.
The check is `async` for its waits, which are `Timer`s; its register
spins block, as [Arrival]{.hid}'s does.

It takes a few refresh periods, and the LED blinks once.
The check drives both LED write paths.

It's compiled into a debug build only, under `cfg(debug_assertions)`,
and its own lines are at `info` level, so a debug flash shows the
bracket under the default
[log filter](../09_reference/build_parameters.md).
[Scribe]{.scribe}'s `debug_press` inside the bracket is at `debug`,
as always, so that one line needs the filter to admit it.
Any board can report the numbers again by reflashing a debug build.

## What it stands in for

[Arrival]{.hid}.
The check feeds synthetic presses through `Planner::plan` and
`PwmSlices::commit`, the real decision and write path, so it covers
the code against the hardware, not the hardware alone.

It exercises [Scribe]{.scribe}, core and task.
`core`'s `Scribe` is covered by the host tests, so check 5 only
confirms the seam, with a result the code can test.
The task's job is mostly the print, which the check can't take over
under `defmt`, so check 6 sends one press through the channel to the
running Scribe and brackets its lines.
The developer can check the `press` line by eye or script against
the `sys_check_expect` line.
That `press` line is a synthetic press,
but it's bracketed by `sys_check` SWD lines, so the
latency accuracy analysis can know to skip it.

## What it touches

It writes the held word and the compare register, through `commit`.
It reads the wrap stamp, both slice counters, the compare register,
and the LED pin's level.
It sends one Keypress into the channel, and writes a few frames to
the RTT buffer.
Only [Wrap]{.led} and [Scribe]{.scribe} share those items while it runs, and
Scribe sees them as it always does, so
[Shared data](rust_shared_data.md) has no rows for the check.

## The checks

Each is described as a purpose, the method,
the field it prints, and the expected value.
They run in the listed order, since each relies on the one before,
with one exception:
check 6's send happens inside check 4, at its commit,
as [Arrival]{.hid}'s would.

The two synthetic presses are `#` then backspace, since a copy or a
flip is visible only as a change from what the register holds, and it
holds `BLANK` at the start.

### Slices and DMA

1.  **The two slices wrap together, and each DREQ paces its channel,
    one transfer per wrap.**
    -   Method: read the timestamp slice, the LED slice, and the
        timestamp slice again,
        in one critical section so the timer interrupt can't land between;
        the two reads of the timestamp slice bound the skew,
        and the LED slice reads between them.
        Then, over a few wraps with no press, read the stamp after each
        and take the step.
    -   Prints: `wrap_step_us`, the step.
    -   Expected: the interval.
        A stamp that doesn't move means the stamp channel isn't pacing;
        a step of two intervals means a pulse was lost.
        Measured 10000 on 2026-10-11, which also settles that the
        count in the DMA's endless mode isn't consumed.
2.  **The ticks sit on the clock's multiples.**
    -   Method: take the stamp modulo the interval.
        The spec puts the refresh ticks on multiples of the interval from
        the clock's zero, and `PwmSlices::new` writes both counters to 0,
        spins until the clock reads a multiple, then issues the one `EN`
        write.
        The spin's exit and that write land within the multiple's
        microsecond, and the divider's phase at enable adds under a
        count, so the error is below the timer's resolution.
    -   Prints: `offset_us`, the stamp modulo the interval.
    -   Expected: 0 or 1.
        The slice counts on the PLL's clock and the stamp reads the
        crystal's timer, so their microsecond edges sit at a fixed
        phase to each other; when that phase plus the stamp channel's
        latency after the wrap crosses a timer edge, the stamp floors
        to the multiple plus one.
        Measured 1 on 2026-10-11, in seven flashes, and left as is:
        nothing plans against the multiples, only against the stamp.
        Writing the counters to 1 would hide it, at the risk of ticks
        on 9999 if the phase ever falls short on another board or
        build, which only a debug build could see.
        The first version wrote the counters to the clock modulo the
        interval instead of spinning, and the code between that read
        and the enable, cold from flash, measured 8.
3.  **DMA reads the timer and writes the register, and the copy
    lands within the gap [Arrival]{.hid} spins for.**
    -   Method: make a synthetic press of `#` planned for After,
        so `commit` writes the held word alone.
        After the next wrap, spin reading the compare register with
        `next_is` and count the cycles until the held value appears.
        The cycles come from the M33's cycle counter, under
        [Tooling](#sys-check-tooling).
        The spin is bounded, and the stamp from check 1 already shows
        the timer read is real.
    -   Prints: `copy_cycles`, the cycles until the copy lands.
    -   Expected: well under a microsecond, which is 150 cycles;
        a dozen is the expectation, and 31 was measured on 2026-10-11,
        the spin's detection of the wrap included.
        A copy that never lands reads as the spin's bound.
        If the chip turns out not to have a cycle counter,
        the field prints `Unavailable` and the method is reassessed.
4.  **The register is double-buffered: each path's level reaches the pin
    at the wrap and not before.**
    -   Method: first the `#` from check 3, which the copy carried into
        the register, reaches the pin at its After tick: approach that
        wrap on the timer, then spin on the pin's level until it flips,
        noting the counter.
        That tick having passed, the two presses' ticks differ, so make
        a synthetic press of backspace mid-period, planned for Next, so
        `commit` writes the register.
        Send it to [Scribe]{.scribe} as check 6 says,
        then spin on the pin's level until it flips again, noting the
        counter.
        The pin read needs the pad's input enabled, which `new` does.
        It runs at the build's interval, on the slice as `new` configured
        it: a mid-period write leaves at least a millisecond before the
        wrap, and the slice is tested as the firmware will use it.
    -   Prints: `copy_flip_at`, the counter when the `#` reached the
        pin, and `write_flip_at`, the counter when the backspace did.
        On a dark background the first is the pin rising and the second
        falling; a light background swaps them.
    -   Expected: 0 or 1, both.
        A 1 is the pin still at the old level for up to a count after
        the wrap.
        Both at 1 is the slice registering its output on the divided
        clock, a lag the same in each direction.
        The `#`'s at 0 and the backspace's at 1 is the slice
        dropping the output for a compare
        of 0 one count after the wrap, so the LED turns off a count
        later than it turns on.
        Measured 1 and 1 on 2026-10-11, in five flashes, after the
        backspace's alone read 1 in seven.
        The lag is the same in each direction,
        so the pin follows every tick by a count, and the
        pin-to-tick distance the design budgets at 25 μs is that
        microsecond.
        A value near the press's phase is the write reaching the pin
        early, and the design's "last write before the wrap wins"
        doesn't hold.

### Scribe, the core

5.  **`core`'s `Scribe` sees the same presses the same way.**
    -   Method: feed the Keypresses from checks 3 and 4 to a fresh
        `Scribe`, in order: each `observe` returns `None`, since their
        ticks differ, and `tick_passed` twice returns two `Press` lines,
        printed nowhere.
        It's a confirmation of the seam, not a test of the rules, which
        the host tests own.
    -   Prints: no field.
        The results line printing at all is the pass,
        so a field there could only ever read `Ok`.
    -   Expected: agreement.
        The code checks this one, so a mismatch halts the board: an
        `error`-level line naming the call and what it returned, which
        every filter admits, then a panic.
        The message is in the RTT buffer before the halt, and the probe
        reads it from the halted core, so nothing is lost; the results
        line and the end state never print, which is the point.
        A debug build only, since the check is.

### Scribe, the task

6.  **The task prints a press as planned.**
    -   Method: check 4's press goes into the Keypress channel at its
        commit, as [Arrival]{.hid}'s would, with a frame of 0, since USB
        hasn't started, and a report spelled as the tester sends
        backspace, for a debugger's sake.
        After check 4, wait generously: `Timer::at` several intervals
        past the tick, since nothing else is waiting on boot,
        so Scribe's lines land before the results line.
        The ordering is by the wait, not by a signal, and the wait is
        sized so that holds.
        Check 4's pin spin blocks after the send, but it ends at the tick,
        and Scribe's deadline is a margin past the tick.
        Nothing blocks past that deadline: both timers expiring before one
        poll would let the executor run `main` first.
    -   Prints: `sys_check_expect` before the commit, with the press's
        key, arrival, tick, and latency as the check planned them,
        then [Scribe]{.scribe}'s own `press` and `debug_press` lines.
    -   Expected: the `press` line matches `sys_check_expect`.
        The code can't check this one; the reader can, from two adjacent
        lines.
        `debug_press`'s `wrap_us` and `pin` are then the after-the-tick
        record for a real press through the real task, which is what the
        check wanted from Scribe.

## The lines

A bracket: the path's state at the start, the expectation for check
6, [Scribe]{.scribe}'s two lines for that press, the results line,
and the state at the end.
The results line is the one `sys_check` line a reader greps for, and
the end state repeats the start's state fields, so the two compare
by eye.

```text
event=sys_check_start next=blank held=blank pin=low waiting=0 arrival=ram
event=sys_check_expect key=backspace arrival_us=322000 tick_us=330000 latency_us=8000
event=press key=backspace arrival_us=322000 frame=0 tick_us=330000 latency_us=8000
event=debug_press key=backspace tick_us=330000 wrap_us=330000 pin=low fake_us=330120
event=sys_check SysCheck { wrap_step_us: 10000, offset_us: 1, copy_cycles: Count(31), copy_flip_at: 1, write_flip_at: 1 }
event=sys_check_end next=blank held=blank pin=low waiting=0
```

The state fields are the register's key as `next`, the held word's
as `held`, the pin's level, and the Keypress channel's length as
`waiting`; how they're read is under
[What it leaves behind](#sys-check-leaves).
The start line also carries `arrival`, `ram` or `flash`: whether
`Arrival::on_report`'s address lies in `.data`, between the linker's
`__sdata` and `__edata`, which is where its `link_section` attribute
puts it and the reset handler copies it.
That proves the placement took.
It can't show that the helpers inlined into it, which is a one-time
look at the symbol table once the phase 4 body exists.
[SWD logging](../09_reference/swd_log.md) is the contract for the
events, the fields, and their order.
This page proposes the three bracket events, `arrival` on the start
line, `offset_us` on the results line, that line's struct
shape, and the rule that a `press` inside the bracket is the check's.

The results line is the one line in the log whose fields are
`field: value` inside braces rather than `key=value`.
The check collects the five results into one struct and prints it
with `defmt`'s derived `Format`, so the numbers have names in one
place and the line is the struct.
`copy_cycles` is an enum, `Count(12)` or `Unavailable`, printed as the
derive prints a variant.
A parser takes both shapes.

The lines can be lost without harm.
The RTT buffer is 1 KB by default, set at build time by
`DEFMT_RTT_BUFFER_SIZE`, and a frame that doesn't fit is dropped
whole.
The bracket is about eight short frames, so that happens only with no
probe draining the buffer, when nobody is reading anyway.
The check never calls `defmt::flush`, which can busy-wait on the probe
and stall the boot.

(sys-check-leaves)=
## What it leaves behind

The path as it found it: both plan words at `BLANK`, the pin at
`BLANK`'s level, the channel empty, and [Scribe]{.scribe} idle.
The last write is check 4's, `commit` of backspace, which is
`Key::RESTING`, for Next, the same path a detach uses, so both words
hold `BLANK` and the LED is at rest from its tick on.
The stamp is live, the counters are running, and the channels are
armed, as `start` left them; nothing else was changed, since the
slice configuration is never touched.

The state lines read that without a new accessor.
The register is `next_is`, the pin `pin_is_high`, and the channel's
length is the `Channel`'s own.
The held word has no reader by design, so the check waits one wrap.
The copy has then moved the held word into the register, where
`next_is` reads it as `held`.
The pin now shows the register's old value, which confirms the `next`
read before the wait.
A pass at the start, after the first wrap, and a pass at the end.
[Scribe]{.scribe}'s own state isn't read;
the channel empty and its `press` line inside the bracket are the
evidence it's idle.

(sys-check-tooling)=
## Tooling

What the check is built with, and what was looked at and passed
over, from a survey of the pinned Embassy checkout, `cortex-m`,
`defmt`, and the RP2350 datasheet on 2026-10-08.

A hand-written module.
`embedded-test`, `defmt-test`, and Embassy's own `tests/rp/` each
build a test as its own binary, run under probe-rs or teleprobe with a
reset per test, so none can run inside the firmware's boot.
Embassy's tests are worth copying for the shape of a check, a
cycle-based delay, a read, and an assert with bounds, but not for the
harness.
A failed `defmt::assert!` panics, and `panic-probe` disables
interrupts, prints, and raises a HardFault, which is the halt check 5
wants and no other check does.

-   **Cycles.** The M33's DWT cycle counter, `CYCCNT`, through
    `cortex_m::peripheral::DWT`: `has_cycle_counter()` once at the
    start, since the RP2350 datasheet lists the counter in 3.7.4.11
    but gives `NOCYCCNT` a reset value of 1 in the `DWT_CTRL` table,
    then `DCB::enable_trace()` and `DWT::enable_cycle_counter()`.
    Tracing is off after a power-on reset with no debugger attached,
    so the check enables it itself, or `copy_cycles` reads 0 in the
    no-probe case the check exists for.
    Embassy doesn't take the core peripherals, so
    `cortex_m::Peripherals::take()` is free.
    A counter that isn't there prints `Unavailable`.
-   **Timed spins run from RAM**, as [Arrival]{.hid}'s handler is to, so
    `copy_cycles` measures the copy and not a flash cache miss.
    Each timed region sits between `compiler_fence(SeqCst)` calls,
    since PAC reads and the cycle count are volatile and keep their
    order with each other, but code between them can move.
    The PWM block is on APB, where a read costs at least three cycles
    and a write four, so each pass of the poll loop takes several
    cycles.
    The count is exact only to within one pass: a reading of a dozen
    means somewhere in the dozen's neighborhood, not twelve.
    The plan channel's write crosses the same bridge, so the two
    contend.
    The dev profile's `opt-level = 1` sets the loop's cost, so the
    numbers aren't comparable across profiles, which doesn't matter
    for a debug-only check.
-   **The wrap as a span's start.** `Pwm::wrapped` and `clear_wrapped`
    read and clear the slice's raw interrupt flag, set in the same
    pulse as the DMA request whether or not the interrupt is on.
    They take `&mut self`, so `PwmSlices` wraps them in a thread-side
    method; spinning until the counter drops is the alternative.
-   **Driver and PAC.** The driver covers `counter`, `set_counter`,
    `PwmBatch::set_enabled` for the one `EN` write, and the DMA
    channel's `new_no_interrupt`, `number`, and `regs`.
    The PAC is needed for reading the compare register back, the DMA
    busy bit and endless mode, the pad's input enable, which `Pwm::new`
    sets only in the input-count modes and `Drop` clears, and the pin
    level through `IO_BANK0`.
    `gpio::Flex` can't share the pin, since it moves the function
    select to SIO.
-   **Critical section** around check 1's counter reads, Embassy's
    `critical_section::with`, a spinlock plus interrupts off for tens
    of cycles; not `cortex_m::interrupt::free`, which bypasses it.
-   **Waiting.** `embassy_time::Timer::at` for check 6's wait, with the
    run-queue note under that check.
    No `Signal` or reply channel from [Scribe]{.scribe},
    since that would be the task exposing its state for the check's sake.

Passed over: `cortex_m::asm::delay`, coarse where `Timer` isn't; the
second core, whose bus traffic would enter the measurement;
`rtt-target`, which `defmt-rtt` already is; and `embassy-rp`'s `_test`
feature, which is for its own host tests.
