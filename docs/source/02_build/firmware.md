# Flash firmware

## Download release files

Download the latest release files from
[GitHub release](https://github.com/mmccoyd/typing-latency-tester/releases)
and uncompress the release archive.

The download will contain firmware files for several microcontroller boards.
Select the file named for your board.

## Drag the .uf2 file onto the device

-   Put the microcontroller into boot mode by
    holding down the `BOOTSEL` button on the microcontroller board
    while plugging it into the computer, and then releasing the button.
-   A drive with the board name should appear on your computer with a virtual file system.
-   Drag the firmware `.uf2` file onto that drive.
-   The microcontroller should then reboot automatically, removing that drive.
-   The tester should then be ready for use.


