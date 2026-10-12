# Units

Every unit in the firmware that runs code, raises an interrupt,
or moves data,
with its execution context, what wakes it,
and the longest stretch it masks interrupts,
so the arrival handler's start jitter is a sum rather than an estimate.
A unit is an interrupt handler, a thread-mode task, or a peripheral,
DMA included.
The data they share is on [Shared data](rust_shared_data.md),
and the interrupt priorities at the end are derived from it.
Status: matches the declared code, bodies pending,
with every critical-section length unmeasured.

In the notes, CrS marks a short critical section, tens of cycles,
and Log marks a `defmt` frame, which takes no critical section:
`defmt-rtt` runs in its drop-on-contention mode.

## Handlers

Run on their interrupt, preempt whatever is running, and never wait.

```{list-table}
:header-rows: 1
:widths: 16 16 16 52

* - Unit
  - Interrupt
  - Woken by
  - Critical sections and notes
* - [Arrival]{.hid} handler
  - `USBCTRL_IRQ`,
    listed ahead of the driver's handler
  - Any USB controller event (IN/OUT, attach, stall)
  - CrS: Keypress push into the channel, tens of cycles.<br>
    Leaves `BUFF_STATUS` for the driver's handler to clear.<br>
    Runs from RAM.
    Never logs.
* - USB host driver handler
  - `USBCTRL_IRQ`,
    second in the list
  - Same interrupt as [Arrival]{.hid}
  - CrS: driver's own, tens of cycles.<br>
    Clears `BUFF_STATUS` and wakes the bus and class tasks.
* - Time driver handler
  - `TIMER0_IRQ_0`
  - Alarm 0, set by `embassy-time`
  - CrS: Embassy's own, taking expired timers off the queue,
    tens of cycles.<br>
    Wakes tasks whose timers expired.
```

## Thread-mode tasks

Share the single executor on core 0.
Each runs until its next `await`,
so a blocking call in any of them stalls all of them,
and every critical section any of them takes masks the handlers above.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Woken by
  - Critical sections and notes
* - Executor
  - Any task's waker, called from a handler or a task
  - No critical section: the run queue and task state update by
    compare-and-swap.<br>
    Runs each woken task until its next `await`,
    and sleeps in `WFE` when none is ready.<br>
    `embassy-executor`'s `raw/mod.rs` picks its atomics state,
    and `run_queue.rs` its atomic queue, when `target_has_atomic` is
    set, as it is for `thumbv8m.main`, checked at the pinned commit.
* - [Scribe]{.scribe} task
  - A Keypress arriving in the channel, or its wait for the oldest
    waiting press's tick running out
  - CrS: One per Keypress received, tens of cycles<br>
    CrS: One per wait, queuing its timer, tens of cycles;
    a wait covers every press whose tick is ahead.<br>
    Log: one frame per line printed.<br>
    Decides each press's fate with `core::led::scribe::Scribe`,
    prints `press` after the tick.
* - [Forwarder]{.cdc} CDC
  - A CDC IN completion
  - CrS: Channel or driver sections, tens of cycles.<br>
    Log: one log frame per `pre_start` seen, malformed `pre_start`,
    or CDC read error.<br>
    Scans for `pre_start`, writes packets to the UART by DMA.
* - Host bus task
  - Bus events (attach and detach) and device work
  - CrS: The driver's, and one per outcome reported to the status,
    tens of cycles.<br>
    Log: one log frame per lifecycle event: attach, detach, and each
    interface's connect, refused, timeout, or loss.<br>
    Per attach, a `select` over the bus event and the device work,
    since a detach doesn't end a pending read: in the pinned driver,
    the detach interrupt wakes no transfer, an interrupt read returns
    only on a packet, and a bulk read has no timeout.<br>
    The device work, in order:<br>
    Enumerates.<br>
    Opens HID with `HidHost`, setting the boot protocol and the idle
    rate; `HidHost::set_idle` folds a STALL into success, so the
    refused branch is the boot-protocol request's alone.<br>
    Opens CDC with `CdcAcmHost`, setting DTR once per
    enumeration.<br>
    Each open runs under its connect timeout as a deadline from the
    attach, so the spec's lifecycle timers are the opens' deadlines,
    and the `select` dropping an open still waiting is the spec's
    "stops the timer."
    What the lifecycle lists no outcome for, a failed enumeration, a
    missing interface, or a request with no answer, is left to its
    deadline, which reports the timeout.<br>
    Each outcome goes to the status, whose `Link` per interface
    holds whether it opened, so loss is logged only if it had.<br>
    Keeps the HID interrupt endpoint polled: each read re-arms it,
    and a report left unread would hold the next.
    The report's bytes are [Arrival]{.hid}'s, read from the buffer in
    the handler; the task drops its copy.<br>
    On detach: drops the handlers and the device, which frees the
    address; writes `BLANK` to the LED path; reports the detach to
    both links; loops.
* - Status LED task
  - The status color changing
  - CrS: One per color read, tens of cycles.<br>
    Owns the NeoPixel driver and writes it when the color changes,
    so no reporter waits on the PIO.
    Never logs.
    The status starts booting; `main` ends the flash at `BOOT_FLASH`
    from power on, and the host bus task reports each interface's
    outcomes.
```

## Peripherals

Run on their own, grouped by which way data crosses them.
The inputs and the UART's DMA raise interrupts; the LED path raises none.

### In

Bring time and the tester's traffic in, and raise the interrupts above.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Driven by
  - Notes
* - Timer
  - The crystal, 1 MHz
  - Read for the arrival stamp and the wrap stamp;<br>
    alarm 0 belongs to `embassy-time`.
* - USB controller
  - The host port:<br>
    Polls HID interrupt endpoint each frame.<br>
    Runs CDC bulk transfers driver starts
  - Writes each completed packet, HID report or CDC data, into DPRAM,
    sets its bit in `BUFF_STATUS`, and raises `USBCTRL_IRQ`.
```

### In and out

Drive the LED, and bring its timing back in, in cause order:
the slices' wraps trigger [Wrap]{.led}.
Neither raises an interrupt.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Driven by
  - Notes
* - PWM slices, LED and timestamp
  - Divider 150 off the system clock.<br>
    Counters aligned to the clock at boot,
    both enabled in one write
  - The LED slice sets the pin from the compare register at each wrap.
    Each raises its wrap DREQ for [Wrap]{.led}:
    the LED slice paces the copy, the timestamp slice the stamp.<br>
    Configured once by the driver, written afterward through the PAC.
* - [Wrap]{.led}, two DMA channels
  - The slices' wrap DREQs, one per channel, once per refresh interval
  - Plan channel: the held word into the compare register.<br>
    Stamp channel: `TIMERAWL` into the wrap stamp.<br>
    Lands a few cycles after the wrap.
    Runs in hardware, so no critical section delays it,
    and raises no interrupt.
```

### Out

Carry the stream, the log, and the connection state out.
Only the UART's DMA raises an interrupt, its transfer completing.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Driven by
  - Notes
* - UART0 with DMA
  - [Forwarder]{.cdc}
  - CrS: the driver's waker, once per packet, tens of cycles.<br>
    Carries the tester's CDC stream to the Debug Probe
    without a busy wait.
    Its DMA completion interrupt wakes [Forwarder]{.cdc}.
* - RTT buffer
  - Any unit that logs, through `defmt-rtt`
  - Log: each frame copies in with interrupts on.<br>
    A frame that doesn't fit a full buffer is dropped whole.<br>
    Handlers never log, short of a panic.
* - Status RGB LED
  - The status LED task, over a PIO state machine and a DMA channel
  - Shows the status's color: red over blue over green, or off.
    The PIO and the DMA channel each raise an interrupt the driver
    uses to hand the write back to the task.
```

## Priorities

Two of the four levels are used, P0 the most urgent.
Every interrupt starts at P0 after reset, so each one is set explicitly.
The levels are set in one place at init,
so an interrupt-mode executor on `SWI_IRQ_0`, if one is ever wanted,
can take P1 by moving the rest down to P2.

```{list-table}
:header-rows: 1
:widths: 12 24 64

* - Level
  - Interrupt
  - Why
* - P0
  - `USBCTRL_IRQ`
  - The arrival stamp and decision.<br>
    Delayed only by interrupt entry and critical sections.
    [Wrap]{.led} is DMA, so it needs no level.
* - P1
  - `TIMER0_IRQ_0`, UART, DMA, `PIO0_IRQ_0`
  - Nothing on the press path.
    The DMA and PIO interrupts are the status LED driver's;
    [Wrap]{.led}'s channels raise none.
```

## System check

Runs once before USB starts, with [Scribe]{.scribe} the only other
task spawned, so it shares the core with nothing but [Wrap]{.led} and
Scribe.
The executor is already running by then:
`main` is itself a task, the first one, and the check runs inside it.
[System check](sys_check.md) is its page.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Runs
  - Critical sections and notes
* - System check
  - Before USB, once; debug build only
  - Stands in for [Arrival]{.hid}: synthetic presses through the real
    decision function and write path, against the live slices and
    [Wrap]{.led}, one of them sent on to [Scribe]{.scribe}.<br>
    CrS: one, around its counter reads, tens of cycles.<br>
    Log: a bracket of `sys_check` frames.<br>
    Waits on `embassy-time` between its steps.
```
