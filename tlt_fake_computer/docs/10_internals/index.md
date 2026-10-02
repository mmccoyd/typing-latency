# Internals

This describes the architecture of the fake computer.

## Microcontroller

A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and the Tiny 2350 doesn't expose the SWD pins.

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
[The PIO plan](old/rust_pio_plan.md) is the fallback.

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
whys
background
old/pwm_vs_pio
old/rust_pio_plan
old/architecture_rust
old/architecture_cpp
```
