<!-- vale Google.Headings = NO -->

# XIAO RP2350 and RP2040

```{image} /_static/building/xiao_2040_wired.jpeg
:class: dark-light
:width: 300px
:align: center
:alt: The breadboard fully wired.
```

The Seeed Studio XIAO boards are tiny and low cost.
They have one fewer row of through-hole pins than the Pimoroni Tiny boards.
But the buttons on the XIAO 2040 are very small,
while those on the 2350 are even smaller.

For embedded development,
both of these have solder pads on the bottom for SWD,
but you would want to use their
[expansion base](https://wiki.seeedstudio.com/Seeeduino-XIAO-Expansion-Board/)
with its pogo pins to access them.


## Board specs and pinout

-   [Seeed Studio RP2040
        ](https://wiki.seeedstudio.com/XIAO-RP2040/)
-   [Seeed Studio RP2350
        ](https://wiki.seeedstudio.com/getting-started-xiao-rp2350/)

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

With the USB port pointing up and away from you,
leave three columns free to the right of the microcontroller
and two columns free to its left.

<!-- vale Google.Ordinal = NO -->

-   Left:
    -   Analog A2 at D2: 3rd pin down, sensor return lead (short)
-   Right:
    -   Ground: 2nd pin down
    -   Power 3v: 3rd pin down, sensor power lead (long)
    -   D10: 4th pin down, Third button
    -   D9: 5th pin down, Main button
    -   D8: 6th pin down, Second button

## Shops

-   RP2040
    -   [Seeed Studio pre-soldered
        ](https://www.seeedstudio.com/Seeed-Studio-XIAO-RP2040-Pre-Soldered-p-6333.html)
    -   [DigiKey
        ](https://www.digikey.com/en/products/detail/seeed-technology-co-ltd/102010428/14672129)
-   RP2350

    -   [Seeed Studio pre-soldered
        ](https://www.seeedstudio.com/Seeed-Studio-XIAO-RP2350-Pre-Soldered-p-6336.html)

    -   [PiHut][PiHut XIAO RP2350],
    -   [DigiKey
        ](https://www.digikey.com/en/products/detail/seeed-technology-co-ltd/102010637/26553898)



[Seeed Studio XIAO RP2350]: https://www.seeedstudio.com/Seeed-Studio-XIAO-RP2350-Pre-Soldered-p-6336.html
[PiHut XIAO RP2350]: https://thepihut.com/products/xiao-rp2350-raspberry-pi-rp2350?variant=53975452156289
