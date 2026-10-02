# Units

Every unit in the firmware that runs code or raises an interrupt,
with its execution context, what wakes it,
and the longest stretch it masks interrupts,
so the arrival handler's start jitter is a sum rather than an estimate.
A unit is an interrupt handler, a thread-mode task, or a peripheral.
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
* - [Wrap]{.led} handler
  - `PWM_IRQ_WRAP`
  - The slice counter wrapping, once per refresh interval
  - Cr: none<br>
    Copies the held word into the compare register,
    bumps the tick counter, and stores the wrap stamp.
    A few dozen instructions.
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
    Tentative: the M0+ has no compare-and-swap, so Embassy falls back to
    critical sections; unverified against the pinned crate.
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
    CrL: one log frame per `pre_start` seen.<br>
    Scans for `pre_start`, writes packets to the UART by DMA.
* - Host bus task
  - Bus events (attach and detach) and device work
  - CrS: The driver's.<br>
    Enumerates, opens HID and CDC, frees the address on detach.
    Writes `BLANK` to the LED path on detach.<br>
    Tentative: also owns the lifecycle timers below.
* - Lifecycle timers
  - `embassy-time` after an attach
  - CrS: One per attach, queuing the timer, tens of cycles.<br>
    CrL: One log frame on timeout.<br>
    Sets the on-board LED red or blue if HID or CDC hasn't opened.<br>
    Tentative: a task of its own or part of the host bus task.
```

## Peripherals

Run on their own and raise the interrupts above,
except RTT and RGB raise no interrupt.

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
* - PWM slice on the LED
  - Divider 125 off the system clock.<br>
    Counter aligned to the clock at boot
  - Sets the pin from the compare register at each wrap
    and raises `PWM_IRQ_WRAP`.<br>
    Configured once by the driver, written afterward through the PAC.
* - UART0 with DMA
  - [Forwarder]{.cdc}
  - Carries the tester's CDC stream to the Debug Probe
    without a busy wait.
* - RTT buffer
  - Any unit that logs, through `defmt-rtt`
  - Each frame copies under a critical section.<br>
    A full buffer overwrites the oldest bytes.<br>
    Handlers never log.
* - On-board RGB LED
  - The lifecycle timers and the host bus task
  - Shows the current connection state.
```

## Priorities

Four levels, P0 the most urgent.
Every interrupt starts at P0 after reset, so each one is set explicitly.

```{list-table}
:header-rows: 1
:widths: 12 24 64

* - Level
  - Interrupt
  - Why
* - P0
  - `PWM_IRQ_WRAP`
  - The held-word copy must land before any press is judged against
    the new period.<br>
    If USB were above it, a press between the wrap and the copy would
    write the register and be overwritten by the stale held word.
* - P1
  - `USBCTRL_IRQ`
  - The arrival stamp and decision.<br>
    Delayed only by the wrap handler's few dozen instructions.
* - P2
  - Reserved
  - An interrupt-mode executor on `SWI_IRQ_0`, if one is ever wanted.
* - P3
  - `TIMER_IRQ_0`, UART, DMA
  - Nothing on the press path.
```
