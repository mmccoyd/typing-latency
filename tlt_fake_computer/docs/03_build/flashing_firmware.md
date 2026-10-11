# Building and flashing the firmware

The firmware is Rust,
built with Cargo in the container or on the host.
It's flashed on the host with `probe-rs`
over the Pi Debug Probe's SWD.
The tools in [Rust toolchain](rust_toolchain.md) are needed.

## Layout

`tlt_fake_computer/` is a Cargo workspace with two crates:

-   The root package, `tlt-fake-computer`, is the firmware binary:
    `src/main.rs`, with `memory.x` and `build.rs` for the linker.
-   `core/` is `tlt-fake-core`, the logic that doesn't depend on the
    board, such as the tick math.
    It has no embedded dependencies, so its tests run on the host.

`.cargo/config.toml` sets the board as the default target,
the `flip-link` linker, the `probe-rs` runner,
and the defaults for the
[build parameters](../09_reference/build_parameters.md).

## Build

```bash
cd tlt_fake_computer
LED_REFRESH_INTERVAL_US=8333 cargo build --release
```

The first build fetches the crates, including Embassy from its git pin.
The ELF lands at<br>
`tlt_fake_computer/target/thumbv8m.main-none-eabihf/release/tlt-fake-computer`.

`cargo size --release -- -A` lists the sections.
`.start_block`, right after the vector table,
is the image definition the RP2350's boot ROM looks for,
and `.data` and `.bss` sit at the top of RAM,
with the stack below them where `flip-link` put it.

Plain `cargo build`, `cargo check`, and `cargo clippy` cover the
firmware package only;
add `--workspace` to include the core crate.

The dev profile builds at `opt-level = 1`,
as the unoptimized async binary is slow enough to distort timing.
`DEFMT_LOG=info,tlt_fake_computer=debug` in the environment raises
the fake's log level from the `info` default in `.cargo/config.toml`;
see [Log filter](#log-filter).

### Host

The host needs the build tools from [Rust toolchain](rust_toolchain.md).

### Debug build

```bash
cd tlt_fake_computer
cargo build
```

The ELF lands at<br>
`tlt_fake_computer/target/thumbv8m.main-none-eabihf/debug/tlt-fake-computer`.

A debug build compiles in the [system check](../10_internals/sys_check.md),
which a release build leaves out.
The check runs once at boot, before USB starts,
and prints its bracket of `sys_check` lines after `sys_config`.
It takes about a dozen refresh intervals and blinks the LED once.
Its `debug_press` line needs the log filter at `debug`, as above;
the rest of the bracket shows at the `info` default.

Reflash a debug build whenever the numbers are wanted again.

## Host tests

```bash
cargo test-host
```

The alias runs the core crate's tests on the host,
with an explicit target to override the board default.

## Flash from the host


With the probe plugged into the host and the fake powered,
flash over SWD:

```bash
cd tlt_fake_computer
probe-rs run --chip RP235x \
    target/thumbv8m.main-none-eabihf/release/tlt-fake-computer
```

The fake resets and sends its `defmt` log to the terminal,
starting with the `sys_boot` line.
The fake's USB connector can stay attached to the tester,
and the `BOOTSEL` button isn't needed.

`cargo run --release`, on the host, does the build and the flash together,
through the runner in `.cargo/config.toml`.
`cargo run` in the container builds, then fails at the runner,
as there's no USB to reach the probe.

### Flash a debug build

The same command, with the debug ELF:

```bash
cd tlt_fake_computer
probe-rs run --chip RP235x \
    target/thumbv8m.main-none-eabihf/debug/tlt-fake-computer
```

Or `cargo run` with no `--release`, on the host,
to build and flash it in one step.
The log then shows the system check's bracket after `sys_config`;
[System check](../10_internals/sys_check.md) has the expected lines.
To see its `debug_press` line too, raise the filter for the run:

```bash
DEFMT_LOG=info,tlt_fake_computer=debug cargo run
```

The filter is compiled in,
so changing it rebuilds the firmware before the flash.
