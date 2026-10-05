# Rust development phases

The order the Rust fake lands in, from docs-only to a working device,
with each phase ending in something measured.
`../10_internals/rust_pwm_plan.md` is the design the phases build.
Status: sketch, written 2026-09-30, updated 2026-10-02 for the DMA design.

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
    -   Declarations done 2026-10-02.
        `core` holds the parameters, parsed and range-checked at
        compile time, and the `Key` and `Keypress` types.
        The firmware holds the two statics, the `Keypress` channel, the
        two-handler USB binding with an empty Arrival, the priorities,
        and a receive-only Scribe.
        Its `hw.rs` holds the slice, pin, DMA channel, and HID slot
        constants, with one PAC accessor per hardware row.
        `cargo check`, `clippy`, and a release link all pass.
        One API drift found: the pinned executor's `spawn` takes a
        token, and `must_spawn` is gone.
    -   Then the decision function in native tests,
        the LED slice and its twin with their counters aligned to the
        clock and started together,
        Wrap's DMA channels,
        and the debug-build boot check,
        whose `sys_check` confirms the hardware facts the design builds on:
        the wrap DREQs and the twin's alignment, the copy and its gap,
        and double buffering.
        Proves the tick with no probe and retires the datasheet
        dependencies.
2.  **Host enumeration.**
    Attach the tester, enumerate, count enumerations on a cold tester
    boot, survive detach and reattach, and show the on-board LED
    states and lifecycle log lines.
    Settles the enumeration policy, whether `board_boot` can be
    expected, and whether the lifecycle timers are a task of their own
    or part of the host bus task.
3.  **CDC to UART, with DTR.**
    Forward packets, parse `pre_start`, stamp it, and watch the
    stream with the graph utility on the real computer.
    Proves the second job and gives the host-side logging path before
    any timing pressure.
4.  **HID to LED.**
    The arrival handler on the device, the Scribe task,
    and the `press`, `replaced_press`, `late_press`,
    and `debug_press` lines.
    The handler reads the USB frame number for each press,
    which `press` logs to match the tester's `hid_press_ack_frame`.
    The arrival stamp modulo 1000 is the check on the handler's start,
    and so on the critical sections ahead of it,
    whose lengths are unmeasured until then.
    Proves the core job.
5.  **Acceptance.**
    Full tester runs: created against observed latency, the spread of
    fake arrival minus tester acknowledgment, and the clock drift
    slope across a run.
    Proves the fake's purpose.
6.  **Optional.**
    A soak run.
