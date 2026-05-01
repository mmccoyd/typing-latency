# Development phases for the fake computer

This is the ordering for moving the fake from docs-only to a
working device. Each phase has a concrete deliverable and stops
short of work the next phase redoes.
Phases 1–3 are docs and the platform-independent core,
phases 4–6 add USB and wire it together,
phases 7–8 are polish and open-question work.

## 1. Architecture and design notes

Before any code, settle these in `README.md` and `docs/`:

-   **Module split.** Proposed:
    -   `lib/tlt_fake_common/`—platform-independent core:
        refresh scheduler, HID-symbol-to-LED-command mapping,
        mode resolution, time math. Testable on the host
        machine. Mirrors `tlt_firmware/lib/tlt_common/`.
    -   `src/`—board glue: TinyUSB setup, Pico-PIO-USB setup,
        pin assignments, `setup()`/`loop()`. Stays minimal.
-   **Native test harness.** Which `platformio.ini` env, what's
    asserted, what's stubbed. Mirror `tlt_firmware/`'s
    `native_main` and `native_test` envs.
-   **Single-threaded baseline.** HID polling pauses during the
    500 ms blue flash and during refresh-tick waits. Accepted as
    low fidelity. Multicore promotion is deferred to phase 8;
    its layout is sketched here so it isn't a surprise later
    (USB stacks on core 1 per Pico-PIO-USB convention, LED
    scheduler on core 0, cross-core command queue).
-   **Mode compile arg.** Name and shape of the `-D` flag that
    selects dark mode versus light mode, and the brightness
    constant. Plumbed via `platformio.ini` build flags.

Output: one short architecture section in `README.md`, or a
new `docs/architecture.md` if it grows past a screen.

## 2. Project skeleton and native USB device

First code lands.

-   `platformio.ini` with one env for the Pimoroni Tiny 2350
    using the earlephilhower pico-core, modeled on
    `tlt_firmware/platformio.ini`.
-   `src/main.cpp` with empty `setup()`/`loop()` plus
    TinyUSB CDC device init.
-   Boot green flash for 500 ms, then LED to `SPACE`.
-   USB enumerates as `tlt fake computer`. Use TinyUSB default
    PID/VID until real ones are assigned.

Smoke test: plug into a host machine, see the CDC port and
the green flash.

## 3. Scheduler and LED state machine, native-tested

Build the timing core without any USB.

-   `lib/tlt_fake_common/refresh_scheduler.{h,cpp}`—given a
    submission time, returns the next refresh tick at or after
    `t + kProcessDelay`. Anchored at boot.
-   `lib/tlt_fake_common/led_state.{h,cpp}`—maps HID symbol
    plus current mode to an LED command (`set CHAR`,
    `set SPACE`, `flash blue then return`). Honors the dark or
    light mode compile arg from phase 1.
-   GoogleTest under `test/` exercises both: sequences of
    `(t, event)` pairs produce the expected LED change times.
-   `native_main` env links the core without USB headers, to
    catch missing symbols early.

No USB activity yet, LED behavior on the device is unchanged
from phase 2.

## 4. PIO USB host shell

-   Pico-PIO-USB integration on `GPIO6` (D−) and `GPIO7` (D+).
-   Enumerate the tester or any USB HID keyboard.
-   Decode HID reports and log them out the device CDC port for
    inspection. Don't drive the LED yet.
-   Confirm 1 kHz polling settles cleanly when the bus is idle.

Smoke test: type on a connected keyboard, see decoded reports
on the host machine's serial monitor.

## 5. Wire HID to LED

Main deliverable.

-   HID handler maps `#` down to `set CHAR`, backspace down to
    `set SPACE`, and `|` down to a 500 ms blue flash that
    returns to the prior steady state.
-   Submissions go through the phase-3 scheduler, so LED
    changes happen on the next refresh tick after the
    process delay.
-   HID polling pauses for the blue-flash duration, as the
    spec permits.

End-to-end check: tester types `#`, fake's LED rises 5–15 ms
later (5 ms process delay plus 0–10 ms refresh-tick alignment
at the default `kRefreshHz = 100 Hz`).
The brightness-sensing circuit sees the edge.

Failure signal from the tester itself: if the LED change isn't
visible enough, the tester aborts with "Not enough brightness
separation" and skips both the `|` and the final CDC report,
per the README's input dependencies.
A clean run produces both.

## 6. CDC pass-through

-   Host CDC RX to device CDC TX, with forward-before-ack
    ordering.
-   Concurrent with HID handling on the same loop. OK to
    share the loop tick.
-   Handles the three traffic shapes the tester emits
    (starting, per-`#`, final report) with no shape-specific
    logic—just bytes.

Validation: run a tester pattern that exercises all three.
The host machine's serial logger captures complete forwarded
data.
Full coverage of per-`#` and final-report traffic depends on
phase 5 producing enough brightness change for the tester to
keep going.
Until then, only the "starting" data is guaranteed.

## 7. Mode compile arg verified

-   Plumb the mode `-D` flag through `platformio.ini`. Either
    one env per mode or one env with the flag swappable.
-   Reflash and verify dark/light inversion: `SPACE` and
    `CHAR` swap roles, boot green still ends at `SPACE`.

## 8. Open-question resolution

-   Measure PIO USB host polling jitter under load
    (the open issue in `docs/issues.md`). Confirm or refute
    the timing claim.
-   If single-threaded fidelity is unacceptable—HID pauses
    during the blue flash or refresh waits show up in the
    measured data—promote to multicore using the layout
    sketched in phase 1. The conversion is a swap, not a
    rewrite.
-   Decide PID/VID assignment if the TinyUSB defaults cause
    enumeration warnings on any host platform.
