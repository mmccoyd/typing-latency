# Build and flash in terminal

Can build in container but flash needs to be on host.

## Build in the container

Bootstrap earlephilhower: first time only as platform not pre-warmed in image.

```bash
pio pkg install --global --platform \
    "https://github.com/maxgerhardt/platform-raspberrypi.git"
```

Build

```bash
cd /workspace/tlt_fake_computer
pio run -e pimoroni_tiny2350
```

Creates `tlt_fake_computer/.pio/build/pimoroni_tiny2350/firmware.uf2`,
visible on the host at the same path under your workspace,
as `/workspace` is bind-mounted.

## Flash from the host

Hold `BOOTSEL` on the Tiny 2350 while plugging it in. The board
enumerates as a USB mass storage device, typically auto-mounted at
`/media/$USER/RP2350` (the label varies by Pico SDK version).

Copy the UF2 onto it:

```bash
cp tlt_fake_computer/.pio/build/pimoroni_tiny2350/firmware.uf2 \
    /media/$USER/RP2350/
```

The board reboots and runs the firmware. The mass-storage drive
disappears.

## Verify the CDC port

After flashing, the board enumerates as a CDC serial device on the
host:

```bash
ls /dev/ttyACM*
# or: tio --list
# or: lsusb
```

To watch the port:

```bash
tio /dev/ttyACM0
```

## Why this way

VS Code's dev-containers extension opens this repo at `/workspace`,
which is the multi-project repo root—not a PlatformIO project
root. The PlatformIO sidebar's build and upload buttons expect the
workspace to *be* a project, so they can't see this project's
`platformio.ini`. Drive the build from the integrated terminal
instead.

Flashing from inside the container doesn't work either: the
devcontainer doesn't pass USB devices through. The build output is
bind-mounted to the host, though, so you flash from the host shell
using `BOOTSEL`.

## Why not flash from the container?

`devcontainer.json` doesn't add `--device=` or `/dev/bus/usb` to
`runArgs`, so the container can't see USB devices. USB passthrough
would let `pio run -t upload` work end-to-end inside the container,
but the host-side `BOOTSEL` drag is the standard Linux dev-loop and
doesn't need any container reconfiguration. Revisit if it gets old.

