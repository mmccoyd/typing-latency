# Building device firmware in container

Device firmware **builds** run inside the co-development container.
**Flashing** has to happen on the host — the container doesn't pass
USB devices through, so `pio run --target upload` can't talk to a board
from inside.

Why each half works the way it does:

-   The container ships PlatformIO (`pio --version` → 6.2.0)
    with the device platform already installed.
    -   `platformio.ini` pins the earlephilhower platform to a commit of
        `github.com/maxgerhardt/platform-raspberrypi.git`.
    -   The container image bakes that same commit,
        along with the framework, toolchain, and tools it selects.
    -   A first build downloads only the libraries.
    -   `../TOOLING_PLATFORMIO.md` describes each of those parts,
        and what chooses its version.
-   The container doesn't include host device access, so no
    `/dev/ttyACM*` is exposed.
    That's an intentional sandbox choice;
    flashing stays on the host where USB is already wired up.

These notes are here instead of in the co-development container
as co-development is a core setup these days,
and these notes belong near the code they're about.

## Project layout caveat

The container workspace root is `/workspace`, two levels *up* from the
PlatformIO project at `/workspace/project/tlt_firmware/`.
The VS Code PlatformIO extension assumes the PlatformIO project
sits at the workspace root,
thus the PlatformIO IDE integration (toolbar, env picker, target buttons)
doesn't activate cleanly when VS Code is opened at the top-level
typing-latency folder. You can do other project work at that level,
just not PlatformIO integration mediated work.

Use the **terminal** inside the container for `pio` commands. clangd
still works for editing — see the `compile_commands.json` notes in
`tlt_firmware/CLAUDE.md`.

## Device build: terminal in container

From the container shell:

```bash
cd tlt_firmware
pio run -e pimoroni_tiny2350
```

Env names live in `platformio.ini`.
The platform, framework, and toolchain are already in `~/.platformio/`,
around 2 GB, baked into the image.
The first build for a given environment downloads its libraries
into `tlt_firmware/.pio/`.
A clean first build of `pimoroni_tiny2350` takes roughly half a minute;
incremental builds are seconds.

### When the platform pin is bumped

PlatformIO matches the `platform =` line against what's installed as text,
so the container's baked copy only counts while the two agree exactly.
The image sets its copy with `PIO_DEVICE_PLATFORM` in the container's
Dockerfile.

When `platformio.ini` names a commit the image doesn't have,
the build doesn't stop.
PlatformIO clones the new platform into `~/.platformio/`,
with whatever framework commit it selects, and carries on.
That's fine for trying a bump,
but the download repeats in every new container
until the image's value is changed to match and the image rebuilt.

The build produces artifacts under:

```
tlt_firmware/.pio/build/<env>/
    firmware.elf
    firmware.bin
    firmware.uf2
```

Because `/workspace/project` is a bind mount of this repo, those files are
also visible from the host at the same path under the host repo root —
which is what makes the build-here-flash-there split convenient.

## Native unit tests: also in container

The PlatformIO `native` platform is pre-warmed in the image build,
so the host-side test environment runs without a device or further
downloads:

```bash
cd tlt_firmware
pio test -e native_test
```

## Flashing on the host

Two options, depending on what's on the host.

**BOOTSEL drag-and-drop** — no host PlatformIO needed:

1.  Hold `BOOTSEL` on the board while plugging it in. The Pico
    enumerates as a USB mass-storage volume.
2.  Copy `tlt_firmware/.pio/build/<env>/firmware.uf2` from the host
    file system onto that volume. The board reboots into the new
    firmware automatically.

**Host PlatformIO upload** — if PlatformIO is installed on the host:

```bash
cd <host repo>/tlt_firmware
pio run -e pimoroni_tiny2350 --target upload
```

Host PlatformIO reuses the container's `.pio/build/` artifacts.
If the host hasn't built at the pinned commit before,
it fetches its own copy of the platform and toolchain
into the host's `~/.platformio/`.

## Debug builds and the `Pi Debug Probe`

The `*-debug` environments use CMSIS-DAP via the Pi Debug Probe (see
`platformio.ini`). Same split applies: build in container, attach the
probe to the host, and run upload or debug from the host where the
probe is enumerated.
