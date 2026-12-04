# Trace chart for the PWM dimming example

This Pikchr code draws the synthetic LED backlight graph
in the "PWM dimming" section of the user `06_examples/index.md` page.
The user page describes what the graph shows;
this folder covers how it's drawn.

## File structure

-   `README.md`: this overview
-   `pwm_led.pikchr`: one trace under an LED backlight at 180 Hz PWM
    and 80% brightness, with the pre `A` and `B` ranges overlapping
-   No `include/` of its own: it uses the refresh chunks
    `colors.pikchr` and `frame.pikchr` from
    `../../01_intro/refresh/include/`

## The model

The rate, brightness, and levels follow the CCFL capture shown just
before the graph, so the only change is the backlight type.

-   **Backlight:** a square wave, 5.56 ms period, on for 80% of it,
    then fully dark for about 1.1 ms.
    An LED follows its power in microseconds, so the edges are instant.
-   **Levels:** 800 for `A` and 135 for `B`, of the 950 axis top,
    near the capture's peaks.
-   **Off phases:** the first starts at 2.6 ms, placed so off phases fall
    before, during, and after the panel change.
-   **Ranges:** each reaches down to dark, so `B` sits inside `A`.
    They're drawn side by side, `A` to the left, so the overlap shows.
    A floor of 0.025 of the plot height stands in for sensor noise.
    There's no goal line and no crossing dot,
    as the tester reports too little separation.
-   **Timing and panel:** the refresh examples' ideal model:
    a 2 ms CPU, a 10 ms refresh, one press just before an update,
    and an 8 ms eased fall.

## Pikchr notes

-   Pikchr's `int()` rounds to nearest,
    so the place in the period floors with `int(x - 0.5)`.
-   A 0.1 ms step over 250 steps keeps the off edges upright.
    Pikchr has no loops, so the steps are nested macros.
