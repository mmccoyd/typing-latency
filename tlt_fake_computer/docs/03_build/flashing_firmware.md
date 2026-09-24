# Building and flashing the firmware

The firmware can be built with the VSCode PlatformIO extension,
if the firmware sub project is opened as the root project in VSCode.
You can also build in the companion `tl-codev` container, if you'd like.
But flashing must be done from the host.
Status: this is the old PlatformIO plan. It needs a full Rust rework.

## Build in the `tl-codev` container

Bootstrap earlephilhower:
The first time only as platform isn't pre-warmed in the image.

```bash
cd tlt_fake_computer
pio pkg install --global --platform \
    "https://github.com/maxgerhardt/platform-raspberrypi.git"
```

Build

```bash
cd tlt_fake_computer
pio run -e pimoroni_tiny2040
```

Creates `tlt_fake_computer/.pio/build/pimoroni_tiny2040/firmware.uf2`,
visible on the host at the same path under your workspace,
as `/workspace/project` is bind-mounted.

## Flash from the host

Flashing is from the Pi Debug Probe over SWD.

Below here is old.

Hold `BOOTSEL` on the Tiny 2040 while plugging it in. The board
enumerates as a USB mass storage device, typically auto-mounted at
`/media/$USER/RP2040` (the label varies by Pico SDK version).

Copy the UF2 onto it:

```bash
cp tlt_fake_computer/.pio/build/pimoroni_tiny2040/firmware.uf2 \
    /media/$USER/RP2040/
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

## Why not flash from the container?

The `tl-codev` container doesn't have access to the host USB ports
so as to not add to the container host connection.
The host-side `BOOTSEL` drag is the standard Linux dev-loop.
USB passthrough would let `pio run -t upload` work end-to-end
inside the container.
Revisit if it gets old.

