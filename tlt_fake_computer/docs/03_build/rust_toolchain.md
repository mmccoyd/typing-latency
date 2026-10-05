# Rust toolchain

These tools are needed to build, flash, and monitor the fake's firmware.
Building needs Rust,
but flashing needs only `probe-rs` and the Pi Debug Probe.

## Build tools

`rustup` and two extras are needed.
The `tl-codev` container has all of these baked in.

-   `rustup`
    reads `tlt_fake_computer/rust-toolchain.toml`,
    which pins the Rust version, the components, and the target,
    and installs whatever's missing on the first `cargo` run.
    -   Components: `rust-src`, `rustfmt`, `clippy`, `llvm-tools`,
        and `rust-analyzer`.
    -   Target: `thumbv8m.main-none-eabihf`, the RP2350's Cortex-M33.

    Run the <https://rustup.rs> installer.

-   `flip-link`, the linker set in `.cargo/config.toml`.
    It puts the stack below static data,
    so a stack overflow faults instead of corrupting memory.

    ```bash
    cargo install flip-link --version 0.1.12 --locked
    ```

-   `cargo-binutils`, for `cargo size` and `cargo objdump`,
    over the toolchain's `llvm-tools`.

    ```bash
    cargo install cargo-binutils
    ```

No ARM GCC is needed, as Rust links with its own `rust-lld`.

## Host tools

These run on the host the Debug Probe is plugged into.
None of these are needed in the container, as it has no USB access.

-   `probe-rs-tools`, for flashing over SWD
    and decoding the fake's `defmt` log.

    Install it from the <https://probe.rs> prebuilt release
    or the installer script.
-   A `probe-rs` udev rule, so the probe works without root.

    Copy `69-probe-rs.rules` from the `probe-rs` docs
    into `/etc/udev/rules.d/`, then reload:

    ```bash
    sudo udevadm control --reload
    sudo udevadm trigger
    ```

-   `tio` for the Debug Probe's UART that carries the tester's CDC.

    Install from your distribution's packages.

The host doesn't need a Rust toolchain when the container builds,
since `probe-rs` flashes the ELF the container created.
With a host Rust toolchain,
`cargo run --release` builds and flashes in one step,
still through `probe-rs-tools` and the udev rule.


