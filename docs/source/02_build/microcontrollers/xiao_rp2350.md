<!-- vale Google.Headings = NO -->

# XIAO RP2350 and RP2040

<!-- vale Google.Headings = YES -->

```{image} /_static/building/xiao_2040_wired.jpeg
---
class: dark-light
width: 300px
align: center
alt: >-
  The Seeed Studio XIAO RP2040 sits across the center channel of a
  quarter-size breadboard, USB connector at the top, with three buttons
  down the right side. The analog wires run in the outer two columns on
  the left and the outer column on the right, to one row above the
  resistor. The power wire runs from inside the buttons on the right
  across to above the resistor on the left. The ground wires run from
  outside the buttons at the top to inside them at the resistor. The
  resistor lies five rows below the board pins, spanning from the left
  side to the right.
---
```

The Seeed Studio XIAO boards are tiny and low cost.
They have one fewer row of through-hole pins than the Pimoroni Tiny boards.
But the buttons on the XIAO 2040 are very small,
while those on the 2350 need a tool to press, rather than a fingertip.

For embedded development,
both have solder pads on the bottom for SWD,
but you would want to use their
[expansion base](https://wiki.seeedstudio.com/Seeeduino-XIAO-Expansion-Board/)
with its pogo pins to access them.


## Board specs and pinout

-   [Seeed Studio RP2040](
     https://wiki.seeedstudio.com/XIAO-RP2040/)
        and [pinout](https://wiki.seeedstudio.com/XIAO-RP2040/#hardware-overview)
-   [Seeed Studio RP2350](
    https://wiki.seeedstudio.com/getting-started-xiao-rp2350/)
    and [pinout](https://wiki.seeedstudio.com/XIAO_RP2350_Pin_Multiplexing/)

## Wiring

These two boards can use the same wiring, though the firmware is unique to each.

<!-- vale Google.Will = NO -->

Insert the microcontroller into the breadboard
with the USB port pointing up and away from you
along the breadboard center line.
Position the microcontroller so that there is exactly
one row of breadboard pins
left unused just under the USB connector.
That will give an easier experience for plugging and unplugging
the USB cable.
Leave two columns free to the left of the microcontroller
and three columns free to its right.

<!-- vale Google.Ordinal = NO -->

The XIAO boards have no pin labels on top,
so these name each pin by its position and GP number,
with the pinout diagram's D name after.

-   Left:
    -   Sensor: 3rd pin down `GP28`, A2 and D2, sensor return lead (short)
-   Right:
    -   Ground: 2nd pin down `GND`
    -   Power: 3rd pin down `3V3`, sensor power lead (long)
    -   **Hz** button: 4th pin down `GP3`, D10, to GND two pins above
    -   **Test** button: 5th pin down `GP4`, D9
    -   **Pattern** button: 6th pin down `GP2`, D8

For UART debug log monitoring, if you want it:

-   Transmit: Bottom pin on the left `GP0`, `D6`, `TX0`, at 921,600 baud
-   Ground: 2nd pin on the right `GND`.

## Shops

-   RP2040
    -   [Seeed Studio pre-soldered][Seeed 2040]
    -   [DigiKey][DigiKey 2040]
-   RP2350
    -   [Seeed Studio pre-soldered][Seeed 2350]
    -   [PiHut][PiHut XIAO RP2350]
    -   [DigiKey][DigiKey 2350]

[PiHut XIAO RP2350]: https://thepihut.com/products/xiao-rp2350-raspberry-pi-rp2350?variant=53975452156289
[Seeed 2040]: https://www.seeedstudio.com/Seeed-Studio-XIAO-RP2040-Pre-Soldered-p-6333.html
[Seeed 2350]: https://www.seeedstudio.com/Seeed-Studio-XIAO-RP2350-Pre-Soldered-p-6336.html
[DigiKey 2040]: https://www.digikey.com/en/products/detail/seeed-technology-co-ltd/102010428/14672129
[DigiKey 2350]: https://www.digikey.com/en/products/detail/seeed-technology-co-ltd/102010637/26553898
