# Rust development phases

The order the Rust fake lands in, from docs-only to a working device,
with each phase ending in something measured.
`../10_internals/rust_pwm_plan.md` is the design the phases build.
Status: phase 1 is declared, bodies pending; the later phases are the plan.

## Early checks

Things to try as soon as the host stack enumerates the tester,
since a failure changes the plan.

-   Detach and reattach.
    The tester's `Setup()` reattaches to add HID only if CDC has
    already mounted, so a cold tester boot is expected to present as
    one enumeration, not two; that's unmeasured, and phase 2 counts it.
    A reflash or reset of the tester mid-session detaches and
    reattaches regardless.
    The host stack has to survive that and reopen both interfaces,
    with the LED back at `BLANK`.
-   DTR on the CDC interface.
    Settled by reading: the tester's CDC `write()` loops on the DTR
    state, so the fake sends `SET_CONTROL_LINE_STATE` with DTR set
    once per enumeration, after opening the CDC interface.
    Phase 3 confirms it on the wire.

## Phases

Ordered so the cheap risk retirements come first, and so the host
stack and the logging path are exercised with nothing timed before
the timed path goes in.

0.  **Scaffolding.**
    -   Toolchain pin, the workspace with the firmware package and the
        host-testable `core` crate, `.cargo/config.toml` with the
        parameter defaults, `memory.x` and `build.rs` for the linker,
        flashing over SWD, and one `sys_boot` line over RTT.
    -   Proves the tooling.
    -   Done 2026-10-01: the workspace builds, links, and passes a host
        test in the container and on the host, and the flashed board
        prints the boot line.
1.  **Declarations, then the LED path with no USB.**
    -   First the declarations alone: the statics, the channel and Keypress
        types, `bind_interrupts!` with empty handlers, and the priorities,
        so `cargo check` confirms each mechanism on
        [Shared data](../10_internals/rust_shared_data.md)
        against Embassy's real types before any handler body is written.
    -   Declarations done, as of 2026-10-05.
        Every type, static, and register accessor on
        [Code layout](../10_internals/code_layout.md) exists,
        with `todo!()` where a body is due:
        -   `core`: the parameters, `Key`, `Keypress`, `UsbReport`,
            `Micros32`, `Plan`, `Planner`, the new-press rule,
            `Scribe` with its three calls, and the `pre_start` `Scanner`.
        -   `led`: `LedPath` taking the peripherals, `PwmSlices` owning
            both slices, `Wrap` owning both DMA channels, the `Arrival`
            handler with `on_report` unwired, the receive-only Scribe
            task with `log_presses` unwired, and the empty system check.
        -   `main`: the two-handler USB binding, the priorities, and the
            `sys_boot` and `sys_config` lines.
        -   The build targets the RP2350 only, since 2026-10-05.
        -   Clippy is clean on the board target and the host tests,
            and a release build links.
    -   `Planner::plan` in `core` has its body, as of 2026-10-10:
        a docstring example and host tests cover the three plans,
        both boundaries, and the timer rollover.
    -   Still to do, in order:
        -   `PwmSlices::new`: both slices configured, with the compare
            register seeded with `Key::RESTING`'s word through the
            driver's `Config`, so boot shows `BLANK` on either
            background; counters aligned to the clock, enabled in one
            `EN` write, and the LED pad's input enabled for the
            read-back.
        -   `Wrap::new`: both channels armed on their wrap DREQs, then
            `start`'s wait for the first wrap, at most one interval, so
            the stamp is valid before it returns.
        -   `LedPath::start` wired into `main`, the slices parked for
            Scribe, and Scribe spawned before the check.
        -   The debug-build system check, whose `sys_check` bracket
            confirms the hardware facts the design builds on and runs
            one press through Scribe; the page is
            `../10_internals/sys_check.md`.
    -   Proves the tick with no probe and retires the datasheet
        dependencies.
2.  **Host enumeration.**
    -   Attach the tester and enumerate it.
    -   Count enumerations on a cold tester boot.
    -   Survive detach and reattach.
    -   Show the status LED states on the PIO NeoPixel breakout,
        and the lifecycle log lines.
    -   Settles the enumeration policy, whether `board_boot` can be
        expected, and whether the lifecycle timers are a task of their
        own or part of the host bus task.
3.  **CDC to UART, with DTR.**
    -   Forward packets.
    -   Parse `pre_start` and stamp it.
    -   Watch the stream with the graph utility on the real computer.
    -   Proves the second job and gives the host-side logging path
        before any timing pressure.
4.  **HID to LED.**
    -   The arrival handler on the device, reading the USB frame number
        for each press.
    -   The Scribe task, and the `press`, `replaced_press`,
        `late_press`, and `debug_press` lines; `press` logs the frame
        to match the tester's `hid_press_ack_frame`.
    -   The arrival stamp modulo 1000 as the check on the handler's
        start, and so on the critical sections ahead of it, whose
        lengths are unmeasured until then.
    -   Proves the core job.
5.  **Acceptance.**
    -   Full tester runs.
    -   Created against observed latency.
    -   The spread of fake arrival minus tester acknowledgment.
    -   The clock drift slope across a run.
    -   Proves the fake's purpose.
6.  **Optional.**
    -   A soak run.
