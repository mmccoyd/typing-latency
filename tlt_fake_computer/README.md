# Fake reference latency computer for testing

This is a fake computer, built from an RP2350 microcontroller with an LED,
to create data for measuring the latency tester's accuracy.
The full description is in the `docs/` subfolder here,
starting with its [`index.md`](docs/index.md),
including a warning that some of the fake's documents
lag behind latency tester changes.

Status (2026-10-12):

-   Spec and design are written.
-   On the board, the firmware:
    -   Runs its PWM and DMA refresh tick.
    -   As USB host, opens the tester's CDC and HID interfaces.
-   Still to come:
    -   Forwarding the CDC results to the real computer.
    -   The HID-to-LED path and log.
-   For details, see
    [`docs/13_development/dev_phases.md`](docs/13_development/dev_phases.md).

The Rust conventions, for writing or reviewing the firmware, are in
[`RUST.md`](RUST.md); the lint floor is `Cargo.toml` and `clippy.toml`.
