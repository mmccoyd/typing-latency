# Rust development phases

The order the Rust fake lands in, from docs-only to a working device,
with each phase ending in something measured.
`old/dev_phases_cpp.md` is the C++ phasing it replaces, and
`../10_internals/rust_pwm_plan.md` is the design the phases build.
Status: sketch, written 2026-09-30.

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
    Toolchain pin, the workspace with the firmware package and the
    host-testable `core` crate, `.cargo/config.toml` with the
    parameter defaults, `memory.x` and `build.rs` for the linker,
    flashing over SWD, and one `sys_boot` line over RTT.
    Proves the tooling.
    Done 2026-10-01: the workspace builds, links, and passes a host
    test in the container and on the host, and the flashed board
    prints the boot line.
1.  **PWM self-check, with no USB.**
    The slice on the LED pin at both levels, the counter aligned to
    the clock at boot, the double-buffer check by spinning on the
    pin's input bit and logging the counter when it flips, and wrap
    stamps against planned tick times.
    Proves the tick with no probe and retires the one datasheet
    dependency.
2.  **Host enumeration.**
    Attach the tester, enumerate, count enumerations on a cold tester
    boot, survive detach and reattach, and show the on-board LED
    states and lifecycle log lines.
    Settles the enumeration policy and whether `board_boot` can be
    expected.
3.  **CDC to UART, with DTR.**
    Forward packets, parse `pre_start`, stamp it, and watch the
    stream with the graph utility on the real computer.
    Proves the second job and gives the host-side logging path before
    any timing pressure.
4.  **HID to LED.**
    The decision function in native tests first, then the arrival
    handler on the device, the bookkeeping task, and the `press`,
    `replaced_press`, and `late_press` lines.
    The arrival stamp modulo 1000 is the check on the handler's start.
    Proves the core job.
5.  **Acceptance.**
    Full tester runs: created against observed latency, the spread of
    fake arrival minus tester acknowledgment, and the clock drift
    slope across a run.
    Proves the fake's purpose.
6.  **Optional.**
    A soak run, the `rp235x` feature, the frame-number field in the
    `ab` document, and DMA for the held-word copy if the wrap
    interrupt version went in first.
