# Tooling for PlatformIO

This describes what PlatformIO installs to build the firmware, and why:
the layers between `pio run` and C++ running on an RP2040 or RP2350.
It covers what each layer is, who publishes it, what chooses its version,
and where it lands on disk.
Editor and lint tools for C++ are described elsewhere:
`README_DEV.md` has the editor setup, and `CLAUDE.md` the lint commands.

## The short version

One line in `platformio.ini` chooses nearly everything:

```ini
platform = https://github.com/maxgerhardt/platform-raspberrypi.git#b106a27
```

That commit of the platform names a commit of pico-core,
and pico-core names its compiler.
PlatformIO itself and the libraries are the two parts it doesn't choose.

## The layers, for a device build

Listed from the command you type down to the chip.
Versions are those the pin selects, as of 2026-12-12.

1.  **PlatformIO Core**, 6.2.0. The `pio` command.
    -   What: a Python program that reads `platformio.ini`,
        installs whatever the environment asks for, and starts the build.
        It compiles nothing itself.
    -   From: PyPI, installed on the host or in the container.
    -   Version chosen by: whoever installed it. Not pinned by this repo.
2.  **SCons**, `tool-scons` 4.11.
    -   What: the build engine, a Python `make`.
        PlatformIO runs every build through it.
        The project's `cpp_flags.py` and `system_includes.py`
        are SCons scripts that run inside it.
    -   From: the PlatformIO registry.
    -   Version chosen by: PlatformIO Core.
3.  **The platform**, `platform-raspberrypi` 1.20.0 at `b106a27`, 15 MB.
    -   What: PlatformIO's description of a chip family. It holds:
        -   `platform.json`: the list of packages a build might need,
            with the pico-core commit.
        -   `platform.py`: picks the packages for this board and framework,
            and swaps in the real toolchain download for this machine.
        -   `boards/`: one JSON file per board, 163 of them.
            `pimoroni_tiny2350.json` says the MCU is an `rp2350`,
            a Cortex-M33 at 150 MHz with 4 MB of flash,
            and names the pico-core variant to use.
        -   `builder/`: the SCons scripts for compile, link, and upload.
            For `framework = arduino` with `board_build.core = earlephilhower`
            they hand over to a build script inside pico-core.
    -   From: maxgerhardt's fork on GitHub.
        The official PlatformIO platform doesn't carry pico-core,
        which is why the line is a git URL and not a registry name.
    -   Version chosen by: the `#b106a27` in `platformio.ini`.
        The repo rarely tags a release, so the pin is a plain commit.
        Most of the commits aren't for pico-core or other tools
        the tester uses.
4.  **pico-core**, `framework-arduinopico` at `5ff4b2e4`, 1.5 GB.
    Also called arduino-pico, or the earlephilhower core.
    -   What: the Arduino framework ported on top of the
        Raspberry Pi Pico C++ SDK for the RP2040 and RP2350 chips.
        It's the largest part of what a firmware image contains.
        It holds:
        -   `cores/rp2040/`: the Arduino API, `Arduino.h`, `setup()` and
            `loop()` startup, `Serial`, and the rest. One core serves
            both chip families.
        -   `lib/rp2040/` and `lib/rp2350/`: Raspberry Pi's Pico SDK 2.3.1,
            prebuilt as `libpico.a`, with the linker scripts.
            The SDK is the layer that actually touches the hardware.
        -   `libraries/`: bundled Arduino libraries.
            `-DUSE_TINYUSB` in `platformio.ini` selects
            `Adafruit_TinyUSB_Arduino` from here, the USB stack that makes
            the board a keyboard and a serial port.
        -   `variants/`: per-board pin names and defaults.
        -   `tools/platformio-build.py`: the build script the platform
            hands over to. It sets the compiler flags,
            `-std=gnu++23` among them.
            That one line is why the firmware is C++23.
    -   From: earlephilhower's `arduino-pico` on GitHub,
        cloned with its submodules.
        About 1 GB of the size is git history, and 350 MB the SDK source.
    -   Version chosen by: the platform's `platform.json`.
        `5ff4b2e4` is 33 commits past the 6.4.0 release.
5.  **The toolchain**, `toolchain-rp2040-earlephilhower`, GCC 16.1.0, 400 MB.
    -   What: the cross compiler, `arm-none-eabi-g++`,
        with its C++ standard library and newlib as the C library.
        It runs on the build machine and emits ARM code.
        One toolchain covers the RP2040's Cortex-M0+
        and the RP2350's Cortex-M33.
        The RP2350's RISC-V cores need a second one,
        which no environment here asks for.
    -   From: earlephilhower's `pico-quick-toolchain` releases on GitHub.
    -   Version chosen by: the platform's `platform.py`,
        which carries the download URL for each kind of build machine.
6.  **Two small tools**, about 5 MB together.
    -   `tool-picotool-rp2040-earlephilhower`: turns the linked `.elf`
        into the `.uf2` you drag onto the board, and can upload over USB.
    -   `tool-pioasm-rp2040-earlephilhower`: assembles programs
        for the chips' PIO blocks. Installed with every build,
        though this firmware has no PIO programs.
    -   From, and version chosen by: the same as the toolchain.
7.  **Libraries**, under 1 MB.
    -   What: `Bounce2` and `ArduinoLog`,
        plus `Adafruit NeoPixel` on the boards with an RGB LED.
    -   From: the PlatformIO registry.
    -   Version chosen by: the `lib_deps` ranges in `platformio.ini`,
        such as `^2.72`, so a newer compatible release is taken when one
        appears.
8.  **The project's own code.**
    `src/`, and `lib/tlt_common` and `lib/tlt_device`, compiled by layer 5
    against layers 4 and 7.

## Where it lands

-   `~/.platformio/platforms/`: layer 3.
-   `~/.platformio/packages/`: layers 2, 4, 5, and 6.
-   `tlt_firmware/.pio/libdeps/<env>/`: layer 7, one copy per environment.
-   `tlt_firmware/.pio/build/<env>/`: object files and the firmware image.

The first two are shared by every PlatformIO project on the machine,
about 2 GB for this one.
The `.pio/` folder belongs to this project,
and deleting it costs only a rebuild and a library download.

## The native build is much shorter

The `native_test` and `native_main` environments use `platform = native`,
which shares layers 1 and 2 and replaces the rest:

-   The platform is a 100 kB stub with no framework and no toolchain.
-   The compiler is whatever `g++` the machine has.
-   `-std=gnu++23` is set by hand in `platformio.ini`,
    to match what pico-core sets for the device.
-   GoogleTest comes from the registry as a library.
-   `lib/tlt_native` and `lib/tlt_native_arduino` stand in
    for the Arduino API that pico-core would have provided.

## What moves when

-   Nothing in layers 3 to 6 moves unless the `#<commit>` changes.
    Without a pin, each machine gets whatever the platform's branch head
    defines at its first install,
    including shifts in the compiler (GCC 16.1) and C++ standard (C++23).
-   To bump pico-core, or the compiler, pick a newer platform commit.
    There's no separate knob for either.
-   PlatformIO matches the `platform =` line against what's installed
    as text.
    A machine that has the old commit clones the new one on its next build,
    without asking.
-   The co-development container bakes layers 2 to 6 into its image
    for the pinned commit.
    `dev_docs/firmware_in_container.md` covers keeping the two in step.
