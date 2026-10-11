# Fake computer for testing

This is a fake computer, built from an RP2350 microcontroller with an LED,
to create data for measuring the latency tester's accuracy.
The full description is in the `tlt_fake_computer/docs/` folder
starting with its [`index.md`](docs/index.md).

Status: Spec and PWM design written; the Rust firmware runs its PWM
and DMA refresh tick on the board, with USB and the press path still
to come.

