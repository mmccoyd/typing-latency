# Flash firmware

## Download release files

Download the latest release files from
[GitHub release](https://github.com/mmccoyd/typing-latency-tester/releases)
and uncompress the release archive.


## Drag the .uf2 file onto the device

-   Put the microcontroller into boot mode by
    holding down the `BOOTSEL` button on the microcontroller board
    while plugging it into the computer, and then releasing the button.
-   Drive `RP2350` should appear on your computer with a virtual file system.
-   Drag the `tiny2350/firmware.uf2` file onto that drive.
-   The microcontroller should then reboot automatically, removing that drive.
-   The tester should then be ready for use.


