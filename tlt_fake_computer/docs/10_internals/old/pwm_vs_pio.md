# PWM versus PIO

The delta between the blind second-opinion pass, with its discussion,
and the PIO notes in `rust_pio_plan.md`, item by item.
The pass and discussion are
`notes/project/research/rust/fable_led_tick_pass.md` and
`fable_led_tick_discussion.md`.

Disagreements:

-   **What drives the tick.**
    The PIO notes count down in a state machine; the pass ranks a PWM
    slice first, because its double-buffered compare register takes a
    value any time and applies it at the wrap, which removes the
    cutoff push the PIO needs.
    Lean: PWM, with PIO as the fallback.
-   **Where the press is decided.**
    The PIO notes have the handler stamp and a task push at the
    cutoff; the discussion moved the decision into the handler, so no
    thread-mode code is on the press path.
    Lean: handler decides.
-   **Processing cutoff.**
    The PIO notes make the cutoff an event, since a pushed word can't
    be replaced; under PWM there's no cutoff event, each press writes
    as it's seen, and the boundary press has the same budget either
    way.
    Lean: no cutoff event.
-   **`pull noblock` repeating the last value.**
    The notes say it repeats the last value; the datasheet (3.4.7)
    says an empty FIFO loads the OSR from X, so a countdown in X would
    clobber it and the loop needs Y.
    Moot under PWM; fix in the fallback if it's ever built.
-   **Logging mode.**
    The notes pick non-blocking skip mode and keep prints short to
    bound its critical section; the pass found that mode truncates
    frames when full, and that `drop-on-contention` with
    `disable-blocking-mode` takes no critical section and drops whole
    frames.
    Lean: adopt both features.

Agreement, for a different reason:

-   **Detach.**
    The notes accept a `BLANK` pushed through the tick path landing up
    to an interval late as fine; the spec now says pending updates may
    complete, so it's within spec rather than tolerated.
-   **Timer alarms.**
    The notes expect `embassy-time` to claim one alarm, and the source
    confirms it's `ALARM0` only; under PWM no second alarm is needed,
    since the wrap interrupt is the tick interrupt.

Agreement:

-   **Arrival stamp** in a handler chained ahead of the driver's,
    keyed on `BUFF_STATUS` for the HID endpoint; the source confirms
    the hardware polls that endpoint and NAKs don't set the bit.
    The handler now also reads the buffer and decides.
-   **Host bus task** needing a select, since a pending interrupt read
    awaits only its buffer waker and never errors on detach.
-   **Class handlers**: the tester advertises the boot protocol
    (`board.cpp:125-133`); DTR once per enumeration.
-   **Handlers in RAM.**
-   **Testable core**, now the decision function rather than the
    two-plan rotation.
-   **Enumeration count**: not examined by the pass; unchanged.

New in the second opinion, with no counterpart in the notes: the
counter-register tick choice, the held word and its copy invariant,
the arrival-modulo-1000 jitter check, the no-probe double-buffer
check, and the deferred frame-number field.

