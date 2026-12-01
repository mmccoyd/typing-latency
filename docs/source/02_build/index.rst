Build
=====

.. grid:: 1 2 2 2
   :gutter: 0

   .. grid-item-card::
    :margin: 0
    :shadow: none
    :text-align: center
    :img-top: /_static/parts/parts_pre.jpeg
    :link: ../_static/parts/parts_pre.jpeg
    :img-alt: The parts spread out before assembly: light sensor, shrink tubing, two jumper wires, resistor, breadboard, microcontroller, buttons, USB cable, wire strippers, and three spools of red, green, and black wire.
    :link-alt: Full-size photo of the parts

    Parts and tool

   .. grid-item-card::
    :margin: 0
    :shadow: none
    :text-align: center
    :img-top: /_static/building/tiny_2350_with_usb.jpeg
    :link: ../_static/building/tiny_2350_with_usb.jpeg
    :img-alt: The assembled tester with sensor and USB wires.
    :link-alt: Full-size photo of the assembled tester

    Tester

To build the tester, you need to assemble a few parts
to connect a sensor to a resistor and a microcontroller
to make the circuit below,
and you need to drag the firmware
onto the microcontroller drive.
No soldering is needed
if the microcontroller board has pre-soldered headers.
`Pre-compiled firmware <https://github.com/mmccoyd/typing-latency/releases>`__
is provided for the recommended boards.
For other boards,
you need to configure and compile the firmware for your board,
which can be done directly on
`GitHub <https://github.com/mmccoyd/typing-latency>`__.

The circuit creates a
`voltage divider <https://en.wikipedia.org/wiki/Voltage_divider>`__
for the microcontroller to read the brightness sensor
and provides four buttons for user control and reset.
Using colored wires in your build helps to keep straight the connections
for power (red), signal (green), and ground (black).


.. image:: /_static/tlt_breadboard_schematic.svg
   :class: dark-light
   :width: 100%
   :alt: The schematic shows the light sensor and resistor on the left, the microcontroller in the center, and the buttons on the right.


.. toctree::
   :maxdepth: 2

   parts_collect
   parts_prep
   wire_breadboard
   firmware
   verify


.. toctree::
   :maxdepth: 2
   :caption: Alternatives

   other_parts
   other_microcontrollers
   other_micro/index
   others
