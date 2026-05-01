# Picking a starting board and reorganizing options

Third pass. The substantive change is naming a starting board
explicitly and pulling the alternatives discussion into its own
doc.

## Pimoroni Tiny 2350 as the starting target

Earlier docs talked about the RP2350 generically and named the
Tiny 2350 only in pin specifics
(LED on 18/19/20, PIO USB on `GPIO6`/`GPIO7`).
That left the actual board choice implicit and split between two
files (the old `docs/alternatives.md` and the README's
"Microcontroller and board" subsection).

The choice is now explicit:
the **Pimoroni Tiny 2350** is the starting target,
recorded in `docs/microcontroller_board_options.md`
alongside the alternatives
(Pico Plus 2, Waveshare RP2350-USB-A, RP2040 fallbacks).

Pinning the board now means early code can hardcode the Tiny 2350
pinout.
A board-abstraction layer can come later when a second board
shows up on the bench.
Building it pre-emptively would just be churn against a single
known target.

## Doc reorg

`docs/alternatives.md` is gone.
Its content lives in `docs/microcontroller_board_options.md`,
grouped under processor-family headings.
The README's "Microcontroller and board" subsection
(which restated the same RP2350 capability) is also gone
since the same point is now in the options doc.
The README's "Hardware" wrapper section collapsed too—
"Breadboard wiring" is now a top-level section since it was
the only thing left under it.

## Prose polish

Several small phrasings from the previous review got fixed:
`a Hz rate timing` → `a refresh-rate cadence`,
the heading `### CDC pass-through …` is now hyphenated,
the truncated `to data through to computer` line is rewritten,
and `1kHz` → `1 kHz`.
None were load-bearing,
but the README scans more cleanly now.
