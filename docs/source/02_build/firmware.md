# Flash firmware

## Download firmware `.uf2` file

From the latest stable or preview
[GitHub release](https://github.com/mmccoyd/typing-latency/releases)
page,
in the Assets section,
download the `.uf2` file named for your microcontroller board.

Each release also publishes a `SHA256SUMS` file
you can use to confirm the download arrived intact.
That check and the others available are in
[Verifying a release](verify.md).

## Drag the `.uf2` file onto the device

-   Put the microcontroller into boot mode by
    holding down the `BOOTSEL` button on the microcontroller board
    while plugging it into the computer, and then releasing the button.
-   A drive named `RPI-RP2` (on RP2040 boards) or `RP2350` (on RP2350 boards)
    should appear on your computer with a small virtual filesystem.
-   Drag the firmware `.uf2` file onto that drive.
-   The microcontroller should then reboot automatically, removing that drive.
-   The tester should then be ready for use.

:::{note}
Your computer may warn that the drive wasn't ejected properly.
That's expected and harmless.
The board reboots once it has the whole firmware file,
which removes the virtual drive without ejecting it.
:::
