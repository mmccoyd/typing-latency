# Architecture and phasing pass—fake computer

Fourth scoping entry. Builds on `2026-04-30-initial-scoping.md`,
`2026-04-30-spec-cleanup.md`, and `2026-04-30-board-choice.md`.
This pass turned a two-line `DEV_PHASES.md` stub into eight
phases and lifted the architecture out of the README into its
own doc.

## Eight phases, ordered around the testable core

The phasing landed in this order:

1.  Architecture and design notes (this pass).
2.  Native USB device skeleton.
3.  Scheduler and LED state machine, native-tested.
4.  PIO USB host shell.
5.  HID-to-LED wiring (the main deliverable).
6.  CDC pass-through.
7.  Mode compile-arg verification.
8.  Open-question resolution.

The choice that drove the order. Phase 3 (the timing core)
lands before any USB work. The fake's most testable code—the
refresh scheduler, the HID-symbol-to-LED-command mapping, the
mode resolution—is also the code most likely to harbor subtle
bugs (off-by-one on tick alignment, mode inversion swallowing
an event). Native-testing that core under GoogleTest before
USB work means a regression in phase 5's end-to-end check is
almost certainly a wiring problem, not a timing problem.

The reverse order—USB shell first, scheduler grafted on
afterwards—was tempting because it matches the way the
device boots. It got rejected because it leaves the
hardest-to-test logic untested through the longest part of
the build.

## Single-threaded baseline, multicore deferred

The README's prior "Multicore or single-threaded" section was
hand-wavy ("might simplify things"). The architecture doc
takes a position: single-threaded baseline, multicore deferred
to phase 8 as a measurement-driven promotion.

Single-threaded works because the spec already accepts the
known fidelity dent—HID polling pauses for the 500 ms blue
flash and for the 5–15 ms wait per `#` or backspace. The
500 ms pause is the one big enough to stress CDC, and USB CDC
flow control covers it without dropping bytes. Phase 8
confirms the stacks honor that under load.

If phase 8 measurements show otherwise, the architecture doc
sketches the multicore target so the conversion is a swap,
not a rewrite:

-   USB stacks on core 1 (Pico-PIO-USB's preferred placement,
    since its bit-banged Full-Speed host wants tight loop
    timing).
-   LED scheduler on core 0.
-   Cross-core command queue between them, sized for a small
    enum plus a payload byte.

Splitting CDC off on its own core was rejected explicitly.
CDC and HID share the TinyUSB pumping cycle, so they want to
live together. What gets peeled off is the LED's *waits*,
not CDC.

## Architecture lives in its own doc, not the README

The first instinct was to add a short architecture section
inside `README.md`. The position shifted as the architecture
filled out: layered shape, native test plan, threading model,
mode flag, and brightness constant. That's a screen and a
half of architectural decisions, and it's a different kind
of document from the spec.

`README.md` stays the canonical *spec*—what the fake does.
`docs/architecture.md` is the *how*—module split, test
harness shape, threading model, configuration surface. The
agent-facing `CLAUDE.md` now points at both, alongside
`DEV_PHASES.md` and the latest `dev_log/`.

## Spec gaps closed since the cleanup pass

Several small spec gaps came up during this pass and got
closed in the README before the architecture doc was drafted:

-   Post-blue-flash LED state. Now "then to what it was just
    before"; previously silent.
-   Boot-flash to start-state transition. Now "set it to
    `SPACE`", which works under either mode.
-   HID coalescing during a busy window. The fake pauses HID
    polling, doesn't queue or collapse events.
-   The 5–15 ms HID-to-LED total at default settings,
    surfaced concretely in `DEV_PHASES.md` phase 5 as an
    end-to-end check value.
-   Mode framing reworked from a single `kInverseBrightness`
    flag to explicit dark and light modes with `SPACE` and
    `CHAR` colors, and a brightness constant separated from
    the mode flag.

PID/VID stays open and now lives in phase 8.

## What didn't change

The functional spec—`#` and backspace driving the LED, `|`
triggering a blue flash, boot showing green, CDC pass-through
forwarding before acknowledging, refresh-aligned LED
updates—is intact. This pass was about packaging the spec's
implementation, not changing the spec.
