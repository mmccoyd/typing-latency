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

## Handlers

Run on their interrupt, preempt whatever is running, and never wait.

```{list-table}
:header-rows: 1
:widths: 16 16 16 52

* - Unit
  - Interrupt
  - Woken by
  - Critical sections and notes
* - Arrival handler
  - `USBCTRL_IRQ`,
    listed ahead of the driver's handler
  - The USB controller completing a buffer
  - One, the record push into the channel, tens of cycles.
    Runs from RAM.
    Never logs.
    Leaves `BUFF_STATUS` for the driver's handler to clear.
* - USB host driver handler
  - `USBCTRL_IRQ`,
    second in the list
  - The same interrupt
  - The driver's own, tens of cycles.
    Clears `BUFF_STATUS` and wakes the bus and class tasks.
* - Wrap handler
  - `PWM_IRQ_WRAP`
  - The slice counter wrapping, once per refresh interval
  - None.
    Copies the held word into the compare register,
    bumps the tick counter, and stores the wrap stamp.
    A few dozen instructions.
* - Time driver handler
  - `TIMER_IRQ_0`
  - Alarm 0, set by `embassy-time`
  - Embassy's own, tens of cycles.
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
* - Bookkeeping task
  - A record arriving in the channel
  - One per record received, tens of cycles,
    and one per log frame inside `defmt-rtt`, about a microsecond.
    Drops repeats, derives `replaced_press`,
    prints `press` after the tick.
* - Host bus task
  - Bus events (attach and detach) and device work
  - The driver's.
    Enumerates, opens HID and CDC, frees the address on detach.
    Writes `BLANK` to the LED path on detach.
    Tentative: also owns the lifecycle timers below.
* - CDC forwarder
  - A CDC IN completion
  - Channel or driver sections, tens of cycles;
    one log frame per `pre_start` seen.
    Scans for `pre_start`, writes packets to the UART by DMA.
* - Lifecycle timers
  - `embassy-time` after an attach
  - One log frame on timeout.
    Sets the on-board LED red or blue if HID or CDC hasn't opened.
    Tentative: a task of its own or part of the host bus task.
```

## Peripherals

Run on their own and raise the interrupts above.

```{list-table}
:header-rows: 1
:widths: 16 24 60

* - Unit
  - Driven by
  - Notes
* - PWM slice on the LED pin
  - Divider 125 off the system clock,
    counter aligned to the clock at boot
  - Sets the pin from the compare register at each wrap
    and raises `PWM_IRQ_WRAP`.
    Configured once by the driver, written afterward through the PAC.
* - USB controller
  - The host port, polling the HID endpoint each frame
  - Writes the report into DPRAM, sets `BUFF_STATUS`,
    and raises `USBCTRL_IRQ`.
* - UART0 with DMA
  - The CDC forwarder
  - Carries the tester's CDC stream to the Debug Probe
    without a busy wait.
* - Timer
  - The crystal, 1 MHz
  - Read for the arrival stamp and the wrap stamp;
    alarm 0 belongs to `embassy-time`.
* - On-board RGB LED
  - The lifecycle timers and the host bus task
  - Shows the current connection state.
* - RTT buffer
  - Any unit that logs, through `defmt-rtt`
  - Each frame copies under a critical section;
    a full buffer overwrites the oldest bytes.
    Handlers never log.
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
    the new period.
    With USB above it, a press between the wrap and the copy would
    write the register and be overwritten by the stale held word.
* - P1
  - `USBCTRL_IRQ`
  - The arrival stamp and decision,
    delayed only by the wrap handler's few dozen instructions.
* - P2
  - Reserved
  - An interrupt-mode executor on `SWI_IRQ_0`, if one is ever wanted.
* - P3
  - `TIMER_IRQ_0`, UART, DMA
  - Nothing on the press path.
```
