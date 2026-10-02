# Internals

This describes the architecture of the fake computer.

## Microcontroller

A Pimoroni Tiny 2040 is used as it has through-hole pins for the SWD
and the Tiny 2350 doesn't expose the SWD pins.

## General sketch

A PWM slice keeps the refresh tick and sets the LED pin.
Its compare register is double-buffered, so a value written at any
time takes effect at the next wrap, and the register is the coming
tick's plan.
The USB arrival interrupt decides what each press does and writes the
register, or a held word for the tick after.
A bookkeeping task prints to SWD after the tick.

For the plan details, see [Rust PWM arch](rust_pwm_plan.md).
[The PIO plan](old/rust_pio_plan.md) is the fallback.

## Timing

When an LED update has been planned,
performing it at its planned timestamp
has the highest priority over other processing.

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

## Detailed pages

```{toctree}
:maxdepth: 2

rust_pwm_plan
rust_units
rust_shared_data
background
old/pwm_vs_pio
old/rust_pio_plan
old/architecture_rust
old/architecture_cpp
```
