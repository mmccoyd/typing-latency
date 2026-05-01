# Architecture

This is the layered shape that implements the spec.
`README.md` is the spec itself, `DEV_PHASES.md` is the
order in which the architecture lands, and `dev_log/`
captures the reasoning behind decisions recorded here.

## Module split

The fake splits into a platform-independent core under
`lib/tlt_fake_common/` and a thin board-glue layer under
`src/`. The split mirrors `tlt_firmware/`'s `lib/tlt_common/`
and `src/` arrangement, and for the same reason: anything
testable on the host machine wants to live where it can
be tested.

### `lib/tlt_fake_common/`

Platform-independent. No USB headers, no Arduino headers,
no GPIO. Compiles native and on-target.

-   `refresh_scheduler.{h,cpp}`—given a submission time `t`
    and a clock-source function, returns the next refresh
    tick at or after `t + kProcessDelay`. The cadence is
    anchored at boot (clock zero is the start of an
    interval). Pure timing math.
-   `led_state.{h,cpp}`—given a HID symbol, the current
    mode, and the current steady state, returns an LED
    command. Three commands cover the spec: `SetSpace`,
    `SetChar`, and `FlashBlue` (with implicit return to
    the prior steady state when the flash ends). Owns the
    dark/light mode resolution.
-   `mode.h`—the compile-time mode selector (filled by
    the `-D` flag, see below) and the `kBrightness` constant
    that picks the medium-brightness level for the on
    states.
-   `data_types.h`—enums for the HID events the fake reacts
    to (`#`, backspace, `|`, plus an "ignore" sentinel) and
    for LED commands.

### `src/`

Board glue. Stays minimal.

-   `main.cpp`—holds `setup()` and `loop()`. Initializes
    both USB stacks, pumps them, and wires HID input from
    the host stack through `led_state` and `refresh_scheduler`
    into `led_io`.
-   `led_io.{h,cpp}`—drives the Tiny 2350's RGB pins
    (red 18, green 19, blue 20, all active-low) per LED
    commands. Owns the boot green flash too.
-   `cdc_pipe.{h,cpp}`—host-CDC RX to device-CDC TX byte
    pipe with forward-before-ack ordering, per the spec.

This is single-board firmware today. A board-abstraction
layer can come later when a second board shows up on the
bench. Building it pre-emptively against one known target
would just be churn—the same position taken in
`dev_log/2026-04-30-board-choice.md`.

## Native test harness

`platformio.ini` mirrors `tlt_firmware/`'s native envs.

-   `native_main` links `tlt_fake_common` against a fake
    `main` that calls each public symbol once. Catches
    missing symbols early, before the full test suite runs.
-   `native_test` runs GoogleTest under `test/`. It asserts:
    -   `refresh_scheduler` returns the right tick for
        representative `(t_event, kProcessDelay, kRefreshHz)`
        triples, including edge cases: `t_event` exactly on
        a tick, one tick before, and `t_event = 0`.
    -   `led_state` maps `(hid_symbol, mode, current_state)`
        to the right command for both modes, including
        `FlashBlue`'s return-to-prior semantics.
    -   The mode flag inverts `SetSpace`/`SetChar` colors
        as expected, with the boot green-then-`SPACE`
        transition landing at the right steady state under
        either mode.

Stubbed in native: the system clock (tests inject a fake
`now_us()`), GPIO (tests don't call `led_io`), and USB
(tests don't call `cdc_pipe`—it's covered by on-device
smoke).

## Threading model

The baseline is single-threaded. Multicore is deferred to
phase 8 as a measurement-driven promotion. Both layouts
are sketched here so the conversion is well-defined when
phase 8 calls for it.

### Single-threaded baseline

One core runs both USB stacks (`tud_task()` for the native
CDC device, `tuh_task()` for the Pico-PIO-USB host) and the
LED scheduler on the same loop. Pico-PIO-USB supports this:
both stacks can pump from one core, and the spec's
accepted-fidelity stance means the resulting timing slop
doesn't disqualify the layout.

The known fidelity dent: host-port HID and CDC polling both
pause during the 500 ms blue flash, and during the 5–15 ms
wait that follows a `#` or backspace event (process delay
plus refresh-tick alignment at the default 100 Hz cadence).
They pause together because `tuh_task()` services both
endpoints from the same pump—pausing one without the other
isn't a single-core option. The 500 ms pause is the only
one big enough to stress the CDC pass-through. The spec
tolerates *delayed* polling for the final CDC report—USB
buffering and CDC flow control cover the delay—but it
doesn't tolerate dropped bytes (`README.md` § "CDC
pass-through" is explicit on that). Phase 8 confirms the
stacks honor flow control under load.

### Deferred multicore layout

If phase 8 measurements show single-thread fidelity isn't
enough—dropped CDC during the blue flash, HID polling drift
that affects timing—the promotion target is:

-   **Core 1** owns both USB stacks. Pumps `tud_task()` and
    `tuh_task()` together; this is what Pico-PIO-USB
    recommends for multicore configs, since its bit-banged
    Full-Speed host needs tight loop timing. Receives HID
    reports and pushes LED commands into a shared queue.
    Receives CDC bytes and forwards them to the device CDC
    TX before acking host RX—same ordering as the
    single-threaded version, just on one core.
-   **Core 0** owns the LED. Drains the command queue, runs
    `refresh_scheduler`, holds the 500 ms blue-flash timer,
    and writes GPIO at the right moment.
-   **Inter-core**: a small ring buffer or the earlephilhower
    core's `rp2040.fifo` 32-bit FIFOs. Each LED command
    fits in a single word—a small enum plus a payload byte
    for the pre-flash steady state.

Splitting CDC off on its own core is rejected. CDC and HID
both run inside the TinyUSB pumping cycle, so they want to
live together. What gets peeled off is the LED's *waits*,
not CDC.

The conversion is a swap, not a rewrite: `tlt_fake_common`
is unchanged, `src/main.cpp` gains a `setup1()`/`loop1()`
pair and a queue. That's why deferral is cheap—nothing
about the baseline blocks the promotion.

## Mode compile arg and brightness

Mode is a compile-time choice between `dark` and `light`,
selected by a `-D` flag in `platformio.ini`. Default: dark
mode. To build for light mode, define `TLT_FAKE_LIGHT_MODE`:

```ini
build_flags =
    -DTLT_FAKE_LIGHT_MODE
```

In `tlt_fake_common/mode.h`:

```cpp
#ifdef TLT_FAKE_LIGHT_MODE
constexpr Mode kMode = Mode::Light;
#else
constexpr Mode kMode = Mode::Dark;
#endif
```

`kBrightness` is a plain `constexpr uint8_t` in the same
header, set to a medium value (initial guess `0x40`) and
tuned during phase 5 against the brightness-sensing
circuit. It isn't a compile arg—the spec calls for one
knob there, not two.

Two `platformio.ini` envs, one per mode, are simpler than a
single env with a swappable flag and easier to spot in CI
logs. Phase 7 does the verification flash-and-flip across
both.

## What's intentionally not here

-   The PID/VID assignment. Phase 8 decides; TinyUSB
    defaults are fine until then.
-   The brightness target value. Phase 5 tunes it.
-   The PIO USB host's polling-jitter measurement plan.
    That's an issue, not an architecture decision; it
    lives in `docs/issues.md`.
