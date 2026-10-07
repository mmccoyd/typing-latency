# Implementation background

Useful information for the implementation.

## LED display

The fake display is a separate through-hole LED on the breadboard,
driven from GP15 and active high, turned on when the pin is high.
A separate LED can sit right against the tester's sensor,
which is more difficult with an LED on the board.

## Status LED

The status LED of the spec is an RGB NeoPixel breakout on GP16,
as neither Pico 2 has an RGB LED;
the part and wiring are under [Status LED breakout](#status-led).

-   The breakout carries one WS2812B, a 5050 RGB LED with its driver
    in the package, taking one serial data line.
-   `embassy-rp` ships the driver, `pio_programs::ws2812`:
    one PIO state machine clocks the bits out and one DMA channel
    feeds it, so a color write costs the executor nothing.
-   Its color type is `RGB8` from `smart-leds-trait`,
    a dependency `embassy-rp` already carries,
    with a `const fn new(r, g, b)` for the status colors.
-   The WS2812B wants its bytes in GRB order, the driver's default.

## PWM slice

What the RP2350's PWM block does, from datasheet section 12.5,
for the slice that drives the LED and the twin that paces the wrap stamp.
Which slice, divider, and TOP the fake uses are design choices,
in [Rust PWM arch](rust_pwm_plan.md) and the configuration tables.

-   Twelve slices, each with a 16-bit counter and two output channels,
    A and B, that share the counter and its wrap value (12.5.1).
-   Slice n's channels are on GP 2n for A and GP 2n+1 for B,
    repeating from GP16 (table 1183),
    so GP15 is slice 7 B, and slice 4 is GP8 and GP9.
    A slice reaches only the pins whose function is set to PWM.
-   The counter counts from 0 to TOP and wraps to 0,
    a period of TOP + 1 counts.
    TOP is 16 bits, so the period is at most 65,536 counts
    (12.5.2.1, 12.5.2.6).
-   The count rate is the system clock over DIV,
    an 8.4 fixed-point divider: 8 integer bits and 4 fractional bits,
    so 1 to 255 15/16, with an integer part of 0 meaning 256
    (12.5.2.4, table 1186).
    At the 150 MHz system clock, a divider of 150 counts microseconds.
-   CC, the counter compare register, is one 32-bit word:
    A in bits 15:0, B in bits 31:16 (table 1188).
    A channel's pin is high while its compare value is above the counter.
    A compare value of 0 holds the pin low and TOP + 1 holds it high,
    both without a pulse at the wrap (12.5.2.2).
-   CC and TOP are double-buffered.
    Software writes its copy at any time, with any value.
    The hardware takes the copy at the wrap to 0 and not before,
    so the last write before a wrap is the one that lands (12.5.2.3).
-   CTR is the counter itself, 16 bits, readable and writable
    (table 1187).
    Two slices with the same divider and TOP started in the same cycle
    run in lockstep, with the phase their counters held at the start
    (12.5.2.8).
-   Each slice has one enable bit, `CSR.EN`.
    The `EN` register aliases all twelve,
    so one write starts or stops several slices in the same cycle
    (12.5.2.8, table 1245).
-   Each wrap sets the slice's interrupt flag and, in the same pulse,
    raises a one-cycle DMA request, `DREQ_PWM_WRAP0` through 11
    (12.5.2.7, table 1254).
-   The pad's input buffer, `IE`, resets off on GP0 through GP47
    (table 885 and the registers after it),
    so reading a PWM output's level back needs `IE` set.
    Pad isolation, `ISO`, resets on.
    `embassy-rp`'s `Pwm::new` at the pinned commit clears `ISO` and sets
    the pin function.
    It sets `IE` only in the input count modes.
    Erratum E9, leakage with `IE` set, also needs the output buffer off
    (appendix D.5.1), so it doesn't reach a pad the PWM drives.

## Timer and DMA

-   The RP2350 has two system timers, `TIMER0` and `TIMER1`,
    each a 64-bit microsecond counter read as two 32-bit words (12.8).
    Reading `TIMELR` latches `TIMEHR` until `TIMEHR` is read,
    so a bare `TIMELR` read in a handler can leave a 64-bit read in
    thread mode stale.
    `TIMERAWL` and `TIMERAWH` read the same words with no side effect
    (12.8.2, 12.8.4.1).
-   The DMA is a bus manager of its own:
    it moves data while the cores run, and while their interrupts are
    masked (12.6).
-   A channel paced by a DREQ makes one transfer per DREQ pulse.
    The DMA keeps a credit count per channel, so a pulse that arrives
    while the channel is busy isn't lost.
    Several channels must not share one DREQ (12.6.4.2).
-   `TRANS_COUNT` is a 28-bit count with a 4-bit mode in the top bits:
    up to 2²⁸ − 1 transfers per sequence, then the channel halts;
    mode 1 retriggers at the end, and mode 15, endless, never decrements
    (12.6.2.2).
    The RP2040's 32-bit count doesn't carry over.
