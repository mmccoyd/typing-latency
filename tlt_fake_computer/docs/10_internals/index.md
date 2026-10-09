# Internals

This describes the architecture of the fake computer.

## Microcontroller

A Raspberry Pi Pico 2 or Pico 2 W with headers is used, an RP2350
board with an SWD connector.
The RP2350's compare-and-swap lets the executor and the log run
without critical sections, which are what delay the arrival handler.
Its USB controller stops a stalled pipe in hardware,
which keeps the host driver's interrupt simpler.
It's also the chip of the tester's Pico 2 build.

## General sketch

A PWM slice keeps the refresh tick and sets the LED pin.
Its compare register is double-buffered, so a value written at any
time takes effect at the next wrap,
and the register is that next tick's plan.
The USB arrival interrupt decides what each press does.
The press may write the register for the next tick
but always writes the held word for the tick after that.
At each wrap, after the slice latches the LED from the register,
DMA copies the held word into the register
and stamps the time, with no code running.
The Scribe task prints to SWD after the tick.

For the plan details, see [Rust PWM arch](rust_pwm_plan.md).

## Timing

When an LED update has been planned,
the update happens in hardware at the planned tick,
so no processing can delay it.

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

## Detailed pages

```{toctree}
:maxdepth: 2

rust_pwm_plan
rust_units
rust_shared_data
code_layout
sys_check
whys
background
```
