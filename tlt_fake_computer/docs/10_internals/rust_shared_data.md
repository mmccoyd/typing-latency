# Shared data

Every piece of data more than one [unit](rust_units.md) touches,
with its writer, its readers, the mechanism that keeps the sharing safe,
and the invariant a reader can rely on.
Hardware registers are rows too, since a register has an owner after
init just as a static does.
Status: matches the declared code, bodies pending.

Current, Next, and After name the refresh interval showing
and the two to come,
as defined in the PWM plan's [terms](#pwm-terms).

In a debug build, the [system check](sys_check.md)
also writes the held word and compare register
and reads the wrap stamp, slice counters, compare register, and pin,
as [Arrival]{.hid} and [Scribe]{.scribe} do,
sends one Keypress into the channel,
and writes its `sys_check` frames to the RTT buffer.
It runs before USB starts, while only [Wrap]{.led} and Scribe share
those items, and Scribe sees them as it always does,
so it's left out of the rows.

## Mechanisms

Each row uses one of four:

-   Owned: one unit touches it, so nothing is shared.
-   Atomic: a single load or store of one word.
    The other side of each such row is a DMA channel,
    which can only read or write a word,
    so none of them uses the M33's compare-and-swap.
-   Critical section: masks all interrupts for the access.
-   Channel: `embassy-sync` `Channel` with a `CriticalSectionRawMutex`,
    pushed with `try_send` from a handler and awaited by a task;
    or its `Signal`, which keeps the latest value only, where a reader
    wants the current state and not the history.

## LED path

```{list-table}
:header-rows: 1
:widths: 14 14 14 14 44

* - Item
  - Writer
  - Readers
  - Mechanism
  - Meaning and invariant
* - Wrap stamp<br>
    (Current)
  - [Wrap]{.led}
  - [Arrival]{.hid}.<br>
    [Scribe]{.scribe}
  - Atomic, single writer, by DMA
  - Current interval's start time.<br>
    The timer value at the latest wrap.<br>
    Valid once the slice counter is past 0;
    at 0 the stamp channel may not have landed.<br>
    Zero until the first wrap, which `start` waits for before anything
    can read it.
* - Compare register<br>
    (Next)
  - [Arrival]{.hid}.<br>
    [Wrap]{.led}.<br>
    Host bus task on detach.<br>
    Driver at init
  - The slice, at each wrap
  - Hardware register, one word, last write wins
  - The Next tick's plan.<br>
    Double-buffered, so a write lands at the next wrap and only then.
    Seeded at init with `Key::RESTING`'s word, so boot shows `BLANK`
    on either background.
    After init, only [Arrival]{.hid}, [Wrap]{.led}, and the detach path
    write it, and thread-mode code never calls `set_config` again.
* - Held word<br>
    (After)
  - [Arrival]{.hid}.<br>
    Host bus task on detach
  - [Wrap]{.led}
  - Atomic
  - The After tick's plan.<br>
    Every press writes it, and a press for the Next tick writes the
    register as well, so a stale value always means "repeat Current's
    level" and never makes a spurious edge.
* - Slice counter
  - The slice; init writes it once
  - [Arrival]{.hid}
  - Hardware register
  - Microseconds into the current period.<br>
    Not part of the plan.<br>
    A smaller read than an earlier one means a wrap landed between.
    A 0 means [Wrap]{.led} may not have landed yet,
    so the stamp and register may still describe the old ticks.
* - LED pin level
  - The slice
  - [Scribe]{.scribe}
  - Hardware register, read only
  - The pad's level,
    true while the slice drives the pin high.<br>
    Readable by enabling the pad's input.
* - Keypress channel
  - [Arrival]{.hid}
  - [Scribe]{.scribe}
  - Channel
  - One Keypress per send: arrival stamp, frame number, key,
    planned tick, whether it was late, and the USB bytes as received.
    Tentative: a full channel drops the Keypress and counts the drop.
* - Prior key
  - [Arrival]{.hid}
  - [Arrival]{.hid}
  - Owned
  - The `Key` in the prior HID report, or none, for detecting a new press.
    An `ErrorRollOver` report clears it.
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
    Host bus task, through the class driver's read
  - Hardware, DPRAM
  - The eight-byte report.
    Valid once `BUFF_STATUS` is set, not while bytes are landing,
    and until the bus task's read re-arms the endpoint, which it does
    only after the driver's handler has run, so [Arrival]{.hid}
    always reads first.
* - USB frame number
  - The USB controller
  - [Arrival]{.hid}.<br>
    The driver's handler
  - Hardware register, `SOF_RD`
  - The 11-bit number of the latest start-of-frame,
    the same number the tester logs as `hid_press_ack_frame`.<br>
    Reading it clears the start-of-frame interrupt, `HOST_SOF`,
    which costs nothing on the RP2350,
    since the driver's handler doesn't use that interrupt there.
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
    [Scribe]{.scribe}.<br>
    `embassy-time`
  - Hardware register, read only
  - Microseconds since boot on the crystal.
    The arrival stamp.<br>
    Always `TIMERAWL`: `TIMELR` latches the high word on each read,
    a side effect a DMA read mustn't have.
    `embassy-time` reads the raw pair too.
* - Status
  - `main`, ending the boot flash.<br>
    Host bus task, reporting each interface's outcome
  - Status LED task
  - Critical section for the change;
    the color after it by Signal
  - Each interface's `Link`, waiting, open, or failed, and whether the
    boot flash is on.<br>
    The color is derived, never stored: red if HID failed, else blue
    if CDC failed, else green if booting, else off, so the LED can't
    disagree with the lifecycle.
    A detach returns a link to waiting, which is the spec's "clears
    red".
* - UART transmit
  - [Forwarder]{.cdc}, by DMA
  - The Debug Probe
  - Owned
  - The forwarded CDC stream.
    A DMA write, so no busy wait on the executor.
* - RTT buffer
  - [Scribe]{.scribe}.<br>
    [Forwarder]{.cdc}.<br>
    Host bus task
  - The Debug Probe, over SWD
  - Atomic, dropping on contention
  - The `defmt` log frames.
    Each frame copies in with interrupts on,
    so it never holds off [Arrival]{.hid}.
    A frame is dropped whole when the buffer has no room for it,
    or when a handler logs while a task is mid-frame.
    Handlers never write it, short of a panic.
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
  - Init, at the top of `main`, before any other task is spawned
  - The NVIC
  - Set once
  - The table on [Units](rust_units.md).
    An interrupt-mode executor's priority is set before `start`
    and never after.
* - Slice configuration
  - Driver at init
  - The LED slice and the timestamp slice
  - Set once
  - Divider 150, TOP of interval minus one,
    the LED slice's channel on the LED pin, the timestamp slice on no pin.
    Both counters written, then both enabled in one `EN` write,
    so they wrap in the same cycle.
    The driver objects stay alive for the program,
    since dropping one disables its slice and resets the pin.
* - [Wrap]{.led} channel setup
  - Init, before the system check
  - The two DMA channels
  - Set once
  - Each paced by its own slice's wrap DREQ, the LED slice for the
    copy and the timestamp slice for the stamp.
    Fixed addresses, endless mode, and their interrupts off.
    Copy: the held word to the compare register.
    Stamp: `TIMERAWL` to the wrap stamp.
* - HID interrupt slot
  - Fixed by what the fake opens
  - [Arrival]{.hid}
  - Constant
  - Interrupt endpoint 1: the HID pipe is the only interrupt pipe the
    fake opens, and the driver hands out the lowest free slot.
    So [Arrival]{.hid} checks bits 2 and 3 of `BUFF_STATUS`
    and takes the buffer address from endpoint control word 1.
    The driver keeps the slot private, so it can't be queried;
    a hub or a second interrupt pipe would break this.
```
