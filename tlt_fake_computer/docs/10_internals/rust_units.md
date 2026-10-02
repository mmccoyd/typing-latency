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
Status: first cut from the [PWM plan](rust_pwm_plan.md),
written 2026-10-01, with every critical-section length unmeasured.

In the notes, CrS marks a short critical section, tens of cycles,
and CrL a log frame's, about a µs.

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
  - CrS: record push into the channel, tens of cycles.<br>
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
  - `TIMER_IRQ_0`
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
  - CrS: one per wake and one per poll, run-queue and task-state
    updates, tens of cycles.<br>
    Runs each woken task until its next `await`,
    and sleeps in `WFE` when none is ready.<br>
    The M0+ has no compare-and-swap, so Embassy falls back to critical
    sections: `embassy-executor`'s `raw/mod.rs` picks its
    critical-section state when `target_has_atomic` is unset,
    as it is for `thumbv6m`, checked at the pinned commit.
* - [Scribe]{.scribe} task
  - A record arriving in the channel
  - CrS: One per record received, tens of cycles<br>
    CrS: One per record for the after-tick wait,
    queuing its timer, tens of cycles.<br>
    CrL: One per log frame inside `defmt-rtt`, about a µs.<br>
    Drops repeats, derives `replaced_press`,
    prints `press` after the tick.
* - [Forwarder]{.cdc} CDC
  - A CDC IN completion
  - CrS: Channel or driver sections, tens of cycles.<br>
    CrL: one log frame per `pre_start` seen, malformed `pre_start`,
    or CDC read error.<br>
    Scans for `pre_start`, writes packets to the UART by DMA.
* - Host bus task
  - Bus events (attach and detach) and device work
  - CrS: The driver's.<br>
    CrL: one log frame per lifecycle event: attach, detach, and each
    interface's connect, refused, or loss.<br>
    Enumerates, then opens HID with `KbdHandler`, which needs the boot
    protocol the tester advertises, and CDC with `CdcAcmHost`,
    setting DTR once per enumeration.
    Runs as a `select` over the bus event and the device work,
    since the driver never errors a pending read on detach;
    the shipped keyboard example hangs there.
    On detach, drops the handlers, frees the address,
    writes `BLANK` to the LED path, and loops.<br>
    Tentative: also owns the lifecycle timers below.
* - Lifecycle timers
  - `embassy-time` after an attach
  - CrS: One per attach, queuing the timer, tens of cycles.<br>
    CrL: One log frame on timeout.<br>
    Sets the on-board LED red or blue if HID or CDC hasn't opened.<br>
    Tentative: a task of its own or part of the host bus task.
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
* - PWM slices, LED and twin
  - Divider 125 off the system clock.<br>
    Counters aligned to the clock at boot,
    both enabled in one write
  - The LED slice sets the pin from the compare register at each wrap.
    Each raises its wrap DREQ for [Wrap]{.led}:
    the LED slice paces the copy, the twin the stamp.<br>
    Configured once by the driver, written afterward through the PAC.
* - [Wrap]{.led}, two DMA channels
  - The slices' wrap DREQs, one per channel, once per refresh interval
  - Copy channel: the held word into the compare register.<br>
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
  - CrL: each frame copies under a critical section, about a µs.<br>
    A full buffer overwrites the oldest bytes.<br>
    Handlers never log.
* - On-board RGB LED
  - The lifecycle timers and the host bus task
  - Shows the current connection state.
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
  - `TIMER_IRQ_0`, UART, DMA
  - Nothing on the press path.
```

## Boot check

Runs once at init, before the executor starts and before USB,
so it shares the core with nothing but [Wrap]{.led}.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Runs
  - Critical sections and notes
* - Boot check
  - Init, once; debug build only
  - Stands in for [Arrival]{.hid} and for [Scribe]{.scribe}:
    synthetic presses through the real decision function and write path,
    against the live slice and [Wrap]{.led}.<br>
    CrL: one `sys_check` frame.<br>
    Checks the wrap DREQs and the twin's alignment, the copy and its
    gap, and double buffering.
```
