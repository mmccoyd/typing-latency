# Wire breadboard

```{image} /_static/building/tiny_2350_wired_sensor.jpeg
:class: dark-light
:width: 500px
:align: center
:alt: The breadboard fully wired with sensor jumpers and USB connected.
```

The Tiny should be wired as above, to make the below circuit.

The schematic's left vs. right layout closely
matches the pin locations for the Tiny 2350.
The only differences are that the Tiny 2350 has a built-in reset button
and that putting the third button on the left allows a tighter layout.

The organizing idea behind the button locations is that
`Run Test` is used most frequently, so it has the convenient spot in the corner,
`Change Pattern` is near it, and
`Change Hz` is off to the side, as the least frequently needed.

## Wiring

```{include} other_micro/_tiny_2350_wiring.md
```

## Schematic

```{figure} /_static/tlt_schematic.svg
:class: dark-light
:width: 100%
:alt: The schematic shows the light sensor and resistor on the left, the microcontroller in the center, and the buttons on the right.
```

