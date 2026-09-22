# Internals

## Boot prints an alive message

When starting, the fake sends a status message over `defmt` to show it's alive.

## LED display

The fake display is the Tiny 2040's onboard RGB LED.
Those LEDs are wired as Red: 18, Green: 19, and Blue: 20.
Each of which is active low, turned on when the pin is low.

## Boot state

The LED starts in the `BLANK` state.

## Tests

The fake has a modest native test harness to check the basic build
and the features that can be tested on the development machine.

```{toctree}
:maxdepth: 2

background
architecture_rust
architecture_cpp
```
