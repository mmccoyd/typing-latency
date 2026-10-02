# Shared data

Every piece of data more than one [unit](rust_units.md) touches,
with its writer, its readers, the mechanism that keeps the sharing safe,
and the invariant a reader can rely on.
Hardware registers are rows too, since a register has an owner after
init just as a static does.
Status: first cut from the [PWM plan](rust_pwm_plan.md),
written 2026-10-01.

## Mechanisms

Each row uses one of four:

-   Owned: one unit touches it, so nothing is shared.
-   Atomic: a single load or store, which the M0+ makes atomic for a
    word.
    There's no compare-and-swap, so anything needing read-modify-write
    goes under a critical section instead.
-   Critical section: masks all interrupts for the access.
-   Channel: `embassy-sync` `Channel` with a `CriticalSectionRawMutex`,
    pushed with `try_send` from a handler and awaited by a task.

## LED path

```{list-table}
:header-rows: 1
:widths: 14 14 14 14 44

* - Item
  - Writer
  - Readers
  - Mechanism
  - Meaning and invariant
* - Compare register
  - [Arrival]{.hid}.<br>
    [Wrap]{.led}.<br>
    Host bus task on detach.<br>
    Driver at init
  - The slice, at each wrap
  - Hardware register, one word, last write wins
  - The coming tick's plan.
    Double-buffered, so a write lands at the next wrap and only then.
    After init, only handlers and the detach path write it,
    and thread-mode code never calls `set_config` again.
* - Held word
  - [Arrival]{.hid}.<br>
    Host bus task on detach
  - [Wrap]{.led}
  - Atomic
  - The plan for the tick after next.
    Every press writes it, and a press for the coming tick writes the
    register as well, so a stale value always means "repeat the current
    level" and never makes a spurious edge.
* - Tick counter
  - [Wrap]{.led}
  - [Arrival]{.hid}.<br>
    [Scribe]{.scribe}
  - Atomic, single writer
  - Which tick is coming.
    Compared before a write to detect a late press.
* - Wrap stamp
  - [Wrap]{.led}
  - [Scribe]{.scribe}
  - Atomic, single writer
  - The timer value at the last wrap, for the tick-sync check.
* - Slice counter
  - The slice; init writes it once
  - [Arrival]{.hid}
  - Hardware register
  - Microseconds into the current period.
    Read twice in [Arrival]{.hid}, before and after deciding,
    and a smaller second read means a wrap landed during [Arrival]{.hid}.
* - Record channel
  - [Arrival]{.hid}
  - [Scribe]{.scribe}
  - Channel
  - One record per report: arrival stamp, key, planned tick.
    Tentative: a full channel drops the record and counts the drop.
* - Previous report
  - [Scribe]{.scribe}
  - [Scribe]{.scribe}
  - Owned
  - For dropping repeated reports before the log.
```

## USB and timing

```{list-table}
:header-rows: 1
:widths: 14 14 14 14 44

* - Item
  - Writer
  - Readers
  - Mechanism
  - Meaning and invariant
* - `BUFF_STATUS` HID bit
  - The USB controller sets it.<br>
    The driver's handler clears it
  - [Arrival]{.hid}
  - Hardware register
  - Set means a report is in the HID buffer.<br>
    [Arrival]{.hid} reads and never clears.
* - HID IN endpoint buffer
  - The USB controller
  - [Arrival]{.hid}.<br>
    Class handler
  - Hardware, DPRAM
  - The eight-byte report.
    Valid once `BUFF_STATUS` is set, not while bytes are landing.
* - CDC IN endpoint buffer
  - The USB controller
  - [Forwarder]{.cdc}, through the class driver
  - Hardware, DPRAM
  - The tester's CDC stream, one packet at a time.
    Valid once the class driver completes the IN transfer,
    which is what wakes [Forwarder]{.cdc}.
* - Timer low word
  - The timer
  - [Arrival]{.hid}.<br>
    [Wrap]{.led}.<br>
    `embassy-time`
  - Hardware register, read only
  - Microseconds since boot on the crystal.
    The arrival stamp.
* - HID and CDC interface state
  - Host bus task
  - Lifecycle timers
  - Tentative: owned by the host bus task,
    reported by channel or signal
  - Whether each interface opened,
    so loss is logged only if it had.
* - UART transmit
  - [Forwarder]{.cdc}, by DMA
  - The Debug Probe
  - Owned
  - The forwarded CDC stream.
    A DMA write, so no busy wait on the executor.
* - RTT buffer
  - [Scribe]{.scribe}.<br>
    [Forwarder]{.cdc}.<br>
    Lifecycle timers
  - The Debug Probe, over SWD
  - Critical section
  - The `defmt` log frames.
    Each frame copies in under a critical section,
    which holds off [Arrival]{.hid} and [Wrap]{.led} for its length.
    A full buffer overwrites the oldest bytes.
    Handlers never write it.
```

## Configuration

```{list-table}
:header-rows: 1
:widths: 14 14 14 14 44

* - Item
  - Writer
  - Readers
  - Mechanism
  - Meaning and invariant
* - Build parameters
  - The build, from `[env]`
  - Every unit
  - Constants
  - Refresh interval, processing delay, background.
    Parsed and range-checked at compile time.
* - Interrupt priorities
  - Init, before any executor starts
  - The NVIC
  - Set once
  - The table on [Units](rust_units.md).
    An interrupt-mode executor's priority is set before `start`
    and never after.
* - Slice configuration
  - Driver at init
  - The slice
  - Set once
  - Divider 125, TOP of interval minus one, channel on the LED pin.
    The driver object stays alive for the program,
    since dropping it disables the slice and resets the pin.
```
