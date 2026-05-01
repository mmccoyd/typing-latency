# Initial scoping pass—fake computer

This is the first entry in `dev_log/`.
Entries here record decisions and pivots that aren't otherwise
recoverable from the code or the commit log.
Use the filename pattern `YYYY-MM-DD-slug.md` so entries sort
chronologically and the date is visible without opening the file.

## Context

The fake computer started life as `tlt_firmware/test_fake_computer/`,
a docs-only sketch nested inside the tester firmware project.
Before any code landed, a scoping review surfaced a handful of
issues that were easier to fix on paper than after a `platformio.ini`
existed.
This entry records what shifted and why.

## What changed and why

### Moved to a sibling directory

The fake lives at `tlt_fake_computer/` at the repo root,
not under `tlt_firmware/`.

Two reasons.
First, the `test_` prefix collides with PlatformIO's convention
for unit-test directories,
which would have made the layout read as a test suite of the
tester firmware rather than its own deliverable.
Second, the fake shares almost nothing with `tlt_firmware/lib/tlt_common`—
it's a HID host plus CDC pass-through plus PIO USB device,
none of which appear in the tester's libraries.
The "share `tlt_common`" argument for nesting was weak,
and a sibling directory matches the actual coupling
(documented in the README, no source-level dependency).

### Native USB is the device side, PIO USB is the host side

Original sketch put the native USB hardware on the keyboard-facing
host port to maximize timing fidelity to the tester.
The PIO USB stack would have served the device port to the real computer.

The flip was driven by flashing ergonomics.
Reflashing an RP2350 over USB requires the native port to be in
device mode, so the original arrangement meant cabling contortions
or a forced BOOTSEL+BOOT sequence on every flash.
Putting the CDC-and-flashing role on the native USB removes that
friction at the cost of running keyboard HID through PIO USB.

The tradeoff is real but tolerable.
Keyboard HID is low-volume,
and Pico-PIO-USB has a working Full-Speed host implementation.
Whether PIO host jitter is low enough for our timing claims
is now an open question rather than a blocker—captured in
`docs/issues.md` and tracked alongside the
`docs/using_native_for_host.md` note that preserves the
alternative arrangement
(native host, PIO device) in case you have to revert.

### Tiny 2350 RGB LED pins are concrete

The earlier README said "on-board pins 18 to 20" without
specifying which channel went where.
Now: red on 18, green on 19, blue on 20, all active-low.
This came from the Tiny 2350 schematic linked in
`docs/references.md`.

### `KInverseBrightness` is a compile argument

Originally described as "a code constant."
Reframed as a compile-time argument so it lines up with how
the tester firmware injects compile-time configuration—
`-D` flags driven from `platformio.ini`.
No code yet, but the convention is set.

### Flashing description simplified

The original README walked through holding BOOTSEL,
pressing and releasing BOOT,
then releasing BOOTSEL to force the native USB into device mode.
With the role swap that's no longer needed:
the native USB is already the device port,
so BOOTSEL alone behaves the way the RP2350 datasheet promises.

## What stayed open

-   Whether PIO USB host can hit the timing fidelity the tester needs.
    Tracked in `docs/issues.md`.
-   Whether the CDC pass-through wants the second RP2350 core
    or fits comfortably single-threaded.
    A code-time question, not a scoping one.

## What didn't change

The functional spec—HID `#`/backspace driving the LED,
'|' triggering a blue flash,
boot showing green for half a second,
CDC pass-through forwarding before acknowledging,
configurable `kProcessDelay` and `kRefreshHz` with refresh-aligned
LED updates—is intact.
The pivot was about packaging and pinout, not behavior.
