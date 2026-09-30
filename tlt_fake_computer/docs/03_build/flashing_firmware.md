# Building and flashing the firmware

The firmware is Rust,
built with Cargo in the container or on the host.
It's flashed on the host with `probe-rs`
over the Pi Debug Probe's SWD.
The tools in [Rust toolchain](rust_toolchain.md) are needed.

## Build

```bash
cd tlt_fake_computer
LED_REFRESH_INTERVAL_US=8333 cargo build --release
```

The first build fetches the crates with the Embassy dependencies.
The ELF lands at<br>
`tlt_fake_computer/target/thumbv6m-none-eabi/release/tlt_fake_computer`.

`cargo size --release` lists flash and RAM use.

`cargo run` in the container builds, but fails to run,
as there's no USB to reach the probe.

## Flash from the host

With the probe plugged into the host and the fake powered,
flash over SWD:

```bash
cd tlt_fake_computer
probe-rs run --chip RP2040 \
    target/thumbv6m-none-eabi/release/tlt_fake_computer
```

The fake resets and sends its `defmt` log to the terminal.
The fake's USB connector can stay attached to the tester,
and the `BOOTSEL` button isn't needed.

`cargo run --release`, on the host, does the build and the flash together.

