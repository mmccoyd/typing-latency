# Phase 2—first code lands

Fifth scoping/build entry. Builds on
`2026-05-01-architecture-and-phasing.md`. This pass shipped
phase 2 from `DEV_PHASES.md`: a working `platformio.ini`, a
minimal `src/main.cpp` that boot-flashes green and sits at
SPACE, and a USB CDC device that enumerates as
`tlt fake computer`. Smoke test passed: green flash on boot,
single `/dev/ttyACM0` on the host.

## Flat, single env in platformio.ini

The phase 2 deliverable says "one env for the Pimoroni Tiny
2350" and that's literally what landed: a single
`[env:pimoroni_tiny2350]` block, no `earlephilhower_common`
base to extend from.

The alternative—mirroring `tlt_firmware/platformio.ini`'s
`[env:earlephilhower_common]` and per-board envs structure—was
rejected for now. It's empty scaffolding until phase 7 adds a
mode-flipped second env. If phase 7 lands a second env, three
lines of churn pulls a common base out then. If it instead uses
a swappable `-D` flag on a single env, no refactor at all.
YAGNI either way.

Other deliberate omissions from the firmware-side ini:

-   No `lib_deps`. `lib/` is empty until phase 3 introduces the
    platform-independent core.
-   No `native_*` envs. Phase 3 adds them when there's
    host-testable code to run.
-   No `lib_compat_mode = strict`. Pointless without
    platform-specific libs to enforce against.
-   No `cpp_flags.py`, `tl-expected`, or `CPPLINT.cfg`.
    Firmware-only niceties; pull them in later if a real need
    appears.

## Minimal main.cpp, no led_io split yet

`docs/architecture.md` calls for an `src/led_io.{h,cpp}` that
owns RGB pin driving and the boot flash. That extraction got
deferred to phase 3.

Phase 2 has exactly two LED actions: the boot green flash and
LED off for SPACE. A two-action module is premature abstraction.
Phase 3 introduces real LED state management—`led_state`'s
`SetSpace`/`SetChar`/`FlashBlue` commands plus the refresh
scheduler—and at that point pulling pin driving into `led_io`
gives the abstraction something to mediate. Today, the two
helpers (`ledOff`, `ledOnly`) sit in `main.cpp` and that's
fine.

## TinyUSB took three iterations

CDC bring-up was the load-bearing tricky bit, and the path to
"it just works" wasn't obvious. Three failed configurations on
the way:

-   **`Serial.begin(115200)`.** With `-DUSE_TINYUSB` on the
    earlephilhower core, `Serial` isn't the CDC device. The
    core hands USB to Adafruit_TinyUSB and the CDC instance is
    named `SerialTinyUSB`. Linker errored on
    `undefined reference to Serial` and to
    `Adafruit_USBD_CDC::begin(unsigned long)`.
-   **Drop the `Serial.begin()` call entirely, no TinyUSB
    headers.** Build succeeded. Device flashed; green flash
    appeared on boot. But `lsusb` showed nothing, no `dmesg`,
    no `/dev/ttyACM*`. The USB peripheral came up but
    advertised no class descriptors—Adafruit_TinyUSB wasn't
    linked, because PlatformIO's LDF only pulls a library in
    when something `#include`s one of its headers.
-   **`#include <Adafruit_TinyUSB.h>` plus an explicit
    `Adafruit_USBD_CDC usb_cdc; usb_cdc.begin(0)`.** Device
    enumerated—as *two* CDC interfaces. `CFG_TUD_CDC` defaults
    to 2 on rp2040/rp2350; the core's auto-instantiated
    `SerialTinyUSB` claims one slot and the explicit instance
    claims another. `tio` showed `/dev/ttyACM0` and `ttyACM1`.

The settled answer: include `<Adafruit_TinyUSB.h>` to force
the library into the link, then let the core's `SerialTinyUSB`
be the only CDC. No explicit instance, no `.begin()` call.
`tlt_firmware/lib/tlt_device/src/typing_latency_tester.cpp:31`
uses the same pattern—wraps `SerialTinyUSB` without ever
calling its `.begin()`.

The rationale lives at the include site in `src/main.cpp`, not
in `setup()`, so future readers tempted to drop a "useless"
include find the warning at the right place.

## Build and flash workflow on Linux

Added `docs/build_in_termial.md` documenting the loop.
PlatformIO's VS Code sidebar treats the workspace root as the
project root and can't find this project's `platformio.ini`
because the workspace root is `/workspace`, the multi-project
repo. Drive the build from the integrated terminal and flash
from the host via BOOTSEL on the Tiny 2350. The build output
sits on the workspace bind mount, so the UF2 is visible on the
host without any extra wiring.

Two devcontainer specifics worth recording:

-   `PLATFORMIO_DISABLE_AUTO_INSTALLATION=1` in the devcontainer
    image blocks `pio run` from auto-fetching missing platforms.
    The earlephilhower platform isn't pre-warmed (only `native`
    is), so first build needs a manual
    `pio pkg install --global --platform
    "https://github.com/maxgerhardt/platform-raspberrypi.git"`.
-   `devcontainer.json` doesn't pass USB devices through, so
    `pio run -t upload` can't see the board. Flashing happens
    from the host. Adding USB passthrough to `runArgs` would
    let in-container upload work, but the host-side BOOTSEL
    drag is the standard Linux dev-loop and doesn't need any
    container reconfig. Revisit if it gets old.

## What didn't change

The architecture and phasing settled in
`2026-05-01-architecture-and-phasing.md` are intact. Phase 2
shipped exactly what `DEV_PHASES.md` called for, and the
deferred decisions (mode flag in phase 7, PID/VID in phase 8,
`led_io` extraction in phase 3) stay deferred.

## What's next

Phase 3 lands `refresh_scheduler` and `led_state` under
`lib/tlt_fake_common/`, plus `native_main` and `native_test`
envs in `platformio.ini`, all native-tested via GoogleTest.
