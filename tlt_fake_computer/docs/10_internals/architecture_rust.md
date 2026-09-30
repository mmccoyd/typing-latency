# Rust architecture

The layered shape of the Rust fake that implements the spec
in `../01_overview/`.
`architecture_cpp.md` is the C++ design it replaces.
Status: rough draft, three timing options sketched.

## Option: interrupts at the two timed edges

Only two moments need tight timing:
the HID transfer completing and the LED pins changing.
This option puts an interrupt on each of those
and leaves everything else to ordinary Embassy tasks.
The processing delay, at least 1 ms, is the tasks' slack:
the math only has to finish before the LED tick it targets,
so thread-mode latency doesn't reach the LED edge.
That leaves about 5× margin on the 25 µs LED accuracy.

The pieces:

-   Transfer-complete interrupt:
    a handler chained ahead of the host driver's in `bind_interrupts!`
    reads `BUFF_STATUS`
    and, when the completed buffer is the HID endpoint's,
    stores the timer value as the last HID stamp.
    One HID read is in flight at a time, so one slot is enough.
    NAKed polls don't complete a transfer, so they don't stamp.
-   Math task:
    takes the report and its stamp,
    finds a newly present `#` or backspace,
    and computes the target tick,
    the first tick at or after stamp plus delay.
    It stores the target as a ready pin level,
    so the LED interrupt does one register write.
    If the target tick has already passed,
    it reports that rather than moving to a later tick.
-   LED interrupt:
    a timer alarm re-armed at absolute times,
    last target plus the interval, so the cadence doesn't drift.
    It sets the LED pin from `queue[0]`,
    reads the timer right after as the set time,
    shifts `queue[1]` into `queue[0]`,
    and signals the cleanup task.
    It runs at a higher priority than the USB controller interrupt.
-   Cleanup and print task:
    computes the created latency
    and prints the press log line over SWD.
-   CDC task:
    forwards each CDC packet to the UART.
    It yields at each `await`, and the interrupts preempt it,
    so it needs no explicit yielding for the math task.

The queue shift could move to the cleanup task instead,
keeping the interrupt to the pin write and the time read.
For one copy of a few words, doing it in the interrupt is simpler.

The printed lateness is the check on this option:
single-digit microseconds means it's working.

Things to check when building it:

-   Which timer alarm `embassy-time` claims,
    so the LED tick takes another,
    or uses a PWM wrap interrupt instead.
-   Critical sections mask every interrupt regardless of priority,
    so a long one delays the LED edge.
    `defmt-rtt` likely holds one for each log frame,
    so keep prints short and out of the interrupts,
    and check whether the probe tool sets the RTT channel to block when full.
    The mutexes shared between the tasks and the interrupts
    should only be held to copy a few words.
-   Whether the handlers need to run from RAM
    to avoid flash cache misses on their first run after a gap.

## Option: the second core owns the LED

The RP2040's second core runs nothing but the LED,
so no other code can delay the LED edge,
and the timing needs no further thought once it works.
A two-core split is also the likely shape for a Rust tester,
so the fake is where to learn it.

Core 0 keeps everything else from the first option:
the USB host, the transfer-complete interrupt and its stamp,
the math task, CDC forwarding, and printing.

Core 1 owns the LED queue outright.

-   Commands in:
    the math task sends each change through the SIO FIFO
    as a target tick and a `CHAR` or `BLANK` value.
    The FIFO is hardware, eight words deep each way,
    and takes no lock.
-   Slot choice:
    core 1 alone puts a command in `queue[0]` or `queue[1]`,
    since it knows exactly which tick is next.
    That removes the first option's race,
    the math task choosing a slot just as the tick fires.
    A command for a tick already past is sent back as late.
-   The tick:
    core 1 runs with interrupts off,
    waiting on the timer register for the next tick,
    then sets the LED pin,
    reads the timer as the set time,
    shifts the queue,
    and sends the tick and set time back through its FIFO.
    Lateness drops to tens of nanoseconds.
-   Results out:
    the FIFO interrupt on core 0 wakes the cleanup task,
    which prints as in the first option.

Core 1 doesn't log and takes no locks.
Anything it reports goes back through the FIFO.

Things to check when building it:

-   Whether `embassy-rp`'s critical section also takes a hardware spinlock
    when both cores run.
    If so, core 1 must never enter one,
    or a core 0 log could stall it.
-   Core 1's code runs from RAM,
    since a flash cache miss on core 0 can stall core 1's fetches too.
-   Starting core 1 with `embassy_rp::multicore::spawn_core1`
    and its own stack,
    and debugging both cores with probe-rs.

## Option: a PIO state machine drives the LED

A PIO state machine keeps the tick and writes the pins,
so the LED edge lands on an exact system clock cycle
and no core does timed work at the edge.
It replaces the second core rather than adding to it:
learning PIO takes the place of learning a two-core split.

A state machine can't read the system timer,
but it can count its own cycles,
and that's as good here.

-   The tick:
    a countdown loop takes one cycle per step,
    so at 125 MHz a 10 ms interval is exactly 1,250,000 cycles.
-   The pin:
    `out pins, 1` sets the LED pin in one cycle.
-   Values in:
    at each tick the program pulls the next value from its TX FIFO.
    If none is waiting, `pull noblock` repeats the last one,
    so a missed update skips a change
    without slipping the cadence.
-   Tick times:
    the system clock and the 1 MHz timer come from the same crystal,
    so they don't drift apart.
    Tick *k* is the start time plus *k* intervals,
    with the start read from the timer
    when software enables the state machine,
    to within about 1 µs.

A pushed value can't be taken back,
so software can't push early and replace it later,
as the two-slot rule would.
The rule's own window avoids that.
A keypress counts for tick *k* only if its stamp plus the delay
is at or before *k*,
so the value for tick *k* is final once *k* minus the delay has passed,
plus a margin for the math.
Software pushes it then,
still most of a millisecond before the tick.
That deadline suits a plain task on core 0.

Software keeps the slot logic and the late check:
the math task still computes each press's target tick,
and a push task sends each tick's value at its push time.
Lateness is zero by construction,
so software can't measure it.
An `irq` instruction at each tick
lets an interrupt record the tick time,
as a check on the start phase.

Things to check when building it:

-   `embassy-rp`'s PIO support and `pio_asm!`
    for writing and loading the program.
-   The loop's fixed instructions per tick,
    subtracted from the countdown so the interval is exact.
-   How the push task wakes at *k* minus the delay:
    an `embassy-time` timer is enough,
    since the deadline is loose.
